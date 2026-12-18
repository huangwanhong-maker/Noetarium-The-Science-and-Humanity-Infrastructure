"""Validate EPA Baltimore chemical receptor models and measure later PM2.5 errors."""
import argparse
import csv
from datetime import datetime
import hashlib
import io
from pathlib import Path
import subprocess

import numpy as np
from scipy.optimize import brentq, linprog, nnls

ROOT = "https://raw.githubusercontent.com/quanted/esat/82d25373bf90473b2d4bee10a48aad66bf443a13/data/"
FILES = {
    "Dataset-Baltimore_con.txt": "cb182b5078ec8553eb7fe11bd69392ea650c14971e21980767735c1d3cb25f3e",
    "Dataset-Baltimore_unc.txt": "39978da917bee1065ee9e5a0dbf6416ba1fb368d504665b06a074eaf20e7ae33"}
NAMES = ["Ammonium Ion", "Calcium", "Elemental Carbon", "Iron", "Organic Carbon",
         "Potassium Ion", "Silicon", "Sulfate", "Total Nitrate", "Zinc"]


def load(cache, download):
    data = []
    for name, digest in FILES.items():
        file = cache / name
        if file.exists():
            raw = file.read_bytes()
        elif download:
            raw = subprocess.run(["curl", "-fsSL", "--max-time", "60", "--retry", "2", ROOT+name],
                                 check=True, stdout=subprocess.PIPE).stdout
        else:
            raise FileNotFoundError(f"provide {file} or run with --download")
        if hashlib.sha256(raw).hexdigest() != digest:
            raise ValueError(f"file digest mismatch for {name}")
        if not file.exists():
            cache.mkdir(parents=True, exist_ok=True)
            file.write_bytes(raw)
        rows = [r for r in csv.DictReader(io.StringIO(raw.decode()), delimiter="\t") if r["Date"]]
        days = [datetime.strptime(r["Date"], "%m/%d/%Y") for r in rows]
        values = np.array([[float(r[k]) for k in NAMES] for r in rows])
        mass = np.array([float(r["PM2.5"]) for r in rows])
        data.append((days, values, mass))
    (days, x, mass), (dates, u, su) = data
    if days != dates or len(set(days)) != 630 or len(days) != 630:
        raise ValueError("unexpected paired dates")
    np.testing.assert_allclose(su, .1*mass)
    # Exclude likely median substitutes conservatively. This is a
    # concentration/uncertainty heuristic, not a measured QC field.
    use = ~np.any(np.isclose(u, 4*x, rtol=1e-8, atol=1e-12), axis=1)
    early = np.array([d.year <= 2005 for d in days])
    train, test = use & early, use & ~early
    return x[train], u[train], x[test], u[test], mass[train], mass[test]


def payload(data):
    # Never send later mass to C++.
    x, _, test = data[:3]
    return "\n".join([f"{len(x)} {len(test)}"] +
                     [" ".join(map(str, a.ravel().tolist())) for a in data[:-1]]) + "\n"


def endpoints(a, b, z, c):
    """Independent dual search, using a full-rank observed design."""
    d, _, rank, _ = np.linalg.lstsq(a.T, c, rcond=None)
    if rank != len(c):
        raise ArithmeticError("dual reference requires full column rank")
    limit = np.sum((a @ z - b)**2) + 4

    def bound(sign):
        def point(lam):
            return nnls(a, b + sign*lam*d)[0]

        def difference(lam):
            return np.sum((a @ point(lam) - b)**2) - limit

        upper = 1.
        for _ in range(100):
            if difference(upper) >= 0:
                return c @ point(brentq(difference, 0, upper, xtol=1e-13))
            if sign < 0 and not point(upper).any():
                return 0.
            upper *= 2
        raise ArithmeticError("dual bracket failed")

    return [bound(-1), bound(1)]


def metrics(prediction, observed):
    error = prediction - observed
    return np.sqrt(np.mean(error**2)), np.mean(abs(error)), np.mean(error)


def sensitivity(full, missing, observed):
    """Paired moving blocks over successive available samples, fixed models."""
    out = []
    n = len(observed)
    for size in [4, 8, 16]:
        rng = np.random.Generator(np.random.PCG64(1729 + size))
        start = rng.integers(0, n-size+1, size=(5000, (n+size-1)//size))
        idx = (start[:, :, None]+np.arange(size)).reshape(5000, -1)[:, :n]

        def rmse(y):
            return np.sqrt(((y-observed)**2)[idx].mean(axis=1))

        diff = rmse(missing)-rmse(full)
        out.extend(np.quantile(diff, [.025, .975]))
    return out


def case(panel, fit, f, g, calibration, predictions):
    x, u, test, error, mass, observed = panel
    experiment, rank = map(int, fit[:2])
    f, g = f.reshape(rank, -1), g.reshape(-1, rank)
    checked = 0

    def compare(actual, expected):
        nonlocal checked
        np.testing.assert_allclose(actual, expected, rtol=2e-7, atol=2e-8)
        checked += np.size(expected)

    # Independent first-order conditions, including zero entries.
    if min(f.min(), g.min()) < 0:
        raise ValueError("negative factor")
    compare(f.sum(axis=1), np.ones(rank))
    r = (x-g@f)/u
    psi = np.clip(r, -2.5, 2.5) if experiment == 1 else r
    loss = (psi*(2*r-psi)).sum()
    unit = 1/(u*u)
    sg = ((psi/u) @ f.T)/np.sqrt(unit @ (f*f).T)
    sf = (g.T @ (psi/u))/np.sqrt((g*g).T @ unit)
    kkt = max(np.abs(np.where(g > 0, sg, np.maximum(sg, 0))).max(),
              np.abs(np.where(f > 0, sf, np.maximum(sf, 0))).max())
    if kkt > .005:
        raise ValueError("selected factors miss stationarity tolerance")
    coef, residual = nnls(g, mass)
    compare(calibration, coef)
    compare(fit[2:], [loss, (r*r).sum(), kkt, residual**2])

    # For ordinary loss, contributions solve full NNLS. For robust
    # loss, evaluate the score above, since the weights depend on G.
    if experiment != 1:
        compare(g, np.array([nnls(f.T/e[:, None], b/e)[0] for b, e in zip(x, u)]))

    mass_predictions = []
    for scenario in range(3):
        present = np.ones(len(NAMES), dtype=bool)
        u2 = error.copy()
        sulfate = NAMES.index("Sulfate")
        if scenario == 1:
            u2[:, sulfate] *= 3
        if scenario == 2:
            present[sulfate] = False
        result = predictions[predictions[:, 1] == scenario]
        compare(result[:, 2], np.arange(len(test)))
        for i, (sample, e) in enumerate(zip(test, u2)):
            a = (f.T/e[:, None])[present]
            b = (sample/e)[present]
            z, residual = nnls(a, b)
            compare(result[i, 3:], [residual**2, np.linalg.matrix_rank(a), z @ coef,
                                    *endpoints(a, b, z, coef)])
        y, lo, hi = result[:, 5:].T
        mass_predictions.append(y)
        stats = (*metrics(y, observed), np.median(hi-lo),
                 np.count_nonzero((lo <= observed) & (observed <= hi)))
        print("predict", experiment, scenario, *(f"{v:.5f}" for v in stats))
    bands = sensitivity(mass_predictions[0], mass_predictions[2], observed)
    print("paired", experiment, *(f"{b:.5f}" for b in bands))
    return checked


def composition(panel, profiles, results):
    """HiGHS oracle with direct assigned masses, eliminating source totals."""
    _, _, test, error = panel[:4]
    f = profiles.reshape(-1, len(NAMES))
    k, m = f.shape
    # z[k,j] includes the whole assigned concentration. Totals are
    # eliminated by sum_j z[k,j] for a fully represented composition.
    count = k*m
    a = np.eye(count)
    totals = np.repeat(np.kron(np.eye(k), np.ones((1, m))), m, axis=0)
    measured = np.tile(np.eye(m), k)
    obj = np.eye(count+1)[-1]
    for width, observed in zip([0., .2], results, strict=True):
        lo = ((1-width)*f.ravel())[:, None]
        hi = np.minimum(1., (1+width)*f.ravel())[:, None]
        base = np.vstack([a-hi*totals, lo*totals-a, measured, -measured])
        expected = []
        for y, u in zip(test, error):
            matrix = np.column_stack([base, np.r_[np.zeros(2*count), -u, -u]])
            rhs = np.r_[np.zeros(2*count), y, -y]
            res = linprog(obj, matrix, rhs, method="highs")
            if not res.success:
                raise ArithmeticError(res.message)
            expected.append(res.fun)
        np.testing.assert_allclose(observed, expected, rtol=2e-7, atol=2e-8)
        print("composition width, median slack, count within 2", width,
              np.median(observed), np.count_nonzero(observed <= 2.))
    return 2*len(test)


def verify(panel, text):
    x, _, test, _, mass, observed = panel
    print("RMSE MAE bias for training mean", *metrics(mass.mean(), observed))
    print("RMSE MAE bias for direct NNLS", *metrics(test @ nnls(x, mass)[0], observed))
    rows = {tag: [] for tag in ("fit", "profiles", "contributions", "calibration", "predict", "slack")}
    for line in text.splitlines():
        name, *values = line.split()
        if name == "run":
            print(line)
        else:
            rows[name].append(np.array(values, dtype=float))
    if len(rows["predict"]) != 9*len(test):
        raise ValueError("missing predictions")
    predictions = np.array(rows["predict"])
    checked = composition(panel, rows["profiles"][0], rows["slack"])
    print("predict experiment scenario RMSE MAE bias median_width count_inside")
    print("paired experiment 4_lower 4_upper 8_lower 8_upper 16_lower 16_upper")
    for j in range(3):
        args = [rows[key][j] for key in ("fit", "profiles", "contributions", "calibration")]
        if args[0][0] != j:
            raise ValueError("unexpected experiment order")
        checked += case(panel, *args, predictions[predictions[:, 0] == j])
    print(f"Compared {checked} numerical outputs with SciPy.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("--cache", type=Path, required=True)
    parser.add_argument("--download", action="store_true")
    args = parser.parse_args()
    panel = load(args.cache, args.download)
    result = subprocess.run([str(args.executable.resolve())], input=payload(panel),
                            text=True, check=True, stdout=subprocess.PIPE)
    verify(panel, result.stdout)


if __name__ == "__main__":
    main()
