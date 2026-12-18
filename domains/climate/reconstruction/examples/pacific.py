"""Replay the Pacific sensor experiment and check it in observation space."""

import argparse
import datetime as dt
import hashlib
import io
import itertools
from pathlib import Path
import shutil
import subprocess
import urllib.request

import h5py
import numpy as np
from scipy.special import ndtr

URL = "https://downloads.psl.noaa.gov/Datasets/noaa.ersst.v5/sst.mnmean.nc"
SHA = "97668fb340b84deac53d3a26ac3e13a3410a17b82ef6af2f47afdeb6981d5abd"
SITES = range(12)


def extract(path):
    # Compare the selected bytes only. The server adds another month
    # with every release and the full-file digest therefore changes.
    with h5py.File(path, "r") as f:
        start = (1981 - 1854) * 12
        stop = start + 531
        epoch = dt.date(1800, 1, 1)
        dates = [(dt.date(1981 + i // 12, i % 12 + 1, 1) - epoch).days for i in range(531)]
        np.testing.assert_equal(f["time"][start:stop], dates)
        np.testing.assert_equal(f["lat"][41:48], np.arange(6, -7, -2))
        np.testing.assert_equal(f["lon"][78:139], np.arange(156, 277, 2))
        data = f["sst"][start:stop, 41:48, 78:139]
        series = np.column_stack((data[:, 0, 2:53:10], data[:, 6, 2:53:10], data[:, 3, ::4]))
    digest = hashlib.sha256(series.astype("<f4").tobytes()).hexdigest()
    if digest != SHA:
        raise ValueError(f"Unexpected 531 by 28 temperature extract at {path}, SHA-256 {digest}")
    return series.astype(np.float64)


def acquire(path, fetch):
    if path.exists():
        return extract(path)
    if not fetch:
        raise FileNotFoundError(f"{path} missing, use --fetch or supply the local NetCDF file")
    path.parent.mkdir(parents=True, exist_ok=True)
    temp = path.with_suffix(path.suffix + ".partial")
    with urllib.request.urlopen(URL, timeout=90) as stream, temp.open("wb") as out:
        shutil.copyfileobj(stream, out)
    data = extract(temp)
    temp.replace(path)
    return data


def generate(data):
    i = np.arange(12)
    noise = 0.09 * (0.65 * np.eye(12)
                    + 0.15 * (i[:, None] // 6 == i // 6)
                    + 0.20 * (i[:, None] % 6 == i % 6))
    rng = np.random.Generator(np.random.PCG64(198112))
    mock = data[372:528, :12] + rng.standard_normal((156, 12)) @ np.linalg.cholesky(noise).T
    return noise, mock


def run(binary, data, mock):
    src = io.StringIO()
    np.savetxt(src, data, fmt="%.17g")
    np.savetxt(src, mock, fmt="%.17g")
    result = subprocess.run([binary, "--detail"], input=src.getvalue(), text=True,
                            stdout=subprocess.PIPE, check=True)
    plans, score, output, risk = {}, {}, {}, {}
    for line in result.stdout.splitlines():
        if line.startswith("row "):
            _, label, month, omitted, target, mean, variance = line.split()
            if label not in output:
                count = 4 if label.endswith("_out") else 1
                output[label] = np.full((156, count, 32, 2), np.nan)
            row = output[label][int(month), int(omitted), int(target)]
            if np.isfinite(row).any():
                raise ValueError("Repeated forecast")
            row[:] = float(mean), float(variance)
        elif line.startswith("design "):
            _, name, loss, worst, *sites = line.split()
            plans[name] = (tuple(map(int, sites)), float(loss), float(worst))
            print(line)
        elif line.startswith("risk "):
            _, name, *values = line.split()
            risk[name] = np.array(values, dtype=float)
            print(line)
        elif line.startswith("score "):
            _, name, lag, *values = line.split()
            score[name, int(lag)] = np.array(values, dtype=float)
            print(line)
        else:
            raise ValueError(line)
    return plans, score, output, risk


def taper(point, sites):
    angle = np.radians(156 + 8 * point - (160 + 20 * (np.array(sites) % 6)))
    x = 6371 * np.arccos(np.cos(np.radians(6)) * np.cos(angle)) / 2000
    inside = 1 - 5*x**2/3 + 5*x**3/8 + x**4/2 - x**5/4
    outside = (4 - 5*x + 5*x**2/3 + 5*x**3/8 - x**4/2 + x**5/12 - 2/(3*x))
    return np.where(x <= 1, inside, np.where(x < 2, outside, 0))


def crps(err, variance):
    sd = np.sqrt(variance)
    z = err / sd
    return err * (2*ndtr(z)-1) + sd * (np.sqrt(2/np.pi) * np.exp(-0.5*z*z) - 1/np.sqrt(np.pi))


def diagnostics(mean, variance, truth):
    err = mean - truth
    return (err.mean(), np.sqrt(np.mean(err**2)), np.sqrt(np.mean(variance)),
            np.mean(np.abs(err) <= 1.959963984540054*np.sqrt(variance)), crps(err, variance).mean())


def verify(data, noise, mock, plans, scores, output, risk):
    # Combine each season's observations and lagged targets, then use
    # unstandardized sample covariances and dense predictive solves.
    fields = np.stack([data[:-3, 12:], data[3:, 12:]], axis=-1).reshape(-1, 32)
    joint = np.column_stack([data[:-3, :12], fields])
    seasons = [joint[m:357:12] for m in range(12)]
    means = np.array([x.mean(axis=0) for x in seasons])
    cov = np.array([np.cov(x.T) for x in seasons])
    cov[:, :12, :12] += noise
    prior = cov[:, 12:, 12:].diagonal(axis1=1, axis2=2)
    truth = fields[372:528]
    month = np.arange(156) % 12
    close = lambda x, y: np.testing.assert_allclose(x, y, atol=5e-10, rtol=1e-11)

    def fit(sites, local=None):
        sites = list(sites)
        if local is None:
            w = np.ones(len(sites))
        else:
            w = taper(local, sites)
            sites = [site for site, weight in zip(sites, w) if weight > 0]
            w = w[w > 0]
        s = cov[:, sites][:, :, sites].copy()
        s += np.diag(noise.diagonal()[sites] * (1/w - 1))
        c = cov[:, sites, 12:]
        gain = np.linalg.solve(s, c)
        post = prior - (gain*c).sum(axis=1)
        return sites, gain, post

    losses = {(): prior.mean(axis=1)}
    for size in range(1, 5):
        for sel in itertools.combinations(SITES, size):
            losses[sel] = fit(sel)[2].mean(axis=1)
    if len(losses) != 794:
        raise ValueError("Missing network")
    average = {s: v.mean() for s, v in losses.items()}
    worst = {s: max(losses[tuple(i for i in s if i != j)].max() for j in SITES) for s in losses}
    greedy = ()
    for _ in range(4):
        greedy = min((s for s in losses if len(s) == len(greedy)+1 and set(greedy) < set(s)),
                     key=average.get)
    selected = {"regular": (1, 4, 7, 10), "mean": min(average, key=average.get),
                "protected": min(worst, key=worst.get), "greedy": greedy}
    for label, sites in selected.items():
        if plans[label][0] != sites:
            raise ValueError(f"Disagree on {label} stations")
        close(plans[label][1:], (average[sites], worst[sites]))
    selected["local"] = selected["mean"]
    labels = set(selected) | {label+"_out" for label in plans}
    if set(output) != labels or len(scores) != 2*len(labels):
        raise ValueError("Unexpected report labels")
    error = 0
    comparisons = 0
    for label in sorted(labels):
        actual = output[label]
        if not np.isfinite(actual).all():
            raise ValueError("Incomplete forecasts")
        sites = selected[label.removesuffix("_out")]
        expected = np.empty_like(actual)
        noiseless = np.empty(actual.shape[:-1])
        measurement = np.empty_like(noiseless)
        for skip in range(actual.shape[1]):
            subset = list(sites)
            if label.endswith("_out"):
                subset.pop(skip)
            for point in (range(16) if label == "local" else [None]):
                ids, gain, post = fit(subset, point)
                surprise = mock[:, ids] - means[month][:, ids]
                estimate = means[month, 12:] + np.einsum("ik,ikj->ij", surprise, gain[month])
                sl = slice(None) if point is None else slice(2*point, 2*point+2)
                expected[:, skip, sl, 0] = estimate[:, sl]
                expected[:, skip, sl, 1] = post[month, sl]
                if point is None:
                    exact = data[372:528][:, ids] - means[month][:, ids]
                    noiseless[:, skip] = (means[month, 12:] + np.einsum("ik,ikj->ij", exact, gain[month]) - truth)**2
                    subnoise = noise[np.ix_(ids, ids)]
                    measurement[:, skip] = (gain * (subnoise @ gain)).sum(axis=1)[month]
        if label != "local":
            pooled = (noiseless + measurement).reshape(13, 12, -1, 32).mean(axis=(0, 3))
            close(risk[label], [noiseless.mean(), measurement.mean(), pooled.max()])
        close(actual, expected)
        error = max(error, np.max(np.abs(actual-expected)))
        comparisons += actual.size
        for lag in [0, 3]:
            sl = slice(lag//3, None, 2)
            y = truth[:, sl]
            baseline = diagnostics(means[month, 12:][:, sl], prior[month, sl], y)
            model = diagnostics(expected[:, :, sl, 0], expected[:, :, sl, 1], y[:, None, :])
            close(scores[label, lag], [actual.shape[1]*y.size, *model, baseline[1], baseline[4],
                                       1-(model[1]/baseline[1])**2, 1-model[4]/baseline[4]])
    print(f"Verified {len(losses)} networks and {comparisons} moments, max difference {error:.3g}")
    for label in ("regular", "mean", "protected"):
        err = output[label + "_out"][..., 0] - truth[:, None, :]
        # 13 years per fixed calendar month and missing instrument.
        risk = (err**2).reshape(13, 12, 4, 32).mean(axis=(0, 3))
        m, j = np.unravel_index(risk.argmax(), risk.shape)
        print(f"{label} maximum month/outage MSE {risk[m,j]:.6f} at month {m+1}, site {selected[label][j]}")
    return means, prior, truth


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("netcdf", type=Path)
    parser.add_argument("--fetch", action="store_true")
    args = parser.parse_args()
    data = acquire(args.netcdf, args.fetch)
    noise, mock = generate(data)
    result = run(args.binary.resolve(), data, mock)
    verify(data, noise, mock, *result)


if __name__ == "__main__":
    main()
