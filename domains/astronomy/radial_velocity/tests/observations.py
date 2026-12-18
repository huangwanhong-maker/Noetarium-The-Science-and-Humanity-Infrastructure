"""Compare the C++ search with direct nonlinear fits and later velocities."""

from argparse import ArgumentParser
from concurrent.futures import ThreadPoolExecutor
from hashlib import sha256
from pathlib import Path
import subprocess
from urllib.request import urlopen

import numpy as np
from scipy.optimize import least_squares

ARCHIVE = "https://exoplanetarchive.ipac.caltech.edu/data/ExoData/0003/0003093/data/"
TABLES = {
    3: (26, "c1001afe68b150fdc38127c54d807850d65b5c1a85db7a2a18f64eef3d1bf9c5"),
    4: (112, "397ae5c32c3d1a52ba111b248a7f73b98d724bdf90e0507c4c1010baad02e14e"),
    8: (54, "faff215af9fba43fc3dc3dde0600ee00d6bbe53b8797de05d756d087e262f53d"),
}


def read(cache, download, index):
    name = f"UID_0003093_RVC_{index:03d}.tbl"
    path = cache / name
    if path.is_file():
        data = path.read_bytes()
    elif download:
        with urlopen(ARCHIVE + name, timeout=60) as src:
            data = src.read(100000)
    else:
        raise FileNotFoundError(f"provide {path} or pass --download")
    size, digest = TABLES[index]
    if sha256(data).hexdigest() != digest:
        raise ValueError(f"unexpected archive version for {name}")
    if not path.exists():
        cache.mkdir(exist_ok=True, parents=True)
        with path.open("xb") as file:
            file.write(data)
    lines = data.decode("ascii").splitlines()
    if "HD 3651" not in lines[0] or not any(
        "|Radial_Velocity" in line.replace(" ", "") for line in lines
    ):
        raise ValueError("unexpected table")
    rows = np.loadtxt([line for line in lines if line.strip() and line.lstrip()[0] not in "\\|"])
    if rows.shape != (size, 3) or not np.isfinite(rows).all() or np.min(rows[:, 2]) <= 0:
        raise ValueError("velocity columns or uncertainty changed")
    if np.min(np.diff(rows[:, 0])) <= 0:
        raise ValueError("epochs are not strictly increasing")
    return rows


def rv(t, parameters):
    """Solve Kepler's equation by Newton iteration, then use true anomaly."""
    _, _, k, omega, period, *shape = parameters
    e, m0 = shape if shape else (0.0, 0.0)
    mean = m0 + 2 * np.pi * ((t - 2450000.0) / period)
    if e == 0.0:
        return k * np.cos(mean + omega)
    mean = (mean + np.pi) % (2 * np.pi) - np.pi
    anomaly = mean.copy()
    for _ in range(20):
        update = (anomaly - e * np.sin(anomaly) - mean) / (1 - e * np.cos(anomaly))
        anomaly -= update
        if np.max(abs(update)) < 2e-14:
            break
    else:
        raise RuntimeError("Kepler iteration failed")
    true = 2 * np.arctan2(np.sqrt(1 + e) * np.sin(anomaly / 2), np.sqrt(1 - e) * np.cos(anomaly / 2))
    return k * (np.cos(true + omega) + e * np.cos(omega))


def direct(rows, jitter):
    # Local verification around the published 62.23-day period. Fit *all*
    # parameters simultaneously, with one offset per early instrument.
    t, y, sigma, instrument = rows.T
    noise = np.hypot(sigma, jitter)

    def residual(p):
        return (rv(t, p) + p[instrument.astype(int)] - y) / noise

    def solve(start):
        lo = [-100.0, -100.0, 0.0, -np.inf, 61.7]
        hi = [100.0, 100.0, 100.0, np.inf, 62.7]
        if len(start) > 5:
            lo += [0.0, -np.inf]
            hi += [0.87, np.inf]
        ans = least_squares(
            residual,
            start,
            bounds=(lo, hi),
            jac="3-point",
            diff_step=1.0e-7,
            ftol=1.0e-13,
            xtol=1.0e-13,
            gtol=1.0e-12,
        )
        if not ans.success:
            raise RuntimeError("nonlinear fit did not converge")
        return ans

    circular = solve([0.0, 0.0, 12.0, np.pi, 62.23])
    fits = []
    for mean in np.arange(-4, 4) * (np.pi / 4):
        start = circular.x.copy()
        start[3] -= mean
        fits.append(solve([*start, 0.45, mean]))
    return circular, min(fits, key=lambda fit: fit.cost)


def holdout(rows, jitter, fit):
    t, y, sigma = rows.T
    residual = y - rv(t, fit.x) if fit is not None else y
    offset = np.average(residual[:5], weights=1 / (sigma[:5] ** 2 + jitter**2))
    errors = residual[5:] - offset
    return offset, np.sqrt(np.mean(errors**2)), np.std(errors)


def compare(executable, tables):
    train = np.concatenate([np.column_stack((v, np.full(len(v), i))) for i, v in enumerate(tables[:2])])
    test = tables[2]
    if max(train[:, 0]) >= min(test[:, 0]):
        raise ValueError("train and test overlap")
    rows = np.concatenate([train, np.column_stack((test, np.full(len(test), 2)))])
    payload = "".join(f"{t:.10f} {y:.15g} {s:.15g} {int(i)}\n" for t, y, s, i in rows)
    raw = subprocess.check_output([executable], input=payload, text=True)
    out = raw.splitlines()
    if len(out) != 6:
        raise ValueError("unexpected study output")
    print("138 training observations, 5 new offset visits, 49 later test velocities.")
    print(
        "jitter  model       P/day     sd/day    e       K/(m/s)  chi2       offset     RMSE   scatter"
    )
    estimates = {}
    for block, jitter in enumerate([3.0, 5.0]):
        null = out[3 * block].split()
        np.testing.assert_allclose(
            [float(null[5]), float(null[7])], holdout(test, jitter, None)[1:], atol=1.0e-8
        )
        print(
            f"{jitter:4.1f}    offsets only, test RMSE {float(null[5]):.5f}, scatter {float(null[7]):.5f}"
        )
        for i, ans in enumerate(direct(train, jitter), start=1):
            label, *values = out[3 * block + i].split()
            n, seed, period, e, k, omega, m0, a, b, chi, sd, offset, rmse, scatter = map(float, values)
            if n != (2049 if i == 1 else 51225) or abs(seed - period) > 0.2:
                raise ValueError("unexpected grid maximum")
            first, second, amp, angle, p, *shape = ans.x
            ex, mean = shape if shape else (0.0, 0.0)
            sigma_p = np.sqrt(np.linalg.inv(ans.jac.T @ ans.jac)[4, 4])
            predicted = holdout(test, jitter, ans)
            np.testing.assert_allclose(
                [period, e, k, a, b, chi, sd, offset, rmse, scatter],
                [p, ex, amp, first, second, 2 * ans.cost, sigma_p, *predicted],
                rtol=0.0,
                atol=1.0e-5,
            )
            np.testing.assert_allclose(
                np.exp(1j * np.array([omega, m0])), np.exp(1j * np.array([angle, mean])), atol=1.0e-5
            )
            orbit = (a, b, k, omega, period)
            estimates[jitter, label] = (orbit + (e, m0) if i == 2 else orbit, offset, rmse)
            print(
                f"{jitter:4.1f}    {label:10s} {period:.5f}  {sd:.5f}  {e:.5f}  {k:.5f}  {chi:8.3f}"
                f"   {offset:8.4f}  {rmse:7.4f}  {scatter:7.4f}"
            )
    return estimates


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("executable")
    parser.add_argument("cache", type=Path)
    parser.add_argument("--download", action="store_true", help="retrieve missing NASA tables")
    args = parser.parse_args()
    with ThreadPoolExecutor(max_workers=3) as pool:
        tables = list(pool.map(lambda i: read(args.cache, args.download, i), TABLES))
    compare(args.executable, tables)
