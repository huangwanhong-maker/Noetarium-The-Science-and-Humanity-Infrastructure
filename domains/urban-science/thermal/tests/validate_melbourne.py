"""Optional City of Melbourne air temperature check, 20–21 January 2025 AEDT.

Modified from City of Melbourne, Microclimate sensors data, CC BY 4.0.
https://data.melbourne.vic.gov.au/explore/dataset/microclimate-sensors-data/
https://creativecommons.org/licenses/by/4.0/

The input contains reported receipt times. Conflicting duplicate timestamps are
masked. An invalid endpoint or original gap over 30 minutes voids an interval.
The optional CSV contains the clipped intervals used in the analysis.
"""

import argparse
from collections import defaultdict
import csv
from datetime import datetime, timedelta, timezone
import io
import json
from pathlib import Path
import shutil
import subprocess
from urllib.parse import urlencode
from urllib.request import urlopen

import numpy as np
from scipy.integrate import quad

AEDT = timezone(timedelta(hours=11))  # Both dates are in daylight saving time.
BEGIN = int(datetime(2025, 1, 20, tzinfo=AEDT).timestamp())
END = BEGIN + 48 * 3600
SPLITS = [BEGIN + h * 3600 for h in [7, 19, 31, 43]]
SITES = (1, 2, 4, 8)
URL = "https://data.melbourne.vic.gov.au/api/explore/v2.1/catalog/datasets/microclimate-sensors-data/exports/json"


def fetch(folder):
    cache = folder / "melbourne-20250119-21.json" if folder else None
    if cache and cache.exists():
        return json.loads(cache.read_bytes())
    devices = ",".join(f"'ICTMicroclimate-{site:02d}'" for site in SITES)
    query = urlencode({
        "select": "device_id,sensorlocation,received_at,airtemperature",
        "where": "received_at >= date'2025-01-19' and received_at < date'2025-01-22' "
                 f"and device_id in ({devices})",
        "timezone": "UTC",
    })
    address = URL + "?" + query
    if shutil.which("curl"):
        raw = subprocess.check_output(["curl", "--fail", "--location", "--silent", "--show-error",
                                       "--max-time", "90", address])
    else:
        with urlopen(address, timeout=60) as response:
            raw = response.read()
    rows = json.loads(raw)
    if cache:
        cache.parent.mkdir(parents=True, exist_ok=True)
        cache.write_bytes(raw)
    return rows


def intervals(rows):
    for site in SITES:
        series = defaultdict(set)
        for row in rows:
            if row["device_id"] == f"ICTMicroclimate-{site:02d}":
                time = datetime.fromisoformat(row["received_at"].replace("Z", "+00:00"))
                series[int(time.timestamp())].add(row["airtemperature"])
        dates = sorted(series)
        if not dates or dates[0] > BEGIN or dates[-1] < END:
            raise ValueError(f"site {site} no longer brackets the requested window")

        def value(date):
            group = series[date]
            return next(iter(group)) if len(group) == 1 and None not in group else np.nan

        for first, last in zip(dates, dates[1:]):
            if last <= BEGIN or first >= END:
                continue
            a, b = value(first), value(last)
            valid = int(last - first <= 1800 and np.isfinite(a) and np.isfinite(b))

            def interp(t):
                return a + (b - a) * (t - first) / (last - first) if valid else 0.

            dates_in = [max(first, BEGIN)] + [t for t in SPLITS if first < t < last] + [min(last, END)]
            for lo, hi in zip(dates_in, dates_in[1:]):
                day = int(7 <= datetime.fromtimestamp(lo, AEDT).hour < 19)
                yield site, lo, hi, day, valid, interp(lo), interp(hi)


def reference(rows):
    # Independently integrate time-above and positive excess by quadrature.
    values = defaultdict(lambda: np.zeros(5))
    for site, start, end, day, valid, a, b in rows:
        total = values[site, day]
        h = (end - start) / 3600
        total[0] += h
        if valid:
            def temperature(t):
                return a * (1 - t) + b * t

            points = [(30 - a) / (b - a)] if min(a, b) < 30 < max(a, b) else []
            total[1] += h
            total[2] += h * quad(temperature, 0, 1)[0]
            total[3] += h * quad(lambda t: float(temperature(t) > 30), 0, 1, points=points)[0]
            total[4] += h * quad(lambda t: max(temperature(t) - 30, 0), 0, 1, points=points)[0]
    expected = []
    for site in SITES:
        for day in (1, 0):
            requested, h, degrees, above, excess = values[site, day]
            if not np.isclose(requested, 24) or h == 0:
                raise ValueError("insufficient time coverage")
            expected.append([site, day, requested, h, degrees / h, above, excess])
    return expected


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("--cache", type=Path, help="optional cache directory under the ignored build tree")
    parser.add_argument("--output", type=Path, help="optional path to local interval CSV")
    args = parser.parse_args()
    raw = fetch(args.cache)
    segments = list(intervals(raw))
    stream = "".join(" ".join(map(str, row)) + "\n" for row in segments)
    result = subprocess.run([args.executable.resolve(), "--melbourne"], input=stream, text=True,
                            check=True, stdout=subprocess.PIPE)
    measured = np.loadtxt(io.StringIO(result.stdout))
    np.testing.assert_allclose(measured, reference(segments), atol=1e-10, rtol=1e-11)
    print(f"City of Melbourne, Microclimate sensors data (modified, CC BY 4.0). "
          f"{len(raw)} reports, {len(segments)} intervals.")
    print("site,day,requested_h,valid_h,mean_c,hours_above_30,degree_hours_above_30")
    for row in measured:
        print(",".join(f"{x:.9g}" for x in row))
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        with args.output.open("w", encoding="utf-8", newline="") as target:
            writer = csv.writer(target)
            writer.writerow(["site", "start_utc_seconds", "end_utc_seconds", "day", "valid", "start_c", "end_c"])
            for site, lo, hi, day, valid, a, b in segments:
                writer.writerow([site, lo, hi, day, valid, a if valid else "nan", b if valid else "nan"])


if __name__ == "__main__":
    main()
