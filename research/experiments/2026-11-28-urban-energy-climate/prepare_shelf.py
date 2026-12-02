"""Build the common Book 2 evidence shelf from verified data-library files and UNFCCC decisions."""

import argparse
import csv
import hashlib
import json
from pathlib import Path
import tempfile
from urllib.request import Request, urlopen

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
CACHE = ROOT / "data/cache"
PDFS = {
    "transition": ("CMA 8, item 5", "https://unfccc.int/documents/665900",
                   "https://unfccc.int/sites/default/files/resource/UAEJTWP_DT_SB65_final.pdf"),
    "loss-and-damage": ("COP 31, item 8(e)", "https://unfccc.int/documents/665889",
                        "https://unfccc.int/sites/default/files/resource/COP31_8e_FRLD.pdf"),
    "technology": ("COP 31, item 9(a)", "https://unfccc.int/documents/665760",
                   "https://unfccc.int/sites/default/files/resource/COP31_9a_decision_COP31_Tech_JAR_dt_sb64_AUV.pdf"),
}
PASSAGES = {
    "transition": ("paragraph 7(d)-(e)", "The decision records the role of worker participation in industrial policy and of planning for skills and job losses."),
    "loss-and-damage": ("paragraphs 8(d), 12", "The decision records a direct budget-support access route through national governments and invites engagement with affected communities."),
    "technology": ("paragraphs 4, 9", "The decision calls for continued regional forums and invites better monitoring and feedback from national designated entities."),
}


EXCERPTS = {
    "transition":"including through the involvement of workers and trade unions in shaping industrial policies and transition measures from the planning stage onward",
    "loss-and-damage":"including direct access via direct budget support through national Governments",
    "technology":"continue organizing the regional national designated entity forums",
}


def checked_file(directory, entry):
    path = directory / entry["file"]
    raw = path.read_bytes()
    if hashlib.sha256(raw).hexdigest() != entry["sha256"] or len(raw) != entry["size"]:
        raise ValueError("Source differs from the retrieval receipt: " + entry["file"])
    return path


def public_pdf(name, url, fetch):
    folder = CACHE / "koinonia-energy-shelf"
    path = folder / (name + ".pdf")
    if fetch and not path.exists():
        folder.mkdir(parents=True, exist_ok=True)
        with urlopen(Request(url, headers={"User-Agent":"Noetarium research source reader"}), timeout=25) as response:
            raw = response.read(12_000_001)
        if not raw.startswith(b"%PDF-") or len(raw) > 12_000_000:
            raise ValueError("UNFCCC source did not return a bounded PDF")
        with tempfile.NamedTemporaryFile(dir=folder, delete=False) as tmp:
            tmp.write(raw)
        Path(tmp.name).replace(path)
    if not path.is_file():
        return {"local status": "source linked; PDF retrieval pending"}
    raw = path.read_bytes()
    if not raw.startswith(b"%PDF-"):
        raise ValueError("Cached source is not PDF")
    return {"local status":"PDF cached", "file":path.relative_to(ROOT).as_posix(),
            "sha256":hashlib.sha256(raw).hexdigest(), "bytes":len(raw)}


def build(fetch=False):
    series = []
    places = {"BGD", "POL", "FJI", "ZAF", "PHL"}
    for profile in ("electricity-access", "co2-per-capita", "ghg-per-capita", "urban-share"):
        directory = CACHE / "worldbank-indicators" / profile
        receipt = json.loads((directory / "retrieval.json").read_bytes())
        source = next(e for e in receipt["requests"] if e["file"] == "values.json")
        rows = json.loads(checked_file(directory, source).read_bytes())[1]
        values = {r["countryiso3code"]:r["value"] for r in rows if r["countryiso3code"] in places
                  and r["date"] == "2020" and r["value"] is not None}
        if set(values) != places:
            raise ValueError("The common source shelf lacks a declared comparison economy")
        series.append({"grade":"A", "provider":"World Bank", "indicator":rows[0]["indicator"],
                       "year":2020, "economies":values, "scope":"country-level contextual comparisons",
                       "url":source["url"], "source sha256":source["sha256"]})
    source_dir = CACHE / "freetown-flood-risk"
    archive = json.loads((ROOT / "data/registry/freetown-flood-risk.json").read_bytes())
    entry = next(r for r in archive["files"] if r["file"].endswith("S1_aalcalc.csv"))
    with checked_file(source_dir, entry).open(encoding="utf-8-sig", newline="") as f:
        loss = list(csv.DictReader(f))
    documents = [{"grade":"A", "governing body and agenda":body, "document page":page, "url":url,
                  "version":"advance unedited version", "locator":PASSAGES[name][0], "reading of passage":PASSAGES[name][1],
                  "reading grade":"C", "excerpt":EXCERPTS[name],
                  "source sha256":hashlib.sha256(EXCERPTS[name].encode("utf-8")).hexdigest(),
                  "source hash scope":"UTF-8 excerpt with whitespace normalized; the separate PDF hash requires a local copy",
                  **public_pdf(name,url,fetch)}
                 for name,(body,page,url) in PDFS.items()]
    return {"scope":"Context for all arms. The five invented communities have no claim of representation of the named places.",
            "indicators":series, "flood risk":{"grade":"A", "title":archive["title"], "credit":archive["credit"],
            "url":entry["url"], "member":entry["member"], "source sha256":entry["sha256"], "rows":loss,
            "interpretation":"A modelled loss table. Units and occupancy classes require the study codebook."},
            "COP records":documents, "UNFCCC index":"https://unfccc.int/cop31/auvs",
            "background reports":["https://doi.org/10.17613/dv4ym-0bf33",
                                  "https://huang-wanhong.com/pdfs/energy-and-climate-action-for-cities.pdf"]}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--fetch", action="store_true")
    args = parser.parse_args()
    shelf = build(args.fetch)
    path = HERE / "common-evidence.json"
    path.write_text(json.dumps(shelf, indent=2, ensure_ascii=False)+"\n", encoding="utf-8")
    print(f"{len(shelf['indicators'])} verified indicators, {len(shelf['flood risk']['rows'])} flood loss rows, "
          f"{sum(r['local status'] == 'PDF cached' for r in shelf['COP records'])} cached UNFCCC PDFs")
