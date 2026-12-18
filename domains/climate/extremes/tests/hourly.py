"""Aggregate the registered Open-Meteo Melbourne series to complete UTC days.

Hourly temperature is instantaneous. Precipitation at 01:00 covers the hour
starting at 00:00, so midnight precipitation belongs to the preceding day.
"""
import argparse
from datetime import datetime, timedelta
from itertools import groupby
import json
import math
from pathlib import Path

DEFAULT = Path(__file__).resolve().parents[4] / "data/cache/open-meteo-hourly/melbourne/hourly.json"


def daily(path, start=2009, end=2025):
    raw = json.loads(path.read_text(encoding="utf-8"))
    h, units = raw["hourly"], raw["hourly_units"]
    if (raw["utc_offset_seconds"] != 0 or units["precipitation"] != "mm"
            or units["temperature_2m"] != "°C"):
        raise ValueError("expected UTC records in mm and °C")
    t = [datetime.fromisoformat(x) for x in h["time"]]
    tx, pr = h["temperature_2m"], h["precipitation"]
    if not (len(tx) == len(pr) == len(t)):
        raise ValueError("hourly fields differ in length")
    if any(hi - lo != timedelta(hours=1) for lo, hi in zip(t, t[1:])):
        raise ValueError("nonconsecutive hourly observations")
    if (not t or t[0] > datetime(start, 1, 1) or t[-1] < datetime(end + 1, 1, 1)
            or t[0].minute or t[0].second or end < start):
        raise ValueError("requested complete calendar years unavailable")
    for day, idx in groupby(range(len(t)), key=lambda i: t[i].date()):
        if not start <= day.year <= end:
            continue
        i = next(idx)
        temp = tx[i:i+24]
        rainfall = pr[i+1:i+25]
        if any(x is None or not math.isfinite(x) for x in temp + rainfall) or min(rainfall) < 0:
            raise ValueError(f"invalid hourly input on {day}")
        yield day, max(temp), min(temp), math.fsum(rainfall)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, default=DEFAULT)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--start", type=int, default=2009)
    parser.add_argument("--end", type=int, default=2025)
    args = parser.parse_args()
    records = list(daily(args.source, args.start, args.end))
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with args.output.open("w", encoding="utf-8") as f:
        for date, maximum, minimum, rainfall in records:
            print(date.year, date.month, date.day, maximum, minimum, rainfall, file=f)
