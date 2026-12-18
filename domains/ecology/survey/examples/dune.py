"""Dune meadow survey experiment. Pinned vegan inputs and independent reference."""

import argparse
import csv
import hashlib
from itertools import combinations, product
from math import comb
from pathlib import Path
import subprocess

import numpy as np
import rdata

REVISION = "26a2f46b2a3434c211c2d445678c101bb0b462e1"
RELEASE = {"dune": "613156178d6b7cc81579e7f096b4202229e83bc871f7974e1e3ef16389e75b18",
           "dune.env": "7a1cda26babc5db30d7ae3def2b10c2bb4f3d0002f078afbf2307829f60b09c5"}
LABELS = ("BF", "HF", "NM", "SF")
SCENARIOS = ("recorded", "uniform", "cover")
POLICIES = ("single", "flexible", "protected")


def load(cache, download):
    tables = {}
    for name, digest in RELEASE.items():
        path = cache / f"{name}.rda"
        if path.exists():
            raw = path.read_bytes()
        elif download:
            url = f"https://raw.githubusercontent.com/cran/vegan/{REVISION}/data/{name}.rda"
            raw = subprocess.run(["curl", "-fsSL", "--max-time", "60", "--retry", "2", url],
                                 check=True, stdout=subprocess.PIPE).stdout
        else:
            raise FileNotFoundError(f"provide {path} or use --download")
        if hashlib.sha256(raw).hexdigest() != digest:
            raise ValueError(f"unexpected {name} release")
        if not path.exists():
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(raw)
        tables[name] = rdata.read_rda(path)[name]
    cover = tables["dune"]
    group = tables["dune.env"]["Management"]
    if not group.index.equals(cover.index) or cover.shape != (20, 30):
        raise ValueError("plot identities or data shape changed")
    h = np.array([LABELS.index(k) for k in group])
    x = cover.to_numpy(dtype=float)
    if not np.isin(x, np.arange(10)).all() or (x > 0).sum() != 197:
        raise ValueError("invalid cover data")
    print("Plots by management", list(zip(LABELS, np.bincount(h).tolist())))
    print("Single-plot records", list(cover.columns[(x > 0).sum(axis=0) == 1]))
    return x.astype(int), h


def launch(exe, x, h):
    payload = "".join(f"{g} "+" ".join(map(str, row))+"\n" for g, row in zip(h, x))
    text = subprocess.run([str(exe.resolve())], input=payload, check=True,
                          text=True, stdout=subprocess.PIPE).stdout
    raw = {}
    for line in text.splitlines():
        name, *fields = line.split()
        n = {"curve": 3, "plan": 2}[name]
        key = (name, *map(int, fields[:n]))
        arr = np.array(fields[n:], dtype=float)
        if key in raw or not np.isfinite(arr).all():
            raise ValueError(f"duplicate or invalid row {key}")
        raw[key] = arr
    return raw


def all_subsets(x, rare):
    # Each 30-bit word represents all recorded taxa in a subset of plots.
    bits = np.array([sum(1 << int(j) for j in np.flatnonzero(row)) for row in x], dtype=np.uint32)
    rare_mask = np.uint32(sum(1 << int(j) for j in rare))
    unions = np.zeros(1, dtype=np.uint32)
    sizes = np.zeros(1, dtype=np.uint8)
    for mask in bits:
        unions = np.r_[unions, unions | mask]
        sizes = np.r_[sizes, sizes+1]
    richness = np.unpackbits(unions.view(np.uint8).reshape(-1, 4), axis=1).sum(axis=1)
    for n in range(21):
        sub = sizes == n
        if sub.sum() != comb(20, n):
            raise AssertionError("missing subset")
        z = richness[sub]
        priorities = unions[sub] & rare_mask
        yield (np.array([z.mean(), z.var(), 0., (priorities == rare_mask).mean(), (priorities > 0).mean()]),
               np.quantile(z, [.05, .5, .95], method="inverted_cdf"))


def model(x, scenario):
    p = np.where(x > 0, .6 if scenario == 1 else np.where(x <= 2, .35, .85), 0.)
    return p


def miss(p, rare, visits):
    # Miss a single taxon, miss both in one campaign, miss both in
    # independent campaigns revisiting the same plots, and miss all three.
    marginal = (1-.9*p)**visits
    joint = (.1+.9*(1-p[:, :, None])*(1-p[:, None, :]))**visits
    idx = np.arange(p.shape[1])
    joint[:, idx, idx] = marginal
    independent = marginal[:, :, None]*marginal[:, None, :]
    triple = (.1+.9*(1-p[:, rare]).prod(axis=1))**visits
    return marginal, joint, independent, triple


def polynomial(a):
    # Coefficient of z^k in product_i (1 + a_i z), divided by the
    # number of k-subsets. Ordinary polynomial arithmetic in NumPy.
    columns = []
    for v in a.reshape(len(a), -1).T:
        coefficients = np.array([1.])
        for r in v:
            coefficients = np.convolve(coefficients, [1., r])
        columns.append(coefficients/[comb(len(a), k) for k in range(len(a)+1)])
    return np.array(columns).T.reshape((len(a)+1, *a.shape[1:]))


def moments(tables, rare):
    f, joint, independent, triple = tables
    mean = len(f)-f.sum()
    site = independent.sum()-f.sum()**2
    obs = (joint-independent).sum()
    # Inclusion-exclusion for the three singleton taxa.
    all_seen = 1-f[rare].sum()+sum(joint[i, j] for i, j in combinations(rare, 2))-triple
    return [mean, site, obs, all_seen, 1-triple]


def curves(x, rare, raw, check):
    rows = []
    for n, (ref, quantiles) in enumerate(all_subsets(x, rare)):
        values = raw.pop(("curve", 0, 1, n))
        check(values, ref)
        rows.append(["recorded", 1, n, *values, *quantiles])
    for scenario, visits in product((1, 2), (1, 2)):
        coeff = [polynomial(v) for v in miss(model(x, scenario), rare, visits)]
        for n in range(21):
            values = raw.pop(("curve", scenario, visits, n))
            check(values, moments([v[n] for v in coeff], rare))
            rows.append([SCENARIOS[scenario], visits, n, *values, "", "", ""])
    return rows


def choices(x, h, rare):
    # Directly average over all subsets within each of the four small
    # strata. These use neither the pooled polynomials nor the C++ recursion.
    result = []
    for g in range(4):
        group = x[h == g]
        cache = {}
        for scenario, visits in product((1, 2), (1, 2)):
            arrays = miss(model(group, scenario), rare, visits)
            for n in range(1, len(group)+1):
                masks = np.array(list(combinations(range(len(group)), n)))
                cache[scenario, n, visits] = [v[masks].prod(axis=1).mean(axis=0) for v in arrays]
        result.append(cache)
    return result


def designs(x, h, rare, raw, check):
    cache = choices(x, h, rare)
    rows = []
    for policy in range(3):
        options = [list(product(range(1, n+1), [1, 2] if policy else [1])) for n in np.bincount(h)]
        menu = list(product(*options))
        cost = np.array([sum(n*(v+2) for n, v in item) for item in menu])
        probabilities = []
        for scenario in (1, 2):
            failure = np.ones((len(menu), 30))
            for j, table in enumerate(cache):
                failure *= np.stack([table[scenario, *a[j]][0] for a in menu])
            probabilities.append(1-failure)
        probabilities = np.stack(probabilities)
        worst = probabilities.sum(axis=2).min(axis=0)
        average = probabilities.sum(axis=2).mean(axis=0)
        floor = probabilities[:, :, rare].min(axis=(0, 2))
        for budget in range(12, 81, 4):
            ans = raw.pop(("plan", policy, budget))
            possible = cost <= budget
            valid = possible & (floor >= (.35 if policy == 2 else 0)-1e-12)
            check(ans[:2], [possible.sum(), valid.sum()])
            row = [POLICIES[policy], budget, *ans]
            if valid.any():
                ok = valid & (worst >= worst[valid].max()-1e-11)
                ok &= average >= average[ok].max()-1e-11
                index = np.flatnonzero(ok & (cost == cost[ok].min()))[0]
                plan = menu[index]
                check(ans[2:11], [cost[index], *np.ravel(plan)])
                for j in range(2):
                    tables = [cache[g][j+1, *a] for g, a in enumerate(plan)]
                    ref = moments([np.prod(np.stack(v), axis=0) for v in zip(*tables)], rare)
                    check(ans[11+3*j:14+3*j], [ref[0], ref[1]+ref[2], ref[3]])
                if len(ans) != 17:
                    raise ValueError("invalid allocation row")
                row.extend([min(ans[11], ans[14]), floor[index]])
            elif len(ans) != 2:
                raise ValueError("infeasible allocation reported")
            else:
                row.extend([""]*17)
            rows.append(row)
    return rows


def save(path, titles, rows):
    with path.open("w", newline="", encoding="utf-8") as f:
        out = csv.writer(f)
        out.writerow(titles.split())
        for row in rows:
            if len(row) != len(titles.split()):
                raise ValueError("incorrect field count")
            out.writerow(row)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("--cache", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--download", action="store_true")
    args = parser.parse_args()
    x, h = load(args.cache, args.download)
    rare = np.flatnonzero((x > 0).sum(axis=0) == 1)
    raw = launch(args.executable, x, h)
    count = 0

    def check(answer, expected):
        nonlocal count
        if np.shape(answer) != np.shape(expected):
            raise AssertionError("reference shape mismatch")
        np.testing.assert_allclose(answer, expected, atol=1e-9, rtol=1e-10)
        count += len(expected)

    accumulation = curves(x, rare, raw, check)
    plans = designs(x, h, rare, raw, check)
    if raw:
        raise AssertionError(f"unverified output {list(raw)}")
    print(f"Compared {count} values, including exact enumeration of {2**20:,} plot subsets.")
    args.output.mkdir(parents=True, exist_ok=True)
    save(args.output/"curve.csv", "scenario visits plots mean site_variance observation_variance "
         "all_three any_three q05 q50 q95", accumulation)
    save(args.output/"design.csv", "policy budget within_budget feasible cost BF_n BF_visits HF_n HF_visits "
         "NM_n NM_visits SF_n SF_visits uniform_mean uniform_variance uniform_all cover_mean cover_variance "
         "cover_all worst_mean minimum_singleton_probability", plans)
    for row in accumulation:
        if row[2] == 10:
            print(f"{row[0]} {row[1]} visit(s), 10 plots, mean {row[3]:.5f}, P(all) {row[6]:.6f}")
    for row in plans:
        if row[1] == 40:
            print(f"{row[0]} at 40, worst mean {row[-2]:.5f}, cover P(all) {row[-3]:.6f}")


if __name__ == "__main__":
    main()
