"""Verify ecology::flux against independent Python calculations on HF004 v36.

Munger and Wofsy (2024), Harvard Forest Data Archive and Environmental
Data Initiative, https://doi.org/10.6073/pasta/56c6fe02a07e8a8aaff44a43a9d9a6a5
"""

import argparse
import hashlib
import io
from pathlib import Path
import subprocess
import tempfile

import numpy as np
import pandas as pd
from scipy.optimize import nnls, linprog
from scipy.sparse import diags, vstack
from scipy.spatial import cKDTree

URL = "https://harvardforest.fas.harvard.edu/data/p00/hf004/hf004-02-filled.csv"
DIGEST = "bdbe8c3580b3ae8008d767d0890d4883fa31446f863b7821b1333fca1a2c57df"
MASS = 12.011*3600/1.e6
KNOTS = 24


def verify(path):
    digest = hashlib.sha256(path.read_bytes()).hexdigest()
    if digest != DIGEST:
        raise ValueError(f"Unexpected HF004 file version, SHA-256 {digest}")


def load(args):
    path = args.cache / "hf004-02.csv"
    if args.fetch and not path.exists():
        args.cache.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(dir=args.cache) as scratch:
            raw = Path(scratch)/"tower"
            subprocess.run(["curl", "--fail", "--location", "--silent", "--show-error",
                            "--max-time", "180", "--retry", "2", "-o", str(raw), URL], check=True)
            verify(raw)
            raw.replace(path)
    verify(path)
    df = pd.read_csv(path, usecols=[0, 7, 10, 11, 14, 15, 16, 17, 28, 29], float_precision="round_trip")
    df.columns = ["date", "obs", "cm", "archive", "modeled", "adjusted", "raw_t", "t", "raw_q", "q"]
    df.index = pd.DatetimeIndex(df.date)
    if not df.index.equals(pd.date_range("1991-10-28", "2023-12-31 23:00", freq="h")):
        raise ValueError("Expected complete hourly labels in local standard time")
    df = df.loc["1992":].copy()
    direct = (df.modeled == 0) & (df.adjusted == 0) & df.obs.notna()
    df["direct"] = direct.astype(int)
    df["obs"] = df.obs.where(df.modeled == 0)
    print("Hours / direct NEE / missing observed temperature, PPFD / negative filled PPFD",
          len(df), direct.sum(), df.raw_t.isna().sum(), df.raw_q.isna().sum(), (df.q < 0).sum())
    df["q"] = df.q.clip(lower=0.)
    if df[["t", "q"]].isna().any().any() or df.loc[direct, "cm"].isna().any():
        raise ValueError("Incomplete drivers or missing friction velocity")
    source = io.StringIO()
    np.savetxt(source, df[["obs", "t", "q", "cm", "direct"]].fillna(-9999).to_numpy(), fmt="%.10g")
    run = subprocess.run([args.binary.resolve()], input=source.getvalue(), text=True,
                         stdout=subprocess.PIPE, check=True)
    return df, iter(run.stdout.splitlines())


def check(lines, name, expected):
    tag, _, payload = next(lines).partition(" ")
    if name != tag:
        raise ValueError(f"Expected {name}, got {tag}")
    np.testing.assert_allclose(np.fromstring(payload, sep=" "), expected,
                               atol=2.e-7, rtol=1.e-9, equal_nan=False)


def basis(index):
    # Dense linear interpolation by distance to each knot on a circle.
    time = ((index.dayofyear-1)+index.hour/24)/(365+index.is_leap_year.astype(int))
    d = np.abs(time.to_numpy()[:, None]*KNOTS-np.arange(KNOTS))
    return np.maximum(0., 1.-np.minimum(d, KNOTS-d))


def profile(lines, name, x, target, grid, shape):
    # Direct augmented least squares. Avoid the compressed normal system
    # and sparse interpolation used in the C++ fitting routine.
    eye = np.eye(KNOTS)
    diff = np.sqrt(10.)*(eye-np.roll(eye, 1, axis=1))
    augmented = np.r_[target, np.zeros(KNOTS)]
    history = []
    for parameter in grid:
        design = np.vstack([x*shape(parameter)[:, None], diff])
        coef, residual = nnls(design, augmented)
        history.append((residual**2, parameter, coef, design[:-KNOTS] @ coef))
    _, best, amplitude, predicted = min(history, key=lambda h: h[0])
    losses = [h[0] for h in history]
    check(lines, name, np.r_[len(target), best, ((predicted-target)**2).sum(), amplitude, x.sum(axis=0), losses])
    print(f"  {name}  n={len(target)} shape={best} SSE={((predicted-target)**2).sum():.2f}")
    return best, amplitude


def train(lines, data):
    use = data.loc[:"2011"].dropna(subset=["net"])
    dark = use[use.q <= 10.]
    day = use[use.q > 10.]

    def multiplier(t, e):
        return np.exp(e*(1/56.02-1/(t+46.02)))

    activation, r = profile(lines, "resp", basis(dark.index), dark.net.to_numpy(),
                            np.arange(50, 451, 25), lambda e: multiplier(dark.t.to_numpy(), e))

    def respiration(data):
        return (basis(data.index) @ r)*multiplier(data.t.to_numpy(), activation)

    photons = day.q.to_numpy()-10.
    half, p = profile(lines, "uptake", basis(day.index), respiration(day)-day.net.to_numpy(),
                      np.arange(100, 901, 50), lambda h: photons/(photons+h))
    later = data.loc["2012":].copy()
    q = np.maximum(0., later.q.to_numpy()-10.)
    later["resp"] = respiration(later)
    later["gpp"] = (basis(later.index) @ p)*q/(q+half)
    later["model"] = later.resp-later.gpp
    return later


def donors(frame, mask, target):
    """Find maximum-window analogs via an independent range query."""
    net, model, t, q = [frame[key].to_numpy() for key in ("net", "model", "t", "q")]
    y = np.where(mask, net, model)
    direct = y.copy()
    matched = np.zeros(len(frame), dtype=bool)
    errors = np.zeros(len(frame))
    sources = np.flatnonzero(mask)
    where = np.flatnonzero(target)
    features = np.column_stack((np.arange(len(frame))/(24*28), t/2.5, q/50., 2.*(q > 10.)))
    tree = cKDTree(features[sources])
    candidates = tree.query_ball_point(features[where], r=1.+1.e-12, p=np.inf)
    for i, nearby in zip(where, candidates):
        if len(nearby) < 8:
            continue
        ids = sources[nearby]
        ids = ids[(np.abs(t[ids]-t[i]) <= 2.5) & (np.abs(q[ids]-q[i]) <= 50.)]
        for radius in (7, 14, 28):
            pick = ids[np.abs(ids-i) <= 24*radius]
            if len(pick) < 8:
                continue
            dates = pick//24
            m = len(np.unique(dates))
            if m < 3:
                continue
            residual = net[pick]-model[pick]
            mean = residual.mean()
            y[i] += mean
            direct[i] = net[pick].mean()
            if np.isfinite(net[i]):
                day_sums = np.bincount(dates, weights=residual-mean)
                errors[i] = np.linalg.norm(day_sums)*np.sqrt(m/(m-1))/len(pick)
            matched[i] = True
            break
    return direct, y, matched, errors


def annual(lines, frame, year):
    kept = frame.net.notna().to_numpy()
    direct, result, matched, _ = donors(frame, kept, ~kept)
    runs = np.diff(np.r_[-1, np.flatnonzero(kept), len(kept)])-1
    count = [year, kept.sum(), matched.sum(), (~(matched | kept)).sum(), runs.max()]
    sums = np.array([result[kept].sum(), result[~kept].sum(), result.sum(), direct.sum(),
                     frame.resp.sum(), frame.gpp.sum(), (result-frame.model).sum(), (~kept).sum()])*MASS
    check(lines, "year", [*count, *sums])
    if year == 2023:
        scenario = frame.assign(net=frame.permissive)
        revised = scenario.net.notna().to_numpy()
        _, estimate, _, _ = donors(scenario, revised, ~revised)
        gaps = np.diff(np.r_[-1, np.flatnonzero(revised), len(revised)])-1
        permissive = [revised.sum(), gaps.max(), estimate.sum()*MASS]
        check(lines, "relax", permissive)
        print("  2023 relaxed filter, count / longest gap / NEE", np.round(permissive, 3))
        y, model, q, t = [frame[key].to_numpy() for key in ("net", "model", "q", "t")]
        adjacent = kept[:-24] & kept[24:] & (np.abs(t[24:]-t[:-24]) <= 2.5)
        adjacent &= (np.abs(q[24:]-q[:-24]) <= 50.) & ((q[24:] <= 10.) == (q[:-24] <= 10.))
        for dark in (True, False):
            starts = []
            for i in np.flatnonzero(adjacent & ((q[:-24] <= 10.) == dark)):
                if i-24 not in starts:
                    starts.append(i)
            a = np.array(starts)
            change = y[a+24]-y[a]
            delta = change-(model[a+24]-model[a])
            pair = [len(a), change.mean(), change.std(ddof=1)/np.sqrt(2), delta.std(ddof=1)/np.sqrt(2)]
            check(lines, "pairs", pair)
            print("  2023 pairs", "dark" if dark else "lit", np.round(pair, 4))
        # Independent sparse program for the largest feasible common
        # decrement in R and G at the same modeled NEE.
        n = len(frame)
        diff = diags([-1., 1.], [0, 1], shape=(n-1, n))
        bound = np.column_stack([np.zeros(n), np.minimum(.25*frame.resp, frame.gpp)])
        result_lp = linprog(-np.ones(n), A_ub=vstack([diff, -diff]),
                            b_ub=np.full(2*(n-1), .25), bounds=bound, method="highs")
        if not result_lp.success:
            raise RuntimeError(result_lp.message)
        r, g = frame.resp.sum(), frame.gpp.sum()
        limits = MASS*np.array([r+result_lp.fun, r, g+result_lp.fun, g, r-g])
        check(lines, "bounds", limits)
        print("  2023 respiration / uptake ranges, fixed model NEE", np.round(limits, 3))
    return np.r_[count, sums, frame.archive.sum()*MASS]


def blocks(lines, frame, year, long_gap):
    index = frame.index
    if long_gap:
        hidden = (index >= f"{year}-04-15") & (index < f"{year}-08-13")
    else:
        hidden = (index.day >= 11) & (index.day <= 17)
    observed = frame.net.notna().to_numpy()
    direct, result, matched, errors = donors(frame, observed & ~hidden, observed & hidden)
    for month in range(1, 2 if long_gap else 13):
        keep = observed & hidden
        if not long_gap:
            keep &= index.month == month
        if keep.sum() < (240 if long_gap else 24):
            continue
        truth = frame.net.to_numpy()[keep]
        pred = np.stack([frame.model.to_numpy(), direct, result])[:, keep]
        scores = np.column_stack((np.full(3, truth.sum()), pred.sum(axis=1),
                                  ((pred-truth)**2).sum(axis=1)))
        check(lines, "block", np.r_[year, month, len(truth), matched[keep].sum(),
                                     errors[keep].sum(), scores.ravel()])
        yield len(truth), scores, matched[keep].sum(), year

def evaluate(lines, calibration, test):
    sizes = np.array([s[0] for s in test])
    print(f"  {len(calibration)} calibration and {len(test)} test blocks, {sizes.sum()} test slots, "
          f"{sum(s[2] for s in test)} matches")
    for k, name in enumerate(("model", "direct", "corrected")):
        residuals = np.array([(sample[1][k, 1]-sample[1][k, 0])/sample[0]
                              for sample in calibration])
        rank = int(np.ceil((len(residuals)+1)*.90))
        radius = np.sort(np.r_[np.abs(residuals), np.inf])[rank-1]
        obs, pred, ss = np.stack([b[1][k] for b in test]).T
        covered = int((np.abs(pred-obs) <= sizes*radius).sum())
        bias = (pred-obs).sum()/sizes.sum()
        rmse = np.sqrt(ss.sum()/sizes.sum())
        if not np.isfinite(radius):
            radius = covered = -1
        check(lines, "test", [k, len(residuals), rank, radius, len(sizes),
                              covered, sizes.sum(), bias, rmse])
        print(f"    {name:9s} bias={bias:8.4f} RMSE={rmse:8.4f} radius={radius:7.4f} covered={covered}")


def run(data, lines, threshold):
    print(f"u* >= {threshold} m/s")
    check(lines, "threshold", [threshold])
    data["permissive"] = data.obs.where(data.cm/100. >= threshold)
    data["net"] = data.permissive.where(data.direct == 1)
    later = train(lines, data)
    for long_gap in (False, True):
        check(lines, "long", [long_gap])
        estimates, calibration, test = [], [], []
        for year in range(2012, 2024):
            frame = later.loc[str(year)]
            if not long_gap:
                estimates.append(annual(lines, frame, year))
            (calibration if year < 2018 else test).extend(blocks(lines, frame, year, long_gap))
        if not long_gap:
            a = np.stack(estimates)
            print("  Later years 2018-23 mean NEE / alternative / archived", np.round(a[6:, [7, 8, -1]].mean(axis=0), 3))
            print("  2023", np.round(a[-1], 3))
        print("  Long outages" if long_gap else "  Weekly outages")
        evaluate(lines, calibration, test)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cache", type=Path, required=True)
    parser.add_argument("--binary", type=Path, required=True)
    parser.add_argument("--fetch", action="store_true")
    args = parser.parse_args()
    data, lines = load(args)
    for minimum in (.2, .35, .5):
        run(data, lines, minimum)
    if next(lines, None) is not None:
        raise RuntimeError("Unexpected C++ output")
    print("All checks passed.")


if __name__ == "__main__":
    main()
