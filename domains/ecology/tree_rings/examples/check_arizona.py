"""Opt-in AZ618 and Dai (NOAA PSL) comparison. See ../arizona.md for provenance."""
import argparse
from datetime import datetime, timedelta
import hashlib
from itertools import product
from pathlib import Path
import subprocess

import h5py
import numpy as np

TREE = "https://www.ncei.noaa.gov/pub/data/paleo/treering/measurements/northamerica/usa/"
PSL = "https://downloads.psl.noaa.gov/Datasets/dai_pdsi/pdsi.mon.mean.selfcalibrated.nc"
SOURCES = {
    "az618.rwl": (TREE + "az618.rwl", "f4467da586abc9e1c7935718a69f17f6c7e57de8ddf7019eb9cc1eae7bd17472"),
    "az618-rwl-noaa.txt": (TREE + "az618-rwl-noaa.txt", "7a6d0115e69bb981758fb93755f8c79c8fa00b98ff5807e24625fc8ccbe054c8"),
    "dai.nc": (PSL, "803a9087b9804c00bcd2e13c03eff096d927b805c754d1677d6a854db47d7517"),
}
YEARS = np.arange(1901, 2015)
TRAIN = YEARS < 1980


def fetch(cache):
    cache.mkdir(parents=True, exist_ok=True)
    for name, (url, digest) in SOURCES.items():
        path = cache / name
        payload = path.read_bytes() if path.exists() else subprocess.check_output(
            ["curl", "--fail", "--silent", "--show-error", "--location", "--max-time", "180",
             "--retry", "2", "--proto", "=https", url])
        if hashlib.sha256(payload).hexdigest() != digest:
            raise ValueError(f"Unexpected version of {name}. Check provenance before use.")
        if not path.exists():
            path.write_bytes(payload)


def rings(cache):
    path = cache / "az618-rwl-noaa.txt"
    lines = path.read_text(encoding="utf-8").splitlines()
    start = next(i for i, line in enumerate(lines) if line.startswith("age_CE"))
    names = [field.removesuffix("_raw") for field in lines[start].split()[1:]]
    table = np.genfromtxt(path, skip_header=start + 1)
    np.testing.assert_array_equal(table[:, 0], np.arange(1646, 2019))
    np.testing.assert_equal(table.shape, (373, 18))
    # Decode the independent Tucson representation of exactly the same observations.
    original = np.full_like(table[:, 1:], np.nan)
    closed = set()
    for line in (cache / "az618.rwl").read_text(encoding="utf-8").splitlines()[3:]:
        if not line.strip():
            continue
        tree, year = line[:8].strip(), int(line[8:12])
        for i, width in enumerate(map(int, line[12:].split())):
            if tree in closed:
                raise ValueError("Unexpected data after end of series")
            if width == 999:
                closed.add(tree)
            else:
                original[year + i - 1646, names.index(tree)] = width / 100
    np.testing.assert_equal(len(closed), 17)
    np.testing.assert_array_equal(original, table[:, 1:])
    np.testing.assert_equal(np.isfinite(original).sum(), 4323)
    np.testing.assert_equal((original == 0).sum(), 47)
    print("AZ618 archive agrees in two formats on 4323 widths and 47 observed zeros")
    return np.array(names), table[YEARS - 1646, 1:]


def climate(cache):
    with h5py.File(cache / "dai.nc", "r") as f:
        np.testing.assert_equal(f["time"].attrs["units"], b"hours since 1800-01-01 00:00:0.0")
        dates = [datetime(1800, 1, 1) + timedelta(hours=float(t)) for t in f["time"]]
        np.testing.assert_equal(dates, [datetime(y, m, 1) for y in range(1850, 2015) for m in range(1, 13)])
        # Four centers bracketing the site (lat, lon in that order).
        np.testing.assert_array_equal(f["lat"][38:40], [36.25, 38.75])
        np.testing.assert_array_equal(f["lon"][26:28], [-113.75, -111.25])
        monthly = f["pdsi"][(1901 - 1850) * 12:, 38:40, 26:28].astype(float)
        if not np.all(np.abs(monthly) <= 100):
            raise ValueError("Missing or out-of-range climate observation")
    summer = monthly.reshape(-1, 12, 2, 2)[:, 5:8].mean(1)
    u, v = (36.462 - 36.25) / 2.5, (-112.406 + 113.75) / 2.5
    return [summer[:, 0, 1], np.array([1-u, u]) @ summer @ np.array([1-v, v])]


def outputs(binary, names, measurements, drivers):
    table = [" ".join(names)]
    for i, year in enumerate(YEARS):
        row = np.where(np.isnan(measurements[i]), -1, measurements[i])
        table.append(" ".join(map(str, [year, drivers[0][i], drivers[1][i], *row])))
    result = subprocess.run([binary], input="\n".join(table) + "\n", text=True, check=True, stdout=subprocess.PIPE)
    keys = {"sample": 0, "growth": 1, "alignment": 1, "fit": 2, "pulse": 3, "prediction": 3,
            "event": 1, "tree": 2, "mean": 2, "recovery": 2, "scenario": 1}
    out = {}
    for line in result.stdout.splitlines():
        fields = line.split()
        end = keys[fields[0]] + 1
        key = tuple(fields[:end])
        if key in out:
            raise ValueError(f"Duplicate output {key}")
        out[key] = np.asarray(fields[end:], dtype=float)
    return out


def compare(got, want, tol=2e-10):
    np.testing.assert_allclose(got, want, rtol=tol, atol=tol, equal_nan=True)


def memory(take, x, c, site, lag):
    # SVD-based OLS and a dense kernel quadratic form on observed dates.
    years = np.arange(max(1, lag), TRAIN.sum())
    X = np.column_stack([np.ones(len(years)), x[years-1], *(c[years-j] for j in range(lag+1))])
    beta, *_ = np.linalg.lstsq(X, x[years], rcond=None)
    residual = x[years] - X @ beta
    omega = np.maximum(0, 1 - np.abs(np.subtract.outer(years, years)) / 4)
    influence = np.linalg.pinv(X) * residual
    cov = influence @ omega @ influence.T
    holdout = np.where(~TRAIN)[0]
    pred = np.column_stack([np.ones(len(holdout)), x[holdout-1],
                            *(c[holdout-j] for j in range(lag+1))]) @ beta
    error = pred - x[holdout]
    rmse = np.sqrt(np.mean(error**2))
    persistence = np.sqrt(np.mean((x[holdout-1] - x[holdout])**2))
    compare(take("fit", site, lag), [len(years), np.sqrt(np.mean(residual**2)), len(holdout), rmse,
                                    np.abs(error).mean(), error.mean(), persistence, *beta, *cov.ravel()])
    for i, value in zip(holdout, pred):
        compare(take("prediction", site, lag, YEARS[i]), [value])

    def response(b):
        return np.array([sum(b[j+2]*b[1]**(h-j) for j in range(min(lag, h)+1)) for h in range(6)])

    # Differentiate explicit polynomials with complex steps independently
    # of the C++ recurrence and its carried analytic gradient.
    gradient = np.column_stack([response(beta + 1j*1e-20*v).imag / 1e-20 for v in np.eye(len(beta))])
    pulses = response(beta)
    for h, effect in enumerate(pulses):
        direct = beta[2+h] if h <= lag else 0.
        d, dc = gradient[h], gradient[:h+1].sum(0)
        compare(take("pulse", site, lag, h), [direct, effect-direct, effect, np.sqrt(d @ cov @ d),
                                              pulses[:h+1].sum(), np.sqrt(dc @ cov @ dc)])
    print(f"climate {site}, lag {lag}, RMSE {rmse:.6f}, MAE {np.abs(error).mean():.6f}, "
          f"bias {error.mean():.6f}, persistence RMSE {persistence:.6f}")
    print("  coefficients", beta, "SE", np.sqrt(cov.diagonal()))
    print("  pulse", pulses, "SE", np.sqrt(np.diag(gradient @ cov @ gradient.T)))

    if site == 0 and lag == 2:
        # Solve both triangular systems in full. No future observations
        # enter either recursive prediction.
        t = np.arange(2002, 2008) - YEARS[0]
        neutral = c.copy()
        neutral[t[0]] = 0

        def project(driver):
            rhs = beta[0] + sum(beta[j+2] * driver[t-j] for j in range(lag+1))
            rhs[0] += beta[1] * x[t[0]-1]
            return np.linalg.solve(np.eye(6) - beta[1]*np.eye(6, k=-1), rhs)

        actual, alternative = project(c), project(neutral)
        delta = actual - alternative
        for h, date in enumerate(YEARS[t]):
            d = gradient[h] * c[t[0]]
            dc = gradient[:h+1].sum(0) * c[t[0]]
            compare(take("scenario", date), [actual[h], alternative[h], x[t[h]] - actual[h], delta[h],
                    np.sqrt(d @ cov @ d), delta[:h+1].sum(), np.sqrt(dc @ cov @ dc)])
        print("  2002 to 2007 actual-driver fit", actual, "neutral-2002 fit", alternative)
        print("  observed", x[t], "cumulative difference", delta.sum(), "SE", np.sqrt(dc @ cov @ dc))


def runs(path, consecutive=2, threshold=1.):
    # Enumerate all binary completions of unknown post-event years.
    hits = []
    for bits in product([0., 1.], repeat=int(np.isnan(path).sum())):
        y = path.copy()
        y[np.isnan(path)] = bits
        success = np.convolve((y >= threshold).astype(int), np.ones(consecutive), "valid") == consecutive
        hits.append(np.maximum.accumulate(np.pad(success, (consecutive-1, 0))))
    low, high = np.all(hits, 0), np.any(hits, 0)
    return low, high


def events(take, x, names, c):
    years = YEARS[(c <= -2) & ~TRAIN]
    np.testing.assert_array_equal(years, [1989, 1996, 2002, 2012])
    for year in years:
        t = year - YEARS[0]
        start = x[t-3:t+1]
        keep = np.all(np.isfinite(start), 0)
        pre, event = start[:-1, keep].mean(0), start[-1, keep]
        after = np.full((len(pre), 5), np.nan)
        horizon = min(5, YEARS[-1] - year)
        after[:, :horizon] = x[t+1:t+1+horizon, keep].T
        post = after[:, :3].mean(1)
        ratios = np.column_stack([event, after]) / pre[:, None]
        complete = ratios[:, :horizon+1]
        complete = complete[np.isfinite(complete).all(1)]
        summary, sensitivity = np.split(take("event", year), [7])
        for spec, check in zip([(3, 1, 1.), (3, 2, .9), (5, 2, 1.)], sensitivity.reshape(3, 3)):
            before, consecutive, level = spec
            earlier = x[t-before:t, keep].mean(0)
            values = [runs(path/b, consecutive, level) for path, b in zip(after, earlier)
                      if np.isfinite(b) and b > 0]
            lo, hi = np.array(values)[:, :, -1].sum(0)
            compare(check, [len(values), lo, hi])
            if year == 2002:
                print(f"  {year} pre {before}, duration {consecutive}, level {level}, by five {lo} to {hi} of {len(values)}")
        compare(summary[:-1], [year, keep.sum(), (~keep).sum(), 0, np.isfinite(post).sum(), len(complete)])
        low, high = [], []
        for i, name in enumerate(names[keep]):
            l, h = runs(ratios[i, 1:])
            low.append(l)
            high.append(h)
            compare(take("tree", year, name), [pre[i], event[i], post[i], event[i]/pre[i],
                    post[i]/event[i] if event[i] else np.nan, post[i]/pre[i], (post[i]-event[i])/pre[i],
                    h.argmax()+1 if h.any() else 0, l.argmax()+1 if l.any() else 0])
        for j, (l, h) in enumerate(zip(np.array(low).T, np.array(high).T)):
            compare(take("recovery", year, j+1), [np.isfinite(after[:, j]).sum(), l.sum(), h.sum(),
                                                  l.mean(), h.mean()])
        means = complete.mean(0)
        for j, mean in enumerate(means):
            compare(take("mean", year, j), [mean, complete[:, j].std(ddof=1)/np.sqrt(len(complete))])
        # Different RNG and draw count, so use an explicit simulation tolerance.
        draws = np.random.default_rng(2).integers(0, len(complete), (50000, len(complete)))
        radius = np.quantile(np.abs(complete[draws].mean(1)-means).max(1), .95)
        if abs(radius - summary[-1]) > .03:
            raise ValueError("Bootstrap radius outside independent simulation tolerance")
        print(f"{year} eligible {keep.sum()} complete {len(complete)} means {means} band {summary[-1]:.5f} "
              f"by five {np.sum(low, 0)[-1]} to {np.sum(high, 0)[-1]}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", required=True, type=Path)
    parser.add_argument("--cache", required=True, type=Path)
    args = parser.parse_args()
    fetch(args.cache)
    names, widths = rings(args.cache)
    drivers = climate(args.cache)
    out = outputs(args.binary.resolve(), names, widths, drivers)
    count = len(out)
    print("Nearest cell summer scPDSI", dict(zip(YEARS[~TRAIN & (drivers[0] <= -2)].tolist(),
                                                 drivers[0][~TRAIN & (drivers[0] <= -2)].tolist())))

    def take(*key):
        return out.pop(tuple(map(str, key)))

    eligible = np.isfinite(widths[TRAIN]).sum(0) >= 70
    indices = widths[:, eligible] / np.nanmean(widths[TRAIN, :][:, eligible], 0)
    labels = names[eligible]
    training = indices[TRAIN]
    # This archive has complete training support for the eligible cohort.
    if not np.all(np.isfinite(training)):
        raise ValueError("Incomplete cohort")
    n = training.shape[1]
    r = np.corrcoef(training.T)[np.triu_indices(n, 1)].mean()
    eps = n*r / (1 + (n-1)*r)
    compare(take("sample"), [17, n, n, r, eps])
    x = np.nanmean(indices, 1)
    for i, year in enumerate(YEARS):
        v = indices[i, np.isfinite(indices[i])]
        m = np.median(v)
        mad = np.median(abs(v-m))
        biweight = np.average(v, weights=np.maximum(0, 1-((v-m)/(9*mad))**2)**2) if mad else m
        compare(take("growth", year), [len(v), x[i], biweight])
    center = []
    D = np.diff(training, axis=0)
    for i, label in enumerate(labels):
        ref = np.delete(D, i, axis=1).mean(1)
        candidate = D[2:-2, i]
        correlations = [np.corrcoef(candidate, ref[j:j+len(candidate)])[0, 1] for j in range(5)]
        compare(take("alignment", label), [len(candidate), *correlations])
        center.append(np.argmax(correlations) == 2)
    print(f"Calibration {n} trees, rbar {r:.6f}, EPS {eps:.6f}, zero-lag maxima {sum(center)}")
    for site, c in enumerate(drivers):
        for lag in (0, 2):
            memory(take, x, c, site, lag)
    events(take, indices, labels, drivers[0])
    if out:
        raise ValueError(f"Unexpected outputs {list(out)[:5]}")
    print(f"Independent checks passed for {count} output rows")


if __name__ == "__main__":
    main()
