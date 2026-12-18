"""Charleston harmonic prediction and high waters. All files are opt-in."""
import argparse
import csv
from datetime import datetime, timedelta
from hashlib import sha256
import io
import json
from pathlib import Path
import subprocess

import numpy as np
from scipy.optimize import least_squares
from scipy.signal import find_peaks

API = "https://api.tidesandcurrents.noaa.gov/api/prod/datagetter"
HARMONICS = "https://api.tidesandcurrents.noaa.gov/mdapi/prod/webapi/stations/8665530/harcon.json?units=metric"
SHA = {
    "fine01.csv": "2529108bd91a4a2ad07c3374a820cda0fc83eb66a2b1a9a74b988de1200ec0cb",
    "fine02.csv": "9922802cb31f5b7d0b21183752ac0fadafb707fbd3206af9bd0949dc6412e3a5",
    "fine03.csv": "49a0f442722140c3d49576469369a5fd1836b4e509c27295a73027ce7f471bf6",
    "fine04.csv": "c1025bfcd366c9546c19a21159e0fd0585ab6d6ca159892d0ee2d9cde28a9573",
    "fine05.csv": "326b0dbcb3404f85598d054c8cdbf674425239553cfd2e12084de21077759d11",
    "fine06.csv": "9c021876b3a30d10a3f0b24ba7007444e5f65e24bc09f3b2347e5a65a11f674c",
    "fine07.csv": "c712cd3bd6cf75275031d4e9c0b374163d37cdd0e888b39ab2a0c71cfd083f43",
    "fine08.csv": "3c65627f43885f1f76ab823fbf81747a257fda2309ce5b78fc088f0be5df8e80",
    "fine09.csv": "19b022a04f7656904b882cbea806c459cf877e61c9cb1089669a632ea7f64570",
    "fine10.csv": "ff10f8f0a32be5996896bf8c41a950925f8dd7d21bee92be233b62c8f32ea54b",
    "fine11.csv": "b6449a4bfbcf956255b38c6e5ba034a89151e2c580fd730ac16f437738be7209",
    "fine12.csv": "944d2842033cb4a8794d38ef7caa729af79b039fd3ffcdca068befa5361c36ce",
    "2022.csv": "5ef1918725251c79255afc61d3f903043bf78f491e47ae4e08d8c3d2d1bb70a0",
    "2023.csv": "bcd87af5685e745515cd5bc328dd0256c4ca5c69f90f912f4bbf665cd4ed86fa",
    "2024.csv": "279ce0f510a356014aa9376f1b7b60e4eab91816495f677fc0bfd4a4214ffea9",
    "tide22.csv": "aaa052be1392960dc9a8ac014422b11362246d14200e02a5a086522df8bd58b2",
    "tide23.csv": "45cc269f0172b1506d421d7c957099765e8cab42116ebaa50265784cde2d1cc2",
    "tide24.csv": "c77035830806e270c34ef54110b2169ea348f1436581c327c576e037b85a6a18",
    "harmonics.json": "f82116a16c3ac5dde7ab563c00281c610f82c8122ef7af040e5037c550b3634b",
}
LINES = "M2 S2 N2 K2 K1 O1 P1 Q1 M4 M6 MK3 S4 MN4 NU2 MU2 2N2 SA SSA L2".split()


def checked(cache, name, url, fetch):
    p = cache/name
    if p.exists():
        raw = p.read_bytes()
    elif fetch:
        raw = subprocess.check_output(["curl", "-fsSL", "--proto", "=https", "--retry", "2", "--max-time", "90",
                                       "--max-filesize", "600000", url])
    else:
        raise FileNotFoundError(f"{p} missing, pass --fetch to retrieve the public files")
    if sha256(raw).hexdigest() != SHA[name]:
        raise ValueError(f"Unexpected NOAA version of {name}")
    if not p.exists():
        cache.mkdir(exist_ok=True, parents=True)
        p.write_bytes(raw)
    return raw.decode("utf-8")


def read(cache, fetch=False):
    doc = json.loads(checked(cache, "harmonics.json", HARMONICS, fetch))
    rates = {q["name"]: q["speed"] for q in doc["HarmonicConstituents"]}
    years = []
    origin = datetime(2022, 1, 1)
    for y in (2022, 2023, 2024):
        start = datetime(y, 1, 1)
        n = (datetime(y+1, 1, 1)-start).days*24
        clock = [start+timedelta(hours=i) for i in range(n)]
        panel = np.zeros((n, 6))
        panel[:, 0] = y-2022
        panel[:, 1] = [t.month for t in clock]
        panel[:, 2] = np.arange(n)+(start-origin).days*24
        for name, product in [(f"{y}.csv", "hourly_height"), (f"tide{y%100}.csv", "predictions")]:
            url = (f"{API}?product={product}&application=Noetarium&begin_date={y}0101&end_date={y}1231"
                   "&datum=MHHW&station=8665530&time_zone=gmt&units=metric&format=csv")
            if product == "predictions":
                url += "&interval=h"
            table = csv.reader(io.StringIO(checked(cache, name, url, fetch)))
            columns = [v.strip() for v in next(table)]
            headings = ["Water Level", "Sigma", "I", "L"] if product == "hourly_height" else ["Prediction"]
            if columns != ["Date Time", *headings]:
                raise ValueError("NOAA response columns changed")
            for i, (t, row) in enumerate(zip(clock, table, strict=True)):
                if row[0] != t.strftime("%Y-%m-%d %H:%M"):
                    raise ValueError("Non-hourly record or mismatched timestamps")
                if product == "hourly_height":
                    panel[i, 3:5] = float(row[1]), int(row[3:] == ["0", "0"])
                else:
                    panel[i, 5] = float(row[1])
        mm = 1000*panel[:, [3, 5]]
        np.testing.assert_allclose(mm, np.rint(mm), atol=1e-10, rtol=0)
        years.append(panel)
    return np.array([rates[name] for name in LINES]), years


def six_minutes(cache, fetch, hourly, cycles):
    # Freeze the cycle boundaries from hourly predictions. Only the
    # measurement frequency changes in this separate sampling check.
    y, good = [], []
    for month in range(1, 13):
        start = datetime(2024, month, 1)
        stop = datetime(2024, month+1, 1) if month < 12 else datetime(2025, 1, 1)
        end = stop-timedelta(days=1)
        url = (f"{API}?product=water_level&application=Noetarium&begin_date={start:%Y%m%d}&end_date={end:%Y%m%d}"
               "&datum=MHHW&station=8665530&time_zone=gmt&units=metric&format=csv")
        data = csv.reader(io.StringIO(checked(cache, f"fine{month:02d}.csv", url, fetch)))
        if [v.strip() for v in next(data)] != ["Date Time", "Water Level", "Sigma", "O or I (for verified)", "F", "R", "L", "Quality"]:
            raise ValueError("unexpected water_level header")
        for k, row in zip(range(240*(stop-start).days), data, strict=True):
            if row[0] != (start+timedelta(minutes=6*k)).strftime("%Y-%m-%d %H:%M"):
                raise ValueError("off-grid sample")
            y.append(float(row[1]))
            good.append(row[3:] == ["0", "0", "0", "0", "v"])
    y, good = np.asarray(y), np.asarray(good)
    np.testing.assert_array_equal(y[::10], hourly[:, 3])
    np.testing.assert_array_equal(good[::10], hourly[:, 4])
    pairs = []
    for row in cycles:
        a, b = row[:2].astype(int)
        sl = slice(10*a, 10*b+1)
        if len(row) == 12 and not row[-1] and good[sl].all():
            pairs.append([row[5], y[sl].max()])
    coarse, fine = np.array(pairs).T
    if np.any(coarse > fine):
        raise ValueError("hourly maximum larger than nested maximum")
    print("six-minute", len(y), "excluded", sum(~good), "paired peaks", len(fine), "median / max gain",
          np.median(fine-coarse), max(fine-coarse))
    for level in (.57, .47, .37):
        print("level", level, "hourly / six-minute", sum(coarse > level), sum(fine > level))
    return coarse, fine


def run(binary, rates, years):
    src = io.StringIO()
    np.savetxt(src, rates, fmt="%.16g")
    np.savetxt(src, np.concatenate(years), fmt="%d %d %d %.3f %d %.3f")
    raw = subprocess.check_output([binary], input=src.getvalue(), text=True)
    models, water, risk = {}, [[], [], []], {}
    for row in raw.splitlines():
        key, name, *rest = row.split()
        values = np.asarray(rest, dtype=float)
        if key == "cycle":
            water[int(name)].append(values)
        elif key == "risk":
            risk[int(name), int(values[0])] = values[1:]
        elif key == "test":
            models[key, name, int(values[0])] = values[1:]
        else:
            models[key, name] = values
    return models, water, risk


def check(result, expected):
    np.testing.assert_allclose(result, expected, atol=3e-10, rtol=1e-8)


def forecasts(rates, years, models):
    def design(t, width):
        phase = np.deg2rad(t[:, None]*rates[:width])
        return np.column_stack([np.ones(len(t)), np.stack([np.cos(phase), np.sin(phase)], axis=2).reshape(len(t), -1)])

    def departures(panel):
        return (panel[:, 3]-panel[:, 5])[panel[:, 4] == 1]
    correction = departures(years[0]).mean()
    print("2022 mean offset", correction, "offset-corrected NOAA RMSE",
          *(np.sqrt(np.mean((departures(z)-correction)**2)) for z in years[1:]))
    for name in ("eight", "extended", "robust"):
        width = 8 if name == "eight" else 19
        sample = years[0]
        keep = sample[:, 4] > 0
        X = design(sample[keep, 2], width)
        y = sample[keep, 3]
        beta = np.linalg.lstsq(X, y, rcond=None)[0]
        cap = np.inf
        if name == "robust":
            cap = .18
            sol = least_squares(lambda p: X@p-y, beta, jac=lambda p: X.copy(), loss="huber", f_scale=cap,
                                gtol=1e-11, ftol=1e-14, xtol=1e-14)
            if not sol.success:
                raise RuntimeError(sol.message)
            # Exact stationary point conditional on this active set.
            r = y-X@sol.x
            a = abs(r) < cap
            beta = np.linalg.solve(X[a].T@X[a], X[a].T@y[a] + cap*X[~a].T@np.sign(r[~a]))
            np.testing.assert_array_equal(a, abs(y-X@beta) < cap)
        err = y-X@beta
        active = abs(err) < cap
        solves, clipped, *coefs = models["fit", name]
        check(coefs, beta)
        check(clipped, (~active).sum())
        # Sum lagged products on a full hourly grid with zero contributions at missing times.
        scores = np.zeros((len(keep), X.shape[1]))
        scores[keep] = X*np.clip(err, -cap, cap)[:, None]
        meat = scores.T@scores
        for lag in range(1, 24):
            M = scores[lag:].T@scores[:-lag]
            meat += (1-lag/24)*(M+M.T)
        bread = np.linalg.inv(X[active].T@X[active])
        check(models["cov", name], (bread@meat@bread).ravel())
        print(name, "solves", int(solves), "clipped", int(clipped), "M2", np.hypot(*coefs[1:3]))
        for i in (1, 2):
            z = years[i]
            pred = models["test", name, i]
            check(pred, design(z[:, 2], width)@beta)
            k = z[:, 4] > 0
            def rms(v):
                return np.sqrt(np.mean(v[k]**2))
            print(i+2022, "usable", k.sum(), "vs prediction / gauge / NOAA vs gauge",
                  *(f"{rms(v):.6f}" for v in (pred-z[:, 5], pred-z[:, 3], z[:, 5]-z[:, 3])))


def heights(years, models, water):
    valid = []
    for i, (data, rows) in enumerate(zip(years, water, strict=True)):
        y, usable, z = data[:, 3:].T
        _, info = find_peaks(-z, plateau_size=1)
        lows = info["left_edges"]
        check(models["cover", str(i)], [len(y)-lows[-1]+lows[0]-1, len(lows)-1])
        high = []
        lags, boundary, omitted = [], 0, 0
        for a, b, row in zip(lows[:-1], lows[1:], rows, strict=True):
            idx = np.arange(a, b+1)
            peak = a+np.argmax(z[idx])
            ref = [a, b, peak, z[peak]]
            if np.all(usable[idx]):
                h = a+np.argmax(y[idx])
                j = a+np.argmax(y[idx]-z[idx])
                edge = max(y[a], y[b]) == y[h]
                ref += [h, y[h], h-peak, y[h]-z[peak], y[peak]-z[peak], j, y[j]-z[j], edge]
                if not edge:
                    high.append([data[peak, 1], z[peak], y[h]-z[peak], y[h]])
                    lags.append(h-peak)
                boundary += int(edge)
            else:
                omitted += 1
            check(row, ref)
        valid.append(np.asarray(high))
        print(2022+i, "cycles / omitted / edge / usable / shifted / max abs lag (h)",
              len(rows), omitted, boundary, len(high), np.count_nonzero(lags), max(abs(np.array(lags))))
    return valid


def deficit(matrix):
    # Hall deficiency in the fractional matching problem. Neighborhoods
    # nest by tide, so the least connected k rows attain the smallest union.
    n, m = matrix.shape
    counts = np.sort(matrix.sum(axis=1))
    return max(0, np.max(np.arange(1, n+1)*m-counts*n))/m


def verify(rates, years, models, water, risk):
    forecasts(rates, years, models)
    groups = heights(years, models, water)
    hist = np.concatenate(groups[:2])
    later = groups[2]
    if len(risk) != 39:
        raise ValueError("Incomplete threshold report")
    for (month, threshold), row in risk.items():
        source, target = hist, later
        if month:
            source = source[source[:, 0] == month]
            target = target[target[:, 0] == month]
        surge = np.rint(1000*source[:, 2])
        tide = np.rint(1000*target[:, 1])
        total = tide[:, None]+surge
        above = total > threshold
        count = (np.rint(1000*target[:, 3]) > threshold).sum()
        check(row, [len(hist), len(surge), len(tide), count, deficit(~above), above.sum()/len(surge),
                    len(tide)-deficit(above), np.maximum(total-threshold, 0).mean()/1000])
    for threshold in (570, 470, 370):
        for conditional in (False, True):
            rows = [risk[m, threshold] for m in (range(1, 13) if conditional else [0])]
            print(threshold, "monthly" if conditional else "pooled", "observed / min / independent / max",
                  np.sum(rows, axis=0)[3:7].round(4))
    return groups


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("cache", type=Path)
    parser.add_argument("--fetch", action="store_true")
    parser.add_argument("--fine", action="store_true", help="verify peaks using 12 additional six-minute files")
    args = parser.parse_args()
    inputs = read(args.cache, args.fetch)
    result = run(args.binary, *inputs)
    verify(*inputs, *result)
    if args.fine:
        six_minutes(args.cache, args.fetch, inputs[1][2], result[1][2])
