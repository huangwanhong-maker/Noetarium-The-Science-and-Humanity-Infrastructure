"""Optional DE Africa Sentinel-1 RTC comparison around Búzi, Mozambique.

Fetch two same-track VV windows and quality masks, then verify all C++ block
summaries with NumPy and SciPy. Keep cached data and derived CSVs in build/.
Contains modified Copernicus Sentinel data (2019), processed by DE Africa.
"""

import argparse
from concurrent.futures import ThreadPoolExecutor
import io
from pathlib import Path
import subprocess
import sys

import numpy as np
from scipy import stats

sys.path.insert(0, str(Path(__file__).resolve().parents[4]))
from data.acquisition import stac
from data.formats import tiff

ROOT = 'https://explorer.digitalearth.africa/stac/collections/s1_rtc/items/'
BASIN = 's3://deafrica-sentinel-1/'
BUCKET = 'https://deafrica-sentinel-1.s3.af-south-1.amazonaws.com/'
SCENES = [('a91fa147-4410-5eb0-a886-5017ef9a4b34', '2019-03-13', 'sentinel-1a'),
          ('f12e4caa-6d29-5e87-ade1-bd4d95db2aec', '2019-03-19', 'sentinel-1b')]
COL, ROW, SIZE, STEP = 2048, 4096, 512, .0002
BLOCK = 4


def fetch():
    def get_scene(scene):
        item_id, day, platform = scene
        item = stac.request_json(ROOT + item_id, timeout=15)
        expected = {'platform': platform, 'sat:orbit_state': 'ascending', 'sat:relative_orbit': 174,
                    'odc:region_code': 'S20E034', 'sar:product_type': 'RTC', 'sar:instrument_mode': 'IW'}
        if (item['id'] != item_id or item['collection'] != 's1_rtc' or stac.when(item).date().isoformat() != day
                or any(item['properties'][k] != v for k, v in expected.items())):
            raise ValueError('unexpected item, date, geometry or product')
        return item

    def read(pair):
        item, key = pair
        band = stac.raster_band(item, key)
        if (band.get('scale', 1) != 1 or band.get('offset', 0) != 0
                or str(band['nodata']).lower() != ('nan' if key == 'vv' else '0')):
            raise ValueError('unexpected scale or fill')
        uri = stac.asset_href(item, key)
        if not uri.startswith(BASIN):
            raise ValueError('unexpected source bucket')
        image = tiff.GeoTIFF.url(BUCKET + uri[len(BASIN):])
        if image.epsg != 4326 or image.raster_type != 'area' or image.transform != (34., STEP, -19., STEP):
            raise ValueError('unexpected grid')
        return image.main.window(COL, ROW, SIZE, SIZE)

    with ThreadPoolExecutor(max_workers=4) as pool:
        items = list(pool.map(get_scene, SCENES))
        bands = list(pool.map(read, ((item, key) for item in items for key in ('vv', 'mask'))))
    return np.stack(bands, axis=-1).astype(np.float64)


def data(cache):
    path = cache / 's1_rtc-S20E034-20190313-20190319-buzi.npy' if cache else None
    if path and path.exists():
        values = np.load(path, allow_pickle=False)
    else:
        values = fetch()
        if path:
            path.parent.mkdir(parents=True, exist_ok=True)
            np.save(path, values)
    if values.shape != (SIZE, SIZE, 4) or not np.isin(values[:, :, [1, 3]], [0, 1, 2]).all():
        raise ValueError('unexpected shape or mask code')
    return values


def reference(blocks):
    power, masks = blocks[:, :, ::2], blocks[:, :, 1::2]
    valid = np.isfinite(power) & (power > 0) & (masks == 1)
    counts = valid.sum(axis=1)
    keep = valid.all(axis=(1, 2))
    before, after = np.where(keep[:, None], power.mean(axis=1), np.nan).T
    result = [counts, 10*np.log10(before), 10*np.log10(after)]
    for looks in (8, 16, 32):
        p = np.maximum.reduce([
            stats.gamma.sf(before, looks, scale=10**-1.4 / looks),
            stats.gamma.cdf(after, looks, scale=10**-1.7 / looks),
            stats.f.cdf(after/before * 10**.6, 2*looks, 2*looks)])
        corrected = stats.false_discovery_control(np.where(keep, p, 1.), method='by')
        result.extend([p, np.where(keep, corrected, np.nan)])
    return np.column_stack(result)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('executable', type=Path)
    parser.add_argument('--cache', type=Path, help='cache under the ignored build tree')
    parser.add_argument('--output', type=Path, help='optional derived CSV, EPSG:4326')
    args = parser.parse_args()
    n = SIZE // BLOCK
    grid = data(args.cache)
    blocks = grid.reshape(n, BLOCK, n, BLOCK, 4).transpose(0, 2, 1, 3, 4).reshape(n*n, BLOCK**2, 4)
    stream = io.StringIO()
    # Nonfinite powers are encoded as zero, which the adapter rejects.
    np.savetxt(stream, np.where(np.isfinite(grid), grid, 0.).reshape(-1, 4), fmt='%.17g')
    proc = subprocess.run([args.executable.resolve(), '--scene'], text=True, check=True,
                          input=stream.getvalue(), stdout=subprocess.PIPE)
    result = np.loadtxt(io.StringIO(proc.stdout))
    np.testing.assert_allclose(result, reference(blocks), atol=2e-12, rtol=2e-11, equal_nan=True)
    keep = np.isfinite(result[:, 2])
    print(f'{keep.sum()} of {n*n} complete paired blocks')
    print('Median change (dB)', np.nanmedian(result[:, 3] - result[:, 2]))
    for col, looks in zip((5, 7, 9), (8, 16, 32)):
        print(f'L={looks}, BY at 0.05, {(result[:, col] <= .05).sum()} darkening candidates')
    if args.output:
        row, col = np.divmod(np.arange(n*n), n)
        lon = 34 + STEP * (COL + BLOCK * (col + .5))
        lat = -19 - STEP * (ROW + BLOCK * (row + .5))
        args.output.parent.mkdir(parents=True, exist_ok=True)
        np.savetxt(args.output, np.column_stack([lon, lat, result]), fmt='%.15g', delimiter=',', comments='',
                   header='longitude,latitude,n_before,n_after,before_db,after_db,p8,by8,p16,by16,p32,by32')
    print('Contains modified Copernicus Sentinel data (2019), processed by Digital Earth Africa.')


if __name__ == '__main__':
    main()
