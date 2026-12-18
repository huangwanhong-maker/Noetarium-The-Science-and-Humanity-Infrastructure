"""Compare the C++ support rules with full, uncompressed SciPy linear programs."""
import argparse
import hashlib
import io
from pathlib import Path
import struct
import subprocess
import zlib

import numpy as np
import pandas as pd
from scipy.optimize import linprog

URL = "https://zenodo.org/records/17279151/files/cybench-data.zip"
START, END = 1025418059, 1039137373
SHA = "14d1456f874a4b36342660d514181b52492823d70016601c389a7c32c451ff26"
# Local member headers and compressed lengths in the pinned CY-Bench 1.10 archive.
MEMBERS = {
    "meteo": (1025418059, 10133100, 31124380),
    "soil_moisture": (1035551257, 3127372, 13666664),
    "crop_calendar": (1038678735, 487, 1498),
    "ndvi": (1038679328, 213281, 1489619),
    "yield": (1038892706, 15768, 55066),
    "fpar": (1038908572, 227381, 1225425),
}
CHANNELS = {"rain": [0], "weather": [0, 1, 2, 3], "vegetation": [4, 5],
            "all": list(range(6)), "tail": list(range(6)), "robust": list(range(6))}


def load(path, fetch=False):
    if path.exists():
        data = path.read_bytes()
    elif fetch:
        data = subprocess.check_output([
            "curl", "--fail", "--location", "--silent", "--show-error", "--proto", "=https",
            "--max-time", "180", "--range", f"{START}-{END}", "--max-filesize", str(END-START+1), URL])
    else:
        raise FileNotFoundError(f"Provide {path} or run once with --fetch")
    if len(data) != END-START+1 or hashlib.sha256(data).hexdigest() != SHA:
        raise ValueError("unexpected CY-Bench revision or range")
    if not path.exists():
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)

    def read(key):
        offset, size, length = MEMBERS[key]
        p = offset-START
        n, extra = struct.unpack_from("<HH", data, p+26)
        name = data[p+30:p+30+n]
        if data[p:p+4] != b"PK\x03\x04" or name.decode() != f"cybench-data/maize/BF/{key}_maize_BF.csv":
            raise ValueError("wrong archive member")
        a = p+30+n+extra
        raw = zlib.decompress(data[a:a+size], -15)
        if len(raw) != length:
            raise ValueError("wrong archive member size")
        x = pd.read_csv(io.BytesIO(raw))
        if not (x.crop_name == "maize").all():
            raise ValueError("wrong crop")
        return x

    calendar = read("crop_calendar").set_index("adm_id").sort_index()
    places = calendar.index
    if (not places.is_unique or len(places) != 45 or not places.str.startswith("BF-A2-").all()
            or calendar.sos.max() > 180 or calendar.eos.min() < 250):
        raise ValueError("dates or administrative units")
    years = np.arange(2001, 2015)
    panel = pd.MultiIndex.from_product([years, places], names=["year", "adm_id"])
    yields = read("yield").pivot(index="harvest_year", columns="adm_id", values="yield")
    y = yields.loc[years, places].to_numpy()
    np.testing.assert_equal((np.isfinite(y).sum(), np.nanmin(y) > 0), (623, True))

    def season(name, first, lower, upper):
        frame = read(name)
        frame = frame.loc[(frame.date % 10000 // 100).isin([7, 8]) &
                          (frame.date // 10000).between(first, 2014)].copy()
        if frame.duplicated(["date", "adm_id"]).any():
            raise ValueError("duplicate observation")
        frame["year"] = frame.date // 10000
        if name == "meteo":
            frame["hot"] = (frame.tmax > 35).astype(int)
        grouped = frame.groupby(["year", "adm_id"])
        count = grouped.size()
        if len(count) != (2015-first)*45 or not count.between(lower, upper).all():
            raise ValueError("date coverage")
        return grouped

    weather = season("meteo", 2001, 62, 62)
    columns = [weather.prec.sum(), weather.cwb.sum(), weather.hot.sum(),
               season("soil_moisture", 2003, 62, 62).rsm.mean(),
               season("ndvi", 2001, 4, 8).ndvi.mean(), season("fpar", 2001, 6, 6).fpar.mean()]
    x = np.stack([v.reindex(panel).to_numpy().reshape(y.shape) for v in columns], axis=-1)
    # Soil moisture starts in 2003. The first two entries are unused by
    # both the training reference and the later comparisons.
    if not np.isnan(x[:2, :, 3]).all():
        raise ValueError("unexpected soil moisture support")
    x[:2, :, 3] = 0
    if not np.isfinite(x).all():
        raise ValueError("missing index")
    return years, places, y, x


def run(binary, years, places, y, x):
    year, j = np.meshgrid(years, np.arange(len(places)), indexing="ij")
    rows = np.column_stack([year.ravel(), j.ravel(), np.nan_to_num(y, nan=-1).ravel(), x.reshape(-1, 6)])
    buf = io.StringIO()
    np.savetxt(buf, rows, fmt=" ".join(["%d", "%d"]+["%.17g"]*7))
    raw = subprocess.check_output([binary], input=buf.getvalue(), text=True)
    results = {}
    for line in raw.splitlines():
        kind, budget, label, *fields = line.split()
        scenario = int(fields.pop(0)) if kind == "test" else -1
        key = int(budget), label, scenario
        if kind not in ("fit", "test") or key in results:
            raise ValueError("unexpected output")
        results[key] = np.array(fields, dtype=float)
    return results



def arrays(y, x):
    """Independent rolling benchmark and empirical conditional ranks."""
    prior = pd.DataFrame(y).rolling(5, min_periods=3).median().shift(1).to_numpy()
    score = np.clip((.9-y/prior)/.4, 0, 1)
    bounds = np.stack([np.nan_to_num(score, nan=v) for v in (0., 1.)], axis=-1)
    signals = np.empty_like(x)
    for k in range(6):
        for j in range(x.shape[1]):
            v = x[:, j, k]*(-1 if k == 2 else 1)
            sample = np.sort(v[2 if k == 3 else 0:9])
            mid = np.mean([np.searchsorted(sample, v, side=s) for s in ("left", "right")], 0)
            signals[:, j, k] = np.interp(mid/len(sample), [.1, .5], [1., 0.])
    return bounds, signals


def solve(lo, hi, scenarios, mean, tail):
    """One slack per district and year, with explicit tail excesses.

    This full LP uses no supporting planes or calls to C++.
    """
    t, n = lo.shape
    k = scenarios[0].shape[-1]
    block = t*n + 1 + t
    width = k + block*len(scenarios) + 1
    rows, rhs = [], []

    def add(count, bound):
        r = np.zeros((count, width))
        rows.append(r)
        rhs.extend(np.broadcast_to(bound, (count,)))
        return r

    add(1, 1)[0, :k] = 1
    for s, x in enumerate(scenarios):
        first = k+s*block
        last = first+t*n
        # First k variables are weights. Per scenario append absolute
        # mismatch bounds, a quantile variable and yearly excesses.
        add(1, mean)[0, :k] = x.mean((0, 1))
        add(t, 1.8*mean)[:, :k] = x.mean(1)
        for sign, value in [(-1., hi), (.35, lo)]:
            r = add(t*n, sign*value.ravel())
            r[:, :k] = sign*x.reshape(-1, k)
            r[:, first:last] = -np.eye(t*n)
        epigraph = add(1, 0)[0]
        epigraph[first:last] = (1-tail)/(t*n)
        epigraph[last] = tail
        epigraph[last+1:last+1+t] = tail/(.3*t)
        epigraph[-1] = -1
        r = add(t, 0)
        r[:, first:last] = np.kron(np.eye(t), np.ones(n)/n)
        r[:, last] = -1
        r[:, last+1:last+1+t] = -np.eye(t)
    opt = linprog(np.r_[np.zeros(width-1), 1], np.vstack(rows), rhs, method="highs",
                  options={"primal_feasibility_tolerance": 1e-9, "dual_feasibility_tolerance": 1e-9})
    if not opt.success:
        raise ArithmeticError(opt.message)
    return opt.fun


def upper_tail(x):
    # For equally weighted seasons the minimum is attained at a sample value.
    return min(z+np.maximum(x-z, 0).mean()/.3 for z in x)


def evaluate(bounds, promise, mean):
    from itertools import product
    annual = promise.mean(1)
    limit = 1.8*mean
    delivery = promise/np.maximum(1., annual[:, None]/limit)
    low, high = bounds.transpose(2, 0, 1)
    gaps = np.maximum(bounds-delivery[:, :, None], 0).mean(1)
    excess = np.maximum(delivery[:, :, None]-bounds, 0).mean((0, 1))
    missing = np.where(high != low)
    if len(missing[0]) != 2:
        raise ValueError("expected two unknown test outcomes")
    miss, paired = [], []
    for values in product((0, 1), repeat=len(missing[0])):
        need = low.copy()
        need[missing] = values
        miss.append(np.mean(delivery[need >= .5] < .05))
        uniform = delivery.mean(1, keepdims=True)
        paired.append((np.maximum(need-uniform, 0)-np.maximum(need-delivery, 0)).mean(1))
    # Here the two unknowns occur in separate years. Extremize each
    # year's gain before averaging, including both signs of the gain.
    paired = np.stack([np.min(paired, 0), np.max(paired, 0)], 1)
    return np.r_[annual.mean(), delivery.mean(), np.mean(annual > limit+1e-12),
                 bounds.mean((0, 1)), gaps.mean(0), excess[::-1],
                 [upper_tail(col) for col in gaps.T], min(miss), max(miss), paired.mean(0),
                 paired.ravel(), annual, delivery.mean(1)]


def verify(years, places, y, x, results):
    bounds, indicators = arrays(y, x)
    train, test = bounds[3:9], bounds[9:]
    lo, hi = train[:, :, 0], train[:, :, 1]
    n = len(places)
    seen = set()

    def check(key, numbers):
        np.testing.assert_allclose(results[key], numbers, rtol=1e-8, atol=2e-8, equal_nan=False, err_msg=str(key))
        seen.add(key)

    print("Missing or no baseline in design", int(np.sum(lo != hi)), "of", len(lo)*n)
    print("Reported severe needs by year", (test[:, :, 0] >= .5).sum(1))
    for budget in (4, 8, 12, 16):
        mean = budget/100
        for name, value in (("none", 0), ("equal", mean)):
            check((budget, name, 0), evaluate(test, np.full(test.shape[:2], value), mean))
        for label, features in CHANNELS.items():
            tail = .6 if label in ("tail", "robust") else 0
            data = indicators[:, :, features]
            outage = data.copy()
            outage[:, :, np.array(features) >= 4] = 0
            scenarios = [data[3:9]] + ([outage[3:9]] if label == "robust" else [])
            value = solve(lo, hi, scenarios, mean, tail)
            key = budget, label, -1
            upper, lower, steps, *w = results[key]
            if not (len(w) == len(features) and min(w) >= 0 and sum(w) <= 1+1e-10 and
                    lower <= value+1e-9 and value <= upper+1e-9 and 0 < steps <= 150):
                raise ArithmeticError(f"invalid bracket or trigger weights {key}")
            np.testing.assert_allclose([upper, lower], value, rtol=0., atol=2e-8)
            scores = []
            for a in scenarios:
                p = a @ w
                if p.mean() > mean+1e-10 or p.mean(1).max() > 1.8*mean+1e-10:
                    raise ArithmeticError("calibration budget")
                loss = np.maximum(hi-p, .35*(p-lo)).mean(1)
                scores.append((1-tail)*loss.mean()+tail*upper_tail(loss))
            np.testing.assert_allclose(max(scores), upper, rtol=0., atol=1e-10)
            seen.add(key)
            for i, a in enumerate([data, outage]):
                check((budget, label, i), evaluate(test, a[9:] @ w, mean))
        print("Budget", budget, "percent. Promise, payment, cap frequency, shortfall, severe miss, spatial gain")
        for label in ("none", "equal", *CHANNELS):
            v = results[budget, label, 0]
            print(f"{label:10s}", np.round(v[[0, 1, 2, 5, 6, 11, 12, 13, 14]], 5))
        for label in ("all", "tail", "robust"):
            print(label, "weights", results[budget, label, -1][3:].round(5), "no optical shortfall",
                  results[budget, label, 1][5:7].round(5))
    if seen != set(results):
        raise ValueError("unexpected extra outputs")
    print("Equal-spend spatial gain after deleting one evaluation season, budget 8")
    for label in CHANNELS:
        gain = results[8, label, 0][15:25].reshape(5, 2)
        deleted = (gain.sum(0)-gain)/4
        print(label, deleted.min().round(6), deleted.max().round(6))
    print("Verified 24 designs and 56 replays.")


def check_split(binary, inputs, results):
    # Future yield reports can change the evaluation targets, never the
    # selected weights, predictions or spending. Future index readings
    # can change only test results.
    years, places, y, x = inputs
    replaced = y.copy()
    replaced[9:] = .01
    replay = run(binary, years, places, replaced, x)
    shifted = x.copy()
    shifted[9:] *= .75
    other = run(binary, years, places, y, shifted)
    for key, v in results.items():
        if key[2] == -1:
            np.testing.assert_array_equal(v, other[key])
            np.testing.assert_array_equal(v, replay[key])
        else:
            np.testing.assert_array_equal(v[:3], replay[key][:3])
            np.testing.assert_array_equal(v[-10:], replay[key][-10:])
    print("No test-year leakage in these perturbations.")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("binary", type=Path)
    cli.add_argument("path", type=Path)
    cli.add_argument("--fetch", action="store_true")
    args = cli.parse_args()
    inputs = load(args.path, args.fetch)
    results = run(args.binary.resolve(), *inputs)
    verify(*inputs, results)
    check_split(args.binary.resolve(), inputs, results)
