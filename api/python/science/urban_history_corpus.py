"""Python client and compiler for the C++20 Urban Generative-Relational History Corpus engine (ADR 0214).

Composes archeion::{fixity, holdings, custody, provenance, packages, events, preservation},
morphe::topology::{worldlines, invariants, spins}, plurimetric 3D+1D GIS geometry, discrete
Helmholtz-Hodge decomposition, U(1) gauge holonomy, and Wick-rotated complex spacetime evolution.
"""

from __future__ import annotations

import json
import subprocess
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[3]
ENGINE_SRC = ROOT / "api" / "cpp" / "engines" / "urban-history-corpus" / "main.cpp"
ENGINE_BIN = ROOT / "data" / "cache" / "engines" / "urban-history-corpus" / "engine"

INCLUDE_DIRS = [
    ROOT / "api" / "cpp",
    ROOT / "foundations" / "archeion" / "fixity" / "include",
    ROOT / "foundations" / "archeion" / "holdings" / "include",
    ROOT / "foundations" / "archeion" / "arrangement" / "include",
    ROOT / "foundations" / "archeion" / "provenance" / "include",
    ROOT / "foundations" / "archeion" / "custody" / "include",
    ROOT / "foundations" / "archeion" / "retention" / "include",
    ROOT / "foundations" / "archeion" / "access" / "include",
    ROOT / "foundations" / "archeion" / "packages" / "include",
    ROOT / "foundations" / "archeion" / "datasets" / "include",
    ROOT / "foundations" / "archeion" / "events" / "include",
    ROOT / "foundations" / "archeion" / "preservation" / "include",
    ROOT / "foundations" / "apodeixis" / "kernel" / "include",
    ROOT / "foundations" / "morphe" / "algebra" / "include",
    ROOT / "foundations" / "morphe" / "arithmetic" / "include",
    ROOT / "foundations" / "morphe" / "combinatorics" / "include",
    ROOT / "foundations" / "morphe" / "formal" / "include",
    ROOT / "foundations" / "morphe" / "topology" / "include",
]

WATCH_FILES = [
    ENGINE_SRC,
    ROOT / "api" / "cpp" / "science" / "urban_history_corpus.hpp",
    ROOT / "foundations" / "archeion" / "events" / "include" / "archeion" / "events" / "spacetime.hpp",
    ROOT / "foundations" / "archeion" / "events" / "include" / "archeion" / "events" / "corpus.hpp",
    ROOT / "foundations" / "archeion" / "preservation" / "include" / "archeion" / "preservation" / "preservation.hpp",
]


def ensure_built(force: bool = False) -> Path:
    """Compile the C++20 engine if absent or older than its headers."""
    ENGINE_BIN.parent.mkdir(parents=True, exist_ok=True)
    if not force and ENGINE_BIN.exists():
        bin_mtime = ENGINE_BIN.stat().st_mtime
        if all(p.exists() and p.stat().st_mtime <= bin_mtime for p in WATCH_FILES):
            return ENGINE_BIN
    cmd = [
        "g++",
        "-std=c++20",
        "-O3",
        "-Wall",
        "-Wextra",
        "-Wpedantic",
        str(ENGINE_SRC),
        "-o",
        str(ENGINE_BIN),
    ]
    for inc in INCLUDE_DIRS:
        cmd.extend(["-I", str(inc)])
    res = subprocess.run(cmd, capture_output=True, text=True)
    if res.returncode != 0:
        raise RuntimeError(f"Failed to compile urban_history_corpus engine:\n{res.stderr}")
    return ENGINE_BIN


def ask(request: dict[str, Any]) -> dict[str, Any]:
    """Send a single JSON request to the compiled C++20 engine and return the parsed JSON answer."""
    exe = ensure_built()
    payload = json.dumps(request, ensure_ascii=False)
    res = subprocess.run([str(exe)], input=payload, capture_output=True, text=True, check=False)
    if res.returncode != 0:
        raise RuntimeError(f"Engine error ({res.returncode}): {res.stderr.strip() or res.stdout.strip()}")
    out = json.loads(res.stdout)
    if isinstance(out, dict) and "ok" in out:
        if not out["ok"]:
            raise RuntimeError(f"Engine refused request: {out.get('error', 'unknown error')}")
        return out["result"]
    if isinstance(out, dict) and "error" in out and len(out) == 1:
        raise RuntimeError(f"Engine refused request: {out['error']}")
    return out


def audit(corpus: dict[str, Any], **kwargs: Any) -> dict[str, Any]:
    return ask({"op": "audit", "corpus": corpus, **kwargs})


def event_complex(corpus: dict[str, Any], min_standing: str = "proposed") -> dict[str, Any]:
    return ask({"op": "complex", "corpus": corpus, "min_standing": min_standing})


def metrics(corpus: dict[str, Any], metric: str = "wgs84_3d", c_eff: float = 1000.0, **kwargs: Any) -> dict[str, Any]:
    return ask({"op": "metrics", "corpus": corpus, "metric": metric, "c_eff": c_eff, **kwargs})


def dynamics(corpus: dict[str, Any], t_evol: float = 1.0, beta_evol: float = 0.5, **kwargs: Any) -> dict[str, Any]:
    return ask({"op": "dynamics", "corpus": corpus, "t_evol": t_evol, "beta_evol": beta_evol, **kwargs})


def export_rdf(corpus: dict[str, Any], base_iri: str | None = None) -> dict[str, Any]:
    req: dict[str, Any] = {"op": "rdf", "corpus": corpus}
    if base_iri:
        req["base_iri"] = base_iri
    return ask(req)


def package_bagit(payload_text: dict[str, str] | None = None, payload_files: dict[str, str] | None = None,
                  info: list[list[str]] | None = None, date: str = "2026-12-05") -> dict[str, Any]:
    return ask({
        "op": "package",
        "payload_text": payload_text or {},
        "payload_files": payload_files or {},
        "info": info or [],
        "date": date,
    })


def analyze_all(corpus: dict[str, Any], **kwargs: Any) -> dict[str, Any]:
    return ask({"op": "all", "corpus": corpus, **kwargs})
