"""Reconstruct two Arctic flights and compare the C++ budgets with NumPy.

Adapted from George, Luebke, Klingebiel, Mech and Ehrlich (2024),
doi:10.1594/PANGAEA.968900, CC BY 4.0. See ../arctic.md for the
exclusions, numerical methods and limits of interpretation.
"""

import argparse
from dataclasses import dataclass
from hashlib import sha256
from io import StringIO
from pathlib import Path
import subprocess

import h5py
import numpy as np
from pyproj import Geod
from scipy.spatial import ConvexHull


URL = "https://download.pangaea.de/dataset/968900/files/merged_HALO_P5_beta_v2.nc"
SHA256 = "ac31a71a836564585d80889ec828be4ae310d657d62f94ac3164f075ef461e6c"
EARTH = Geod(a=6371000, b=6371000)
TOP, BOTTOM = 30000., 95000.
GRAVITY = 9.80665
CENTER_TIME = 13.5 * 3600
LONGITUDE = {15: -2., 16: 14.}
RUNS = ("moving", "steady", "launch", "coarse", "strict")


@dataclass
class Profile:
    index: int
    launch: tuple
    rows: np.ndarray


def check(ok, message):
    if not ok:
        raise ValueError(message)


def obtain(cache):
    cache.mkdir(parents=True, exist_ok=True)
    path = cache / URL.split("/")[-1]
    content = path.read_bytes() if path.is_file() else subprocess.check_output(
        ["curl", "-fsSL", "--retry", "3", "--max-time", "300", "--proto", "=https", URL])
    check(sha256(content).hexdigest() == SHA256, "incorrect archive digest")
    if not path.exists():
        path.write_bytes(content)
    return path


def data(path):
    with h5py.File(path) as f:
        ts = f["launch_time"]
        obs = f["interpolated_time"]
        check(ts.attrs["units"] == b"seconds since 2022-03-22 09:04:04", "launch clock changed")
        check(obs.attrs["units"] == b"nanoseconds since 2022-03-22 09:08:50.750000128", "sample clock changed")
        initial = np.datetime64("2022-03-22T09:04:04")
        origin = np.datetime64("2022-03-22T09:08:50.750000128")
        takeoff = initial + ts[:].astype("timedelta64[s]")
        platforms = f["platform_id"][:]
        flights = {}
        for day in LONGITUDE:
            start = np.datetime64(f"2022-03-{day}")
            mask = (platforms == b"HALO") & (takeoff.astype("datetime64[D]") == start)
            profiles = []
            for i in np.flatnonzero(mask):
                fields = [f[key][i].astype(float) for key in ("p", "q", "u", "v", "lat", "lon")]
                time = (origin - start) / np.timedelta64(1, "s") + obs[i] * 1e-9
                matrix = np.column_stack([*fields, time])
                good = np.isfinite(matrix).all(axis=1)
                for key in ("m_p", "m_ta", "m_rh", "m_u", "m_v"):
                    good &= np.isin(f[key][i], [1, 2])
                rows = matrix[good]
                check(len(rows) >= 2 and np.all(np.diff(rows[:, 0]) < 0), "invalid pressure order")
                launch = (float(f["flight_lat"][i]), float(f["flight_lon"][i]),
                          float((takeoff[i] - start) / np.timedelta64(1, "s")))
                check(np.all((rows[:, 6] >= launch[2]) & (rows[:, 6] < launch[2]+1800)), "time mismatch")
                profiles.append(Profile(i, launch, rows))
            flights[day] = profiles
    check([len(v) for v in flights.values()] == [25, 23], "flight changed")
    return flights


def payload(flights):
    stream = StringIO()
    for day, profiles in flights.items():
        print(len(profiles), file=stream)
        for p in profiles:
            print(p.index, *p.launch, len(p.rows), file=stream)
            np.savetxt(stream, p.rows, fmt="%.17g")
        kept = [p for p in profiles if support(p)[-1] == 1]
        for vertices in polygons(kept, day):
            print(len(vertices), *vertices, file=stream)
    return stream.getvalue()


def parse(output):
    sizes = {"support": 2, "column": 2, "budget": 2, "level": 2, "delete": 2, "cov": 1, "area": 2,
             "prediction": 2, "blocks": 1}
    rows = {}
    for line in output.splitlines():
        label, *data = line.split()
        n = sizes[label]
        key = (label, *map(int, data[:n]))
        check(key not in rows, "duplicate output row")
        rows[key] = np.array(data[n:], dtype=float)
    return rows


def support(profile):
    p = profile.rows[:, 0]
    gaps = -np.diff(p)
    contact = -np.diff(np.clip(p, TOP, BOTTOM))
    skipped = contact[gaps > 1000].sum()
    covered = contact[gaps <= 1000].sum()
    return np.array([max(0, BOTTOM-p[0]), max(0, p[-1]-TOP), skipped,
                     gaps[contact > 0].max(), covered/(BOTTOM-TOP)])


def project(profile, day, launch=False, center=None):
    p, q, u, v, lat, lon, time = profile.rows.T
    if launch:
        lat, lon, time = (np.full_like(p, x) for x in profile.launch)
    # Independent azimuth implementation via PROJ on the same sphere.
    here, there = center or (74., LONGITUDE[day])
    az, back, distance = EARTH.inv(np.full_like(p, there), np.full_like(p, here), lon, lat)
    turn = np.deg2rad(az-back-180)
    x = distance*np.sin(np.deg2rad(az))
    y = distance*np.cos(np.deg2rad(az))
    east = u*np.cos(turn)+v*np.sin(turn)
    north = v*np.cos(turn)-u*np.sin(turn)
    return p[::-1], np.array([q, east, north, x, y, time])[:, ::-1]


def column(mapped):
    # Integrate exact cubics using Simpson panels with midpoint samples.
    p, values = mapped
    edges = np.r_[TOP, p[(TOP < p) & (p < BOTTOM)], BOTTOM]
    field = np.array([np.interp(edges, p, row) for row in values[:3]])
    q, u, v = np.stack((field[:, :-1], .5*(field[:, :-1]+field[:, 1:]), field[:, 1:]), axis=1)
    w = np.diff(edges) * np.array([1., 4., 1.])[:, None] * q / (6*GRAVITY)
    water = w.sum()
    east, north = (u*w).sum(), (v*w).sum()
    spread = np.sqrt(((u*u+v*v)*w).sum()/water - (east**2+north**2)/water**2)
    return np.array([water, east, north, east/water, north/water, spread])


def polygons(profiles, day):
    # Gnomonic projection maps great circles to straight lines.
    lat, lon, _ = np.array([p.launch for p in profiles]).T
    az, _, meters = EARTH.inv(np.full_like(lat, LONGITUDE[day]), np.full_like(lat, 74.), lon, lat)
    points = np.column_stack([np.sin(np.deg2rad(az)), np.cos(np.deg2rad(az))]) * np.tan(meters[:, None]/6371000)
    indices = np.arange(len(profiles))
    for sample in [indices] + [np.delete(indices, i) for i in indices]:
        yield sample[ConvexHull(points[sample]).vertices]


def boundary(profiles, day, rows):
    flows = np.array([column(project(p, day, center=p.launch[:2]))[1:3] for p in profiles])
    positions = np.array([p.launch for p in profiles])
    rates = []
    for trial, vertices in enumerate(polygons(profiles, day)):
        lat, lon, time = positions[vertices].T
        area, perimeter = EARTH.polygon_area_perimeter(lon, lat)
        check(area > 0, "expected a counterclockwise polygon")
        az, reverse, lengths = EARTH.inv(lon, lat, np.roll(lon, -1), np.roll(lat, -1))
        u, v = flows[vertices].T
        a = v*np.sin(np.deg2rad(az)) - u*np.cos(np.deg2rad(az))
        b = np.roll(u, -1)*np.cos(np.deg2rad(reverse)) - np.roll(v, -1)*np.sin(np.deg2rad(reverse))
        # Split each segment at internal zero crossings, then trapezoids.
        inward = outward = 0.
        for l, r, distance in zip(a, b, lengths):
            x = [0., l/(l-r), 1.] if l*r < 0 else [0., 1.]
            y = np.interp(x, [0., 1.], [l, r])
            inward += distance*np.trapezoid(np.maximum(0, y), x)
            outward += distance*np.trapezoid(np.maximum(0, -y), x)
        rate = (inward-outward)/area
        expected = [len(vertices), area, perimeter, lengths.max(), np.ptp(time), inward, outward, rate]
        np.testing.assert_allclose(rows.pop(("area", day, trial)), expected, rtol=2.e-10, atol=1.e-15)
        rates.append(3600*rate)
        if not trial:
            print(f"Hull {len(vertices)} vertices, {area/1e6:.1f} km², longest leg {lengths.max()/1e3:.2f} km,"
                  f" {np.ptp(time)/3600:.2f} h, convergence {3600*rate:.5f} mm/h")
    print("Redrawn hull range (mm/h)", np.round([min(rates[1:]), max(rates[1:])], 5))


def arrays(mapped, run):
    levels = np.linspace(BOTTOM, TOP, 14 if run == 3 else 131)
    fields = [[np.interp(levels, p, y) for y in values] for p, values in mapped]
    q, u, v, x, y, t = np.moveaxis(np.array(fields), 0, -1)
    cols = [np.ones_like(x), x/100000, y/100000]
    if run != 1:
        cols.append((t-CENTER_TIME)/3600)
    design = np.stack(cols, axis=2)
    responses = np.stack([q, u, v, q*u, q*v], axis=2)
    return levels, design, responses


def field(x, y):
    # Explicit SVD pseudoinverse on uncentered coordinates, independent
    # of the normalized pivoted QR used by the C++ implementation.
    inverse = np.linalg.pinv(x)
    b = inverse @ y
    q, u, v, east, north = b[:, 0, :].T
    dx, dy = b[:, 1]/100000, b[:, 2]/100000
    convergence = -dx[:, 3]-dy[:, 4]
    advection = -u*dx[:, 0]-v*dy[:, 0]
    mass = -q*(dx[:, 1]+dy[:, 2])
    terms = [q, east, north, convergence, advection, mass, convergence-advection-mass]
    if b.shape[1] == 4:
        tendency = b[:, 3, 0]/3600
        terms += [tendency, tendency-convergence]
    return b, np.column_stack(terms)


def design_stats(x):
    inverse = np.linalg.pinv(x)
    leverage = np.diagonal(x @ inverse, axis1=1, axis2=2).max(axis=1)
    center = (inverse[:, 0, :]**2).sum(axis=1)
    centered = x[:, :, 1:] - x[:, :, 1:].mean(axis=1, keepdims=True)
    correlation = centered / np.linalg.norm(centered, axis=1, keepdims=True)
    vif = np.diagonal(np.linalg.inv(correlation.transpose(0, 2, 1) @ correlation),
                      axis1=1, axis2=2).max(axis=1)
    radius = np.linalg.norm(x[:, :, 1:3], axis=2).max(axis=1)*100000
    return np.column_stack((leverage, center, vif, radius))


def integral(y, p):
    return np.sum((y[1:] + y[:-1]) * (-np.diff(p)/(2*GRAVITY))[:, None], axis=0)


def reference(mapped, run):
    p, x, y = arrays(mapped, run)
    _, terms = field(x, y)
    diagnostic = design_stats(x)
    deletions = []
    # Refit each deletion explicitly. Each held-out response uses its
    # own observed position and descent time along the column.
    for i in range(x.shape[1]):
        others = np.arange(x.shape[1]) != i
        b, subset = field(x[:, others], y[:, others])
        error = np.einsum("pi,pij->pj", x[:, i], b) - y[:, i]
        deletions.append(np.r_[integral(error[:, [0, 3, 4]], p), integral(subset, p)])
    deletions = np.array(deletions)
    rms = np.sqrt((deletions[:, :3]**2).mean(axis=0))
    total = np.r_[x.shape[1], integral(terms, p), diagnostic.max(axis=0), rms[0], np.hypot(*rms[1:])]
    return p, np.column_stack([terms, diagnostic]), total, deletions


def block_check(day, mapped, selected, rows):
    p, x, y = arrays(mapped, 0)
    times = [a.launch[2] for a in selected]
    n = len(times)
    labels = np.argsort(np.argsort(times, kind="stable"))*4//n
    error = np.empty((n, 3))
    baseline = np.empty_like(error)
    for group in range(4):
        held = labels == group
        b, _ = field(x[:, ~held], y[:, ~held])
        training_mean = y[:, ~held].mean(axis=1)
        for i in np.flatnonzero(held):
            prediction = np.einsum("pi,pij->pj", x[:, i], b)
            error[i] = integral((prediction-y[:, i])[:, [0, 3, 4]], p)
            baseline[i] = integral((training_mean-y[:, i])[:, [0, 3, 4]], p)
    observed = np.stack([rows.pop(("prediction", day, i)) for i in range(n)])
    np.testing.assert_allclose(observed, error, atol=1.e-11, rtol=1.e-9)
    values = [4]
    for array in (error, baseline):
        w, u, v = np.sqrt((array**2).mean(axis=0))
        values += [w, np.hypot(u, v)]
    np.testing.assert_allclose(rows.pop(("blocks", day)), values, rtol=1.e-10)
    print("Four time blocks, withheld RMS for moving fit and training means", np.round(values[1:], 4))


def verify(flights, rows):
    for day, profiles in flights.items():
        selected, columns = [], []
        for profile in profiles:
            stats = support(profile)
            np.testing.assert_allclose(rows.pop(("support", day, profile.index)), stats, atol=1.e-13, rtol=1.e-13)
            if stats[-1] < 1:
                print("Excluded archive row", profile.index, "coverage", round(stats[-1], 4))
                continue
            selected.append(profile)
            expected = column(project(profile, day))
            np.testing.assert_allclose(rows.pop(("column", day, profile.index)), expected, atol=1.e-10, rtol=1.e-11)
            columns.append(expected)
        columns = np.array(columns)
        check(len(columns) == (23 if day == 15 else 22), "unexpected profile selection")
        print(f"March {day} 2022. {len(columns)} of {len(profiles)} profiles")
        print("Median slab vapor (mm), median transport magnitude and maximum (kg/m/s)",
              np.round([np.median(columns[:, 0]), np.median(np.hypot(*columns[:, 1:3].T)),
                        np.hypot(*columns[:, 1:3].T).max()], 4))
        boundary(selected, day, rows)
        for run, name in enumerate(RUNS):
            mapped = [project(a, day, launch=run == 2) for a in selected if run != 4 or support(a)[3] <= 400]
            p, levels, total, deletions = reference(mapped, run)
            actual = rows.pop(("budget", day, run))
            np.testing.assert_allclose(actual, total, rtol=1.e-9, atol=2.e-14)
            print(name, len(mapped), "W, east, north", actual[1:4].round(4),
                  "convergence, advection, mass, mismatch[, tendency, residual] mm/h",
                  (actual[4:-6]*3600).round(5), "withheld RMS", actual[-2:].round(4))
            if run:
                continue
            block_check(day, mapped, selected, rows)
            print("Max leverage, center leverage, VIF, radius (km)",
                  np.r_[actual[-6:-3], actual[-3]/1000].round(4))
            checked = np.stack([rows.pop(("level", day, v)) for v in p])
            np.testing.assert_allclose(checked[:, :9], levels[:, :9], atol=1.e-18, rtol=1.e-9)
            np.testing.assert_allclose(checked[:, 9:], levels[:, 9:], atol=1.e-12, rtol=1.e-10)
            retained = np.stack([rows.pop(("delete", day, i)) for i in range(len(mapped))])
            np.testing.assert_allclose(retained, deletions, atol=2.e-14, rtol=1.e-9)
            n = len(retained)
            covariance = np.cov(deletions[:, 3:], rowvar=False) * (n - 1)**2/n
            measured = rows.pop(("cov", day)).reshape(9, 9)
            se = np.sqrt(np.diag(covariance))
            scaled = np.max(np.abs(covariance-measured)/np.outer(se, se))
            check(scaled < 1.e-9, "jackknife covariance disagreement")
            print("Jackknife SE of rates (mm/h)", (3600*se[3:]).round(5))
            print("Retained convergence range (mm/h)", (3600*np.array(
                [min(retained[:, 6]), max(retained[:, 6])])).round(5))
            j = (abs(retained[:, 6] - actual[4])).argmax()
            print("Most influential row", selected[j].index, "retained convergence",
                  round(float(3600*retained[j, 6]), 5))
    check(not rows, "unexpected output")
    print("Verified 48 coverage reports, 45 columns, 47 spherical polygons, 262 pressure regressions, 10 integrated budgets,"
          " 45 block predictions, 45 explicit profile deletions and 2 joint covariance matrices.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cache", required=True, type=Path)
    parser.add_argument("--binary", required=True, type=Path)
    args = parser.parse_args()
    flights = data(obtain(args.cache))
    text = subprocess.check_output([str(args.binary.resolve())], input=payload(flights), text=True)
    verify(flights, parse(text))


if __name__ == "__main__":
    main()
