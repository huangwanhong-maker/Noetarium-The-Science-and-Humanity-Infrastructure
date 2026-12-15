"""The stars of the trial, chosen by a rule written down before any of them was looked at.

    python3 targets.py            writes targets.json from the NASA Exoplanet Archive's tables
    python3 targets.py --fetch    fetches their light curves into the data library's cache

The tables: `cumulative`, every Kepler object of interest with its disposition and flags (TAP), and `q1_q17_dr25_stellar`, the
stars Kepler watched. The classes, each a set of stars:

    planets   every object of interest of the star is confirmed or a candidate, and one confirmed has a period in the range
    pairs     the star's only object of interest is a false positive in that range, flagged as another star's eclipse alone
    beside    the same, flagged alone as an eclipse of another star beside it, seen by the image moving: what one light
              curve cannot tell
    empty     no object of interest; watched for twelve quarters or more, of known magnitude, its number ending in 26

Within a class the stars are put in the order of the SHA-256 of their number written in decimal, and the first ten (five of
`beside`) taken. The six stars on which the method was developed are left out.

Two more sets are the next in the same order, each taken after a trial had shown a fault in how a swinging star's dips were judged, to
try the mended rule on stars not seen before: `second`, the next ten of `pairs`; `third`, the ten of `pairs` after those and the next
ten of `planets`.
"""

from __future__ import annotations

import argparse
import collections
import csv
import hashlib
import io
import json
import subprocess
import sys
import urllib.parse
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(ROOT / "data"))

from products.light_curves import get  # noqa: E402

RANGE = (0.5, 60.0)
DEVELOPMENT = {11904151, 9002278, 10666592, 10686876, 8311864, 3733346}
TAP = "https://exoplanetarchive.ipac.caltech.edu/TAP/sync"
TABLES = "https://exoplanetarchive.ipac.caltech.edu/cgi-bin/nstedAPI/nph-nstedAPI"
COLUMNS = "kepid,kepoi_name,kepler_name,koi_disposition,koi_fpflag_nt,koi_fpflag_ss,koi_fpflag_co,koi_fpflag_ec,koi_period,koi_time0bk,koi_duration,koi_depth,koi_prad,koi_model_snr,koi_kepmag"


def table(url: str, **query) -> list[dict]:
    return list(csv.DictReader(io.StringIO(get(url + "?" + urllib.parse.urlencode(query)).decode("utf-8"))))


def number(row: dict, key: str) -> float | None:
    return float(row[key]) if row[key] else None


def choose() -> dict:
    objects = collections.defaultdict(list)
    for row in table(TAP, query=f"select {COLUMNS} from cumulative order by kepoi_name", format="csv"):
        objects[int(row["kepid"])].append(row)
    inside = lambda row: RANGE[0] <= (number(row, "koi_period") or 0) <= RANGE[1]   # noqa: E731
    false = lambda row, flags: row["koi_disposition"] == "FALSE POSITIVE" and tuple(row[f"koi_fpflag_{f}"] for f in ("nt", "ss", "co", "ec")) == flags   # noqa: E731
    classes = {
        "planets": [k for k, v in objects.items() if all(r["koi_disposition"] != "FALSE POSITIVE" for r in v) and any(r["koi_disposition"] == "CONFIRMED" and inside(r) for r in v)],
        "pairs": [k for k, v in objects.items() if len(v) == 1 and false(v[0], ("0", "1", "0", "0")) and inside(v[0])],
        "beside": [k for k, v in objects.items() if len(v) == 1 and false(v[0], ("0", "0", "1", "0")) and inside(v[0])],
        "empty": [int(r["kepid"]) for r in table(TABLES, table="q1_q17_dr25_stellar", select="kepid,nkoi,st_quarters,kepmag", where="kepid like '%26'", format="csv")
                  if r["nkoi"] == "0" and r["kepmag"] and r["st_quarters"].count("1") >= 12 and int(r["kepid"]) not in objects],
    }
    out = {"rule": "the first of each class in the order of the SHA-256 of the star's number", "range_days": RANGE, "source": "NASA Exoplanet Archive: cumulative; q1_q17_dr25_stellar", "classes": {}}
    for name, stars in classes.items():
        ordered = sorted((k for k in stars if k not in DEVELOPMENT), key=lambda k: hashlib.sha256(str(k).encode()).hexdigest())
        described = [
            {"kic": k, "objects": [{"name": r["kepoi_name"], "planet": r["kepler_name"] or None, "disposition": r["koi_disposition"], "period": number(r, "koi_period"), "epoch": number(r, "koi_time0bk"), "duration_h": number(r, "koi_duration"),
                                    "depth_ppm": number(r, "koi_depth"), "radius": number(r, "koi_prad"), "snr": number(r, "koi_model_snr")} for r in objects.get(k, [])]}
            for k in ordered[:30]]
        out["classes"][name] = {"among": len(ordered), "stars": described[:5 if name == "beside" else 10]}
        if name == "pairs":
            out["second"] = {"pairs": {"stars": described[10:20]}}
            out["third"] = {"planets": {"stars": planets}, "pairs": {"stars": described[20:]}}
        planets = described[10:20]
    return out


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__.split("\n", 1)[0])
    parser.add_argument("--fetch", action="store_true")
    a = parser.parse_args()
    path = HERE / "targets.json"
    if a.fetch:
        stars = [str(s["kic"]) for part in ("classes", "second", "third") for c in json.loads(path.read_text(encoding="utf-8"))[part].values() for s in c["stars"]]
        sys.exit(subprocess.run([sys.executable, str(ROOT / "data" / "products" / "light_curves.py"), *stars]).returncode)
    path.write_text(json.dumps(choose(), indent=1, ensure_ascii=False) + "\n", encoding="utf-8")
    for name, c in json.loads(path.read_text(encoding="utf-8"))["classes"].items():
        print(name, c["among"], [s["kic"] for s in c["stars"]])


if __name__ == "__main__":
    main()
