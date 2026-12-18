"""Reproduce a geographic remapping experiment on one day of NOAA OISST v2.1."""
import argparse
import hashlib
from pathlib import Path
import subprocess

import h5py
import numpy as np

URL = ("https://www.ncei.noaa.gov/data/sea-surface-temperature-optimum-interpolation/"
       "v2.1/access/avhrr/202407/oisst-avhrr-v02r01.20240704.nc")
SHA = "dd3b93eba92397b52fdf438fe8d2eceeae2054934dfe436f02bf531347cc51c0"
CACHE = Path(__file__).resolve().parents[4] / "build/earth-next/remap/summer.nc"


def read(path, fetch):
    if fetch and not path.exists():
        path.parent.mkdir(parents=True, exist_ok=True)
        temp = path.with_suffix(".part")
        subprocess.run(["curl", "-fsSL", "--retry", "2", "--max-time", "120", URL, "-o", temp], check=True)
        if hashlib.sha256(temp.read_bytes()).hexdigest() != SHA:
            raise ValueError("Unexpected OISST download")
        temp.replace(path)
    if hashlib.sha256(path.read_bytes()).hexdigest() != SHA:
        raise ValueError("Unexpected OISST file. Check product and revision.")
    with h5py.File(path) as data:
        np.testing.assert_array_equal(data["lon"][:], .125 + np.arange(1440) / 4)
        np.testing.assert_array_equal(data["lat"][:], -89.875 + np.arange(720) / 4)
        arrays = []
        for name in ("sst", "err"):
            band = data[name]
            np.testing.assert_equal(band.shape, (1, 1, 720, 1440))
            np.testing.assert_equal(band.attrs["_FillValue"].item(), -999)
            np.testing.assert_equal(band.attrs["add_offset"].item(), 0)
            np.testing.assert_allclose(band.attrs["scale_factor"].item(), .01)
            arrays.append(band[0, 0])
        np.testing.assert_array_equal(arrays[0] == -999, arrays[1] == -999)
        return arrays


def sector_areas():
    # Numerical integration in geodetic latitude. Each native cell is
    # 0.25° wide. All coarse edges in latitude are native edges here.
    nodes, weights = np.polynomial.legendre.leggauss(8)
    phi = np.deg2rad(-89.875 + np.arange(720)[:, None] / 4 + nodes / 8)
    f = 1 / 298.257223563
    w2 = 1 - (2 * f - f * f) * np.sin(phi) ** 2
    curvature = 6378137. ** 2 * (1 - f) ** 2 / w2 ** 2
    return (curvature * np.cos(phi)) @ weights * np.deg2rad(.125) * np.deg2rad(.25)


def reference(s, err):
    mask = s != -999
    x = np.where(mask, s, 0) / 100.
    area = sector_areas()[:, None]
    valid = mask * area
    # Coarse cell west edges are 0.1° east of native boundaries. Sum
    # blocks aligned at -180°, remove 40% of their first column and
    # add 40% of the next block's first column, with cyclic indexing.
    def block(a):
        tiled = np.roll(a, 720, axis=1).reshape(36, 20, 72, 20)
        edge = tiled[:, :, :, 0].sum(axis=1)
        return tiled.sum(axis=(1, 3)) + .4 * (np.roll(edge, -1, axis=1) - edge)

    full = block(np.broadcast_to(area, s.shape))
    covered = block(valid)
    integral = block(x * valid)
    warm = block((s >= 2800) * valid)
    pacific = np.s_[340:380, 680:760]
    w = valid[pacific] / valid[pacific].sum()
    load = w * err[pacific] / 100.
    scalar = {
        "pixels": mask.sum(), "plain_mean": x[mask].mean(), "area_km2": valid.sum() / 1e6,
        "mean_c": np.sum(x * valid) / valid.sum(),
        "warm_km2": warm.sum() / 1e6, "warm_coarse": covered[integral >= 28 * covered].sum() / 1e6,
        "empty_cells": (covered == 0).sum(), "pacific_mean": np.sum(w * x[pacific]),
        "independent_sd": np.linalg.norm(load), "shared_sd": load.sum()
    }
    return scalar, (full, covered, integral, warm)


def evaluate(binary, s, err):
    table = b"".join(b"%d %d\n" % row for row in zip(s.ravel(), err.ravel()))
    rows = subprocess.run([binary], input=table, check=True, stdout=subprocess.PIPE).stdout.splitlines()
    cells, scalar = [], {}
    for row in rows:
        key, *rest = row.decode().split()
        if key == "cell":
            if int(rest[0]) != len(cells):
                raise ValueError("Unexpected row order")
            cells.append(list(map(float, rest[1:])))
        else:
            scalar[key] = float(rest[0])
    return scalar, np.asarray(cells).T.reshape(5, 36, 72)


def audit(s, err, output, cells):
    expected, maps = reference(s, err)
    for key, value in expected.items():
        np.testing.assert_allclose(output[key], value, rtol=1e-12, atol=2e-14, err_msg=key)
    for name in ("mean_coarse", "mean_linear"):
        np.testing.assert_allclose(output[name], expected["mean_c"], rtol=1e-13)
    for column, array in zip((0, 1, 2, 4), maps):
        np.testing.assert_allclose(cells[column], array, rtol=2e-12, atol=0.01)
    if np.any(cells[4] < 0) or np.any(cells[4] > cells[1] + .001):
        raise ValueError("Invalid warm area")
    positive = cells[1] > 0
    observed = cells[3][positive] / cells[1][positive]
    if observed.min() < s[s != -999].min() / 100. - 1e-12 or observed.max() > s.max() / 100. + 1e-12:
        raise ValueError("Unexpected new extremum")
    np.testing.assert_allclose(output["warm_linear"], cells[1][positive][observed >= 28].sum() / 1e6)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("program", type=Path)
    parser.add_argument("--cache", type=Path, default=CACHE)
    parser.add_argument("--fetch", action="store_true", help="Fetch missing data from NOAA")
    args = parser.parse_args()
    s, err = read(args.cache, args.fetch)
    output, cells = evaluate(args.program.resolve(), s, err)
    audit(s, err, output, cells)
    for key, value in output.items():
        print(f"{key:20} {value:.12g}")
    print("Verified 4 quantities in each of 2592 cells against direct aggregation and quadrature.")


if __name__ == "__main__":
    main()
