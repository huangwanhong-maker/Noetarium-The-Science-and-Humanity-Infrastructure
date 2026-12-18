"""Two fixed-site Terra MODIS histories, MTBS comparison and NumPy oracle.

Sources and limitations are documented in ../fires.md. No external requests
on a cache hit. Runs the C++ example on the selected grids, never on labels
imputed from its own detections.
"""

import argparse
import calendar
import datetime as dt
import hashlib
from io import BytesIO
import json
from pathlib import Path
import subprocess
import warnings

import numpy as np
from PIL import Image

MODIS = "https://modis.ornl.gov/rst/api/v1"
MTBS = ("https://imagery.geoplatform.gov/iipp/rest/services/Fire_Aviation/"
        "USFS_EDW_MTBS_CONUS/ImageServer/exportImage")
SITES = {
    2011: ("us_newmexico_nm_los_alamos_13_w", "-106.64,35.74,-106.40,35.98", "h09v05"),
    2020: ("us_california_sierra_soaproot_saddle", "-119.38,36.91,-119.14,37.15", "h08v05"),
}
OPTICAL = ["day_of_year", "b01", "b02", "b07", "qc_500m", "state_500m"]
BURN = ["Burn_Date", "QA", "Burn_Date_Uncertainty"]
CELLS = 17 * 17
HASHES = {
    "2020_Burn_Date": "a1fb73656b85e8c2ffafa9d6a6f0409cd6d3377bf5fabf6e35c85af5c82dccd9",
    "2020_Burn_Date_Uncertainty": "7a82eab667a1a350c397d0e541c12d32358bbeaf4eee0952675054da47ce487c",
    "2020_QA": "728e34c5cdc40fc60c8664dfb3c39561194970d563fcc31440f616e0b448f05f",
    "2020_b01": "a672dd1b8e2d6b098b0d58772fb278780a89a28f4404b43f4d6d675a3f308cbe",
    "2020_b02": "5bdfec1f3c906851f2eb1d89350edbc07301d72344d5c0932fd100c043c836f5",
    "2020_b07": "829c3a0b60f248e0a218fb7d755599158916be8217590294c8df3d8ce07d0de2",
    "2020_day_of_year": "6eee8a25813011ed8d20f0ce63c0f93dfaa6a4ddce6b1fd36c92d08b7266b733",
    "2020_qc_500m": "593c700babcb4e604391f0563a04b9ac634790eb26f624abe90801b847701630",
    "2020_sev.tif": "9639fbf2c9e225cad235d220d0686afb68950db61c869ac55732049345633478",
    "2020_state_500m": "f47c6d6196ca8b6a6fffafccec7341a2d3211dff798c29da32dd29002032ea45",
    "2011_Burn_Date": "9f44ab29bf86150776fa4e90c913f687ebdbe8095892af7ed77d345359f1a94e",
    "2011_Burn_Date_Uncertainty": "424300d18e0a56746cbcbb68c53f1ed034cba814feeafb68205737d2d743e18c",
    "2011_QA": "e5bf5ea9e3dfd2ea9bf8b5bd5a6ecc244328e745c07c7ec3f67fba7be76db556",
    "2011_b01": "bf6a52ef645ea4f9e25219570a5e4876f7b1978170bed058751930923f121ed2",
    "2011_b02": "b2f9d63262f82ad73f9f6ea86bbfc3d381db8dff864d8071a600d78888b57250",
    "2011_b07": "05d0b565732cd523de493dbfb084f309f6df8948d7a506086355ffe93bea991e",
    "2011_day_of_year": "55ce6373896fc97dc085670953b1aa45c8d3fbe1b06e103b3f503033cfb4b911",
    "2011_qc_500m": "f4a12961f860400fb1119a879684afdf747c4828e7a832630833fdbd3a805a46",
    "2011_sev.tif": "8b48d1aff941a962c33529806063860b09c7ba4c56e35298ca61049b94fdcca7",
    "2011_state_500m": "0a2296fb89b517f6bfeff0c6310c19a2ddac4076eda4708ab9e6b7264f8fe3d6"
}


def check(test, message):
    if not test:
        raise ValueError(message)


def fetch(cache, year, key):
    site, bbox, _ = SITES[year]
    name = f"{year}_{key}"
    if key == "sev.tif":
        url = (f"{MTBS}?bbox={bbox}&bboxSR=4326&imageSR=4326&size=800,800"
               "&format=tiff&pixelType=U8&interpolation=RSP_NearestNeighbor"
               f"&mosaicRule=%7B%22where%22%3A%22year%3D{year}%22%7D"
               "&f=image&compression=LZ77&renderingRule=%7B%22rasterFunction%22%3A%22None%22%7D")
    elif key in OPTICAL:
        url = (f"{MODIS}/MOD09A1/{site}/subset?band=sur_refl_{key}"
               f"&startDate=A{year-8}001&endDate=A{year+5}361")
    else:
        last = 336 if calendar.isleap(year) else 335
        url = (f"{MODIS}/MCD64A1/{site}/subset?band={key}"
               f"&startDate=A{year}001&endDate=A{year}{last}")
    path = cache / name
    data = path.read_bytes() if path.exists() else subprocess.check_output(
        ["curl", "-fsSL", "--proto", "=https", "--retry", "3", "--max-time", "120", url])
    check(hashlib.sha256(data).hexdigest() == HASHES[name], f"archive revision or bad file {name}")
    if not path.exists():
        path.write_bytes(data)
    return data


def mtbs(data, grid):
    """Assign centers of the nearest-neighbor WGS84 export to MODIS cells."""
    x0, y0, size = grid
    with Image.open(BytesIO(data)) as im:
        raster = np.array(im)
        dx, dy, _ = im.tag_v2[33550]
        tie = im.tag_v2[33922]
        keys = np.array(im.tag_v2[34735][4:]).reshape(-1, 4).tolist()
        check([2048, 0, 1, 4326] in keys and [1025, 0, 1, 1] in keys, "wrong CRS or pixel registration")
        check(tie[:3] == (0., 0., 0.) and dx > 0 and dy > 0, "unexpected georeference")
        check(raster.shape == (800, 800) and raster.min() >= 0 and raster.max() <= 6, "invalid MTBS classes")
    row, col = np.indices(raster.shape)
    latitude = np.deg2rad(tie[4] - dy * (row + .5))
    longitude = np.deg2rad(tie[3] + dx * (col + .5))
    # Native MODIS sinusoidal sphere. ORNL supplies lower-left corners
    # but the JSON raster order starts at the northwestern cell.
    x = 6371007.181 * longitude * np.cos(latitude)
    y = 6371007.181 * latitude
    def classify(east, north):
        col = np.floor((x - x0) / size - east).astype(int)
        row = 16 - np.floor((y - y0) / size - north).astype(int)
        keep = (row >= 0) & (row < 17) & (col >= 0) & (col < 17)
        pixel = (row * 17 + col)[keep]
        counts = np.bincount(pixel * 7 + raster[keep], minlength=CELLS*7).reshape(CELLS, 7)
        total = counts.sum(axis=1)
        check(np.min(total) >= 200, "MTBS image does not cover the site")
        # Class 6 is unresolved. Skip labels whose majority depends on it.
        high = counts[:, 3] + counts[:, 4]
        label = np.where(2 * high >= total, 1, np.where(2 * (high + counts[:, 6]) < total, 0, -1))
        return label, 2 * counts[:, 0] <= total

    primary, mapped = classify(0., 0.)
    shifts = ((.25, 0.), (-.25, 0.), (0., .25), (0., -.25))
    return primary, mapped, np.stack([classify(dx, dy)[0] for dx, dy in shifts])


def load(cache, year):
    blocks, grid = {}, None
    optical_days = [(y, d) for y in range(year-8, year+6) for d in range(1, 362, 8)]
    monthly = [(year, dt.date(year, m, 1).timetuple().tm_yday) for m in range(1, 13)]
    missing = {(2016, 49)} if year == 2011 else {(2016, 49), (2022, 289)}
    for band in OPTICAL + BURN:
        data = json.loads(fetch(cache, year, band))
        current = tuple(float(data[k]) for k in ("xllcorner", "yllcorner", "cellsize"))
        if grid is None:
            grid = current
        check(current == grid and data["nrows"] == data["ncols"] == 17, "inconsistent MODIS geometry")
        key = f"sur_refl_{band}" if band in OPTICAL else band
        check(data["band"] == key, "mislabelled band")
        if band in ("b01", "b02", "b07"):
            check(float(data["scale"]) == .0001, "unexpected reflectance units")
        slices = {}
        for row in data["subset"]:
            stamp = dt.date.fromisoformat(row["calendar_date"])
            slot = stamp.year, stamp.timetuple().tm_yday
            check(slot not in slices and row["tile"] == SITES[year][2] and row["band"] == key,
                  f"duplicate date or misaligned {key} on {slot}")
            values = np.asarray(row["data"], dtype=float)
            check(values.shape == (CELLS,) and np.all(values == np.rint(values)), "non-integer sample")
            slices[slot] = values.astype(np.int64)
        days = optical_days if band in OPTICAL else monthly
        absent = missing if band in OPTICAL else set()
        check(set(slices) == set(days) - absent, "unexpected calendar")
        blocks[band] = np.stack([slices.get(d, np.full(CELLS, -1)) for d in days])
    label, blocks["mapped"], blocks["shifts"] = mtbs(fetch(cache, year, "sev.tif"), grid)
    return blocks, label


def inputs(blocks, label):
    frames = np.stack([blocks[key] for key in OPTICAL], axis=-1)
    check(np.min(frames[:, :, 0]) >= -1, "invalid dates")
    raw = []
    for k in range(CELLS):
        raw.append(str(label[k]))
        for row in frames[:, k].tolist():
            raw.append("-1" if row[0] < 0 else " ".join(map(str, row)))
    return "\n".join(raw) + "\n"


def median(a, axis=0):
    with warnings.catch_warnings():
        warnings.filterwarnings("ignore", "All-NaN slice encountered", RuntimeWarning)
        return np.nanmedian(a, axis=axis)


def contrasts(year, data):
    """Independent vectorized calendar matching, including masks."""
    from math import comb

    day, red, nir, swir, qc, state = [data[key] for key in OPTICAL]
    starts = np.tile(np.arange(1, 362, 8), 14)[:, None]
    leap = np.repeat([calendar.isleap(y) for y in range(year-8, year+6)], 46)[:, None]
    ok = (starts <= day) & (day < starts + 8) & (day <= 365 + leap)
    ok &= (qc % 4 == 0) & ((qc >> 30) % 2 == 1)
    for band, shift in zip((red, nir, swir), (2, 6, 26)):
        ok &= (band >= 0) & (band <= 10000) & ((qc >> shift) % 16 == 0)
    ok &= (nir + swir > 0) & (nir + red > 0)
    ok &= ((state >> 3) % 8 == 1) & ((state >> 6) % 4 < 3)
    for flag in (0, 1, 2, 8, 9, 10, 11, 12, 13, 15):
        ok &= ((state >> flag) % 2 == 0)
    indices = np.stack([(nir - band) / np.maximum(nir + band, 1)
                        for band in (swir, red)], axis=2)
    indices[~ok] = np.nan
    phase = day - leap * np.clip((day - 59) * .5, 0., 1.)
    n = 46 * 7
    historical = indices[:n].reshape(7, 46, CELLS, 2)
    calendar_days = phase[:n].reshape(7, 46, CELLS)
    active = (starts[n:] >= 121) & (starts[n:] <= 321)
    shape = indices[n:].shape
    loss = np.full(shape, np.nan)
    intervals = np.full((*shape[:2], 3), np.nan)
    # Calculate a complete grid of annual medians for each needed phase,
    # then gather all the cells that actually used that phase.
    for target in np.unique(phase[n:][ok[n:] & active]):
        candidates = np.abs(np.arange(1, 362, 8) - target) <= 28
        ref = np.where((np.abs(calendar_days[:, candidates] - target) <= 20)[..., None],
                       historical[:, candidates], np.nan)
        annual = median(ref, 1)
        center = median(annual)
        scale = np.maximum(.06, 1.4826 * median(np.abs(annual - center)))[:, 0]
        sample = np.sort(annual[:, :, 0], axis=0)
        count = np.isfinite(sample).sum(axis=0)
        low, high = -np.ones(CELLS), np.ones(CELLS)
        for total in range(4, 8):
            where = count == total
            for k in range(total // 2):
                mass = 1 - 2 * sum(comb(total, r) for r in range(k + 1)) / (2 ** total)
                if mass >= .8:
                    low[where] = sample[k, where]
                    high[where] = sample[total - k - 1, where]
        a, b = np.nonzero((phase[n:] == target) & active & ok[n:] & (count >= 4))
        observed = indices[n:][a, b]
        loss[a, b] = center[b] - observed
        intervals[a, b] = (np.array([center[b, 0], low[b], high[b]]) - observed[:, 0]).T / scale[b, None]

    def season(start):
        sample = intervals[start + 15:start + 41].transpose(1, 0, 2)
        score = sample[:, :, 0]
        make = lambda a, x: np.nan_to_num(a, nan=x * 2 / .06)
        return [(make(score, -1), make(score, 1)),
                (make(sample[:, :, 1], -1), make(sample[:, :, 2], 1))]

    summers = loss.reshape(7, 46, CELLS, 2)[2:, 23:33]
    summer_bounds = np.stack([median(summers, 1), np.median(np.nan_to_num(summers, nan=-2), axis=1),
                              np.median(np.nan_to_num(summers, nan=2), axis=1)], axis=3)
    return (ok.sum(axis=0), [season(0)[0], *season(46)],
            np.isfinite(summers[:, :, :, 0]).sum(axis=1), summer_bounds)


def maxima(bounds):
    window = np.lib.stride_tricks.sliding_window_view
    return [np.sort(window(a, 5, axis=1), axis=2)[:, :, 2].max(axis=1) for a in bounds]


def times(low, high, level, width=5, hits=3):
    """Exhaustively try optional hits, leaving irrelevant slots off."""
    forced = sum(1 << i for i in range(len(low)) if low[i] >= level)
    free = sum(1 << i for i in range(len(low)) if low[i] < level <= high[i])
    windows = [(2**width - 1) << i for i in range(len(low) - width + 1)]
    guaranteed, possible = -1, 0
    for k, w in enumerate(windows):
        if (forced & w).bit_count() >= hits:
            guaranteed = k + width - 1
            possible |= 1 << guaranteed
            break
        subset = options = free & w
        while subset:
            trial = forced | subset
            if ((trial & w).bit_count() >= hits and
                    all((trial & old).bit_count() < hits for old in windows[:k])):
                possible |= 1 << (k + width - 1)
                break
            subset = (subset - 1) & options
    return guaranteed, possible


def auc(positive, negative):
    # All pairs, deliberately independent of sorted ranks.
    return np.mean((positive[:, None] > negative) + .5 * (positive[:, None] == negative))


def reference(year, blocks, label, threshold):
    counts, bounds, available, summers = contrasts(year, blocks)
    lo, hi = maxima(bounds[1])
    pos, neg = label == 1, label == 0
    if threshold is None:
        balanced, threshold = max((.5 * (np.mean(lo[pos] >= t) + np.mean(lo[neg] < t)), t)
                                  for t in np.arange(2, 7.1, .5))
        yield ("cut",), np.array([threshold, balanced])
    sensitivity = [np.mean(score[pos] >= threshold) for score in (lo, hi)]
    specificity = [np.mean(score[neg] < threshold) for score in (hi, lo)]
    yield ("agreement", year), np.array([sum(pos), sum(neg), *sensitivity, *specificity,
                                        auc(lo[pos], hi[neg]), auc(hi[pos], lo[neg])])
    extrema = [maxima(x) for x in bounds]
    for k in range(CELLS):
        supported = lo[k]  # peak among observed windows in this cell
        row = [counts[k], np.sum(bounds[1][0][k] == bounds[1][1][k])]
        for (a, b), (low, high) in zip(bounds, extrema):
            row.extend([low[k], high[k], *times(a[k], b[k], threshold)])
        left, right = -1, -1
        if supported >= threshold:
            slot = int(row[8])
            low, high = (x[k] for x in bounds[1])
            first = slot - 4
            crossing = first + np.flatnonzero(low[first:slot + 1] >= threshold)[0]
            before = np.flatnonzero(high[:crossing] < threshold)
            days = blocks["day_of_year"][8*46 + 15:8*46 + 41, k]
            if len(before):
                left = days[before[-1]]
            right = days[crossing]
        row.extend([left, right])
        for channel in (0, 1):
            low, high = summers[:, k, channel, 1:].T
            row.extend(times(-high, -low, -.06, 2, 2))
        yield ("cell", year, k), np.asarray(row)
        for j in range(5):
            yield ("summer", year, k, year + j + 1), np.r_[available[j, k], summers[j, k].ravel()]


def records(output):
    result = {}
    for line in output.splitlines():
        name, *fields = line.split()
        size = {"cut": 0, "agreement": 1, "cell": 2, "summer": 3}[name]
        key = (name, *map(int, fields[:size]))
        check(key not in result, "repeated output")
        result[key] = np.array(fields[size:], dtype=float)
    return result


def describe(year, blocks, label, rows, threshold):
    values = np.stack([rows["cell", year, k] for k in range(CELLS)])
    summary = rows["agreement", year]
    alarm = values[:, 6] >= threshold
    age = values[:, 14:16]
    yes = label == 1
    no = label == 0
    print(year, "total clear", int(values[:, 0].sum()), "season supported", int(values[:, 1].sum()))
    print("MTBS positive, negative, unresolved", int(yes.sum()), int(no.sum()), int((label < 0).sum()))
    print("Confirmed overall, TP, FP, unresolved reference", int(alarm.sum()), int(sum(alarm & yes)),
          int(sum(alarm & no)), int(sum(alarm & ~(yes | no))))
    print("Threshold, balanced agreement", threshold, (summary[2] + summary[5]) / 2)
    print("Bounds on sensitivity, specificity and AUC", summary[2:])
    # Repeat the score conditional on >= half non-background map coverage.
    inside = blocks["mapped"]
    print("Restricted support TP/P and TN/N", int(sum(inside & yes & alarm)),
          int(sum(inside & yes)), int(sum(inside & no & ~alarm)), int(sum(inside & no)))
    shifted = [.5 * (np.mean(alarm[v == 1]) + np.mean(~alarm[v == 0])) for v in blocks["shifts"]]
    print("Registration stress, quarter-cell E/W/N/S balanced agreement", np.asarray(shifted))
    print("Low/high alarm counts by period (prior year, event, event with reference intervals)",
          *[np.sum(values[:, j:j+2] >= threshold, axis=0) for j in (2, 6, 10)])
    print("Median supported crossing day and confirmation period end",
          np.median(values[alarm, 15]), np.median(128 + 8 * values[alarm, 8]))

    # This timing comparison uses a separately produced MODIS burned area
    # record. It shares sensor inputs and is not a field validation.
    burn = blocks["Burn_Date"]
    qa = blocks["QA"]
    valid = (burn > 0) & (qa % 8 == 3) & (qa < 32)
    check(np.max(valid.sum(axis=0)) <= 1, "ambiguous repeat burns")
    mapped = np.any(valid, axis=0)
    overlap = alarm & mapped
    paired = overlap & (age[:, 0] >= 0)
    check(np.any(paired), "no bracketed burn comparisons")
    date = (valid * burn).sum(axis=0)[paired]
    radius = (valid * blocks["Burn_Date_Uncertainty"]).sum(axis=0)[paired]
    left, right = age[paired].T
    print("MCD64A1 dated, flagged overlap, finite brackets", int(mapped.sum()), int(overlap.sum()), int(paired.sum()))
    print("Within (last low, first high], overlapping reported uncertainty, median width",
          int(np.sum((date > left) & (date <= right))),
          int(np.sum((date + radius > left) & (date - radius <= right))), np.median(right - left))
    print("NBR then NDVI, possible and definite return among confirmed detections",
          *[np.array([sum(values[alarm, j + 1] > 0), sum(values[alarm, j] >= 0)]) for j in (16, 18)])
    for follow in [year + 1, year + 5]:
        summer = np.stack([rows["summer", year, k, follow] for k in np.flatnonzero(alarm)])
        print(f"Summer {follow}, usable cells and median of available NBR and NDVI deficits",
              np.count_nonzero(summer[:, 0]), median(summer[:, [1, 4]]))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cache", type=Path, required=True)
    parser.add_argument("--binary", type=Path, required=True)
    args = parser.parse_args()
    args.cache.mkdir(parents=True, exist_ok=True)
    sites = {year: load(args.cache, year) for year in SITES}
    payload = "".join(inputs(*site) for site in sites.values())
    output = subprocess.check_output([str(args.binary.resolve())], input=payload, text=True)
    rows = records(output)
    threshold = None
    count = 0
    for year, (blocks, label) in sites.items():
        for key, expected in reference(year, blocks, label, threshold):
            if key == ("cut",):
                threshold = expected[0]
            np.testing.assert_allclose(rows[key], expected, rtol=0, atol=1e-10, err_msg=str(key))
            count += 1
        describe(year, blocks, label, rows, threshold)
    check(count == len(rows), "unexpected output")
    print(f"Verified {count} rows over {2*CELLS} MODIS cells, including {10*CELLS} summer summaries.")


if __name__ == "__main__":
    main()
