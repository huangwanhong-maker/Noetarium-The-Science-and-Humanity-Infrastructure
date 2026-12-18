"""Independent audit of SWOT LakeSP and Calamus storage. See ../swot.md."""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import subprocess
from time import sleep

import numpy as np
import pandas as pd
from scipy.interpolate import make_interp_spline
from scipy.optimize import isotonic_regression, least_squares

USGS = ("https://www.sciencebase.gov/catalog/file/get/688ce6bdd4be02086276c296"
        "?f=__disk__6e%2F18%2Fe9%2F6e18e96c7fde0eeb76b6bfefbd23c6fdc0a595eb")
RISE = ("https://data.usbr.gov/rise/api/result?itemId={}&dateTime%5Bafter%5D=2022-12-31"
        "&dateTime%5Bbefore%5D=2026-01-02&itemsPerPage=2000")
FILES = {
    "paired_lake_SWOT_gage.csv": (USGS, "bd1536d3a4c4477018f5612e60ee6ff8f7e644388503f619a42a518039d66056"),
    "storage.json": (RISE.format(214), "f8ad638cb949d25ef8d6ea45740bf01cedff1cca3c4463b665c700bcfa0a120d"),
    "level.json": (RISE.format(215), "4b0ce9d06791b4b1b91e20fd6e8d7e1f140daf29fadfad4ff65985dcc35e9ff5"),
}
START = 1735689600  # 2025-01-01 UTC
CALAMUS = "BOR287"
FIELDS = ["site", "time", "pass_id", "wse", "wse_u", "area_total", "area_tot_u", "gauge", "gage_stage_m",
          "quality_f", "xovr_cal_q", "ice_clim_f", "partial_f"]


def download(url):
    # A reset may occur after a partial response. Start a fresh buffer on
    # every retry so an earlier partial file can never enter the digest.
    for attempt in range(4):
        try:
            return subprocess.check_output([
                "curl", "--location", "--fail", "--max-time", "120", "--connect-timeout", "20",
                "--silent", "--show-error", "--proto", "=https", url])
        except subprocess.CalledProcessError:
            if attempt == 3:
                raise
            sleep(2**attempt)


def fetch(cache):
    cache.mkdir(parents=True, exist_ok=True)
    for name, (url, digest) in FILES.items():
        path = cache / name
        raw = path.read_bytes() if path.exists() else download(url)
        if hashlib.sha256(raw).hexdigest() != digest:
            raise ValueError(f"Unexpected source version for {name}. Check for revisions before use.")
        if not path.exists():
            path.write_bytes(raw)


def seconds(values):
    return ((pd.to_datetime(values, utc=True) - pd.Timestamp("1970-01-01", tz="UTC"))
            .dt.total_seconds().astype("int64"))


def panel(cache):
    raw = pd.read_csv(cache / "paired_lake_SWOT_gage.csv", dtype={"gage_id": str, "lake_id": str},
                      skipinitialspace=True, low_memory=False)
    np.testing.assert_equal(len(raw), 84585)
    d = raw[raw.SWOT_data_version == "D"].copy()
    np.testing.assert_equal(len(d), 45207)
    np.testing.assert_array_equal(d.PLD_version.unique(), [202])
    d["site"] = d.gage_agency + d.gage_id
    d["time"], d["gauge"] = seconds(d.SWOT_time), seconds(d.gage_time_UTC)
    d["gap"] = abs(d.time - d.gauge)
    bor = d[d.gage_agency == "BOR"]
    print(f"Daily BOR pairs exceeding one hour: {(bor.gap > 3600).sum()} / {len(bor)}")
    u = d[d.gage_agency == "USGS"]
    one = ((u.groupby("site").lake_id.transform("nunique") == 1) &
           (u.groupby("lake_id").site.transform("nunique") == 1))
    print(f"USGS version D rows {len(u)}, one-to-one station/lake mapping {one.sum()}")
    a = u[one]
    conflicts = a.groupby(["site", "time", "pass_id"]).gage_stage_m.nunique()
    print(f"Conflicting stage groups {(conflicts > 1).sum()}")
    c = bor[bor.site == CALAMUS]
    np.testing.assert_array_equal(c.lake_id.unique(), ["7420369693"])
    matches = pd.concat([a, c], ignore_index=True)
    if matches[FIELDS].isna().any().any():
        raise ValueError("Unexpected missing fields")
    return matches


def outputs(binary, matches):
    text = matches[FIELDS].to_csv(sep=" ", index=False, header=False)
    process = subprocess.run([binary], input=text, stdout=subprocess.PIPE, check=True, text=True)
    out = {}
    sizes = {"comparison": 1, "screen": 1, "score": 1, "height": 3, "curve": 0, "knot": 1,
             "storage": 1, "coverage": 1, "day": 2}
    for line in process.stdout.splitlines():
        v = line.split()
        n = sizes[v[0]] + 1
        k = tuple(v[:n])
        if k in out:
            raise ValueError(f"Duplicate result {k}")
        out[k] = np.array(v[n:], dtype=float)
    return out


def check(x, y, tol=2.e-8):
    np.testing.assert_allclose(x, y, rtol=0, atol=tol)


def series(cache, name, item, units):
    rows = [r["attributes"] for r in json.loads((cache / name).read_text())["data"]]
    a = pd.DataFrame(rows)
    if not ((a.itemId == item) & (a.locationId == 287) & a.result.notna()).all():
        raise ValueError("RISE item or location mismatch")
    t = seconds(a.dateTime)
    if t.duplicated().any():
        raise ValueError("Duplicate timestamp")
    return pd.Series(a.result.to_numpy(float)*units, index=t).sort_index()


def calibration(training, test, tau):
    # Batch regression with an explicit column per track. The last rows
    # are penalty observations excluded from the robust loss.
    def sigma(frame):
        return np.sqrt(frame.wse_u.to_numpy()**2 + .10**2 + (.04*frame.gap.to_numpy()/86400)**2)

    tracks = np.unique(training.pass_id) if tau else []
    d = (training.wse - training.gage_stage_m).to_numpy()
    n = len(training)
    center = np.median(d)

    def design(frame):
        return np.column_stack([np.ones(len(frame)), *(frame.pass_id == t for t in tracks)])

    X = design(training) / sigma(training)[:, None]
    y = (d-center) / sigma(training)
    if tau:
        X = np.vstack([X, np.eye(len(tracks)+1)[1:] / tau])
        y = np.r_[y, np.zeros(len(tracks))]

    def loss(z):
        rho = np.array([z, np.ones_like(z), np.zeros_like(z)])
        robust = (z > 1.5**2) & (np.arange(len(z)) < n)
        u = np.sqrt(z[robust])
        rho[:, robust] = [3*u-2.25, 1.5/u, -.75/u**3]
        return rho

    sol = least_squares(lambda b: X@b-y, np.zeros(X.shape[1]), jac=lambda b: X.copy(), loss=loss,
                        ftol=1.e-13, gtol=1.e-12, xtol=1.e-13)
    if not sol.success:
        raise ValueError("Reference fit failed")
    # Polish the exact solution on the active set identified by SciPy.
    u = X @ sol.x - y
    mask = (abs(u) > 1.5) & (np.arange(len(u)) < n)
    b = np.linalg.solve(X[~mask].T@X[~mask], X[~mask].T@y[~mask] - X[mask].T@(1.5*np.sign(u[mask])))
    clipped = loss((X@b-y)**2)[1]
    check(X.T@(clipped*(X@b-y)), np.zeros(len(b)), 2.e-7)
    covariance = np.linalg.inv(X.T @ (clipped[:, None]*X))
    W = design(test)
    fresh = ~test.pass_id.isin(training.pass_id).to_numpy()
    predicted = test.wse.to_numpy() - (center + W@b)
    sd = np.sqrt(sigma(test)**2 + np.diag(W@covariance@W.T) + tau**2 * fresh)
    errors = predicted - test.gage_stage_m.to_numpy()
    stats = [np.sqrt(np.mean(errors**2)), np.abs(errors).mean(), errors.mean(), (np.abs(errors)<=1.96*sd).sum()]
    return dict(pred=predicted, sd=sd, errors=errors, stats=stats, center=center+b[0], clipped=mask.sum(),
                unseen=fresh.sum(), variance=covariance[0, 0], tuning=tau, design=W, covariance=covariance,
                missing=fresh)


def coverage(take, times, predicted, levels):
    # Direct intersection of ALL cones at each time. Integrate by partitioning
    # at all pairwise cone intersections, even inactive ones.
    days = (times-times[0])/86400
    threshold = 682.
    rate = .15
    grid = days.tolist()
    times_gauge = (levels.index.to_numpy()-times[0])/86400
    obs = np.interp(days, times_gauge, levels.to_numpy())
    daily = np.r_[0, times_gauge[(times_gauge > 0) & (times_gauge < days[-1])], days[-1]]
    heights = np.interp(daily, times_gauge, levels.to_numpy())

    def below(t, x):
        low = np.minimum(x[:-1], x[1:])
        high = np.maximum(x[:-1], x[1:])
        fraction = np.divide(threshold-low, high-low, out=(low<=threshold).astype(float), where=high>low)
        return np.clip(fraction, 0, 1) @ np.diff(t)

    print(f"Calamus interval {days[-1]:.3f} days, maximum gap {np.diff(days).max():.3f} days")
    print(f"Largest absolute RISE interpolation slope {np.max(abs(np.diff(heights)/np.diff(daily))):.5f} m/day")
    print(f"Daily RISE interpolation, mean {np.trapezoid(heights, daily)/days[-1]:.4f} m,"
          f" days <= 682 m {below(daily, heights):.4f}")
    i, j = np.triu_indices(len(days), 1)
    for sign in (-1, 1):
        cut = (days[i]+days[j]+sign*(predicted[i]-predicted[j])/rate)/2
        grid.extend(cut[(cut>days[i]) & (cut<days[j])])
    grid = np.unique(grid)
    for k, radius in enumerate([.25, .5]):
        def envelopes(t):
            margin = rate*np.abs(t[:, None]-days)
            return (predicted-radius-margin).max(1), (predicted+radius+margin).min(1)

        daily_grid = np.arange(0, int(days[-1])+1)
        check([take("day", k, t) for t in daily_grid], np.column_stack(envelopes(daily_grid)))
        required = max(0, ((abs(predicted[i]-predicted[j])-2*radius)/(days[j]-days[i])).max())
        lo, hi = envelopes(grid)
        ref = [required, days[-1], np.diff(days).max(), np.trapezoid(lo, grid)/days[-1],
               np.trapezoid(hi, grid)/days[-1], below(grid, hi), below(grid, lo)]
        check(take("coverage", k), ref)
        misses = np.count_nonzero(abs(obs - predicted) > radius)
        print(f"Stage band +/-{radius} m, {misses} overpass misses, minimum rate {required:.5f} m/day,"
              f" mean {ref[3]:.4f} to {ref[4]:.4f} m, days below {ref[5]:.3f} to {ref[6]:.3f}")


def reservoir(take, training, test, model, cache):
    storage = series(cache, "storage.json", 214, .00123348183754752)  # acre-ft to hm³
    levels = series(cache, "level.json", 215, .3048)
    all_dates = pd.concat([training, test])
    check(levels.loc[all_dates.gauge], all_dates.gage_stage_m, .000501)
    # Compare at the exact paired gauge times. No nearest-date substitution.
    observed = storage.loc[test.gauge].to_numpy(copy=True)
    first = observed[0]
    observed -= first
    grouped = training.groupby("wse").area_total.agg(["mean", "size"])
    h = grouped.index.to_numpy()
    curve = isotonic_regression(grouped["mean"].to_numpy(), weights=grouped["size"].to_numpy())
    area = curve.x
    integral = make_interp_spline(h, area, k=1).antiderivative()
    check(take("curve"), [len(h), len(curve.blocks)-1])
    check([take("knot", j) for j in range(len(h))], np.column_stack([h, area, integral(h)-integral(h[0])]))
    x, a, times = test.wse.to_numpy(), test.area_total.to_numpy(), test.time.to_numpy()
    pred = model["pred"]
    W, covariance = model["design"], model["covariance"]
    future_cov = W@covariance@W.T + np.diag(.1**2 + test.wse_u.to_numpy()**2)
    fresh = model["missing"]
    repeat = test.pass_id.to_numpy()
    future_cov += (fresh[:, None] & fresh & (repeat[:, None] == repeat))*model["tuning"]**2
    estimates, raw_sd, adjusted_sd = [], [], []
    u, v = test.wse_u.to_numpy(), test.area_tot_u.to_numpy()
    for i in range(1, len(x)):
        dh, avg = x[i]-x[0], (a[i]+a[0])/2
        trapezoid = dh*avg
        frustum = dh*(a[i]+a[0]+np.sqrt(a[i]*a[0]))/3
        adjusted = (pred[i]-pred[0])*avg
        err = avg**2*(u[0]**2+u[i]**2)+(v[0]**2+v[i]**2)*dh**2/4
        diff = future_cov[i,i]+future_cov[0,0]-2*future_cov[i,0]
        err_adj = avg**2*diff + (v[0]**2+v[i]**2)*(pred[i]-pred[0])**2/4
        inside = h.min()<=x[i]<=h.max()
        ref = [dh*(a[i]-a[0]) >= 0, trapezoid, frustum, adjusted, np.sqrt(err), np.sqrt(err_adj), inside]
        if not inside or not h.min() <= x[0] <= h.max():
            raise ValueError("Unexpected storage extrapolation")
        volume = integral(x[i]) - integral(x[0])
        span = np.clip(h, min(x[i], x[0]), max(x[i], x[0]))
        endpoints = np.sign(dh)*np.array([area[:-1], area[1:]]) @ np.diff(span)
        check(take("storage", times[i]), [*ref, volume, *sorted(endpoints)])
        estimates.append([trapezoid, frustum, adjusted, volume])
        raw_sd.append(np.sqrt(err))
        adjusted_sd.append(np.sqrt(err_adj))
    e = np.asarray(estimates)-observed[1:, None]
    print("Calamus, 2025 changes in hm³: linear area, frustum, adjusted linear area, prior curve")
    print(f"Starting storage {first:.5f} hm³,"
          f" final change {observed[-1]:.5f} hm³, final estimates", np.array(estimates[-1]))
    print("  RMSE", np.sqrt(np.mean(e**2, 0)), "MAE", np.mean(abs(e), 0))
    print("  Within nominal bands, raw", (abs(e[:,0]) <= 1.96*np.array(raw_sd)).sum(),
          "and adjusted", (abs(e[:,2]) <= 1.96*np.array(adjusted_sd)).sum())
    coverage(take, times, pred, levels)

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", type=Path, required=True)
    parser.add_argument("--cache", type=Path, required=True)
    args = parser.parse_args()
    fetch(args.cache)
    matches = panel(args.cache)
    out = outputs(args.binary.resolve(), matches)
    size = len(out)

    def take(*key):
        return out.pop(tuple(map(str, key)))

    decisions, results = Counter(), []
    absolute, versions, fit_versions = [], Counter(), Counter()
    for name, frame in matches.groupby("site"):
        flags = np.select([
            frame.duplicated(["time", "pass_id"], keep=False),
            (frame.wse_u <= 0) | (frame.area_total <= 0) | (frame.area_tot_u < 0),
            frame.gap > (43200 if name == CALAMUS else 3600),
            frame.quality_f != 0, frame.xovr_cal_q != 0, frame.ice_clim_f != 0, frame.partial_f != 0
        ], np.arange(1,8), default=0)
        np.testing.assert_array_equal(take("screen", name), flags)
        if name != CALAMUS:
            decisions.update(flags.tolist())
        ok = frame.loc[flags==0].sort_values(["time", "pass_id"])
        train = ok[(ok.time<START)&(ok.gauge<START)]
        test = ok[(ok.time>=START)&(ok.gauge>=START)]
        if len(train)<8 or len(test)<3:
            continue
        a, b = calibration(train, test, 0.), calibration(train, test, .05)
        check(take("score", name), [len(train), len(test), b["unseen"], b["clipped"], *a["stats"],
                                    *b["stats"], a["center"], b["center"], b["variance"]])
        check([take("height", name, t, r) for t, r in zip(test.time, test.pass_id)],
              np.column_stack([b["pred"], b["sd"]]))
        if name == CALAMUS:
            print(f"Calamus retained {len(train)} training + {len(test)} later out of {len(frame)}")
            reservoir(take, train, test, b, args.cache)
        else:
            results.append((a,b))
            absolute.extend((test.wse-test.gage_wse_EGM2008).dropna())
            versions.update(test.crid)
            fit_versions.update(train.crid)
    print("USGS screen codes and counts", sorted(decisions.items()))
    check([sum(fit_versions.values()), sum(versions.values()), len(absolute)], [1916, 1069, 583])
    print("USGS processing codes training and later", fit_versions, versions)
    print(f"Absolute WSE subset n={len(absolute)}, median difference {np.median(absolute):.4f} m, "
          f"68th percentile of absolute difference {np.quantile(np.abs(absolute), .68):.4f} m")
    for idx in (0,1):
        models = [pair[idx] for pair in results]
        e = np.concatenate([m["errors"] for m in models])
        print(f"Model {idx} test pairs {len(e)}, lakes {len(models)}, "
              f"RMSE {np.sqrt(np.mean(e**2)):.6f}, MAE {np.mean(abs(e)):.6f}, bias {np.mean(e):.6f}, "
              f"covered {sum(m['stats'][-1] for m in models)}, unseen {sum(m['unseen'] for m in models)}, "
              f"median lake RMSE {np.median([m['stats'][0] for m in models]):.6f}")
    rmse = np.array([[a["stats"][0], b["stats"][0]] for a, b in results])
    improvement = (rmse[:,0] > rmse[:,1]).sum()
    for key, weights in enumerate([np.array([len(a["errors"]) for a,_ in results]), np.ones(len(results))]):
        def metric(keep):
            return np.sqrt(np.average(rmse[keep]**2, weights=weights[keep], axis=0))
        a, b = metric(slice(None))
        drop = np.array([np.diff(metric(np.arange(len(results)) != j))[0] for j in range(len(results))])
        se = np.sqrt((len(drop)-1)*np.var(drop))
        check(take("comparison", key), [a, b, b-a, se, improvement])
        print(f"Weight {key}: baseline {a:.7f}, candidate {b:.7f}, difference {b-a:.7f}, lake SE {se:.7f}")
    print("Lakes with lower pass-model RMSE", improvement)
    if out:
        raise ValueError(f"Unexpected output {list(out)[:5]}")
    print(f"Independent checks passed for {size} output rows")


if __name__ == "__main__":
    main()
