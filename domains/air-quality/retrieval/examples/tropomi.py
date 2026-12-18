"""Check a TROPOMI NO2 overpass with independent NumPy computations.

Data are the KNMI/CAMS European extension of Copernicus Sentinel-5P
TROPOMI orbit 29454. See ../README.md for attribution and restrictions.
"""
import argparse
from hashlib import sha256
from pathlib import Path
import subprocess
import tempfile
import shutil

import h5py
import numpy as np
from pyproj import Transformer
import shapely

URL = ("https://d1qb6yzwaaq4he.cloudfront.net/tropomi/no2_europe/"
       "2023/06/tropomi_no2_cams_20230620.tar")
# Contiguous member of the uncompressed daily tar archive, end inclusive.
START, END = 182730752, 262546022
SHA256 = "eef141d91593e9f8bd50d66b8954b9e0ae2ff63bff2341f3028be15cf1249ef6"


def check(stream):
    digest = sha256()
    for block in iter(lambda: stream.read(1 << 20), b""):
        digest.update(block)
    if digest.hexdigest() != SHA256:
        raise ValueError("Expected the exact orbit 29454 European file, check the archive release")


def prepare(filename, fetch):
    if fetch and not filename.exists():
        filename.parent.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryFile(dir=filename.parent) as f:
            subprocess.run(["curl", "--fail", "--show-error", "--silent", "--location",
                            "--max-time", "600", "--range", f"{START}-{END}",
                            "--max-filesize", str(END-START+1), URL], stdout=f, check=True)
            f.seek(0)
            check(f)
            f.seek(0)
            with filename.open("xb") as out:
                shutil.copyfileobj(f, out)
    with filename.open("rb") as f:
        check(f)


def region(product):
    # Eastings and northings on the European equal-area map. Preselect
    # pixels in a generous geographic box before projecting their corners.
    geo = product["SUPPORT_DATA/GEOLOCATIONS"]
    lat = np.asarray(geo["latitude_bounds"][0], float)
    lon = np.asarray(geo["longitude_bounds"][0], float)
    nearby = ((lat.min(axis=2) < 40) & (lat.max(axis=2) > 36)
              & (lon.min(axis=2) < 26) & (lon.max(axis=2) > 21))
    project = Transformer.from_crs("EPSG:4326", "EPSG:3035", always_xy=True)
    x, y = project.transform(lon[nearby], lat[nearby])
    cx, cy = project.transform(23.72, 37.98)
    box = shapely.box(cx-50000, cy-50000, cx+50000, cy+50000)
    pixels = shapely.polygons(np.stack([x, y], axis=-1))
    if not np.all(shapely.is_valid(pixels)):
        raise ValueError("Review degenerate footprints")
    intersection = shapely.intersection(pixels, box)
    area = shapely.area(pixels)/1.e6
    overlap = shapely.area(intersection)/1.e6
    if np.max(overlap-area) > 1.e-8:
        raise ValueError("Invalid overlap")
    overlap = np.minimum(overlap, area)
    keep = overlap > 0
    match = np.zeros(nearby.shape, bool)
    match[nearby] = keep
    return match, area[keep], overlap[keep], intersection[keep]


def interfaces(product, field):
    bounds = np.asarray(product[field][:], float)
    np.testing.assert_array_equal(bounds[1:, 0], bounds[:-1, 1])
    return np.r_[bounds[:, 0], bounds[-1, 1]]


def compare(product, exe):
    mask, area, overlap, clipped = region(product)
    a = interfaces(product, "tm5_constant_a")
    b = interfaces(product, "tm5_constant_b")
    np.testing.assert_array_equal(product["layer"][:], np.arange(len(a)-1))
    qa = product["qa_value"][0][mask]
    time = product["delta_time"][0][np.nonzero(mask)[0]] // 1000
    valid = np.ones(len(qa), bool)

    def field(name, scale=1.):
        dataset = product[name]
        values = dataset[0]
        if values.ndim == 1:
            values = np.broadcast_to(values, mask.shape)
        raw = values[mask]
        fill = dataset.attrs["_FillValue"].item()
        ok = np.isfinite(raw) & (raw != fill)
        valid[:] &= ok.reshape(len(valid), -1).all(axis=1)
        return raw.astype(float) * scale

    detail = "SUPPORT_DATA/DETAILED_RESULTS/"
    no2 = "nitrogendioxide_tropospheric_column"
    original = field(no2, 1.e6)
    precision = field(no2+"_precision", 1.e6)
    published = field(no2+"_CAMS_apriori_Europe", 1.e6)
    total = field("air_mass_factor_total")
    trop = field("air_mass_factor_troposphere")
    cams = field("air_mass_factor_troposphere_CAMS_apriori_Europe")
    slant = field(detail+"nitrogendioxide_slant_column_density", 1.e6)
    stripe = field(detail+"nitrogendioxide_slant_column_density_stripe_amplitude", 1.e6)
    strato = field(detail+"nitrogendioxide_stratospheric_column", 1.e6)
    upper = field(detail+"air_mass_factor_stratosphere")
    ps = field("SUPPORT_DATA/INPUT_DATA/surface_pressure")
    top = field("tm5_tropopause_layer_index")
    kernel = field("averaging_kernel")
    valid &= (trop > 0) & (cams > 0) & (upper > 0) & (total > 0) & (ps > 0)
    valid &= (top >= 0) & (top < len(a)-1) & (precision >= 0)
    eligible = valid & (qa > 75) & (qa <= 100)
    ids = np.flatnonzero(eligible)
    rows = []

    def offer(*entries):
        rows.append(" ".join(map(str, entries)))

    offer(len(a)-1)
    offer(*a)
    offer(*b)
    offer(len(qa))
    for i in range(len(qa)):
        offer(time[i], area[i], overlap[i], qa[i], int(valid[i]))
    for i in ids:
        offer(i, original[i], precision[i], total[i], trop[i], cams[i], slant[i],
              stripe[i], strato[i], upper[i], ps[i], int(top[i]), *kernel[i])
    result = subprocess.check_output([exe.resolve()], input="\n".join(rows)+"\n", text=True)
    lines = [line.split() for line in result.splitlines()]
    actual = np.asarray([line[1:] for line in lines if line[0] == "pixel"], float)
    summary = np.asarray(lines[-1][1:], float)
    np.testing.assert_array_equal(actual[:, 0], ids)

    # NumPy reference. Integrate a piecewise-constant kernel on each
    # pressure band using its cumulative integral from space downward.
    pressure = a[None, :] + ps[ids, None]*b[None, :]
    sensitivity = kernel[ids]*total[ids, None]/trop[ids, None]
    sensitivity[np.arange(kernel.shape[1]) > top[ids, None]] = 0.
    amounts = sensitivity*(pressure[:, :-1]-pressure[:, 1:])
    integral = np.column_stack([np.zeros(len(ids)), np.cumsum(amounts[:, ::-1], axis=1)])
    pulse = []
    for px, curve, surface in zip(pressure, integral, ps[ids]):
        levels = np.interp(np.array([.4, .5, .9, 1.])*surface, px[::-1], curve)
        pulse.append([(levels[3]-levels[2])/(.1*surface), (levels[1]-levels[0])/(.1*surface)])
    separated = ((slant[ids]-stripe[ids])-upper[ids]*strato[ids])/trop[ids]
    updated = original[ids]*trop[ids]/cams[ids]
    expected = np.column_stack([separated, updated, pulse])
    np.testing.assert_allclose(actual[:, 1:], expected, rtol=0., atol=1.e-10)
    w = overlap[ids]/overlap[ids].sum()
    sigma = np.linalg.norm(w*precision[ids])
    stats = np.r_[len(ids), overlap[ids].sum(), overlap[ids].sum()/overlap.sum(),
                  1./(w@w), w@original[ids], w@expected, sigma, np.hypot(sigma, 1.)]
    np.testing.assert_allclose(summary, stats, rtol=1.e-12, atol=1.e-10)
    print("intersecting, QA pass, complete QA pass, negative retained", len(qa),
          np.sum((qa > 75) & (qa <= 100)), len(ids), np.sum(original[ids] < 0))
    print("time range (UTC seconds after midnight)", time[ids].min(), time[ids].max())
    print("input and used unique area (km²)", shapely.union_all(clipped).area/1.e6,
          shapely.union_all(clipped[ids]).area/1.e6)
    print("max C++ / independent numerical error", np.max(abs(actual[:, 1:]-expected)))
    print("summary", np.round(stats, 8))
    print("archived CAMS-adjusted mean", w@published[ids])

    # These archive fields are stored separately at reduced precision.
    # The two consistency bounds below are regression checks for this
    # fixed orbit and region, entirely separate from the numerical check.
    if product[no2].attrs["QuantizeGranularBitRoundNumberOfSignificantDigits"].item() != 3:
        raise ValueError("unexpected archive precision")
    for label, prediction, delivered in [("slant", separated, original[ids]),
                                         ("changed AMF", updated, published[ids])]:
        err = np.abs(prediction-delivered)
        print(label, "absolute archive residuals (median, 95th percentile, max)",
              np.percentile(err, [50, 95, 100]))
        if np.percentile(err, 95) > .75 or err.max() > 2.:
            raise ValueError("archived retrieval identity outside example tolerance")
    return clipped[ids], original[ids], actual[:, 2], actual[:, 3:5], w


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("orbit", type=Path)
    parser.add_argument("exe", type=Path)
    parser.add_argument("--fetch", action="store_true")
    args = parser.parse_args()
    prepare(args.orbit, args.fetch)
    with h5py.File(args.orbit, "r") as archive:
        compare(archive["PRODUCT"], args.exe)
