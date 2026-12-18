"""Reproduce the hot-dry footprint experiment with NOAA nClimDiv.

No network traffic without --fetch. File retrieval and parsing are separate
from the numerical comparison, which uses SciPy sparse graph algorithms,
FFT polynomial multiplication and expected absolute differences.
"""

import argparse
import hashlib
import io
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
from zipfile import ZipFile

import numpy as np
import pyproj
import shapefile
import shapely
from scipy import sparse
from scipy.signal import fftconvolve
from scipy.special import softmax
from scipy.optimize import brentq


BASE = "https://www.ncei.noaa.gov/monitoring-content/data/us/climdiv/monthly/current/"
RELEASE = "20261207"
BOUNDARIES = "CONUS_CLIMATE_DIVISIONS.shp.zip"
HASHES = {
    BOUNDARIES: "edcfadfd390f41eafb8cd4e112d3ead7444a25e505f43fa29107f0c64516aeb3",
    "climdiv-pcpndv-v1.0.0-20261207": "f8fb6e1026d12b9c7f0cf58f29adeb16107322f665b7b204fe2d039448a4f70b",
    "climdiv-tmaxdv-v1.0.0-20261207": "d88727af7ef6853dd0a6f9dcdc5d2aa755c3a75fb15781f68e500b76666cc3ee",
}


def source(args, name):
    path = args.cache / name
    if args.fetch and not path.exists():
        with tempfile.TemporaryDirectory(dir=args.cache) as d:
            tmp = Path(d)/"raw"
            if not shutil.which("curl"):
                raise RuntimeError("Install curl for --fetch, or supply the original files in --cache")
            subprocess.run(["curl", "--fail", "--silent", "--show-error", "--location",
                            "--retry", "2", "--connect-timeout", "15", "--max-time", "180",
                            "--output", str(tmp), BASE+name], check=True)
            if name in HASHES and hashlib.sha256(tmp.read_bytes()).hexdigest() != HASHES[name]:
                raise ValueError(f"Digest changed for {name}")
            tmp.replace(path)
    digest = hashlib.sha256(path.read_bytes()).hexdigest()
    print(digest, path.name)
    if name in HASHES and digest != HASHES[name]:
        raise ValueError(f"Wrong digest for {name}")
    return path


def polygons(path):
    # Keep ZIP members in memory. The supplied .prj specifies NAD83.
    with ZipFile(path) as archive:
        def member(suffix):
            name, = [x for x in archive.namelist() if x.endswith(suffix)]
            return io.BytesIO(archive.read(name))

        if b"NAD 83" not in member(".prj").read():
            raise ValueError("Unexpected coordinate system")
        with shapefile.Reader(shp=member(".shp"), shx=member(".shx"), dbf=member(".dbf")) as reader:
            records = sorted(((int(rec.record.CLIMDIV), shapely.geometry.shape(rec.shape))
                              for rec in reader.iterShapeRecords()), key=lambda pair: pair[0])
    ids, raw = zip(*records)
    if len(ids) != 344 or len(set(ids)) != 344:
        raise ValueError("Unexpected climate division IDs")
    project = pyproj.Transformer.from_crs(4269, 5070, always_xy=True)
    poly = shapely.transform(np.array(raw), project.transform, interleaved=False)
    for i in np.flatnonzero(~shapely.is_valid(poly)):
        old_area = poly[i].area
        poly[i] = shapely.make_valid(poly[i]).buffer(0)
        print(f"Geometry repair {ids[i]:04d}, area change {poly[i].area-old_area:.4g} m²")
    if not np.all(shapely.is_valid(poly)) or np.any(shapely.is_empty(poly)):
        raise ValueError("Invalid geometry after repair")
    area = shapely.area(poly)/1e6
    i, j = shapely.STRtree(poly).query(poly)
    i, j = i[i < j], j[i < j]
    edges = shapely.boundary(poly)
    overlap = shapely.length(shapely.intersection(edges[i], edges[j]))
    i, j = i[overlap >= 1000], j[overlap >= 1000]
    adj = sparse.coo_matrix((np.ones(len(i)), (i, j)), shape=(len(ids),)*2)
    components = sparse.csgraph.connected_components(adj, directed=False)[0]
    print(f"{len(ids)} divisions, {area.sum():.2f} km², {len(i)} edges, {components} components")
    return ids, area, np.column_stack((i, j))


def record(path, ids, code):
    # Fixed-width state/division ID, element, year and twelve F7.2 columns.
    lookup = {value: i for i, value in enumerate(ids)}
    fields = np.full((85, 12, len(ids)), np.nan)
    for line in path.read_text(encoding="ascii").splitlines():
        key, element, year = int(line[:4]), int(line[4:6]), int(line[6:10])
        if key not in lookup or not 1940 <= year <= 2024:
            continue
        if element != code or len(line) < 94 or line[94:].strip():
            raise ValueError("Malformed monthly row")
        x = fields[year-1940, :, lookup[key]]
        if np.isfinite(x).any():
            raise ValueError(f"Duplicate row for {key} and {year}")
        x[:] = [float(line[i:i+7]) for i in range(10, 94, 7)]
    if not np.all(np.isfinite(fields)) or np.any(fields < (-50 if code == 27 else 0)):
        raise ValueError("Missing or out-of-range NOAA data")
    if code == 27:
        if np.any(fields > 140):
            raise ValueError("Maximum outside specified range")
        return (fields-32)*5/9
    return fields*25.4


def run(binary, area, edges, tx, pr):
    source = io.StringIO()
    source.write(f"{len(area)} {len(edges)}\n")
    np.savetxt(source, area, fmt="%.17g")
    np.savetxt(source, edges, fmt="%d")
    np.savetxt(source, np.column_stack([tx.ravel(), pr.ravel()]), fmt="%.17g")
    result = subprocess.run([binary], input=source.getvalue(), check=True,
                            capture_output=True, text=True)
    return iter(result.stdout.splitlines())


def take(lines, label):
    key, _, values = next(lines).partition(" ")
    if key != label:
        raise ValueError(f"Expected {label}, got {key}")
    return np.fromstring(values, sep=" ")


def equal(x, y, atol=2.e-10):
    np.testing.assert_allclose(x, y, rtol=2.e-11, atol=atol, equal_nan=False)


def margins(lines, tx, pr, lag):
    n = tx.shape[-1]
    samples = pr.reshape(-1, n)
    windows = np.lib.stride_tricks.sliding_window_view(samples, 3, axis=0)
    history = np.full_like(samples, np.nan)
    history[2+lag:] = windows[:len(samples)-2-lag].sum(axis=-1)
    history = history.reshape(pr.shape)
    hot = np.quantile(tx[1:31], .8, axis=0, method="median_unbiased")
    dry = np.quantile(history[1:31], .2, axis=0, method="median_unbiased")
    equal(take(lines, "cuts"), np.stack((hot, dry), axis=-1).ravel())
    heat, deficit = tx[31:]-hot, dry-history[31:]
    # Input resolution is 0.1 F and 0.01 inches. All numeric near-ties
    # in these particular converted records are exact measurement ties.
    heat[np.abs(heat) < 1.e-10] = 0.
    deficit[np.abs(deficit) < 1.e-10] = 0.
    return heat, deficit


def date(index):
    return f"{2001+index//12}-{1+index%12:02d}"


def compare_events(lines, area, edges, heat, deficit, minimum, overlap):
    # All same-month adjacencies at once in a block sparse graph. Use
    # an incidence matrix product for every adjacent-patch intersection.
    n = len(area)
    heat = heat[30:].reshape(-1, n)
    deficit = deficit[30:].reshape(-1, n)
    active = (heat > 0) & (deficit > 0)
    ids = np.flatnonzero(active)
    month, cells = np.unravel_index(ids, active.shape)
    spatial = sparse.coo_matrix((np.ones(len(edges)), edges.T), shape=(n, n))
    block = sparse.kron(sparse.eye(len(active)), spatial, format="csr")
    count, patch = sparse.csgraph.connected_components(block[ids][:, ids], directed=False)
    patch_size = np.bincount(patch, area[cells])
    retained = np.flatnonzero(patch_size >= minimum)
    incidence = sparse.coo_matrix((np.ones(len(ids)), (patch, ids)),
                                  shape=(count, active.size)).tocsr()[retained]
    size = patch_size[retained]
    weighted = incidence.multiply(np.tile(area, len(active))).tocsr()
    link = (weighted[:, :-n] @ incidence[:, n:].T).tocoo()
    keep = link.data >= overlap*np.minimum(size[link.row], size[link.col])
    a, b = link.row[keep], link.col[keep]
    graph = sparse.coo_matrix((np.ones(len(a)), (a, b)), shape=(len(size),)*2)
    total, component = sparse.csgraph.connected_components(graph, directed=False)
    equal(take(lines, "counts"), [len(size), len(a), total])
    monthly = np.stack([take(lines, "month") for _ in active])
    largest = np.zeros(len(active))
    np.maximum.at(largest, month, patch_size[patch])
    kept = np.asarray(weighted.sum(axis=0)).reshape(active.shape).sum(1)
    equal(monthly, np.column_stack((active @ area, largest, kept, np.zeros(len(active)))), 1.e-7)
    branches = np.bincount(a, minlength=len(size)) > 1
    mergers = np.bincount(b, minlength=len(size)) > 1
    node_time = np.bincount(patch, month)/np.bincount(patch)
    patch_time = node_time[retained].astype(int)
    membership = sparse.coo_matrix((np.ones(len(size)), (component, np.arange(len(size)))),
                                   shape=(total, len(size))).tocsr()
    events = (membership @ incidence).tocsr()
    event_volume = np.asarray(membership @ size)
    event_heat = np.asarray(events @ (heat*area).ravel())
    event_deficit = np.asarray(events @ (deficit*area).ravel())
    starts = [events[i].indices.min() for i in range(total)]
    order = np.argsort(starts)
    info = []
    for idx in order:
        t = component == idx
        event_area = np.bincount(patch_time[t], weights=size[t])
        span = np.flatnonzero(event_area)
        sites = np.unique(events[idx].indices % n)
        info.append([span.min(), span.max(), np.argmax(event_area), event_area.max(),
                     event_volume[idx], area[sites].sum(), event_heat[idx], event_deficit[idx],
                     branches[t].sum(), mergers[t].sum(), t.sum(), len(sites)])
    info = np.array(info)
    equal(np.stack([take(lines, "event") for _ in range(total)]), info, 1.e-6)
    equal(take(lines, "labels"), np.asarray(events[order].T @ np.arange(1, total+1)))
    print(f"{len(size)} patches, {len(a)} links, {total} events, "
          f"{int(branches.sum())} splits, {int(mergers.sum())} mergers")
    peak = monthly[:, 0].argmax()
    print(f"Most extensive month {date(peak)}, {monthly[peak, 0]/area.sum():.4%} active, "
          f"{monthly[peak, 1]/area.sum():.4%} largest connected")
    print("Largest volume events, start  end  peak  peak km²  km² months  union km²  splits  mergers")
    for row in info[np.argsort(-info[:, 4])[:3]]:
        print(" ".join(date(int(j)) for j in row[:3]), np.round(row[3:6]).astype(int), row[8:10].astype(int))
    print("2012-07 share, largest share", monthly[11*12+6, :2]/area.sum())


def discrete_independent(weight, p, bins):
    # The probability generating polynomial is a product of two-term
    # factors. Use pairwise FFT convolution instead of in-place updates.
    units = np.floor(bins*weight).astype(int)
    order = np.argsort(units-bins*weight, kind="stable")
    units[order[:bins-units.sum()]] += 1
    terms = []
    for size, probability in zip(units, p):
        f = np.zeros(size+1)
        f[0] = 1-probability
        f[-1] += probability
        terms.append(f)
    while len(terms) > 1:
        terms = [fftconvolve(x, y) for x, y in zip(terms[::2], terms[1::2])] + (
                 [terms[-1]] if len(terms) % 2 else [])
    pmf = np.maximum(0., terms[0])
    error = .5*np.abs(weight-units/bins).sum()
    return np.arange(bins+1)/bins, pmf/pmf.sum(), error


def assess(x, p, y, error=0.):
    # CRPS = E|X-y| - E|X-X'|/2. Evaluate the ordered double sum using
    # the weighted prefix probability and prefix first moment.
    order = np.argsort(x)
    x, p = x[order], p[order]
    spread = p @ (x*np.cumsum(p)-np.cumsum(x*p))
    crps = np.abs(y[:, None]-x) @ p - spread
    q = .15
    probability = np.array([p[x >= q].sum(), p[x-error >= q].sum(), p[x+error >= q].sum()])
    brier = (probability-(y >= q)[:, None])**2
    return np.column_stack([np.broadcast_to(probability, brier.shape),
                            crps, np.maximum(0., crps-2*error), np.minimum(1., crps+2*error),
                            brier[:, 0], brier.min(1), brier.max(1)])


def comparison(lines, area, heat, deficit):
    w = area/area.sum()
    evaluation = np.zeros((24, 3, 30))
    for j, month in enumerate([6, 7, 8]):
        h = heat[:, month-1] > 0
        d = deficit[:, month-1] > 0
        active = h & d
        crossed = ((h[:30]*w) @ d[:30].T).ravel()
        paired = active[:30] @ w
        prob = active[:30].mean(axis=0)
        mean = prob @ w
        variance = (prob*(1-prob)) @ (w*w)
        x, p, error = discrete_independent(w, prob, 50000)
        equal(take(lines, "climate"),
              [paired.mean(), paired.var(), crossed.mean(), crossed.var(), mean, variance, error])
        print(f"{month}  paired {mean:.6f}  crossed {crossed.mean():.6f}  variance ratio "
              f"{paired.var()/variance:.3f}  area resolution ±{error:.6f}")
        share = active[30:] @ w
        evaluation[:, j, :] = np.column_stack([np.arange(2001, 2025), np.full(24, month), share,
            assess(paired, np.full(30, 1/30), share),
            assess(crossed, np.full(900, 1/900), share),
            assess(x, p, share, error)])
    actual = np.stack([take(lines, "case") for _ in range(72)]).reshape(evaluation.shape)
    equal(actual, evaluation)
    y = actual[:, :, 2]
    print(f"Mean test share {y.mean():.5f}, >=15% in {(y >= .15).sum()}/{y.size} cases")
    means = evaluation[:, :, 3:].mean(axis=(0, 1)).reshape(3, 9)
    print("      Prob    CRPS    Brier    | discretization lower, upper")
    for method, row in zip(["paired", "crossed", "separate"], means):
        print(method, np.round(row[::3], 7), np.round(row.reshape(3, 3)[:, 1:].ravel(), 7))
    # Independent bootstrap streams need not give identical endpoints.
    # Check against the spread of the reference bootstrap distribution.
    rng = np.random.default_rng(111)
    starts = rng.integers(0, 24, size=(60000, 8))
    indices = ((starts[:, :, None]+np.arange(3)) % 24).reshape(60000, 24)
    for rival, name in [(9, "crossed"), (18, "separate")]:
        for metric, label in [(6, "CRPS"), (9, "Brier")]:
            years = (evaluation[:, :, metric]-evaluation[:, :, rival+metric]).mean(axis=1)
            draws = years[indices].mean(axis=1)
            expected = np.quantile(draws, [.025, .975])
            value, lower, upper = take(lines, "resample")
            equal(value, years.mean())
            equal([lower, upper], expected, atol=.12*draws.std())
            print(f"Paired minus {name}, {label} {value:.6f} [{lower:.6f}, {upper:.6f}]")


    return evaluation


def outlook(lines, area, heat, deficit, evaluation):
    w = area/area.sum()
    forecast = []
    for t in range(30, 54):
        for m in range(5, 8):
            past = deficit[:30, m] > 0
            current = deficit[t, m] > 0
            share = w @ current
            common = (past & current) @ w
            denom = past @ w + share
            dice = np.divide(2*common, denom, where=denom > 0, out=np.ones(30))
            outcome = ((heat[:30, m] > 0) & current) @ w

            def ess(beta):
                weights = softmax(beta*dice)
                return 1/(weights @ weights)

            beta = 10. if ess(10.) >= 10 else brentq(lambda x: ess(x)-10., 0., 10.)
            p = softmax(beta*dice)
            row = [share, beta, ess(beta)]
            y = np.array([evaluation[t-30, m-5, 2]])
            for weights in [np.full(30, 1./30), p]:
                row.append(weights @ outcome)
                row.extend(assess(outcome, weights, y)[0, ::3])
            forecast.append(row)
            equal(take(lines, "outlook"), np.r_[row, np.column_stack((dice, outcome, p)).ravel()])
    f = np.array(forecast).reshape(24, 3, -1)
    print("Mean dry share, concentration, effective size", np.round(f[:, :, :3].mean(axis=(0, 1)), 5))
    print("Prior mask, mean area, probability, CRPS, Brier", np.round(f[:, :, 3:7].mean(axis=(0, 1)), 7))
    print("Similarity weights, same metrics", np.round(f[:, :, 7:].mean(axis=(0, 1)), 7))
    rng = np.random.default_rng(111)
    blocks = rng.integers(0, 24, size=(60000, 8))
    index = ((blocks[:, :, None]+np.arange(3)) % 24).reshape(60000, 24)
    for name, losses in [("mask minus paired", f[:, :, 5:7]-evaluation[:, :, [6, 9]]),
                         ("kernel minus mask", f[:, :, 9:11]-f[:, :, 5:7])]:
        diff = losses.mean(axis=1)
        boot = diff[index].mean(axis=1)
        print(name, "CRPS and Brier, differences and intervals", diff.mean(axis=0),
              np.quantile(boot, [.025, .975], axis=0))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cache", type=Path, required=True)
    parser.add_argument("--binary", type=Path, required=True)
    parser.add_argument("--fetch", action="store_true")
    parser.add_argument("--release", default=RELEASE, help="NOAA version date YYYYMMDD")
    args = parser.parse_args()
    if not re.fullmatch("[0-9]{8}", args.release):
        raise ValueError("Expected an eight-digit release date")
    if args.release != RELEASE:
        print("Using another release with unpinned divisional-file digests. Record hashes for reproduction.")
    args.cache.mkdir(parents=True, exist_ok=True)
    ids, area, edges = polygons(source(args, BOUNDARIES))
    pr = record(source(args, f"climdiv-pcpndv-v1.0.0-{args.release}"), ids, 1)
    tx = record(source(args, f"climdiv-tmaxdv-v1.0.0-{args.release}"), ids, 27)
    lines = run(args.binary.resolve(), area, edges, tx, pr)
    for lag in [1, 0]:
        print(f"\nPrecipitation ending {lag} months earlier")
        heat, deficit = margins(lines, tx, pr, lag)
        compare_events(lines, area, edges, heat, deficit, 10000., .2)
        if lag:
            print("Sensitivity to any positive patch and temporal overlap")
            compare_events(lines, area, edges, heat, deficit, 0., 0.)
        evaluation = comparison(lines, area, heat, deficit)
        if lag:
            outlook(lines, area, heat, deficit, evaluation)
    if next(lines, None) is not None:
        raise ValueError("Unexpected output")
    print("All footprint comparisons passed.")


if __name__ == "__main__":
    main()
