"""The languages of a place, from public records: Melbourne's languages used at home by Statistical Area Level 1 at the 2021
Census and by Statistical Area Level 2 at the Censuses of 2011, 2016 and 2021, and the City of Melbourne's public artworks with
their artists, dates and descriptions (ADR 0215).

Reads, from the data library's cache (fetch them first):

    abs-census-2021-sa1-vic-languages   G13A–E, the language used at home by proficiency in English and sex, by SA1
    abs-census-tsp-sa2-vic-languages    T10A–B, the language used at home by sex at three censuses, by SA2
    abs-asgs-2021-sa1                   the SA1s' generalised boundaries about the City of Melbourne (profile city-of-melbourne)
    melbourne-public-art                the City's public artworks, fountains and monuments, and its outdoor artworks

and writes ``data/cache/products/languages-of-place/melbourne.json``:

    sa1s        each SA1 in the box: its code, SA2, centroid (WGS 84), boundary (rounded to 1e-5 degrees), the persons counted,
                those using English only, those not stating, and the persons using each other language at home;
    languages   each category of the census by its short header, with its long name from the DataPack's metadata, and
                whether it is a group's total (Chinese languages, Indo-Aryan, Southeast Asian Austronesian, other), which
                is not added to its members;
    shares      each language's share of the persons who stated a language in the box (for visibility against a census);
    series      each SA2 meeting the box at 2011, 2016 and 2021: persons using English only, each other language, the total;
    artworks    every record of both of the City's datasets with a point: its title, artist, date, structure, description
                or inscription, and which dataset holds it.

What the census measures is said with it: the language a person uses at home other than English, one per person (the main one),
not the languages a person speaks or knows; a person who uses two others at home is counted once. The Census of 2021 was taken in
a lockdown, when many international students were abroad.

    python data/products/languages_of_place.py
"""

from __future__ import annotations

import csv
import json
import re
import sys
import xml.etree.ElementTree as ET
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
CACHE = ROOT / "data" / "cache"
OUT = CACHE / "products" / "languages-of-place"
G13 = CACHE / "abs-census-2021-sa1-vic-languages"
T10 = CACHE / "abs-census-tsp-sa2-vic-languages"
SA1 = CACHE / "abs-asgs-2021-sa1" / "city-of-melbourne" / "sa1.geojson"
ART = CACHE / "melbourne-public-art" / "all"

GROUP_TOTALS = re.compile(r"_Tot_Tot$|^P_Tot_Tot$|^P_LUatH_NS_Tot$")
NS = {"m": "http://schemas.openxmlformats.org/spreadsheetml/2006/main"}


def long_names(workbook: Path) -> dict[str, str]:
    """Short header → long header, read from a DataPack's metadata workbook (an .xlsx read as XML, no dependency)."""
    z = zipfile.ZipFile(workbook)
    strings = ["".join(t.text or "" for t in si.iter("{%s}t" % NS["m"])) for si in ET.fromstring(z.read("xl/sharedStrings.xml")).findall("m:si", NS)]
    out: dict[str, str] = {}
    for name in z.namelist():
        if not name.startswith("xl/worksheets/sheet"):
            continue
        for row in ET.fromstring(z.read(name)).iter("{%s}row" % NS["m"]):
            vals = []
            for c in row.findall("m:c", NS):
                v = c.find("m:v", NS)
                vals.append("" if v is None else strings[int(v.text)] if c.get("t") == "s" else v.text)
            if len(vals) >= 3 and vals[1] and vals[2]:
                out[vals[1]] = vals[2]
    return out


def language_name(long: str) -> str:
    """'PERSONS_Uses_other_language_Chinese_languages_Cantonese_Total' → 'Chinese languages: Cantonese'."""
    s = re.sub(r"^(PERSONS|MALES|FEMALES)_", "", long)
    s = re.sub(r"_(Total|Census_\d{4}_Persons|Persons)$", "", s)
    s = re.sub(r"^Uses_other_language_", "", s)
    s = re.sub(r"^Language_used_at_home_", "", s)
    s = re.sub(r" ?\d{4} Census$", "", s.replace("_", " ")).strip()
    for group in ("Chinese languages", "Indo Aryan languages", "Southeast Asian Austronesian languages"):
        if s.lower().startswith(group.lower() + " "):
            s = group + ": " + s[len(group) + 1:]
    return s


def clean(text: str) -> str:
    """The City's text with its apostrophes, multiplied by repeated escaping, restored to one, and its line breaks as newlines."""
    text = re.sub(r"'{2,}", "'", text or "")
    return re.sub(r"\s*<br\s*/?>\s*", "\n", text).strip()


def read_table(paths: list[Path], key: str) -> dict[str, dict[str, float]]:
    out: dict[str, dict[str, float]] = {}
    for p in paths:
        with open(p, newline="", encoding="utf-8-sig") as f:
            rows = csv.reader(f)
            head = next(rows)
            for r in rows:
                rec = out.setdefault(r[0], {})
                for h, v in zip(head[1:], r[1:]):
                    try:
                        rec[h] = float(v)
                    except ValueError:
                        rec[h] = 0.0
    return out


def centroid(ring: list[list[float]]) -> tuple[float, float]:
    a = cx = cy = 0.0
    for (x0, y0), (x1, y1) in zip(ring, ring[1:] + ring[:1]):
        k = x0 * y1 - x1 * y0
        a += k
        cx += (x0 + x1) * k
        cy += (y0 + y1) * k
    if abs(a) < 1e-15:
        xs, ys = zip(*ring)
        return sum(ys) / len(ys), sum(xs) / len(xs)
    return cy / (3 * a), cx / (3 * a)


def melbourne() -> dict:
    for need in (G13 / "2021Census_G13A_VIC_SA1.csv", T10 / "2021Census_T10A_VIC_SA2.csv", SA1, ART / "public-artworks.json"):
        if not need.exists():
            raise SystemExit(f"missing {need.relative_to(ROOT)}: fetch abs-census-2021-sa1-vic-languages, abs-census-tsp-sa2-vic-languages, "
                             "abs-asgs-2021-sa1 (profile city-of-melbourne) and melbourne-public-art first")
    names = long_names(G13 / "Metadata_2021_GCP_DataPack_R1_R2.xlsx")
    table = read_table(sorted(G13.glob("2021Census_G13?_VIC_SA1.csv")), "SA1_CODE_2021")
    keys = [k for k in next(iter(table.values())) if k.startswith("POL_") and k.endswith("_Tot") and not k.endswith("UOLSE_Tot")]
    languages = [{"key": k, "name": language_name(names.get(k, k)), "group_total": bool(GROUP_TOTALS.search(k))} for k in keys]
    leaf = [l for l in languages if not l["group_total"]]
    boundaries = json.loads(SA1.read_text(encoding="utf-8"))
    sa1s = []
    for feat in boundaries["features"]:
        code = feat["properties"]["sa1_code_2021"]
        if code not in table:
            continue
        geom = feat["geometry"]
        ring = geom["coordinates"][0] if geom["type"] == "Polygon" else max((p[0] for p in geom["coordinates"]), key=len)
        lat, lon = centroid(ring)
        r = table[code]
        counts = {l["name"]: r[l["key"]] for l in leaf if r.get(l["key"], 0) > 0}
        sa1s.append({"code": code, "sa2": feat["properties"]["sa2_code_2021"], "sa2_name": feat["properties"]["sa2_name_2021"],
                     "lat": round(lat, 6), "lon": round(lon, 6), "boundary": [[round(x, 5), round(y, 5)] for x, y in ring],
                     "persons": r.get("P_Tot_Tot", 0.0), "english_only": r.get("PSEO_Tot", 0.0), "not_stated": r.get("P_LUatH_NS_Tot", 0.0),
                     "languages": counts})
    stated = sum(s["persons"] - s["not_stated"] for s in sa1s)
    totals: dict[str, float] = {"English only": sum(s["english_only"] for s in sa1s)}
    for s in sa1s:
        for k, v in s["languages"].items():
            totals[k] = totals.get(k, 0.0) + v
    shares = {k: v / stated for k, v in sorted(totals.items(), key=lambda kv: -kv[1])} if stated > 0 else {}

    tnames = long_names(T10 / "Metadata_2021_TSP_DataPack_R1_R2.xlsx")
    series_table = read_table(sorted(T10.glob("2021Census_T10?_VIC_SA2.csv")), "SA2_CODE_2021")
    sa2s = sorted({s["sa2"]: s["sa2_name"] for s in sa1s}.items())
    series = []
    for code, name in sa2s:
        r = series_table.get(code)
        if not r:
            continue
        years = {}
        for y, tag in ((2011, "C11"), (2016, "C16"), (2021, "C21")):
            row = {}
            for h, v in r.items():
                if not h.endswith(f"_{tag}_P"):
                    continue
                base = h[: -len(f"_{tag}_P")]
                long = tnames.get(h, h)
                row[base] = {"name": language_name(re.sub(r"_Census_\d{4}_Persons$", "", long)), "persons": v}
            years[str(y)] = row
        series.append({"code": code, "name": name, "years": years})

    artworks = []
    for file, source in (("public-artworks.json", "public-artworks-fountains-and-monuments"), ("outdoor-artworks.json", "outdoor-artworks")):
        path = ART / file
        if not path.exists():
            continue
        for k, rec in enumerate(json.loads(path.read_text(encoding="utf-8"))):
            pt = rec.get("co_ordinates") or rec.get("geo_point_2d")
            if not pt or pt.get("lat") is None:
                continue
            title = rec.get("name") or rec.get("title") or rec.get("artwork_name") or ""
            artworks.append({"id": f"{source}:{rec.get('asset_id', k)}", "source": source, "title": title, "artist": rec.get("artist") or rec.get("artist_name") or "",
                             "date": str(rec.get("art_date") or rec.get("date") or rec.get("year") or ""), "structure": rec.get("structure") or rec.get("asset_type") or "",
                             "description": clean(rec.get("description") or ""), "inscription": clean(rec.get("inscription") or ""), "address": rec.get("address_point") or rec.get("location") or "",
                             "lat": pt["lat"], "lon": pt["lon"]})
    return {
        "format": "noetarium.languages-of-place/1",
        "place": "City of Melbourne and its surroundings (the SA1s meeting -37.86 to -37.77 S, 144.88 to 145.00 E)",
        "measures": "the language used at home other than English, one per person (the census's question), not languages spoken or known",
        "credit": "ABS 2021 Census DataPacks (GCP SA1 G13, TSP SA2 T10), ASGS Edition 3 SA1 boundaries: CC BY 4.0; City of Melbourne public artworks and outdoor artworks: CC BY 4.0",
        "languages": languages, "sa1s": sa1s, "shares": shares, "stated": stated, "series": series, "artworks": artworks,
    }


def main(argv: list[str]) -> int:
    doc = melbourne()
    OUT.mkdir(parents=True, exist_ok=True)
    path = OUT / "melbourne.json"
    path.write_text(json.dumps(doc, ensure_ascii=False, separators=(",", ":")), encoding="utf-8")
    top = list(doc["shares"].items())[:8]
    print(f"{path.relative_to(ROOT)}: {len(doc['sa1s'])} SA1s, {len(doc['languages'])} categories, {len(doc['series'])} SA2 series, {len(doc['artworks'])} artworks")
    print("  shares of persons stating:", ", ".join(f"{k} {v:.3f}" for k, v in top))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
