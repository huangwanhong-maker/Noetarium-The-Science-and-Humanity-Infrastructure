"""Check the Melbourne example. Requires NumPy, SciPy, Pillow and scikit-image."""

import argparse
import hashlib
import io
from pathlib import Path
import subprocess
from urllib.request import urlopen

import numpy as np
from PIL import Image
from scipy.ndimage import binary_propagation, generate_binary_structure
from skimage.morphology import reconstruction


URL = "https://s3.amazonaws.com/elevation-tiles-prod/terrarium/13/7393/5027.png"
DIGEST = "f7e726a1256316d4bc20cf5be232f0fcd95b5c4b71ca3c8f3097e2346eae3bd2"


def tile(path=None):
    if path:
        raw = Path(path).read_bytes()
    else:
        with urlopen(URL, timeout=45) as response:
            raw = response.read()
    if hashlib.sha256(raw).hexdigest() != DIGEST:
        raise ValueError("Different source tile, verify the source before comparing")
    rgb = np.asarray(Image.open(io.BytesIO(raw)).convert("RGB"), dtype=float)
    if rgb.shape != (256, 256, 3):
        raise ValueError("expected 256 by 256 pixels")
    return rgb@np.array([256, 1, 1/256])-32768


def areas():
    dlon = 2*np.pi/(8192*256)
    lat = np.arctan(np.sinh(np.pi-(5027*256+np.arange(257))*dlon))
    band = -6371008.8**2*dlon*np.diff(np.sin(lat))
    return np.broadcast_to(band[:, None], (256, 256))


def run(binary, z):
    report = subprocess.check_output([binary], input=" ".join(map(str, z.flat)), text=True)
    output = {4: {}, 8: {}}
    for line in report.splitlines():
        degree, name, vals = line.split(maxsplit=2)
        output[int(degree)].setdefault(name, []).append(np.fromstring(vals, sep=" "))
    return output


def sources(z):
    rim = np.ones_like(z, dtype=bool)
    rim[1:-1, 1:-1] = False
    return (z <= 0) & rim


def check(binary, z):
    seed = sources(z)
    area = areas()
    print(f"{seed.sum()} sources, {area.sum()/1e6:.6f} km²")
    for degree, report in run(binary, z).items():
        if {k: len(v) for k, v in report.items()} != {"levels": 1, "curve": 12, "bound": 2, "closure": 3}:
            raise ValueError("incomplete report")
        stencil = generate_binary_structure(2, degree//4)
        levels = reconstruction(np.where(seed, z, z.max()), z, method="erosion", footprint=stencil)
        np.testing.assert_array_equal(report["levels"][0], levels.ravel())

        def reached(stage, blocked=None):
            low = z <= stage
            if blocked is not None:
                low.flat[blocked] = False
            return binary_propagation(seed & low, structure=stencil, mask=low)

        def extent(mask, stage):
            return [mask.sum(), area[mask].sum(), (area[mask]*(stage-z[mask])).sum()]

        print("degree stage  elevation-only km²   connected km²    connected million m³")
        for row in report["curve"]:
            h = row[0]
            wet = reached(h)
            np.testing.assert_array_equal(wet, levels <= h)
            expected = extent(z <= h, h) + extent(wet, h)
            np.testing.assert_allclose(row[1:], expected, rtol=2e-9, atol=1e-7)
            print(f"{degree:6} {h:5.1f} {row[2]/1e6:19.5f} {row[5]/1e6:15.5f} {row[6]/1e6:23.5f}")
        for is_upper, a, v in report["bound"]:
            h = 3 if is_upper else 1
            np.testing.assert_allclose([a, v], extent(reached(h), h)[1:], rtol=2e-9)
        for h, cell, count, weight, total, bridges in report["closure"]:
            before = reached(h)
            delta = before & ~reached(h, int(cell))
            delta.flat[int(cell)] = False
            np.testing.assert_allclose([count, weight, total],
                                       [delta.sum(), area[delta].sum(), area[before].sum()], rtol=2e-9)
            print(f"stage {h:g}, {bridges:g} bridges, largest extra loss {count:g} cells / {weight/1e4:.3f} ha")
    print("131072 thresholds, 24 curves, 4 endpoints and 6 closure effects verified")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("binary")
    parser.add_argument("--tile", help="Local PNG. Otherwise read the tile from AWS in memory")
    args = parser.parse_args()
    check(args.binary, tile(args.tile))
