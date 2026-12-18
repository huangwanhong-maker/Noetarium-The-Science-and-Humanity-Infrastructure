"""Optional independent Sentinel-2 check for a fixed Melbourne COG window.

Downloads seven small windows via the repository's GeoTIFF range reader. Writes
nothing unless --cache or --output is set. The C++ check executable consumes text on stdin.
"""

import argparse
from concurrent.futures import ThreadPoolExecutor
import io
from pathlib import Path
import subprocess
import sys

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[4]))
from data.acquisition import stac
from data.formats import tiff

ITEM = "S2A_55HCU_20200316_0_L2A"
URL = "https://earth-search.aws.element84.com/v1/collections/sentinel-2-l2a/items/" + ITEM
BANDS = ["blue", "green", "red", "nir08", "swir16", "swir22", "scl"]
BOX = (320600, 5810200, 323160, 5812760)  # EPSG:32755, 128 x 128 at 20 metres


def fetch():
    item = stac.request_json(URL)
    if item["id"] != ITEM or item["properties"]["s2:processing_baseline"] != "02.14":
        raise ValueError("unexpected item or processing baseline")

    def read(key):
        band = stac.raster_band(item, key)
        if key != "scl" and (band["scale"] != .0001 or band.get("offset", 0) != 0 or band["nodata"] != 0):
            raise ValueError("unexpected calibration")
        tif = tiff.GeoTIFF.url(stac.asset_href(item, key))
        dn, transform = tif.read_box(*BOX)
        size = 10 if key in BANDS[:3] else 20
        if tif.epsg != 32755 or transform != (BOX[0], size, BOX[3], size):
            raise ValueError("misaligned input grid")
        if size == 10:
            # Propagate any fill and quantize the area average to the nearest DN.
            block = dn.reshape(128, 2, 128, 2)
            dn = np.where(block.min(axis=(1, 3)), np.rint(block.mean(axis=(1, 3))), 0)
        return dn.astype(np.int32).ravel()

    with ThreadPoolExecutor(max_workers=4) as pool:
        return np.column_stack(list(pool.map(read, BANDS)))


def reference(pixels):
    blue, green, red, nir, swir1, swir2 = pixels[:, :6].T / 10000
    valid = np.isin(pixels[:, 6], [4, 5, 6]) & np.all((pixels[:, :6] > 0) & (pixels[:, :6] <= 10000), axis=1)

    def ratio(a, b):
        return np.divide(a, b, out=np.full_like(a, np.nan), where=valid & (b > 1e-6))

    def diff(a, b):
        return ratio(a - b, a + b)

    return np.column_stack([valid, diff(nir, red), ratio(2.5 * (nir - red), 1 + nir + 6*red - 7.5*blue),
                            diff(nir, swir1), diff(nir, swir2), diff(green, nir), diff(green, swir1)])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("--cache", type=Path, help="optional cache directory in the ignored build tree")
    parser.add_argument("--output", type=Path, help="optional derived CSV for local plotting, EPSG:32755")
    args = parser.parse_args()
    cache = args.cache / (ITEM + "-melbourne.npy") if args.cache else None
    if cache and cache.exists():
        pixels = np.load(cache, allow_pickle=False)
    else:
        pixels = fetch()
        if cache:
            cache.parent.mkdir(parents=True, exist_ok=True)
            np.save(cache, pixels)
    if pixels.shape != (128**2, 7):
        raise ValueError("unexpected Melbourne window dimensions")
    stream = io.StringIO()
    np.savetxt(stream, pixels, fmt="%d")
    result = subprocess.run([args.executable.resolve(), "--scene"], input=stream.getvalue(), text=True,
                            check=True, stdout=subprocess.PIPE)
    measured = np.loadtxt(io.StringIO(result.stdout))
    np.testing.assert_allclose(measured, reference(pixels), atol=2e-13, rtol=1e-12, equal_nan=True)
    print(f"{ITEM} passed {len(pixels)} pixels, {measured[:, 0].sum():.0f} clear, "
          f"mean NDVI {np.nanmean(measured[:, 1]):.9f}")
    if args.output:
        # Centre coordinates, calibrated spectra (including flagged cells) and
        # screened C++ indices. North to south, then west to east within each row.
        row, col = np.divmod(np.arange(len(pixels)), 128)
        xy = np.column_stack([BOX[0] + 10 + 20 * col, BOX[3] - 10 - 20 * row])
        rho = np.where(pixels[:, :6] > 0, pixels[:, :6] / 10000, np.nan)
        data = np.column_stack([xy, pixels[:, 6], rho, measured])
        header = "easting,northing,scl,blue,green,red,nir,swir1,swir2,clear,ndvi,evi,ndmi,nbr,ndwi,mndwi"
        args.output.parent.mkdir(parents=True, exist_ok=True)
        np.savetxt(args.output, data, fmt="%.12g", delimiter=",", header=header, comments="")
        print(f"Contains modified Copernicus Sentinel data (2020). {URL}")


if __name__ == "__main__":
    main()
