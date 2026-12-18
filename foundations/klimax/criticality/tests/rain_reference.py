"""Rebuild complete Melbourne rain events and check finite-support fits with SciPy."""
import argparse
from datetime import datetime, timedelta
import hashlib
import json
from pathlib import Path
import subprocess

import numpy as np
from scipy.optimize import minimize
from scipy.special import logsumexp


DEFAULT = Path(__file__).resolve().parents[4] / "data/cache/open-meteo-hourly/melbourne/hourly.json"
SETTINGS = [(1, 0, 1), (1, 0, 2), (3, 0, 1), (3, 1, 1), (6, 0, 1)]
SUPPORT = np.arange(2, 101)


def read(path):
    raw = json.loads(path.read_text(encoding="utf-8"))
    if raw["utc_offset_seconds"] != 0 or raw["hourly_units"]["precipitation"] != "mm":
        raise ValueError("expected UTC timestamps and precipitation in mm")
    h = raw["hourly"]
    t = [datetime.fromisoformat(x) for x in h["time"]]
    q = np.asarray(h["precipitation"], dtype=float)
    if len(t) != len(q) or any(b-a != timedelta(hours=1) for a, b in zip(t, t[1:])):
        raise ValueError("nonconsecutive observations")
    # Each accumulation is indexed by the end of its hour.
    start, split, stop = (t.index(datetime(year, 1, 1)) + 1 for year in (2009, 2019, 2026))
    totals = q[start:stop] * 10
    if not (np.isfinite(totals).all() and (totals >= 0).all()
            and (totals < 1e6).all() and (abs(totals-np.rint(totals)) < 1e-9).all()):
        raise ValueError("expected complete precipitation in tenths of a mm")
    return np.rint(totals).astype(np.int64), split-start


def extract(raw, width, offset, minimum):
    n = (len(raw)-offset) // width
    blocks = raw[offset:offset+n*width].reshape(n, width).sum(axis=1)
    edges = np.flatnonzero(np.diff(np.r_[False, blocks >= minimum, False])).reshape(-1, 2)
    runs = [blocks[i:j] for i, j in edges if i > 0 and j < n]
    return len(edges), runs, np.array([a.sum() for a in runs])


def profiles(runs):
    rows = []
    for k in range(2, 9):
        selected = [r for r in runs if len(r) == k]
        if len(selected) < 10:
            continue
        mean = np.mean(selected, axis=0)
        cdf = np.r_[0., mean.cumsum()] / mean.sum()
        shape = np.diff(np.interp(np.linspace(0, k, 17), np.arange(k+1), cdf)) * 16
        rows.append([k, len(selected), mean.sum(), *shape])
    rows = np.array(rows)
    duration, mass = np.log(rows[:, [0, 2]]).T
    slope, intercept = np.polyfit(duration, mass, 1)
    between = rows[:, 3:] - rows[:, 3:].mean(axis=0)
    residual = mass-intercept-slope*duration
    return rows, slope, np.sqrt(np.mean(between**2)), np.sqrt(np.mean(residual**2))


def fit(train, test, columns):
    # Direct joint minimization of cross entropy in the original size units.
    X = np.column_stack([np.log(SUPPORT), SUPPORT])[:, columns]
    target = train / train.sum()

    def objective(theta):
        score = -(X @ theta)
        logp = score - logsumexp(score)
        return -target @ logp, X.T @ (target-np.exp(logp))

    result = minimize(objective, np.full(len(columns), .04), jac=True,
                      method="SLSQP", bounds=[(0., 8.)]*len(columns),
                      options={"ftol": 1e-14, "maxiter": 500})
    if not result.success:
        raise RuntimeError(result.message)
    theta = np.zeros(2)
    theta[columns] = result.x
    score = -(X @ result.x)
    logp = score - logsumexp(score)
    ks = np.max(np.abs(np.cumsum(target - np.exp(logp))))
    return np.r_[theta, train @ logp, ks, test @ logp / test.sum()]


def verify(program, path=DEFAULT):
    record, split = read(path)
    lines = iter(subprocess.check_output(
        [program, "--rain"], text=True,
        input=f"{len(record)} {split}\n" + " ".join(map(str, record))).splitlines())

    def row(kind):
        head, *numbers = next(lines).split()
        if head != kind:
            raise ValueError(f"expected {kind}, found {head}")
        return np.array([float(v) for v in numbers])

    cases = []
    checked = 0
    for config in SETTINGS:
        count, runs, sizes = extract(record[:split], *config)
        held = extract(record[split:], *config)[2]
        hist, test = (np.bincount(x, minlength=101)[SUPPORT] for x in (sizes, held))
        shapes, slope, scatter, error = profiles(runs)
        run = row("run")
        np.testing.assert_array_equal(run[:9], [
            *config, count, len(sizes), (sizes < 2).sum(), hist.sum(), (sizes > 100).sum(), test.sum()])
        np.testing.assert_allclose(run[9:12], [slope, scatter, error], rtol=0, atol=1e-12)
        if not np.all((run[12:14] >= .005) & (run[12:14] <= 1)):
            raise ValueError("bootstrap fraction out of range")
        fits = np.array([row("model") for _ in range(3)])
        for model, columns in zip(fits, [[0], [1], [0, 1]]):
            ref = fit(hist, test, columns)
            np.testing.assert_allclose(model[[0, 1, 3, 4]], ref[[0, 1, 3, 4]], atol=1e-6, rtol=0)
            np.testing.assert_allclose(model[2], ref[2], atol=1e-7, rtol=0)
        generated = np.array([row("profile") for _ in shapes])
        np.testing.assert_allclose(generated, shapes, rtol=0, atol=1e-11)
        np.testing.assert_array_equal(row("histogram"), hist)
        checked += 12 + fits.size + shapes.size + hist.size
        cases.append((run, fits, generated, hist))
    if next(lines, None) is not None:
        raise ValueError("unexpected additional cases")
    return cases, checked


def held_out_years(record, split, models):
    """Compare common events by onset year, leaving December storms intact."""
    raw = record[split:]
    pairs = np.flatnonzero(np.diff(np.r_[False, raw > 0, False])).reshape(-1, 2)
    complete = pairs[(pairs[:, 0] > 0) & (pairs[:, 1] < len(raw))]
    masses = np.diff(np.r_[0, raw.cumsum()][complete]).ravel()
    keep = (masses >= SUPPORT[0]) & (masses <= SUPPORT[-1])
    onsets = np.datetime64("2019-01-01T00") + complete[keep, 0].astype("timedelta64[h]")
    years = 1970 + onsets.astype("datetime64[Y]").astype(int)
    scores = []
    for alpha, rate, *_ in models:
        value = -alpha*np.log(SUPPORT) - rate*SUPPORT
        scores.append(value[masses[keep]-SUPPORT[0]] - logsumexp(value))
    delta = scores[2] - scores[0]
    np.testing.assert_allclose(delta.mean(), models[2, -1] - models[0, -1], atol=1e-12)
    return [(y, int((years == y).sum()), delta[years == y].mean()) for y in np.unique(years)]


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("--source", type=Path, default=DEFAULT)
    args = parser.parse_args()
    cases, checked = verify(args.executable.resolve(), args.source)
    record, split = read(args.source)
    print(f"{checked} independent values checked")
    print("Precipitation SHA256", hashlib.sha256(record.astype("<i8").tobytes()).hexdigest())
    print("width offset minimum events complete low kept high test slope shape_rms log_rms KS_p taper_p")
    for run, fits, generated, hist in cases:
        print(" ".join(f"{v:.6g}" for v in run))
        for tag, model in zip(("power", "geometric", "tapered"), fits):
            print(f"  {tag:10s}", " ".join(f"{v:11.7f}" for v in model))
    print("Hourly taper minus power, nats per event by UTC onset year")
    for year, n, diff in held_out_years(record, split, cases[0][1]):
        print(year, n, f"{diff:+.7f}")
