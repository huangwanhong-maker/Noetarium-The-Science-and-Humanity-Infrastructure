"""Noetarium Multiscale Life & Earth Python API.

Thin, zero-duplication Python bindings over the compiled native C++20 engine
(`build/biosphere-earth-lab/multiscale_engine`), exposing:
  - cell_lab(**params)        : MAPK cascade, Hodgkin-Huxley, Nernst/GHK, Tyson-Novak cycle,
                                FBA bioenergetics, ADR 0279 UTP -> 5'-expansion bridge, telegraph, adaptation
  - microbe_lab(**params)     : Monod chemostat, Scott-Hwa proteome laws, Luria-Delbruck, persistence,
                                phage lambda switch, Nowak-May viral dynamics, Regoes MSW, cross-feeding
  - physiology_lab(**params)  : anatomy::vessels Poiseuille/Murray solver, Windkessel, Hb-O2 Bohr, IVGTT, Kleiber
  - air_sea_lab(**params)     : COARE 3.5 bulk fluxes, Weiss/Wanninkhof CO2, JONSWAP waves, finite-depth dispersion
  - biosphere_earth(**params) : Coupled Ocean vs C3 Leaf CO2 uptake + 34-system Rosetta 10-fiber atlas
"""

from __future__ import annotations

import json
import subprocess
from pathlib import Path
from typing import Any

REPO_ROOT = Path(__file__).resolve().parents[3]
ENGINE_BIN = REPO_ROOT / "build" / "biosphere-earth-lab" / "multiscale_engine"


def invoke(payload: dict[str, Any], engine: Path | None = None) -> dict[str, Any]:
    binary = engine or ENGINE_BIN
    if not binary.exists():
        raise FileNotFoundError(f"Multiscale C++20 engine binary not found at {binary}")
    proc = subprocess.run(
        [str(binary)],
        input=json.dumps(payload),
        text=True,
        capture_output=True,
        check=False,
    )
    data = json.loads(proc.stdout) if proc.stdout.strip() else {"error": proc.stderr.strip()}
    if proc.returncode != 0 or "error" in data:
        raise RuntimeError(data.get("error", f"engine exited with status {proc.returncode}"))
    return data


def cell_lab(**kwargs: Any) -> dict[str, Any]:
    return invoke({"op": "cell-lab", **kwargs})


def microbe_lab(**kwargs: Any) -> dict[str, Any]:
    return invoke({"op": "microbe-lab", **kwargs})


def physiology_lab(**kwargs: Any) -> dict[str, Any]:
    return invoke({"op": "physiology-lab", **kwargs})


def air_sea_lab(**kwargs: Any) -> dict[str, Any]:
    return invoke({"op": "air-sea-lab", **kwargs})


def biosphere_earth(**kwargs: Any) -> dict[str, Any]:
    return invoke({"op": "biosphere-earth", **kwargs})


def planetary_climate(**kwargs: Any) -> dict[str, Any]:
    return invoke({"op": "planetary-climate", **kwargs})


def emergence_earth(**kwargs: Any) -> dict[str, Any]:
    return invoke({"op": "emergence-earth", **kwargs})


def demography_worlds(**kwargs: Any) -> dict[str, Any]:
    return invoke({"op": "demography-worlds", **kwargs})


def mechanics_precision(**kwargs: Any) -> dict[str, Any]:
    return invoke({"op": "mechanics-precision", **kwargs})


def earth_tissue_logic(**kwargs: Any) -> dict[str, Any]:
    return invoke({"op": "earth-tissue-logic", **kwargs})
