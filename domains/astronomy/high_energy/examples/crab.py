"""Joint Crab counts and an independent spectral fit. See ../crab.md."""
import argparse
from concurrent.futures import ThreadPoolExecutor
from hashlib import sha256
import io
from pathlib import Path
import subprocess

from astropy.io import fits
import numpy as np
from scipy.optimize import brentq, minimize
from scipy.special import xlogy
from scipy.stats import nbinom, poisson

BASE = "https://raw.githubusercontent.com/open-gamma-ray-astro/joint-crab/e395425f94e1357f956700d2b59d4902ca63e71d/results/spectra/"
SHA = "aeae95162a98e3ebf80e57902f2f86087eb538219afffb75be3433b49082309b"
FILES = {"fermi": ["obs0"], "fact": ["stacked"],
         "hess": ["obs23523", "obs23526", "obs23559", "obs23592"],
         "magic": ["obs5029747", "obs5029748"], "veritas": ["obs54809", "obs57993"]}
UNIT = 1e-11


def retrieve(path, fetch):
    names = sorted(f"{t}/{prefix}_{obs}.fits" for t in FILES for obs in FILES[t]
                   for prefix in ("pha", "bkg", "rmf", "arf"))

    def read(name):
        file = path/name
        if file.is_file():
            return file.read_bytes()
        if not fetch:
            raise FileNotFoundError(f"Supply {file} or use --fetch")
        return subprocess.check_output(["curl", "-fsSL", "--proto", "=https", "--max-time", "60",
                                        "--max-filesize", "40000", "--retry", "2", BASE+name])

    digest = sha256()
    with ThreadPoolExecutor(3) as pool:
        content = dict(zip(names, pool.map(read, names)))
    for name, data in content.items():
        digest.update((name+"\n").encode())
        digest.update(data)
    if digest.hexdigest() != SHA:
        raise ValueError("unexpected joint-crab revision")
    for name, data in content.items():
        if not (path/name).exists():
            (path/name).parent.mkdir(parents=True, exist_ok=True)
            (path/name).write_bytes(data)


def observation(path, instrument, obs, common):
    def source(prefix):
        return fits.open(path/instrument/f"{prefix}_{obs}.fits", memmap=False)

    with source("pha") as p, source("bkg") as b, source("rmf") as r, source("arf") as a:
        pha, bkg, rmf, arf = [f[1].data for f in (p, b, r, a)]
        n, k = len(pha), len(arf)
        for f in (p, b, r):
            np.testing.assert_array_equal(f["EBOUNDS"].data["CHANNEL"], np.arange(n))
            for col in ("E_MIN", "E_MAX"):
                np.testing.assert_allclose(p[2].data[col], f[2].data[col])
                if f[2].columns[col].unit != "keV":
                    raise ValueError("reconstructed energy units")
        for d in (pha, bkg):
            np.testing.assert_array_equal(d["CHANNEL"], np.arange(n))
            np.testing.assert_array_equal(d["AREASCAL"], np.ones(n))
        for col in ("ENERG_LO", "ENERG_HI"):
            np.testing.assert_allclose(arf[col], rmf[col], rtol=1e-6)
            if a[1].columns[col].unit != "keV" or r[1].columns[col].unit != "keV":
                raise ValueError("true energy units")
        if a[1].columns["SPECRESP"].unit != "cm2":
            raise ValueError("area units")
        matrix = np.zeros((k, n))
        for index, row in enumerate(rmf):
            offset = last = 0
            groups = row["N_GRP"]
            if len(row["F_CHAN"]) != groups or len(row["N_CHAN"]) != groups:
                raise ValueError("unexpected channel groups")
            for first, length in zip(row["F_CHAN"], row["N_CHAN"]):
                if not (last <= first < n and 0 <= length <= n-first):
                    raise ValueError("invalid group")
                last = first+length
                matrix[index, first:last] = row["MATRIX"][offset:offset+length]
                offset += length
            if offset != len(row["MATRIX"]):
                raise ValueError("matrix row length")
        if not (np.all(matrix >= 0) and np.all(matrix.sum(1) <= 1.0000005)):
            raise ValueError("invalid redistribution")
        ontime, offtime = p[1].header["EXPOSURE"], b[1].header["EXPOSURE"]
        alpha = ontime*pha["BACKSCAL"]/(offtime*bkg["BACKSCAL"])
        keep = (pha["QUALITY"] == 0) & (bkg["QUALITY"] == 0)
        if common:
            keep &= (p[2].data["E_MIN"] >= 3e7) & (p[2].data["E_MAX"] <= 3e10)
        counts = np.column_stack([v[keep] for v in (pha["COUNTS"], bkg["COUNTS"], alpha)])
        edges = np.column_stack([arf["ENERG_LO"], arf["ENERG_HI"]])*1e-9
        energy = np.sqrt(p[2].data["E_MIN"][keep]*p[2].data["E_MAX"][keep])*1e-9
        response = np.column_stack([edges, ontime*arf["SPECRESP"], matrix[:, keep]])
    return list(FILES).index(instrument), counts, response, energy


def load(path, fetch=False, common=True):
    retrieve(path, fetch)
    data = [observation(path, name, obs, common) for name in FILES for obs in FILES[name]]
    summary = np.array([np.vstack([c for k, c, _, _ in data if k == j]).sum(0)[:2] for j in range(5)])
    if common:
        np.testing.assert_equal(summary, [[578, 39], [691, 2455], [458, 640], [784, 909], [288, 192]])
        print("Selected channels", sum(len(c) for _, c, _, _ in data), "ON and OFF totals", summary.astype(int).tolist())
        return data
    np.testing.assert_equal(summary, [[578, 39], [691, 2455], [459, 645], [784, 909], [289, 192]])
    return data


def run(binary, data):
    stream = io.StringIO()
    for j, counts, response, _ in data:
        print(j, len(counts), len(response), file=stream)
        np.savetxt(stream, counts, fmt="%d %d %.17g")
        np.savetxt(stream, response, fmt="%.17g")
    raw = subprocess.check_output([binary], text=True, input=stream.getvalue())
    result = {}
    for line in raw.splitlines():
        key, *numbers = line.split()
        size = 3 if key == "bin" else 2
        name = (key, *map(int, numbers[:size]))
        if name in result:
            raise ValueError("duplicate output")
        result[name] = np.array(numbers[size:], dtype=float)
    return result



def profiled(counts, signal):
    # Solve the OFF score by bracketing, avoiding the analytic root.
    n, m, a = counts.T
    low = np.zeros(len(n))
    high = (n+m)/(1+a)
    for _ in range(58):
        b = (low+high)/2
        residual = (m-(1+a)*b)*(signal+a*b)+n*a*b
        low, high = np.where(residual > 0, b, low), np.where(residual > 0, high, b)
    b = (low+high)/2
    b[(m == 0) & (a*n <= (1+a)*signal)] = 0
    on = signal+a*b

    def deviance(y, mu):
        return 2*(mu-y+xlogy(y, y)-xlogy(y, mu))

    dev = deviance(n, on)+deviance(m, b)
    slope = 1-np.divide(n, on, out=np.zeros_like(on), where=n > 0)
    return b, dev, slope


def model(data, mode):
    """Independent folding in linear energy and differentiation by moments."""
    from scipy.linalg import block_diag
    channels = np.vstack([v[1] for v in data])
    idx = np.concatenate([np.full(len(r), i, dtype=int) for i, _, r, _ in data])
    edges = np.vstack([v[2][:, :3] for v in data])
    matrix = block_diag(*[v[2][:, 3:].T for v in data])
    low, high, area = edges.T
    nodes, weights = np.polynomial.legendre.leggauss(24)
    nominal = (low+high)[:, None]/2+(high-low)[:, None]*nodes/2
    factor = weights*((high-low)*area/2)[:, None]
    ids = np.eye(5)[idx]

    def predict(p):
        shift = p[3:] if mode == 2 else np.zeros(5)
        e = nominal*np.exp(shift[idx, None])
        beta = p[2] if mode else 0.
        curve = p[0]-p[1]*np.log(e)-beta*np.log(e)*np.log10(e)
        y = np.exp(curve+shift[idx, None])*factor
        first = y.sum(1)
        derivatives = [first, (-y*np.log(e)).sum(1)]
        if mode:
            derivatives.append((-y*np.log(e)*np.log10(e)).sum(1))
        if mode == 2:
            d = (y*(1-p[1]-2*beta*np.log10(e))).sum(1)
            derivatives.extend((ids*d[:, None]).T)
        return matrix @ first, matrix @ np.stack(derivatives, 1)

    return channels, predict


def solve(data, mode):
    from scipy.optimize import root
    counts, predict = model(data, mode)
    init = np.array([np.log(3.9*UNIT), 2.45]+([.15] if mode else [])+([0.]*5 if mode == 2 else []))
    precision = np.zeros_like(init)
    if mode == 2:
        precision[3:] = [400., 100., 100., 100., 100.]

    def objective(p):
        signal, jac = predict(p)
        _, dev, slope = profiled(counts, signal)
        return (dev.sum()+precision @ (p*p))/2, jac.T @ slope + precision*p

    # Follow minimization by solving the score to higher precision.
    start = minimize(objective, init, jac=True, method="BFGS")
    score = lambda p: objective(p)[1]
    p = root(score, start.x, method="lm", options={"xtol": 1e-12}).x
    jac = np.zeros((len(p), len(p)))
    for j, d in enumerate(np.eye(len(p))*1e-5):
        jac[:, j] = (score(p+d)-score(p-d))/(2e-5)
    if np.linalg.norm(score(p)) > 2e-7 or np.linalg.eigvalsh(jac).min() <= 0:
        raise ArithmeticError("unresolved spectral optimum")
    cov = np.linalg.inv(jac)
    signal, _ = predict(p)
    b, dev, _ = profiled(counts, signal)
    penalty = precision @ (p*p)
    return p, cov, np.column_stack((signal, b, dev)), penalty


def bands(p, cov):
    from scipy.integrate import quad_vec
    result = []
    for power in (0, 1):
        def integrand(e):
            x = np.array([1., -np.log(e), -np.log10(e)*np.log(e)])[:len(p)]
            return e**power*np.exp(p[:len(x)] @ x)/UNIT*x
        v = quad_vec(integrand, .1, 10., epsabs=1e-10)[0]
        result.extend([v[0], np.sqrt(v @ cov[:len(v), :len(v)] @ v)])
    return result


def held_out(data, p, mode):
    counts, predict = model(data, mode)
    signal, _ = predict(p)

    def at(a, derivative=False):
        _, dev, slope = profiled(counts, a*signal)
        return slope @ signal if derivative else dev.sum()

    score = 0.
    for (n, m, alpha), mu in zip(counts, signal):
        x = np.arange(int(n)+1)
        score += np.log(poisson.pmf(x, mu) @ nbinom.pmf(n-x, m+.5, 1.01/(1.01+alpha)))
    best = brentq(lambda a: at(a, True), 0., 10.)
    target = at(best)+1
    low = brentq(lambda a: at(a)-target, 0., best)
    high = brentq(lambda a: at(a)-target, best, 10.)
    return [at(1.), score, best, low, high, at(best), at(0.)]


def verify(data, results, common=True):
    seen = set()

    def check(key, values):
        np.testing.assert_allclose(results[key], values, atol=2e-8, rtol=4e-7, equal_nan=False, err_msg=str(key))
        seen.add(key)

    for holdout in range(-1, 5):
        train = [v for v in data if v[0] != holdout]
        test = [v for v in data if v[0] == holdout]
        for mode in range(3):
            p, cov, bins, penalty = solve(train, mode)
            params = p if mode else np.r_[p, 0.]
            check(("fit", holdout, mode), np.r_[bins[:, 2].sum(), penalty, params,
                                                cov.ravel(), bands(p, cov)])
            if test:
                scores = held_out(test, p, mode)
                check(("test", holdout, mode), scores)
                print(list(FILES)[holdout], mode, "W, log pred, scale and limits", np.round(scores[:5], 5))
            else:
                keys = [("bin", mode, i, j) for i, v in enumerate(data) for j in range(len(v[1]))]
                np.testing.assert_allclose(np.stack([results[k] for k in keys]), bins, atol=2e-8, rtol=4e-7)
                seen.update(keys)
                print(mode, "W and penalty", bins[:, 2].sum(), penalty, "amplitude / 1e-11", np.exp(p[0])/UNIT,
                      "parameters", p[1:], "SE", np.sqrt(np.diag(cov)), "bands / 1e-11", bands(p, cov))
                if mode == 1 and common:
                    # Nigro et al., joint-crab, results/fit/fit_joint.yaml
                    np.testing.assert_allclose(np.exp(p[0])/UNIT, 3.84912807, atol=.001, rtol=0.)
                    np.testing.assert_allclose(p[1:3], [2.50537353, .23621061], atol=.00002, rtol=0.)
    if seen != set(results):
        raise ValueError("unexpected output")
    print("Checked", len(seen), "records with", sum(map(len, results.values())), "values")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("binary", type=Path)
    cli.add_argument("path", type=Path)
    cli.add_argument("--fetch", action="store_true")
    cli.add_argument("--wide", action="store_true", help="Repeat with all quality-selected bins")
    args = cli.parse_args()
    for common in ([True, False] if args.wide else [True]):
        inputs = load(args.path, args.fetch, common)
        verify(inputs, run(args.binary.resolve(), inputs), common)
