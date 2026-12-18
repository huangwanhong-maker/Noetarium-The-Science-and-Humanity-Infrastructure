"""Satellite stress and underwater temperature. See ../palau.md."""
import argparse
from hashlib import sha256
import io
from pathlib import Path
import subprocess

import numpy as np
import pandas as pd
from scipy.optimize import Bounds, LinearConstraint, milp

URL = "https://media.githubusercontent.com/media/marillalippert/Lippert-et-al_2026_PLOS-One/144c7e18ae1cd34e136ec7265e8b89921ab88956/Data/"
HASH = {
    "Regional_CRW_SST_Full.csv": "b4349fb0b41d08ffe1465434c10922688edae8aa361a60923fd20e06bfb031dc",
    "Regional_CRW_DHW_Full.csv": "2c624b37a84e06fc2c06bd6483d295cc8ec59de995396e4a1d4e89bb4b87fd4b",
    "Merged_Average_Temperatures.csv": "e1e87a9ef26bf5426afa541331b19168f1aaa9305f29261423f737584d45b23e"}
DATES = pd.date_range("2017-01-01", "2021-04-01")
SPLIT = DATES.get_loc("2020-01-01")
GROUPS = ["All", "Southern", "Western", "Fixed"]


def load(path, fetch=False):
    def frame(name):
        file = path/name
        if file.is_file():
            raw = file.read_bytes()
        elif fetch:
            raw = subprocess.check_output(["curl", "-fsSL", "--proto", "=https", "--max-time", "60",
                                           "--max-filesize", "3000000", "--retry", "2", URL+name])
        else:
            raise FileNotFoundError(f"Supply {file} or use --fetch")
        if sha256(raw).hexdigest() != HASH[name]:
            raise ValueError("File mismatch "+name)
        if not file.exists():
            path.mkdir(parents=True, exist_ok=True)
            file.write_bytes(raw)
        return pd.read_csv(io.BytesIO(raw))

    def grid(name):
        f = frame(name)
        f["date"] = pd.to_datetime(f.layer, format="X%Y.%m.%d.12.00.00")
        a = f.pivot(index="date", columns=["site", "x", "y"], values="value").sort_index(axis=1)
        pd.testing.assert_index_equal(a.index, DATES, check_names=False)
        np.testing.assert_equal(a.shape, (1552, 22))
        x = a.to_numpy()*100
        np.testing.assert_allclose(x, np.rint(x), atol=1e-10, rtol=0.)
        return a.columns, np.rint(x).astype(int)

    cols, sst = grid("Regional_CRW_SST_Full.csv")
    labels, dhw = grid("Regional_CRW_DHW_Full.csv")
    pd.testing.assert_index_equal(cols, labels)
    f = frame("Merged_Average_Temperatures.csv")
    f["Date"] = pd.to_datetime(f.Date)
    groups = []
    for group in [*GROUPS[:3], "Northern"]:
        g = f[f.Region == group].pivot(index="Date", columns="Origin", values="Mean_Temp")
        dates = DATES.get_indexer(g.index)
        if dates.min() < 0 or g.isna().any().any():
            raise ValueError(group)
        subset = cols.get_level_values(0) == group
        if group == "All":
            # Regional coverage changes in 2020. Reconstruct the daily footprint.
            matched = f[(f.Region != "All") & (f.Origin == "SSST")].pivot(
                index="Date", columns="Region", values="Mean_Temp")
            mask = matched.loc[g.index, cols.get_level_values(0)].notna().to_numpy()
            s = (sst[dates]*mask).sum(1)/mask.sum(1)
        else:
            s = sst[dates][:, subset].mean(1)
        np.testing.assert_allclose(s/100, g.SSST, atol=1e-10, rtol=0.)
        if group != "Northern":
            groups.append(np.column_stack((dates, g.SSST, g.In_Situ)))
        elif dates.max() >= SPLIT:
            raise ValueError("unexpected northern coverage")
    # Fixed geography with pixel-count weights applied to both region means.
    south, west = groups[1:]
    days, i, j = np.intersect1d(south[:, 0], west[:, 0], return_indices=True)
    groups.append(np.column_stack((days, (9*south[i, 1:]+4*west[j, 1:])/13)))
    return sst, dhw, groups


def run(binary, inputs):
    sst, dhw, groups = inputs
    buf = io.StringIO()
    for x, y in zip(sst.T, dhw.T):
        np.savetxt(buf, np.column_stack((x, y)), fmt="%d")
    for records in groups:
        print(len(records), file=buf)
        np.savetxt(buf, records, fmt="%d %.17g %.17g")
    result = {}
    for line in subprocess.check_output([binary.resolve()], input=buf.getvalue(), text=True).splitlines():
        kind, *cells = line.split()
        n = 1 if kind == "pixel" else 2
        key = (kind, *map(int, cells[:n]))
        if key in result:
            raise ValueError("repeated row")
        result[key] = np.array(cells[n:], dtype=float)
    return result


def gap_reference(x, y, base, stride):
    """Mixed integer program on the seven missing temperatures only."""
    days = np.arange(SPLIT+247, SPLIT+254)
    endpoints = np.arange(days[0], days[-1]+84)
    endpoints = endpoints[(endpoints-SPLIT+1) % stride == 0]
    known = np.where(x >= base+100, x-base, 0)
    known[days] = 0
    need = np.array([y[t]*7-known[t-83:t+1].sum() for t in endpoints])
    active = (days >= endpoints[:, None]-83) & (days <= endpoints[:, None])
    zero = np.zeros_like(active)
    # Temperatures, accumulated increments and hot/cold bits, all integral.
    constraints = [LinearConstraint(np.hstack([zero, active, zero]), need-3, need+3)]
    eye = np.eye(7)
    # C = 0 or C in [100,3300-base]. T-base = C when the flag is set.
    for a, b, c, low, high in [
        (0, 1, -100, 0, np.inf), (0, 1, -(3300-base), -np.inf, 0),
        (1, 0, -(3300-base-99), -np.inf, base+99),
        (1, -1, 1000, -np.inf, base+1000), (1, -1, -1000, base-1000, np.inf)]:
        constraints.append(LinearConstraint(np.hstack([a*eye, b*eye, c*eye]), low, high))
    limits = Bounds(np.repeat([2700, 0, 0], 7), np.repeat([3300, 600, 1], 7))
    values = []
    for i in range(7):
        for sign in (1, -1):
            result = milp(sign*np.eye(21)[i], integrality=1, bounds=limits,
                          constraints=constraints, options={"mip_rel_gap": 0.})
            if not result.success:
                raise ArithmeticError(result.message)
            values.append(int(round(sign*result.fun)))
    return np.array(values)


def heat(sensor, baseline):
    z = sensor-baseline
    return np.convolve(np.where(z >= 1, z, 0), np.ones(84), "valid")/7


def crossing(sensor, baseline, level):
    low, high = -10., 10.
    for _ in range(55):
        mid = (low+high)/2
        if heat(sensor+mid, baseline).max() >= level:
            high = mid
        else:
            low = mid
    return high


def covariance(dates, score, lag):
    # Explicit calendar-time kernel. Never bridge a deployment gap.
    k = np.maximum(1-np.abs(dates[:, None]-dates[None, :])/(1+lag), 0)
    return score.T @ k @ score


def reference(samples):
    train = samples[samples[:, 0] < SPLIT]
    t, x, y = train.T
    u, z, w = samples[samples[:, 0] >= SPLIT].T
    np.testing.assert_equal(np.diff(u), np.ones(len(u)-1))
    a = np.column_stack((np.ones(len(x)), x-x.mean()))
    p = np.linalg.lstsq(a, y, rcond=None)[0]
    influence = np.linalg.pinv(a).T * (y-a@p)[:, None]
    shift = p[0]-x.mean()
    line = p[0]+p[1]*(z-x.mean())
    residuals = np.array([z-w, z+shift-w, line-w])
    rms = np.sqrt(np.mean(residuals**2, axis=1))
    losses = residuals[2]**2-residuals[1]**2
    for lag in (0, 7, 28):
        c = covariance(t, influence, lag)*len(t)/(len(t)-2)
        v = covariance(u, losses-losses.mean(), lag)/len(u)/(len(u)-1)
        yield "calibration", lag, np.r_[x.mean(), shift, p[1], c[0], c[1, 1], rms, losses.mean(), np.sqrt(v)]
    ref = 29.2309
    bias = 1.96*np.sqrt(c[0, 0])
    for j, series in enumerate([z, line, w, w, w]):
        base = ref+[0., shift, shift, shift-bias, shift+bias][j]
        shifts = [crossing(series, base, level) for level in [4., 8.]]
        yield "doses", j, np.r_[base, shifts, heat(series, base)]


def verify(inputs, result):
    sst, dhw, groups = inputs
    grid = np.arange(2800, 3101)
    for i, (x, y) in enumerate(zip(sst.T, dhw.T)):
        # Enumerate every candidate on the centidegree lattice.
        z = x[:SPLIT, None]-grid
        z[z < 100] = 0
        prefix = np.vstack((np.zeros_like(grid), z.cumsum(0)))
        expected = np.rint((prefix[84:]-prefix[:-84])/7)
        base, = grid[np.all(expected == y[83:SPLIT, None], axis=0)]
        np.testing.assert_equal(result["pixel", i], np.r_[base, y[SPLIT:]])
        for stride in (1, 7):
            values = gap_reference(x, y, base, stride)
            np.testing.assert_equal(result["missing", i, stride], values)
            lo, hi = values.reshape(7, 2).T
            true = x[SPLIT+247:SPLIT+254]
            if not ((lo <= true) & (true <= hi)).all():
                raise ArithmeticError("hidden value outside reconstructed range")
    bases = np.array([result["pixel", i][0] for i in range(22)])
    print("References", np.unique(bases, return_counts=True))
    print("Reproduced", (SPLIT-83)*len(bases), "training and", (len(sst)-SPLIT)*len(bases), "later pixel-days.")
    for stride in (1, 7):
        lo, hi = np.concatenate([result["missing", i, stride] for i in range(22)]).reshape(22, 7, 2).transpose(2, 0, 1)
        true = sst[SPLIT+247:SPLIT+254].T
        hot = true >= bases[:, None]+100
        width = (hi-lo)/100
        print("Cadence", stride, "hot hidden", hot.sum(), "certain hot", (lo >= bases[:, None]+100).sum(),
              "certain cool", (hi < bases[:, None]+100).sum(), "median widths hot, cool and all",
              *[np.median(v) for v in (width[hot], width[~hot], width)])
    for j, records in enumerate(groups):
        print(GROUPS[j], "training, later", (records[:, 0] < SPLIT).sum(), (records[:, 0] >= SPLIT).sum())
        for tag, i, expected in reference(records):
            values = result[tag, j, i]
            np.testing.assert_allclose(values, expected, atol=1e-9, rtol=1e-9, equal_nan=False)
            if tag == "calibration":
                if i == 28:
                    print("Model and skill", values.round(6))
            else:
                v = values[3:]
                print("Heat scenario, peak, counts >=4 and >=8, shifts", i, v.max().round(5),
                      (v >= 4).sum(), (v >= 8).sum(), values[1:3].round(5))
    np.testing.assert_equal(len(result), 98)
    print("Verified", sum(map(len, result.values())), "scalars including 616 integer optimization endpoints.")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("binary", type=Path)
    cli.add_argument("path", type=Path)
    cli.add_argument("--fetch", action="store_true", help="Fetch the three missing archive members")
    args = cli.parse_args()
    inputs = load(args.path, args.fetch)
    verify(inputs, run(args.binary, inputs))
