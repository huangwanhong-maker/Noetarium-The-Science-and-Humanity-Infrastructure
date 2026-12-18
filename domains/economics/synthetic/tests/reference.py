"""Independent numerical references for synthetic policy comparisons.

NumPy and SciPy. No download. With two paths, check the optional public
panel application against the native executable and the published vignette.
"""
import argparse
import csv
import hashlib
import itertools
from pathlib import Path
import subprocess

import numpy as np
from scipy.optimize import minimize, linprog


def balance(x, y, zeta, intercept=True):
    """SLSQP on the constrained objective in residual form."""
    a, b = x.copy(), y.copy()
    if intercept:
        a -= a.mean(axis=0)
        b -= b.mean()
    scale = max(1., np.max(np.abs(a-b[:, None])), zeta)
    a, b, z = a/scale, b/scale, zeta/scale

    def objective(w):
        r = a @ w - b
        return r @ r + len(y)*z*z*(w @ w), 2*(a.T @ r + len(y)*z*z*w)

    n = x.shape[1]
    fit = minimize(objective, np.ones(n)/n, jac=True, method="SLSQP", bounds=[(0., 1.)]*n,
                   constraints=[dict(type="eq", fun=lambda w: w.sum()-1, jac=lambda _: np.ones(n))],
                   options={"ftol": 2e-13, "maxiter": 2000})
    if not fit.success:
        raise ArithmeticError(fit.message)
    return fit.x


def scales(a, treated, post):
    sigma = np.diff(a, axis=1).std(ddof=1)
    return sigma, sigma*(treated*post)**.25, sigma*1e-6


def model(c, y, pre, weights=None):
    a = c[:, :pre]
    if weights is None:
        _, unit, time = scales(a, len(y), y.shape[1]-pre)
        omega = balance(a.T, y[:, :pre].mean(axis=0), unit)
        lam = balance(a, c[:, pre:].mean(axis=1), time)
    else:
        omega, lam = weights
    gap = y.mean(axis=0) - omega @ c
    return gap[pre:]-lam @ gap[:pre], omega, lam, gap


def augmentation(c, y, pre, ridge):
    anchor = balance(c[:, :pre].T, y[:, :pre].mean(axis=0), 0, False)
    # Fit separate outcome regressions on donors, with unpenalized
    # intercepts. The C++ code computes equivalent signed weights instead.
    x = np.column_stack([np.ones(len(c)), c[:, :pre]])
    penalty = np.diag([0] + [ridge]*pre)
    r = np.linalg.solve(x.T @ x + penalty, x.T)
    delta = np.r_[1, y[:, :pre].mean(axis=0)] - anchor @ x
    correction = delta @ r
    gap = y.mean(axis=0) - anchor @ c
    return gap-correction @ c, anchor+correction, gap


def cv(c, y, pre, start, grid):
    loss = []
    for z in grid:
        e = [augmentation(c[:, :t+1], y[:, :t+1], t, z)[0][-1] for t in range(start, pre)]
        loss.append(np.sqrt(np.mean(np.square(e))))
    return np.array(loss)


def placebo(c, y, pre, all_units=False):
    pool = np.vstack([c, y]) if all_units else c
    estimates = []
    for treated in itertools.combinations(range(len(pool)), len(y)):
        controls = np.delete(pool, treated, axis=0)
        estimates.append(model(controls, pool[list(treated)], pre)[0].mean())
    return np.array(estimates)


def synthetic():
    c = np.array([[3, 4, 4, 6, 5, 8, 9, 8, 11], [8, 5, 6, 4, 6, 3, 5, 1, 3],
                  [1, 1, 2, 1, 3, 4, 6, 9, 11], [7, 8, 7, 8, 9, 7, 10, 10, 11],
                  [4, 7, 8, 7, 6, 9, 8, 9, 9]], dtype=float)
    y = np.array([[9, 8, 9, 11, 11, 12, 16, 19, 20], [8, 10, 8, 10, 11, 14, 17, 17, 21]], dtype=float)
    pre = 6
    effect, omega, lam, gap = model(c, y, pre)
    print("SDID", effect.mean(), effect, omega, lam, gap)
    print("DID", (y[:, pre:].mean()-y[:, :pre].mean())-(c[:, pre:].mean()-c[:, :pre].mean()))
    print("sham", model(c[:, :pre], y[:, :pre], 4)[0].mean())
    print("ridge", augmentation(c, y, pre, 4))
    print("CV", cv(c, y, pre, 3, [.1, 1., 10., 100.]))
    labels = np.array([1, 1, 2, 3, 4, 5, 6])
    for refit in [False, True]:
        reduced = []
        for j in np.unique(labels):
            keep = labels[:len(c)] != j
            w = omega[keep]
            weights = None if refit else (w / w.sum(), lam)
            reduced.append(model(c[keep], y[labels[len(c):] != j], pre, weights)[0])
        cov = np.cov(np.array(reduced).T, ddof=0) * (len(reduced)-1)
        print("refit", refit, np.sqrt(cov.mean()), cov)
    for full in [False, True]:
        r = placebo(c, y, pre, full)
        print("all units", full, len(r), r.mean(), r.std(), np.sum(np.abs(r)+1e-7 >= abs(effect.mean())))
    print("omit", [model(np.delete(c, j, 0), y, pre)[0].mean() for j in range(len(c))])


def vignette_fit(c, y, pre):
    """Reconstruct the package's finite-stop convention from the quadratic.

    On each simplex segment use the exact scalar minimizer. Run at most
    100 steps from the barycenter and at most 10,000 after sparsification.
    """
    a = c[:, :pre]
    sigma, zu, zt = scales(a, len(y), y.shape[1]-pre)

    def path(x, target, z):
        r = x-target[:, None]
        r -= r.mean(axis=0)
        gram = r.T @ r / len(r) + z*z*np.eye(x.shape[1])
        w = np.ones(x.shape[1])/x.shape[1]
        for steps in (100, 10000):
            if steps == 10000:
                w[w <= w.max()/4] = 0
                w /= w.sum()
            for it in range(steps):
                q = gram @ w
                v = -w.copy()
                v[q.argmin()] += 1
                curvature = v @ gram @ v
                if curvature == 0:
                    break
                alpha = np.clip(-(v @ q)/curvature, 0, 1)
                change = -alpha*(2*v @ q + alpha*curvature)
                w += alpha*v
                if it and change <= (1e-5*sigma)**2:
                    break
        return w

    weights = path(a.T, y[:, :pre].mean(axis=0), zu), path(a, c[:, pre:].mean(axis=1), zt)
    return model(c, y, pre, weights)[0].mean()


def california(path, exe):
    print("SHA-256", hashlib.sha256(path.read_bytes()).hexdigest())
    with path.open() as f:
        rows = list(csv.DictReader(f, delimiter=";"))
    names = sorted(set(row["State"] for row in rows)-{"California"}) + ["California"]
    cells = {(r["State"], int(r["Year"])): r for r in rows}
    if len(names) != 39 or len(rows) != len(cells) or len(rows) != 39*31:
        raise ValueError("unexpected panel shape")
    lines = []
    for state in names:
        values = []
        for year in range(1970, 2001):
            row = cells[state, year]
            if int(row["treated"]) != int(state == "California" and year >= 1989):
                raise ValueError("unexpected treatment history")
            values.append(float(row["PacksPerCapita"]))
        lines.append(values)
    data = np.array(lines)
    c, y, pre = data[:-1], data[-1:], 19
    text = "".join(" ".join(map(str, r))+"\n" for r in data)
    output = subprocess.check_output([exe], text=True, input=text)
    print(output, end="")
    values = {key: list(map(float, tail)) for key, *tail in (line.split() for line in output.splitlines())}

    def check(key, expected, tol=1e-4):
        np.testing.assert_allclose(values[key], expected, atol=tol, rtol=0, err_msg=key)

    tau, omega, lam, gap = model(c, y, pre)
    means = y.mean(axis=0) - c.mean(axis=0)
    check("did_sdid", [means[pre:].mean()-means[:pre].mean(), tau.mean()])
    check("noise", [np.diff(c[:, :pre], axis=1).std(ddof=1)], 1e-11)
    check("effective", [1/(omega @ omega), 1/(lam @ lam)])
    check("sham", [model(c[:, :pre], y[:, :pre], pre-4)[0].mean()])
    omit = [model(np.delete(c, j, 0), y, pre)[0].mean() for j in range(len(c))]
    check("donor_range", [min(omit), max(omit)])
    pseudo = placebo(c, y, pre)
    check("donor_placebos", [pseudo.mean(), pseudo.std()])
    grid = [.01, .1, 1, 10, 100, 1000, 10000]
    loss = cv(c, y, pre, 8, grid)
    check("cv_rms", loss)
    ridge = grid[loss.argmin()]
    check("selected_penalty", [ridge])
    corrected, weights, raw = augmentation(c, y, pre, ridge)
    check("anchor_ridge", [raw[pre:].mean(), corrected[pre:].mean()])
    check("negative_mass", [-weights[weights < 0].sum()])
    base = gap[pre:].mean()-gap[pre-1]
    radius = np.arange(1, len(tau)+1).mean()
    check("trend_lower_upper_breakdown", [base-radius, base+radius, abs(base)/radius])
    # HiGHS uses unscaled inequalities in donor-weight space.
    centered = c - (c[:, :pre] @ lam)[:, None]
    x = centered[:, :pre].T
    b = x @ omega
    treatment = (y[:, pre:].mean() - y[:, :pre].mean(axis=0) @ lam)
    contrast = treatment - centered[:, pre:].mean(axis=1)
    for band, key in [(0, "exact_envelope"), (.5, "relaxed_envelope")]:
        bounds = []
        for sign in [1., -1.]:
            lp = linprog(sign*contrast, A_ub=np.vstack([x, -x]), b_ub=np.r_[b, -b]+band,
                         A_eq=np.ones((1, len(c))), b_eq=[1], method="highs")
            if not lp.success:
                raise ArithmeticError(lp.message)
            bounds.append(lp.fun*sign)
        check(key, bounds, 2e-4)
    package = vignette_fit(c, y, pre)
    print("replicated vignette", package)
    np.testing.assert_allclose(package, -15.60383, atol=1e-5, rtol=0)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("csv", type=Path, nargs="?")
    parser.add_argument("exe", type=Path, nargs="?")
    args = parser.parse_args()
    np.set_printoptions(precision=12)
    if not args.csv and not args.exe:
        synthetic()
    elif args.csv and args.exe:
        california(args.csv, args.exe.resolve())
    else:
        parser.error("pass the CSV and executable together")
