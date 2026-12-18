"""Replay two 148 K transient absorption matrices.

Source: Li, Yao, Jiao and Baranov (2026), doi:10.5281/zenodo.20353137,
CC BY 4.0. Select, scale and average wavelength channels as in ../film.md.
"""

import argparse
from hashlib import sha256
from io import BytesIO
from pathlib import Path
import subprocess
from zipfile import ZipFile

import numpy as np
from scipy.optimize import least_squares
from scipy.special import log_ndtr

URL = "https://zenodo.org/api/records/20353137/files/Figure03_TA%28fluence%29.zip/content"
DIGEST = "9d1b595f3e3ee229ffacb6277d7e5c3ed9dfbd379a3d068ef37d5bfa05ed4c46"
SPARSE = [1, 10, 18, 19, 20, 22, 25, 29, 39, 47, 55, 65, 66, 73, 85, 96]
HELD = [3, 9]
GRID = [1500, 2500, 4000, 6000, 10000]


def check(ok, message):
    if not ok:
        raise ValueError(message)


def data(cache):
    cache.mkdir(parents=True, exist_ok=True)
    path = cache / "fluence.zip"
    raw = path.read_bytes() if path.is_file() else subprocess.check_output(
        ["curl", "-fsSL", "--retry", "3", "--max-time", "180", "--proto", "=https", URL])
    check(sha256(raw).hexdigest() == DIGEST, "archive changed or incomplete")
    if not path.exists():
        path.write_bytes(raw)
    matrices = []
    with ZipFile(BytesIO(raw)) as archive:
        for fluence in ("84", "8p4"):
            name = f"Figure03_TA(fluence)/MAPbI3_148K_{fluence}uJ.csv"
            grid = np.loadtxt(BytesIO(archive.read(name)), delimiter=",", encoding="utf-8-sig")
            check(grid.shape == (109, 513) and np.isfinite(grid).all(), "unexpected matrix")
            wave, time, traces = grid[0, 1:], grid[1:, 0], grid[1:, 1:]
            check(np.all(np.diff(wave) > 0) and np.all(np.diff(time) > 0), "unordered axes")
            edges = np.arange(690, 810, 10)
            indices = [(a <= wave) & (wave < a + 10) for a in edges]
            check(all(np.any(v) for v in indices), "empty band")
            y = np.stack([np.mean(1000 * traces[:, mask], axis=1) for mask in indices])
            matrices.append(((edges + 5 - 750) / 60, time, y))
    return matrices


def payload(matrices):
    return "".join(f"{t:.17g} {v:.17g}\n" for _, time, signals in matrices
                   for trace in signals for t, v in zip(time, trace))


def masks(t):
    inside = ((t >= 1.2) & (t <= 1.6)) | ((t >= 330) & (t <= 630))
    late = t >= 5030
    return ~(inside | late), inside, late


def design(theta, x, t, prompt):
    # Log CDF formulation independent of the scaled-erfc implementation.
    tau, width = np.exp(theta[:-3]), np.exp(theta[-3])
    u = (t[None, :] - (theta[-2] + theta[-1] * x[:, None])) / width
    ratio = width / tau
    value = ratio * (.5 * ratio - u[:, :, None]) + log_ndtr(u[:, :, None] - ratio)
    parts = [np.exp(value)]
    if prompt:
        parts.append(np.exp(-.5 * u**2)[:, :, None])
    parts.append(np.ones(u.shape)[:, :, None])
    return np.concatenate(parts, axis=2)


def coefficients(d, y, keep):
    # Per-channel SVD pseudoinverse instead of pivoted QR.
    return (np.linalg.pinv(d[:, keep]) @ y[:, keep, None])[:, :, 0]


def parameters(x, t, y, train, prompt, seed, fixed=None):
    active = np.arange(len(seed))
    if fixed is not None:
        active = active[active != fixed]
    n = len(seed) - 3
    low = np.r_[np.log([.015] * (n + 1)), -.6, -.6]
    high = np.r_[np.log([1.e5] * n + [.7]), .6, .6]

    def residual(values):
        theta = seed.copy()
        theta[active] = values
        d = design(theta, x, t, prompt)
        c = coefficients(d, y, train)
        return (np.einsum("btm,bm->bt", d, c) - y)[:, train].ravel()

    fit = least_squares(residual, seed[active], bounds=(low[active], high[active]),
                        jac="3-point", method="trf", x_scale="jac",
                        gtol=1.e-12, ftol=1.e-13, xtol=1.e-12)
    check(fit.success, "SciPy fit failed")
    theta = seed.copy()
    theta[active] = fit.x
    return theta, float(fit.fun @ fit.fun)


def joint(theta, x, t, y, train, scatter, transfer):
    # Construct the full simultaneous Jacobian of every time point with
    # respect to all linear amplitudes and nonlinear parameters. No
    # projected derivatives or Schur complement enter this calculation.
    d = design(theta, x, t, scatter)
    c = coefficients(d, y, train)
    mean = np.einsum("btm,bm->bt", d, c)
    cost = np.sum((mean[:, train] - y[:, train])**2)
    bands, times, cols = d.shape
    active = 0 if transfer else len(theta)
    n = active + bands * cols
    joint = np.zeros((bands, times, n))
    for j in range(active):
        step = 2.e-5
        v = np.eye(active)[j] * step
        plus = design(theta + v, x, t, scatter)
        minus = design(theta - v, x, t, scatter)
        joint[:, :, j] = np.einsum("btm,bm->bt", plus - minus, c) / (2 * step)
    for b in range(bands):
        joint[b, :, active + b*cols:active + (b+1)*cols] = d[b]
    matrix = joint[:, train].reshape(-1, n)
    dof = len(matrix) - n
    inverse = np.linalg.pinv(matrix)
    covariance = (inverse @ inverse.T) * (cost / dof)
    error = np.sqrt(np.einsum("bti,ij,btj->bt", joint, covariance, joint, optimize=True))
    # The first rows of the joint pseudoinverse give the kinetic
    # influence of each point. Aggregate those columns by delay.
    groups = train.sum()
    weighted = inverse[:active] * (mean[:, train] - y[:, train]).ravel()
    grouped = weighted.reshape(active, bands, groups).sum(axis=1)
    cr1 = grouped @ grouped.T * groups/(groups-1) * (len(matrix)-1)/dof
    return cost, dof, c, mean, error, np.sqrt(np.diag(covariance)[:active]), cr1


def parse(text):
    rows = {}
    for line in text.splitlines():
        field, *numeric = line.split()
        width = {"profile": 1, "fit": 1, "blocks": 1, "band": 2, "sparse": 2,
                 "time": 3, "delete": 1, "jackknife": 1}[field]
        key = (field, *map(float, numeric[:width]))
        check(key not in rows, "duplicate C++ row")
        rows[key] = np.array(numeric[width:], dtype=float)
    return rows


def check_jackknife(rows, theta, x, t, y, train):
    times = np.flatnonzero(train)
    shifts = []
    for i in times:
        keep = train.copy()
        keep[i] = False
        estimate, _ = parameters(x, t, y, keep, False, theta)
        shifts.append(estimate - theta)
    g = len(shifts)
    computed = np.stack([rows["delete", i] for i in range(g)])
    np.testing.assert_allclose(computed, shifts, atol=5.e-6, rtol=2.e-4)
    covariance = np.cov(shifts, rowvar=False) * (g - 1)**2 / g
    published = rows["jackknife", 1]
    np.testing.assert_array_equal(published[0], len(theta))
    np.testing.assert_allclose(published[1:], covariance.ravel(), atol=1.e-6, rtol=2.e-4)
    longest = np.exp(theta[3])
    delta = np.expm1(np.array(shifts)[:, 3]) * longest
    index = np.abs(delta).argmax()
    print(f"{g} delay deletions, slowest SE {longest * np.sqrt(covariance[3, 3]):.3f} ps,"
          f" largest change {delta[index]:.3f} ps omitting {t[times[index]]:g} ps")


def verify(rows, matrices):
    reference = None
    names = ["3 modes", "4 modes", "4 modes + prompt"]
    print("Fluence, model, lifetimes (ps), sigma (ps), time zero (ps), slope (ps),"
          " RMS by train / gaps / late / sparse, nominal 95% late prediction coverage")
    for key in range(7):
        transfer, scatter = key == 6, key in (2, 5)
        fluence = 84 if key < 3 else 8.4
        x_all, t, y_all = matrices[int(key >= 3)]
        x, y = np.delete(x_all, HELD), np.delete(y_all, HELD, axis=0)
        train, inside, late = masks(t)
        if transfer:
            theta = reference
        else:
            start = [.4, 40, 3000] if key in (0, 3) else [.4, 6, 130, 3000]
            seed = np.r_[np.log(start + [.12]), 0., 0.]
            theta, _ = parameters(x, t, y, train, scatter, seed)
        if key == 1:
            reference = theta
            check_jackknife(rows, theta, x, t, y, train)
            for value in GRID:
                trial = theta.copy()
                trial[3] = np.log(value)
                _, cost = parameters(x, t, y, train, False, trial, 3)
                profile = rows["profile", value]
                np.testing.assert_allclose(profile[0], cost, rtol=1.e-8)
                np.testing.assert_array_equal(profile[1:], [1, 0])

        cost, dof, c, mean, error, se, robust = joint(theta, x, t, y, train, scatter, transfer)
        values = np.r_[np.exp(theta[:-2]), theta[-2:]]
        if not transfer:
            blocks = rows["blocks", key]
            np.testing.assert_array_equal(blocks[:2], [train.sum(), len(se)])
            np.testing.assert_allclose(blocks[2:], robust.ravel(), atol=1.e-7, rtol=2.e-4)
            j = len(se) - 4
            print("Slowest SE in ps, independent and delay clusters",
                  np.round(values[j] * np.array([se[j], np.sqrt(robust[j, j])]), 3))
        fit = rows["fit", key]
        np.testing.assert_array_equal(fit[:4], [1, len(se), 0, dof])
        # For the transferred model small differences between nonlinear
        # optima enter the new cost to first order.
        np.testing.assert_allclose(fit[4], cost, rtol=1.e-6 if transfer else 1.e-8)
        if transfer:
            np.testing.assert_array_equal(fit[5:], rows["fit", 1][5:12])
        np.testing.assert_allclose(fit[5:], np.r_[values, se], atol=5.e-6, rtol=2.e-5)
        amplitudes = np.stack([rows["band", key, b] for b in range(len(x))])
        np.testing.assert_allclose(amplitudes, c, atol=2.e-5, rtol=5.e-5)
        curves = np.array([[rows["time", key, b, delay] for delay in t] for b in range(len(x))])
        np.testing.assert_allclose(curves[:, :, 0], mean, rtol=2.e-5, atol=2.e-5)
        np.testing.assert_allclose(curves[:, :, 1], error, rtol=5.e-5, atol=2.e-6)

        sparse = np.zeros(len(t), dtype=bool)
        sparse[SPARSE] = True
        check(np.all(train[sparse]), "sparse calibration overlaps time holdout")
        held = design(theta, x_all[HELD], t, scatter)
        coeff = coefficients(held, y_all[HELD], sparse)
        predictions = np.einsum("btm,bm->bt", held, coeff)
        profiles = np.stack([rows["sparse", key, b] for b in range(len(HELD))])
        np.testing.assert_allclose(profiles, predictions, atol=2.e-5, rtol=3.e-5)
        rms = [np.sqrt(np.mean((mean[:, sel] - y[:, sel])**2)) for sel in (train, inside, late)]
        rms.append(np.sqrt(np.mean((predictions[:, ~sparse] - y_all[HELD][:, ~sparse])**2)))
        prediction_sd = np.sqrt(error[:, late]**2 + cost/dof)
        coverage = np.mean(np.abs(mean[:, late] - y[:, late]) <= 1.96 * prediction_sd)
        print(fluence, "fixed high-fluence modes" if transfer else names[key % 3],
              np.array2string(values, precision=5, max_line_width=200),
              np.array(rms).round(5), round(coverage, 3))
        if key == 0:
            print("Points per fitted channel", "train", sum(train), "gaps", sum(inside), "late", sum(late))
    print("Fixed slowest lifetime and reoptimized sums of squares",
          [(k, round(float(rows["profile", k][0]), 5)) for k in GRID])
    check(len(rows) == 7753, "unexpected row count")
    print("Verified 7 fits, 90 deletion refits, 5 profile points, 70 amplitude vectors and 9,072 fitted or predicted means.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", type=Path, required=True)
    parser.add_argument("--cache", type=Path, required=True)
    args = parser.parse_args()
    matrices = data(args.cache)
    out = subprocess.check_output([str(args.binary.resolve())], text=True, input=payload(matrices))
    verify(parse(out), matrices)


if __name__ == "__main__":
    main()
