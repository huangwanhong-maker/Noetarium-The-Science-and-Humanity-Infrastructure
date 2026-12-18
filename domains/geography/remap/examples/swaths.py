"""Compare two TROPOMI passes on their common geographic support.

Contains modified Copernicus Sentinel-5P TROPOMI data (2023), processed
by KNMI. See ../swaths.md for attribution, methods and limitations.
"""
import argparse
import hashlib
from pathlib import Path
import subprocess
import tempfile

import h5py
import numpy as np
from pyproj import Geod, Proj
import shapely

BASE = "https://d1qb6yzwaaq4he.cloudfront.net/tropomi/no2_europe/2023/06/"
FILES = (
    (20, 182730752, 262546022, "atmospheric-retrieval/member.nc",
     "eef141d91593e9f8bd50d66b8954b9e0ae2ff63bff2341f3028be15cf1249ef6"),
    (21, 178626560, 260490396, "swaths/day2.nc",
     "2ee849d6084ecc637fe82837be8fbdc7b4d2d0da367922ae3f307fa8687639c2"),
)
CACHE = Path(__file__).resolve().parents[4] / "build/earth-next"
REGION = np.array([[23.22, 37.48], [24.22, 37.48], [24.22, 38.48], [23.22, 38.48]])
R = 6371.0088
PROJ = Proj(proj="gnom", R=R, lat_0=37.98, lon_0=23.72)
GEOD = Geod(a=R, b=R)


def verify(path, sha):
    h = hashlib.sha256()
    with path.open("rb") as src:
        for block in iter(lambda: src.read(1048576), b""):
            h.update(block)
    if h.hexdigest() != sha:
        raise ValueError(f"Unexpected orbit file {path}")


def prepare(cache, spec, fetch):
    day, start, end, local, sha = spec
    dest = cache / local
    if fetch and not dest.exists():
        dest.parent.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(dir=dest.parent) as temp:
            raw = Path(temp) / "orbit.nc"
            subprocess.run(["curl", "--fail", "--silent", "--show-error", "--location",
                            "--max-time", "600", "--max-filesize", str(end-start+1),
                            "--range", f"{start}-{end}", "--output", raw,
                            BASE + f"tropomi_no2_cams_202306{day}.tar"], check=True)
            verify(raw, sha)
            raw.replace(dest)
    verify(dest, sha)
    return dest


def project(points):
    lon, lat = np.moveaxis(points, -1, 0)
    return shapely.polygons(np.stack(PROJ(lon, lat), axis=-1))


def observations(path, visit):
    with h5py.File(path) as src:
        data = src["PRODUCT"]
        geo = data["SUPPORT_DATA/GEOLOCATIONS"]
        lat = np.asarray(geo["latitude_bounds"][0], float)
        lon = np.asarray(geo["longitude_bounds"][0], float)
        qa = data["qa_value"]
        np.testing.assert_allclose(qa.attrs["scale_factor"].item(), .01)
        np.testing.assert_equal(qa.attrs["_FillValue"].item(), 255)
        mask = ((lat.min(axis=2) < 39) & (lat.max(axis=2) > 37) &
                (lon.min(axis=2) < 25) & (lon.max(axis=2) > 22) &
                (qa[0] > 75) & (qa[0] <= 100))
        band = "nitrogendioxide_tropospheric_column"
        for name in (band, band + "_precision"):
            z = data[name]
            mask &= np.isfinite(z[0]) & (z[0] != z.attrs["_FillValue"].item())
        mask &= data[band + "_precision"][0] > 0
        # A generous geographic prefilter keeps a margin around the target.
        # Both solvers receive all of these footprints, including misses.
        corners = np.stack([lon[mask], lat[mask]], axis=2)
        x = np.asarray(data[band][0][mask], float) * 1.e6
        sd = np.asarray(data[band + "_precision"][0][mask], float) * 1.e6
        return np.column_stack([np.full(len(x), visit), x, sd, corners.reshape(-1, 8)])


def calculate(program, rows):
    lines = [str(len(rows))]
    for day, *fields in rows:
        lines.append(str(int(day)) + " " + " ".join(f"{x:.17g}" for x in fields))
    proc = subprocess.run([program], input="\n".join(lines) + "\n", text=True,
                          stdout=subprocess.PIPE, check=True)
    values, zones = {}, {}
    for line in proc.stdout.splitlines():
        key, number, *indices = line.split()
        if key == "zone":
            members = tuple(map(int, indices))
            if members in zones:
                raise ValueError("Repeated group")
            zones[members] = float(number)
        else:
            values[key] = float(number)
    return values, zones


def angle(poly):
    def ring(loop):
        lon, lat = PROJ(*loop.xy, inverse=True)
        return abs(GEOD.polygon_area_perimeter(lon, lat)[0]) / R**2
    return ring(poly.exterior) - sum(map(ring, poly.interiors))


def arrangement(rows, *, retain=None):
    # Independent gnomonic overlay. Each minor arc projects to a line.
    # Node all edges at once, polygonize, index by an interior witness
    # and return each face to the sphere for geodesic area integration.
    window = project(REGION)
    pixels = project(rows[:, 3:].reshape(-1, 4, 2))
    if not shapely.is_valid(pixels).all():
        raise ValueError("invalid pixel geometry")
    selected = pixels[shapely.intersects(pixels, window)]
    index = shapely.STRtree(pixels)
    edges = np.append(shapely.boundary(selected), window.boundary)
    faces = shapely.get_parts(shapely.polygonize([shapely.union_all(edges)]))
    zones = {}
    for face in faces:
        where = face.representative_point()
        if not window.covers(where):
            continue
        ids = tuple(sorted(index.query(where, predicate="within")))
        zones[ids] = zones.get(ids, 0.) + angle(face)
        if retain is not None:
            retain.append((ids, face))
    return zones


def average(rows, grouped, precision=False):
    visits, x, sd = rows[:, :3].T
    a = np.zeros((2, len(x)))
    common = np.zeros_like(a)
    squares = 0.
    for ids, area in grouped.items():
        ids = np.asarray(ids, int)
        w = np.equal.outer([1, 2], visits[ids]).astype(float)
        if precision:
            w /= sd[ids]**2
        normalizer = w.sum(axis=1, keepdims=True)
        w /= np.where(normalizer > 0, normalizer, 1.)
        a[:, ids] += area * w
        if (normalizer > 0).all():
            common[:, ids] += area * w
            squares += area * np.diff(w @ x[ids]).item() ** 2
    total = common[0].sum()
    change = (common[1] - common[0]) / total
    if precision:
        return {"precision_difference": change @ x}
    return {
        "region_km2": angle(project(REGION)) * R**2, "residual_km2": 0.,
        "day1_km2": a[0].sum() * R**2, "day2_km2": a[1].sum() * R**2,
        "common_km2": total * R**2,
        "union_km2": sum(v for ids, v in grouped.items() if ids) * R**2,
        "summed_km2": sum(v * len(ids) for ids, v in grouped.items()) * R**2,
        "day1": a[0] @ x / a[0].sum(), "day2": a[1] @ x / a[1].sum(),
        "common1": common[0] @ x / total, "common2": common[1] @ x / total,
        "difference": change @ x, "rms": np.sqrt(squares / total),
        "independent_sd": np.linalg.norm(change * sd)
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("program", type=Path)
    parser.add_argument("--cache", type=Path, default=CACHE)
    parser.add_argument("--fetch", action="store_true")
    args = parser.parse_args()
    rows = np.vstack([observations(prepare(args.cache, f, args.fetch), i)
                      for i, f in enumerate(FILES, 1)])
    values, zones = calculate(args.program.resolve(), rows)
    expected = arrangement(rows)
    worst = max(abs(zones.get(ids, 0.) - expected.get(ids, 0.)) for ids in zones.keys() | expected.keys())
    print(f"{len(rows)} candidates, {len(zones)} membership sets, largest area difference {worst*R**2*1e6:.6g} m²")
    if worst * R**2 > 1e-7:
        raise ValueError("Mismatch in a coverage zone")
    reference = {**average(rows, expected), **average(rows, expected, True)}
    for key, value in reference.items():
        print(f"{key:22} {values[key]:.12g}")
        np.testing.assert_allclose(values[key], value, rtol=3e-9, atol=1e-8, err_msg=key)


if __name__ == "__main__":
    main()
