"""Optional spatial holdout with 2021 ABS counts and ASGS Edition 3 areas.

Source data from the Australian Bureau of Statistics (CC BY 4.0).
All derived estimates are for validation. No finer data are distributed.
"""

import argparse
from collections import defaultdict
import hashlib
from pathlib import Path
import subprocess

import numpy as np
import openpyxl
from scipy import optimize, special, stats


PRODUCTS = [
    ("https://www.abs.gov.au/census/guide-census-data/mesh-block-counts/2021/"
     "Mesh%20Block%20Counts%2C%202021.xlsx",
     "1ab520c2ff0e07ca88729258c30ee9f7a7133df113a81bac94812582f3b540a3"),
    ("https://www.abs.gov.au/statistics/standards/australian-statistical-geography-standard-asgs/"
     "edition-3-july-2021-june-2026/access-and-downloads/allocation-files/MB_2021_AUST.xlsx",
     "cbfe8b98ed17c3be994f5635bd5fd4cc721b6f798d14f583c41a32c6b6973884"),
]


def products(cache):
    cache.mkdir(parents=True, exist_ok=True)
    paths = []
    for i, (url, digest) in enumerate(PRODUCTS):
        path = cache / f'abs-{i}.xlsx'
        data = path.read_bytes() if path.exists() else subprocess.check_output([
            "curl", "-fsSL", "--retry", "3", "--retry-all-errors",
            "--connect-timeout", "30", "--max-time", "180", url])
        if hashlib.sha256(data).hexdigest() != digest:
            raise ValueError(f"unexpected release or corrupt download for {path}")
        if not path.exists():
            path.write_bytes(data)
        paths.append(path)
    return paths


def region(paths):
    counts = {}
    book = openpyxl.load_workbook(paths[0], read_only=True, data_only=True)
    for name in ('Table 2', 'Table 2.1'):
        for row in book[name].iter_rows(min_row=8, values_only=True):
            key, land, area, homes, people, state = row[:6]
            if str(state) != '2':
                continue
            if str(key) in counts:
                raise ValueError(f'duplicate key {key}')
            counts[str(key)] = (land, area, homes, people)
    book.close()
    joined = {}
    book = openpyxl.load_workbook(paths[1], read_only=True, data_only=True)
    for row in book['MB_2021_AUST'].iter_rows(min_row=2, max_col=14, values_only=True):
        key = str(row[0])
        if key not in counts:
            continue
        if key in joined:
            raise ValueError(f'duplicate assignment {key}')
        land, area, homes, people = counts[key]
        if row[1] != land:
            raise ValueError(f'land-use mismatch for {key}')
        joined[key] = (key, land, area, homes, people, row[4], row[5], row[7], row[9], row[10], row[11])
        if len(joined) == len(counts):
            break
    book.close()
    if len(joined) != len(counts) or len(counts) != 88739:
        raise ValueError('incomplete Victorian concordance')
    return sorted(joined.values())


def aggregates(rows):
    # Group before prediction. Each row is one Mesh Block. No fine count
    # enters a predictor or the pilot-selection rule.
    table = defaultdict(lambda: defaultdict(lambda: np.zeros(7)))
    west = set()
    for key, land, area, homes, people, sa1, sa2, sa3, sa4, name, gccsa in rows:
        if gccsa != '2GMEL':
            continue
        if sa4 == '213':
            west.add(sa2)
        area, homes, people = float(area), int(homes), int(people)
        density = homes / area
        group = 3 if land != 'Residential' else (0 if density < 1000 else (1 if density < 4000 else 2))
        x = table[sa2][sa1]
        x[group] += homes
        x[4] += 1
        x[5] += area
        x[6] += people
    groups = []
    for sa2 in sorted(table):
        rows = np.array([table[sa2][k] for k in sorted(table[sa2])])
        kind = 2 if sa2 in west else int(sa2.endswith('0'))
        groups.append((kind, rows.sum(axis=0), rows))
    if len(groups) != 361 or len(west) != 61 or sum(len(c) for k, p, c in groups if k == 2) != 1967:
        raise ValueError("unexpected geography")
    return groups


def protocol(groups, stage):
    def entry(x, hide):
        return [str(-1 if hide else int(x[6])), *map(str, x[:5])]

    lines = [f"{stage} {len(groups)}"]
    for kind, parent, children in groups:
        split = (kind == 2 and stage > 0) or (kind == 1 and stage == 2)
        line = [str(kind), str(len(children) if split else 0), *entry(parent, kind == 2 and stage == 0)]
        if split:
            for child in children:
                line.extend(entry(child, kind == 2))
        lines.append(" ".join(line))
    return "\n".join(lines)+"\n"


class Reference:
    """Independent log likelihood and randomized quasi-Monte Carlo check."""

    def __init__(self, groups, stage):
        self.parents = np.array([p for k, p, c in groups if k != 2 or stage > 0])
        self.prior = np.log([2.5]*4 + [1.] + [.02]*(1 + (stage == 2)))
        self.scale = np.array([.7]*4 + [2.] + [1.5]*(1 + (stage == 2)))
        self.pilots = None
        if stage == 2:
            self.pilots = np.array([p for k, p, c in groups if k == 1])
            self.children = np.concatenate([c for k, p, c in groups if k == 1])
            np.testing.assert_equal((len(self.pilots), len(self.children)), (31, 908))

    @staticmethod
    def split(data, rates, precision):
        shape = (rates @ data[:, :5].T) * precision
        counts = data[:, 6]
        return np.sum(special.gammaln(counts+shape) - special.gammaln(shape)
                      - special.gammaln(1+counts), axis=1)

    def log_density(self, x):
        x = np.atleast_2d(x)
        values = np.exp(x)
        rates = values[:, :5]
        kappa = values[:, 5:6]
        shape = (rates @ self.parents[:, :5].T) * kappa
        count = self.parents[:, 6]
        ll = stats.nbinom.logpmf(count, shape, kappa/(1+kappa)).sum(axis=1)
        if self.pilots is not None:
            eta = values[:, 6:7]
            ll += self.split(self.children, rates, eta) - self.split(self.pilots, rates, eta)
        return ll - .5*np.sum(((x-self.prior)/self.scale)**2, axis=1)

    def importance(self):
        # Fit a separate mode and curvature in Python. The multivariate-t
        # proposal is corrected by the full density of every Sobol point.
        f = lambda x: -self.log_density(x)[0]
        result = optimize.minimize(f, self.prior, method='Nelder-Mead',
                                   options={'maxiter': 6000, 'xatol': 1.e-5, 'fatol': 1.e-5, 'adaptive': True})
        if not result.success:
            raise RuntimeError(result.message)
        x = result.x
        n, eps, df = len(x), .0005, 7
        step = eps*np.eye(n)
        hessian = np.array([[(f(x+a+b)-f(x+a-b)-f(x-a+b)+f(x-a-b))/(4*eps**2)
                             for a in step] for b in step])
        proposal = np.linalg.inv(hessian)
        u = stats.qmc.Sobol(n+1, seed=1601).random_base2(14)
        standardized = stats.norm.ppf(u[:, :n]) * np.sqrt(df/stats.chi2.ppf(u[:, n:], df))
        points = x + standardized @ np.linalg.cholesky(proposal).T
        scores = np.concatenate([self.log_density(block) for block in np.split(points, 128)])
        scores -= stats.multivariate_t.logpdf(points, loc=x, shape=proposal, df=df)
        weight = special.softmax(scores)
        return weight @ points, 1/(weight @ weight)

    def verify(self, out):
        # Keep loglikelihood evaluation separate from MCMC verification.
        states = out['state'][:, 1:]
        density = np.concatenate([self.log_density(block) for block in np.split(states, 20)])
        np.testing.assert_allclose(out['state'][:, 0], density, atol=1.e-5, rtol=0)
        estimate, ess = self.importance()
        mean, sd, rhat, effective = out['parameter'].T
        if not (np.all(rhat < 1.02) and np.all(effective > 400) and ess > 500):
            raise AssertionError('insufficient MCMC or importance-sampling precision')
        discrepancy = np.max(abs(mean-estimate)/sd)
        if discrepancy > .15:
            raise AssertionError(f'posterior means differ by {discrepancy:.4f} standard deviations')
        print(f'  max Rhat {rhat.max():.4f}, minimum chain ESS {effective.min():.0f}, '
              f'importance ESS {ess:.0f}, max posterior difference {discrepancy:.4f} SD')


def moments(west, stage, states):
    values = np.exp(states[:, 1:])
    results = []
    for parent, children in west:
        if stage == 0:
            mean = values[:, :5] @ parent[:5, None]
            process = mean * (1+1/values[:, 5:6])
        else:
            mu = values[:, :5] @ children[:, :5].T
            alpha = mu * values[:, -1:]
            scale = alpha.sum(axis=1, keepdims=True)
            total = parent[6]
            # Marginal variance from the beta-binomial law.
            process = total * alpha * (scale-alpha) * (scale+total) / (scale**2 * (scale+1))
            mean = total * alpha / scale
        results.append(np.column_stack((mean.mean(axis=0), process.mean(axis=0), mean.var(axis=0))))
    return np.concatenate(results)


def run(binary, groups, stage):
    stdout = subprocess.check_output([str(binary.resolve()), '--melbourne'],
                                     input=protocol(groups, stage), text=True)
    fields = defaultdict(list)
    for line in stdout.splitlines():
        key, *values = line.split()
        fields[key].append(list(map(float, values)))
    return {k: np.asarray(v) for k, v in fields.items()}


def report(name, y, pred, intervals=None):
    error = pred-y
    summary = (f'{name}  bias {error.mean():+.2f}, MAE {np.mean(abs(error)):.2f}, '
               f'RMSE {np.sqrt(np.mean(error**2)):.2f}, WAPE {np.sum(abs(error))/np.sum(y):.2%}')
    if intervals is not None:
        lo, hi = intervals.T
        covered = (y >= lo) & (y <= hi)
        score = hi-lo + 20*(np.maximum(lo-y, 0)+np.maximum(y-hi, 0))
        summary += (f', coverage {covered.mean():.2%}, mean width {(hi-lo).mean():.2f}, '
                    f'interval score {score.mean():.2f}, below/above {(y<lo).sum()}/{(y>hi).sum()}')
    print(summary)


def validate(binary, groups):
    west = [(p, ch) for kind, p, ch in groups if kind == 2]
    truth = np.concatenate([ch[:, 6] for p, ch in west])
    n_blocks = int(sum(p[4] for p, ch in west))
    print(f'{n_blocks} Mesh Blocks, {len(west)} SA2, {len(truth)} SA1, '
          f'{int(truth.sum())} usual residents in summed releases')
    area = np.concatenate([p[6]*ch[:, 5]/p[5] for p, ch in west])
    homes = np.concatenate([p[6]*ch[:, :4].sum(axis=1)/p[:4].sum() if p[:4].sum()
                            else p[6]*ch[:, 5]/p[5] for p, ch in west])
    report('SA1 area weights', truth, area)
    report('SA1 dwelling weights', truth, homes)
    for stage, label in enumerate(('SA2 forecast', 'SA1 shared precision', 'SA1 pilot splits')):
        out = run(binary, groups, stage)
        target = out['target']
        observed = truth if stage else np.array([p[6] for p, ch in west])
        report(label, observed, target[:, 0], target[:, 3:])
        Reference(groups, stage).verify(out)
        np.testing.assert_allclose(target[:, :3], moments(west, stage, out['state']),
                                   rtol=1.e-8, atol=1.e-7)
        if stage:
            i = 0
            for p, ch in west:
                np.testing.assert_allclose(target[i:i+len(ch), 0].sum(), p[6], rtol=0, atol=1.e-6)
                i += len(ch)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--binary', type=Path, required=True)
    parser.add_argument('--cache', type=Path, required=True)
    args = parser.parse_args()
    validate(args.binary, aggregates(region(products(args.cache))))


if __name__ == '__main__':
    main()
