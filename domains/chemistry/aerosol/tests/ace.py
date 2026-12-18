"""Optional ACE-SPACE temporal holdout, with independent SciPy activation and fit.

Usage and limitations in ../ace.md. Downloads require an explicit --download.
"""

import argparse
import csv
from datetime import datetime, timezone, timedelta
import hashlib
import io
from pathlib import Path
import subprocess

import numpy as np
from scipy.optimize import minimize_scalar

BINS = "ACESPACE_particle_diameter_bins.csv"
SIZES = "ACESPACE_submicron_aerosol_particle_size_distribution.csv"
CCN = "ACESPACE_cloud_condensation_nuclei_number_concentration_SS{:03d}.csv"
COUNTS = {
    15: "ebbb2639e4bbe5ec2814eb83a411225f306aa078d6b1f3bf0f667bcc66bd7cba",
    20: "c98983461d4a25fd6d05da43a7899f4ae6430fd57b11ab034e6c322e3f910ede",
    30: "9ceaa82b66acf110582dc01954219c84a991145fb0b44daf664676cd67a6ed0f",
    50: "c15979c72d5a890bd36c48bc3229932db5c821ac9a35fd3810e1a3452cc0848a",
    100: "5c64601804320a3aa5e3e37ad221c3ee6a52656c0642438e5d99ae3eb3ee7600",
}
FILES = {
    BINS: (2636700, "f8841120dbe9817f8a68ce0a8ada415964e7f915cc144112cfd0ab6c97e28857"),
    SIZES: (2636700, "437a3f64e343abb3f167bb83e6c5d919b187557c229025ecec000f9d1ae6a5a6"),
    **{CCN.format(k): (4415495, v) for k, v in COUNTS.items()},
}
SPLIT = datetime(2017, 2, 1, tzinfo=timezone.utc)
WINDOW = timedelta(minutes=5)
GRID = np.arange(1, 76) / 50


def fetch(directory, download):
    directory.mkdir(parents=True, exist_ok=True)
    for name, (record, checksum) in FILES.items():
        path = directory / name
        if path.is_file():
            data = path.read_bytes()
        elif download:
            url = f"https://zenodo.org/api/records/{record}/files/{name}/content"
            data = subprocess.check_output([
                "curl", "--proto", "=https", "-fsSL", "--max-time", "180",
                "--max-filesize", "30000000", "--retry", "2", url])
        else:
            raise FileNotFoundError(f"{path} missing, use --download")
        if hashlib.sha256(data).hexdigest() != checksum:
            raise ValueError(f"unexpected digest for {name}")
        if not path.is_file():
            with path.open("xb") as out:
                out.write(data)


def rows(path):
    with path.open(newline="") as f:
        reader = csv.reader(f)
        next(reader)
        yield from reader


def pair(directory):
    bins = np.loadtxt(directory / BINS, delimiter=",", skiprows=1)
    edges = np.r_[bins[:, 0], bins[-1, 2]]
    np.testing.assert_array_equal(edges[1:], bins[:, 2])
    np.testing.assert_allclose(np.diff(np.log10(edges)), 1 / 64, atol=5e-8)
    scans = {}
    for end, _, _, *values in rows(directory / SIZES):
        dndlog = np.array(values, dtype=float)
        valid = np.isfinite(dndlog)
        if np.any(valid):
            if np.any(dndlog[valid] < 0):
                raise ValueError("negative size densities")
            # Individual non-detections in retained scans contribute zero.
            counts = np.where(valid, dndlog, 0.) / 64
            scans[datetime.fromisoformat(end)] = valid.sum(), counts

    pairs = []
    total = 0
    for level in COUNTS:
        for stamp, _, _, t, n, ss in rows(directory / CCN.format(level)):
            total += 1
            start = datetime.fromisoformat(stamp)
            ccn = float(n) * 1e-6
            if not np.isfinite(ccn) or not np.isfinite(float(t)):
                continue
            if abs(float(ss) - level / 100) > 1e-10 or ccn < 0:
                raise ValueError("invalid instrument row")
            # CCN time stamp denotes the start. SMPS labels the end, on a
            # UTC 5-minute grid. Nearest grid point, ties go to the earlier.
            end = start + WINDOW
            point = datetime.fromtimestamp(((int(end.timestamp()) + 149) // 300) * 300, timezone.utc)
            if point not in scans or abs(point - end) > WINDOW / 2:
                continue
            if min(point - WINDOW, start) < SPLIT < max(end, point):
                continue
            valid, spectrum = scans[point]
            pairs.append((start, valid, float(t), level / 10000, ccn, spectrum))
    pairs.sort(key=lambda row: row[0])
    print(f"Of {total} CCN records, {len(pairs)} matched before coverage and total screens.")
    dates, count, t, ss, y, spectra = map(np.asarray, zip(*pairs))
    return edges, dates, count, t, ss, y, spectra


def reference(edges, t, ss, spectra):
    # Eliminate A/Ddry at fixed S. The threshold is the *minimum*
    # required curvature over wet sizes, with no derivative equation.
    def factor(s, k):
        def required(u):
            v = np.exp(u)
            return (np.log1p(s) + np.log1p(k / v)) * np.cbrt(1 + v)
        result = minimize_scalar(required, method="bounded", bounds=(-10, 25),
                                 options={"xatol": 1e-11})
        if not result.success or abs(result.x - 7.5) > 17.49:
            raise RuntimeError("reference minimum not interior")
        return 1 / result.fun

    values, index = np.unique(ss, return_inverse=True)
    ratios = np.array([[factor(s, k) for k in GRID] for s in values])
    tau = 1 - t / 647.096
    sigma = .2358 * tau ** 1.256 * (1 - .625 * tau)
    kelvin = 4e9 * sigma * .01801528 / (8.31446261815324 * t * 997)
    thresholds = np.log(ratios[index] * kelvin[:, None])
    tails = np.c_[np.cumsum(spectra[:, ::-1], axis=1)[:, ::-1], np.zeros(len(t))]
    return np.array([np.interp(cuts, np.log(edges), tail) for cuts, tail in zip(thresholds, tails)])


def fit(pred, y):
    # Profile least-squares residual with each candidate distribution as
    # the origin. Each row is one candidate for the second distribution.
    residual = pred.T - y
    ssq = (residual ** 2).sum(axis=1)
    single = np.argmin(ssq)
    best, a, b, share = ssq[single], single, single, 0.
    for i in range(len(GRID) - 1):
        delta = residual[i + 1:] - residual[i]
        den = (delta ** 2).sum(axis=1)
        q = np.divide(-(delta * residual[i]).sum(axis=1), den, out=np.zeros_like(den), where=den > 0)
        q = np.clip(q, 0, 1)
        loss = ((residual[i] + q[:, None] * delta) ** 2).sum(axis=1)
        j = np.argmin(loss)
        if loss[j] < best:
            best, a, b, share = loss[j], i, i + j + 1, q[j]
    params = [GRID[single], np.sqrt(ssq[single] / len(y)), GRID[a], GRID[b], share, np.sqrt(best / len(y))]
    return params, single, a, b, share


def evaluate(binary, edges, data, reference_pred, minimum, max_total):
    dates, valid, t, ss, y, spectra = data
    use = (valid >= minimum) & (spectra.sum(axis=1) <= max_total)
    train = use & (dates < SPLIT)
    test = use & ~train
    x = np.c_[train[use], t[use], ss[use], y[use], spectra[use]]
    payload = io.StringIO()
    print(len(edges) - 1, *edges, file=payload)
    np.savetxt(payload, x, fmt=["%d"] + ["%.17g"] * (x.shape[1] - 1))
    raw = subprocess.check_output([binary], input=payload.getvalue(), text=True)
    params, rows = raw.split("\n", 1)
    expected, single, a, b, q = fit(reference_pred[train], y[train])
    measured = np.fromstring(params, sep=" ")
    np.testing.assert_allclose(measured, expected, rtol=1e-8, atol=1e-9)
    ref = reference_pred[test]
    expected_prediction = np.c_[ref[:, 14], ref[:, 29], ref[:, single],
                                (1 - q) * ref[:, a] + q * ref[:, b]]
    prediction = np.loadtxt(io.StringIO(rows))
    np.testing.assert_allclose(prediction, expected_prediction, rtol=1e-9, atol=5e-9)
    mean = np.array([np.mean(y[train & (ss == s)]) for s in ss[test]])
    residual = np.c_[mean, prediction] - y[test, None]
    print(f"Minimum finite bins {minimum}, maximum total {max_total:g}")
    print("train/test/above total (test)", train.sum(), test.sum(),
          np.sum(y[test] > spectra[test].sum(axis=1)))
    print("single k, RMSE, lower k, upper k, upper share, RMSE", measured)
    print("maximum absolute numerical discrepancy", np.max(abs(prediction - expected_prediction)))
    print("order: training means by setpoint, k=.3, k=.6, fitted k, fitted pair")
    for label, error in [("overall", residual)] + [
            (f"{s*100:g}%", residual[ss[test] == s]) for s in np.unique(ss)]:
        print(label, len(error), "bias", error.mean(axis=0), "MAE", abs(error).mean(axis=0),
              "RMSE", np.sqrt((error ** 2).mean(axis=0)))
    return single, train, test


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("binary", type=Path)
    parser.add_argument("--download", action="store_true")
    args = parser.parse_args()
    fetch(args.directory, args.download)
    edges, *data = pair(args.directory)
    pred = reference(edges, data[2], data[3], data[5])
    np.set_printoptions(precision=6)
    single, train, test = evaluate(args.binary.resolve(), edges, data, pred, 70, 1e4)
    # Hold the primary fitted kappa fixed. These are coherent offsets of
    # all measurements in one instrument, not stochastic error models.
    dates, _, t, ss, y, spectra = data
    print("distinct train/test UTC days after primary screens",
          len({d.date() for d in dates[train]}), len({d.date() for d in dates[test]}))
    for size, scale in [(.97, 1.), (1.03, 1.), (1., .9), (1., 1.1)]:
        shifted = reference(edges * size, t[test], ss[test], spectra[test] * scale)
        residual = shifted[:, single] - y[test]
        print("diameter, concentration scale", size, scale, "bias", residual.mean(),
              "RMSE", np.sqrt((residual ** 2).mean()))
    for minimum, maximum in [(90, 1e4), (70, np.inf)]:
        evaluate(args.binary.resolve(), edges, data, pred, minimum, maximum)
