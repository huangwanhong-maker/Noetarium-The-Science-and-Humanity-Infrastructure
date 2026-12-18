"""Verify the public sharp and fuzzy RD examples. Downloads only the two pinned CSVs."""

import argparse
import csv
import hashlib
import io
import shutil
import subprocess
from pathlib import Path
from urllib.request import urlopen

import numpy as np
from scipy.linalg import pinv
from scipy.optimize import brentq
from scipy.stats import foldnorm, norm, qmc


BASE = "https://raw.githubusercontent.com/rdpackages-replication/"
TURKEY = (
    "CIT_2020_CUP/62bb142c65a9b1fb3b593d405a97ce1bec17aa50/CIT_2020_CUP_polecon.csv",
    "9399df699d1be429c10265b49a93b4d429422cdec483f659318cdcf208c6d8a2",
)
COLOMBIA = (
    "CIT_2024_CUP/192a67d70ec095182fc1f08fccb90a7c20167f83/CIT_2024_CUP_fuzzy.csv",
    "84c2ef47fae58cb6ec0db7f7fccf2f7120fed6d075d26b03c9b1d8539ff0f996",
)
H, B = 17.23994587632789, 28.57617234833709


def records(source, directory):
    path, digest = source
    target = directory / Path(path).name
    if target.exists():
        raw = target.read_bytes()
    elif shutil.which("curl"):
        raw = subprocess.check_output([
            "curl", "--fail", "--location", "--silent", "--show-error",
            "--max-time", "45", "--retry", "2", BASE + path
        ])
    else:
        with urlopen(BASE + path, timeout=60) as response:
            raw = response.read()
    if hashlib.sha256(raw).hexdigest() != digest:
        raise ValueError(f"Unexpected SHA-256 for {target}")
    if not target.exists():
        target.write_bytes(raw)
    return list(csv.DictReader(io.StringIO(raw.decode("utf-8-sig"))))


def run(binary, name, columns):
    text = "".join(" ".join(map(str, row)) + "\n" for row in zip(*columns))
    result = subprocess.run([str(binary), name], text=True, input=text, check=True, stdout=subprocess.PIPE)
    output = {}
    for line in result.stdout.splitlines():
        label, *values = line.split()
        output[label] = np.asarray(values, dtype=float)
        print(label, " ".join(f"{v:.8f}" for v in output[label]))
    return output


def check(actual, expected, label):
    np.testing.assert_allclose(actual, expected, rtol=1e-9, atol=1e-10, err_msg=label)


def polynomial(x, degree, width, kernel):
    # Independent SVD of the weighted Vandermonde matrix in raw score units.
    X = np.vander(x, degree + 1, increasing=True)
    w = np.maximum(0, 1 - (np.abs(x) / width) ** kernel)
    A = pinv(np.sqrt(w[:, None]) * X) * np.sqrt(w)
    leverage = np.sum(X * A.T, axis=1)
    return A, X, leverage


def rd(x, response, windows=((H, B), (H, B)), *, variance="hc0", degree=1, donut=0, kernel=1):
    """Return signed main and corrected weights and their row residuals."""
    y = np.asarray(response).reshape(len(x), -1)
    weights = np.zeros((2, len(x)))
    residuals = np.zeros((2, *y.shape))
    for sign, (h, b) in zip((-1, 1), windows):
        keep = ((x >= 0) == (sign > 0)) & (np.abs(x) >= donut) & (np.abs(x) < max(h, b))
        u = x[keep]
        A, X, ha = polynomial(u, degree, h, kernel)
        Q, Z, hq = polynomial(u, degree + 1, b, kernel)
        weights[0, keep] = sign * A[0]
        weights[1, keep] = sign * (A[0] - (A[0] @ Z[:, -1]) * Q[-1])
        for j, (a, design, leverage) in enumerate(((A, X, ha), (Q, Z, hq))):
            errors = y[keep] - design @ (a @ y[keep])
            if variance == "hc3":
                errors /= (1 - leverage[:, None])
            residuals[j, keep] = errors
        if variance == "nearest":
            # Direct search over all other rows on the same side of the cutoff.
            for local, global_id in enumerate(np.flatnonzero(keep)):
                distance = np.abs(u - u[local])
                distance[local] = np.inf
                matches = distance <= np.partition(distance, 2)[2]
                count = matches.sum()
                diff = y[global_id] - y[keep][matches].mean(axis=0)
                residuals[:, global_id] = np.sqrt(count / (count + 1)) * diff
    return weights, residuals


def curvature_load(x, w):
    # Evaluate all knots directly, then integrate over cells of constant sign.
    total = 0.0
    for right in (False, True):
        subset = ((x >= 0) == right) & (w != 0)
        d = np.abs(x[subset])
        a = w[subset]
        knots = np.unique(np.append(d, 0))
        heights = np.array([a @ np.maximum(d - knot, 0) for knot in knots])
        for width, left, right_end in zip(np.diff(knots), heights[:-1], heights[1:]):
            if left * right_end < 0:
                fraction = left / (left - right_end)
                total += width * (fraction * abs(left) + (1 - fraction) * abs(right_end)) / 2
            else:
                total += width * abs(left + right_end) / 2
    return total


def interval(value, se, bias):
    radius = se * foldnorm.ppf(.95, bias / se)
    return [value, se, bias, value - radius, value + radius]


def municipalities(args):
    rows = records(TURKEY, args.cache)
    x, y, logpop, rule = np.array([[float(row[j]) for j in ("X", "Y", "lpop1994", "T")] for row in rows]).T
    _, groups = np.unique([row["prov_num"] for row in rows], return_inverse=True)
    check(rule, x >= 0, "municipalities assignment")
    results = run(args.binary, "municipalities", (x, y, logpop, groups))
    check(results["support"], [529, 266, 885, 301], "book windows")

    def report(key, weights, residuals, outcome=y, cluster=None, M=0):
        scores = weights * residuals[:, 0]
        labels = np.arange(len(x)) if cluster is None else cluster
        se = np.linalg.norm(np.bincount(labels, weights=scores))
        bias = M * curvature_load(x, weights) if M else 0
        count = len(np.unique(labels[weights != 0]))
        check(results[key], interval(weights @ outcome, se, bias) + [count], key)

    w, u = rd(x, y, variance="nearest")
    report("ordinary", w[0], u[0])
    report("robust", w[1], u[1])
    report("curvature", w[0], u[0], M=.02)
    wd, ud = rd(x, y, variance="nearest", donut=1)
    report("donut", wd[0], ud[0], M=.02)
    report("change", wd[0] - w[0], u[0], M=.02)
    wp, up = rd(x, logpop, variance="nearest")
    report("log_population", wp[1], up[1], outcome=logpop)
    wh, uh = rd(x, y)
    report("province", wh[1], uh[1], cluster=groups)
    wa, ua = rd(x, y, ((16, 22), (13, 18)), degree=2, kernel=2, variance="hc3")
    report("asymmetric", wa[1], ua[1])

    # Full-precision rdrobust 2.1.2 benchmark and independently printed table.
    check(results["ordinary"][:2], [3.019526443891566, 1.4270528639177125], "rdrobust conventional")
    check(results["robust"][:2], [2.983240479729396, 1.6798923324211947], "rdrobust robust")
    np.testing.assert_allclose(
        results["robust"][[0, 1, 3, 4]], [2.983, 1.680, -.309, 6.276], atol=.0005, rtol=0
    )
    if args.rdrobust:
        from rdrobust import rdrobust
        fit = rdrobust(y, x, vce="nn", nnmatch=3, bwselect="mserd")
        check(fit.bws.values[:, 0], [H, B], "rdrobust bandwidths")
        check(fit.Estimate.values[0], np.vstack([results[j][:2] for j in ("ordinary", "robust")]).T.ravel(),
              "rdrobust recomputation")

    widths = [10, 15, 20, 25]
    scores, estimates = [], []
    for h in widths:
        w, u = rd(x, y, ((h, 1.5 * h),) * 2)
        scores.append(w[1] * u[1, :, 0])
        estimates.append(w[1] @ y)
    matrix = np.stack(scores)
    covariance = matrix @ matrix.T
    se = np.sqrt(np.diag(covariance))
    critical = results["critical"][0]
    for j, (h, estimate) in enumerate(zip(widths, estimates)):
        half = critical * se[j]
        check(results[f"width_{h}"], [estimate, se[j], estimate - half, estimate + half, *covariance[j]],
              f"grid width {h}")
    # Independent quasi-Monte Carlo estimate of the Gaussian maximum quantile.
    correlation = covariance / np.outer(se, se)
    draws = norm.ppf(qmc.Sobol(len(widths), scramble=True, seed=719).random_base2(18))
    maxima = np.abs(draws @ np.linalg.cholesky(correlation).T).max(axis=1)
    np.testing.assert_allclose(critical, np.quantile(maxima, .95), rtol=0, atol=.02)


def aid(args):
    rows = records(COLOMBIA, args.cache)
    x, y, d, rule = np.array([[float(row[j]) for j in ("X1", "Y", "D", "T")] for row in rows]).T
    check(rule, x >= 0, "SPP assignment in released score orientation")
    check(d[x < 0], np.zeros(sum(x < 0)), "one-sided noncompliance")
    results = run(args.binary, "aid", (x, y, d))
    left, right = x[(x > -8) & (x < 0)], x[(x >= 0) & (x < 8)]
    check(results["aid_support"], [len(left), len(right), len(np.unique(left)), len(np.unique(right))], "SPP support")
    response = np.column_stack([y, d])
    w, u = rd(x, response, ((8, 12),) * 2)
    a, b = w[1] @ response
    C = u[1] * w[1, :, None]
    cov = C.T @ C
    check(results["joint"], [a, b, *np.sqrt(np.diag(cov)), cov[0, 1]], "SPP joint")
    check(results["joint"][:4], [.28506622865380904, .6163241762560031, .02945123152066444, .022271762365940435],
          "rdrobust separate HC0 fits")
    if args.rdrobust:
        from rdrobust import rdrobust
        for j, column in enumerate((y, d)):
            fit = rdrobust(column, x, h=8, b=12, vce="hc0")
            check(fit.Estimate.values[0][[1, 3]], results["joint"][[j, j + 2]], "rdrobust recomputation")

    # Invert direct studentized tests on Y - t D by bracketing both roots.
    point = a / b

    def null(t):
        return abs(w[1] @ (y - t * d)) - norm.ppf(.975) * np.linalg.norm(C[:, 0] - t * C[:, 1])

    roots = brentq(null, -1, point), brentq(null, point, 2)
    delta_se = np.linalg.norm(C[:, 0] - point * C[:, 1]) / abs(b)
    check(results["ratio"], [point, delta_se, *roots], "SPP direct inversion")
    dy, dd = w[0] @ response
    load = curvature_load(x, w[0])
    radius = np.linalg.norm(w[0]) * np.sqrt(.5 * np.log(40)) + .002 * load
    check(results["bounded"], [dy - radius, dy + radius, (dy - radius) / (dd + radius),
                                (dy + radius) / (dd - radius)], "SPP bounded outcomes")
    for M in [0, .002, .01]:
        value = w[0] @ (y - .35 * d)
        se = np.linalg.norm(w[0] * (u[0, :, 0] - .35 * u[0, :, 1]))
        bound = 1.35 * M * load
        check(results[f"null_{int(1000 * M)}"], interval(value, se, bound), "SPP bounded null")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", required=True, type=Path)
    parser.add_argument("--cache", required=True, type=Path)
    parser.add_argument("--rdrobust", action="store_true", help="also rerun published Python package 2.1.2")
    args = parser.parse_args()
    if args.rdrobust:
        from importlib.metadata import version
        if version("rdrobust") != "2.1.2":
            raise ValueError("The optional published reference requires rdrobust==2.1.2")
    args.cache.mkdir(parents=True, exist_ok=True)
    municipalities(args)
    aid(args)
    print("Both public examples verified against independent calculations.")
