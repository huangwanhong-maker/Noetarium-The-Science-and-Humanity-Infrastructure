"""The book's founding bench on its original, local World Development Indicators shelf.

The seven operations and the data transformations belong to bench and sdg_shelf. The
completion's founding deposit identifies the former society and its three admitted
programs. The host runs each request in a fresh interpreter with only this shelf.
"""

from __future__ import annotations

import hashlib
import json
import subprocess
import sys
from functools import lru_cache
from pathlib import Path

APP = Path(__file__).resolve().parents[1]
ROOT = APP.parents[1]
if __name__ == "__main__":
    sys.path[:0] = [str(APP), str(ROOT / "api" / "python")]

from koinonia import bench, tools

SOCIETY = ROOT / "data/cache/koinonia/societies/book-models/society.json"
SHELF = bench.shelf.SHELF
SOCIETY_SHA = "dac2e6415864edc4050e05531f2212a5251a010dd0daef89b8570f1245f7c642"
ARCHIVE_SHA = "abbe23673c4e33387e8a7bd02fe31ca26fff841377fa5ce855c18094b1ec52af"
# SHA-256 of {filename: SHA-256} in canonical JSON. All 1,498 compact files
# were reproduced byte for byte from the identified WDI archive using the shelf's format.
SERIES_INDEX_SHA = "ef6d89de96bffd169927cdc33cc7e786cae1f6e61980ad5ebb6052cd841f28d3"
METADATA = {"catalogue.json": "7dd8d2d0b52fca5db60556b65e9e8fda8d0c9721e25ac4555ad29231f812b659",
            "economies.json": "c9acf3932785191a649cbc04c3056af4cf64a236e5c3b49d49be25ddb0440bce",
            "naming.json": "fff4020e57a69c930f2c299a867a1e6a08cd3bed883e11fd45ffb0b401afb9ae"}
LANGUAGE = "Koinonia book bench"


def sha(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


@lru_cache(maxsize=1)
def original_tools(modified: int) -> dict:
    raw = SOCIETY.read_bytes()
    if hashlib.sha256(raw).hexdigest() != SOCIETY_SHA:
        raise ValueError("the society file differs from the founding deposit")
    return json.loads(raw)["book"]["tools"]


@lru_cache(maxsize=1)
def source_digests() -> dict:
    paths = [Path(bench.__file__), Path(tools.__file__), Path(bench.progress.__file__),
             Path(bench.shelf.__file__), ROOT / "api/cpp/science/progress.hpp",
             ROOT / "data/products/naming.py", Path(__file__)]
    return {p.relative_to(ROOT).as_posix(): sha(p) for p in paths}


def founding_bench(hosted) -> bool:
    if hosted.name != "completion" or hosted.preset != "completion":
        return False
    # A different community on the same preset may have founded its own bench.
    act = next((a for a in reversed(hosted.record) if a["kind"] in ("deposit", "modify")
                and a.get("fields", {}).get("holding") == "the society's sealed record"), {})
    return act.get("kind") == "deposit" and act["fields"].get("within") == "record of the run" and act["fields"].get("digest") == SOCIETY_SHA


def instruments(hosted) -> dict:
    if not founding_bench(hosted):
        return {}
    try:
        admitted = original_tools(SOCIETY.stat().st_mtime_ns)
    except (OSError, ValueError):
        admitted = {}
    out = {}
    for name, spec in {**bench.TOOLS, **admitted}.items():
        definition = {"name": name, "about": spec["about"], "params": spec["params"], "holding": "bench",
                      "draws": "bench runs", "language": LANGUAGE, "reads": ["shelf"],
                      "implementation": tools.digest_of(source_digests())}
        if name in admitted:
            definition["admission"] = {"society sha256": SOCIETY_SHA, "turn": spec["admitted"]}
            definition["code"] = spec["code"]
            definition["digest"] = hashlib.sha256(spec["code"].encode()).hexdigest()
            definition["series params"] = spec.get("series params", ["series"])
        else:
            definition["digest"] = tools.digest_of({"tool": name, "sources": source_digests()})
        out[name] = definition
    return out


@lru_cache(maxsize=1)
def series_index() -> dict:
    index = {p.name: sha(p) for p in (SHELF / "series").glob("*.bulk.json")}
    if tools.digest_of(index) != SERIES_INDEX_SHA:
        raise ValueError("the local WDI series differ from the original bulk shelf")
    return index


@lru_cache(maxsize=1)
def catalogue() -> list[dict]:
    if sha(SHELF / "catalogue.json") != METADATA["catalogue.json"]:
        raise ValueError("the catalogue differs from the book's shelf")
    return bench.shelf.catalogue(cached_only=True)


def shelf_page(query: dict) -> dict:
    """Look up an indicator or browse the original catalogue 20 entries at a time."""
    try:
        offset = int(query.get("offset", 0))
    except (TypeError, ValueError):
        return {"content": None, "content status": "offset must be a nonnegative integer"}
    if offset < 0:
        return {"content": None, "content status": "offset must be a nonnegative integer"}
    code = str(query.get("series", "")).strip().upper()
    terms = str(query.get("search", "")).casefold().split()
    try:
        rows = catalogue()
        index = series_index()
    except (ValueError, OSError):
        return {"content": None, "content status": "the book's verified WDI shelf is unavailable"}
    matches = []
    for row in rows:
        if code and row["code"] != code:
            continue
        text = " ".join([row["code"], row["name"], row["note"], row["organisation"], *row["topics"]]).casefold()
        if all(term in text for term in terms):
            matches.append(row)
    end = offset + 20
    return {"content": {"catalogue sha256": METADATA["catalogue.json"], "WDI archive": ARCHIVE_SHA, "matches": len(matches),
                        "next offset": end if end < len(matches) else None,
                        "indicators": [{**r, "series sha256": index[r["code"] + ".bulk.json"]} for r in matches[offset:end]]}}


def execute(tool: dict, params: dict) -> tuple[dict, dict]:
    """Run the original operation and verify the exact series it actually read."""
    try:
        expected = series_index()
        with tools.RUNS:
            process = subprocess.run([sys.executable, "-I", str(Path(__file__).resolve())],
                                     input=json.dumps({"tool": tool, "params": params}),
                                     capture_output=True, encoding="utf-8", timeout=120, check=False)
        if process.returncode:
            return {"refused": "the book bench worker did not complete"}, {}
        answer = json.loads(process.stdout)
        result = answer["result"]
        if "refused" in result:
            return result, {}
        if answer["implementation"] != tool["implementation"]:
            raise ValueError("the worker's implementation differs from the instrument the node described")
        inputs = {**METADATA, "WDI archive": ARCHIVE_SHA, "WDI series index": SERIES_INDEX_SHA,
                  "implementation": answer["implementation"], **answer["engine"]}
        if "admission" in tool:
            inputs["admitting society"] = SOCIETY_SHA
        for row in result["inputs"]:
            if row["sha256"] != expected.get(row["code"] + ".bulk.json"):
                raise ValueError(f"{row['code']} differs from the original bulk shelf")
            inputs[row["code"]] = row["sha256"]
        return result, inputs
    except (OSError, subprocess.TimeoutExpired):
        return {"refused": "the local bench or its shelf is unavailable, or the worker exceeded its time limit"}, {}
    except (ValueError, KeyError) as why:
        return {"refused": str(why)[:300]}, {}


def worker(tool: dict, params: dict) -> dict:
    from functools import partial
    from types import SimpleNamespace
    shelf = bench.shelf
    implementation = tools.digest_of(source_digests())
    for name, digest in METADATA.items():
        path = (ROOT / "data/products" if name == "naming.json" else SHELF) / name
        if sha(path) != digest:
            raise ValueError(f"{name} differs from the book's original shelf")
    # This binding lives only in the single-request child. Every series comes
    # from its compact bulk file, including weights and secondary series.
    bench.shelf = SimpleNamespace(catalogue=partial(shelf.catalogue, cached_only=True),
                                  economies=partial(shelf.economies, cached_only=True),
                                  series=partial(shelf.series, bulk_only=True))
    name = tool["name"]
    engine = {}
    if name in bench.progress.OPS:
        engine["science.progress engine"] = sha(bench.progress.ENGINE.program)
    result = bench.run(name, params, {name: tool} if "admission" in tool else None)
    return {"result": result, "engine": engine, "implementation": implementation}


if __name__ == "__main__":
    try:
        request = json.load(sys.stdin)
        answer = worker(request["tool"], request["params"])
    except OSError:
        answer = {"result": {"refused": "a required local shelf file or scientific engine is unavailable"}}
    except (ValueError, KeyError, TypeError) as error:
        answer = {"result": {"refused": str(error)[:300]}}
    print(json.dumps(answer))
