"""Python client for the Aesthesis C++20 engine (ADR 0283).

Bridges musicology (pitch, tuning, rhythm, harmony, counterpoint),
philosophy (values VAF, plural aesthetics / Hodge decomposition / quotient tower),
and kategoria::rosetta (ADR 0282 Four Universal Common Languages).
"""

from __future__ import annotations

import json
import os
import subprocess
import threading
from pathlib import Path
from typing import Any


REPO_ROOT = Path(__file__).resolve().parents[3]
ENGINE_SRC = REPO_ROOT / "applications" / "aesthesis" / "engine" / "aesthesis_engine.cpp"
ENGINE_BIN = REPO_ROOT / "build" / "aesthesis" / "aesthesis_engine"

INCLUDE_DIRS = [
    REPO_ROOT / "api" / "cpp",
    REPO_ROOT / "domains" / "musicology" / "pitch" / "include",
    REPO_ROOT / "domains" / "musicology" / "tuning" / "include",
    REPO_ROOT / "domains" / "musicology" / "rhythm" / "include",
    REPO_ROOT / "domains" / "musicology" / "harmony" / "include",
    REPO_ROOT / "domains" / "musicology" / "counterpoint" / "include",
    REPO_ROOT / "domains" / "philosophy" / "values" / "include",
    REPO_ROOT / "domains" / "philosophy" / "aesthetics" / "include",
    REPO_ROOT / "foundations" / "kategoria" / "rosetta_compilers" / "include",
]

SYSTEM_INCLUDE_DIRS = [
    REPO_ROOT / "foundations" / "morphe" / "arithmetic" / "include",
    REPO_ROOT / "foundations" / "morphe" / "algebra" / "include",
    REPO_ROOT / "foundations" / "morphe" / "combinatorics" / "include",
    REPO_ROOT / "foundations" / "apodeixis" / "argumentation" / "include",
    REPO_ROOT / "foundations" / "apodeixis" / "kernel" / "include",
]

WATCHED_HEADERS = [
    ENGINE_SRC,
    REPO_ROOT / "api" / "cpp" / "science" / "aesthesis.hpp",
    REPO_ROOT / "domains" / "musicology" / "rhythm" / "include" / "musicology" / "rhythm" / "rhythm.hpp",
    REPO_ROOT / "domains" / "musicology" / "harmony" / "include" / "musicology" / "harmony" / "harmony.hpp",
    REPO_ROOT / "domains" / "musicology" / "counterpoint" / "include" / "musicology" / "counterpoint" / "counterpoint.hpp",
    REPO_ROOT / "domains" / "philosophy" / "values" / "include" / "philosophy" / "values" / "vaf.hpp",
    REPO_ROOT / "domains" / "philosophy" / "aesthetics" / "include" / "philosophy" / "aesthetics" / "judgment.hpp",
    REPO_ROOT / "foundations" / "kategoria" / "rosetta_compilers" / "include" / "kategoria" / "rosetta_compilers" / "four_language_compilers.hpp",
]


def ensure_built(force: bool = False) -> Path:
    """Compile the native C++20 aesthesis_engine binary if missing or stale."""
    ENGINE_BIN.parent.mkdir(parents=True, exist_ok=True)
    if not force and ENGINE_BIN.exists():
        bin_mtime = ENGINE_BIN.stat().st_mtime
        if all((not h.exists()) or h.stat().st_mtime <= bin_mtime for h in WATCHED_HEADERS):
            return ENGINE_BIN

    cmd = ["g++", "-std=c++20", "-O3", "-Wall", "-Wextra", "-Wpedantic", "-Werror"]
    for inc in INCLUDE_DIRS:
        cmd.extend(["-I", str(inc)])
    for inc in SYSTEM_INCLUDE_DIRS:
        cmd.extend(["-isystem", str(inc)])
    cmd.extend([str(ENGINE_SRC), "-o", str(ENGINE_BIN)])

    proc = subprocess.run(cmd, capture_output=True, text=True)
    if proc.returncode != 0:
        raise RuntimeError(f"Failed to build aesthesis_engine:\n{proc.stderr}")
    return ENGINE_BIN


class AesthesisEngine:
    """Persistent line-delimited JSON worker wrapping the compiled C++20 engine."""

    def __init__(self, rebuild: bool = False) -> None:
        self._bin = ensure_built(force=rebuild)
        self._lock = threading.Lock()
        self._proc: subprocess.Popen[str] | None = None

    def _ensure_proc(self) -> subprocess.Popen[str]:
        if self._proc is None or self._proc.poll() is not None:
            self._proc = subprocess.Popen(
                [str(self._bin)],
                stdin=subprocess.PIPE,
                stdout=subprocess.PIPE,
                stderr=subprocess.PIPE,
                text=True,
                bufsize=1,
            )
        return self._proc

    def ask(self, payload: dict[str, Any]) -> dict[str, Any]:
        with self._lock:
            proc = self._ensure_proc()
            assert proc.stdin is not None and proc.stdout is not None
            proc.stdin.write(json.dumps(payload, separators=(",", ":")) + "\n")
            proc.stdin.flush()
            line = proc.stdout.readline()
            if not line:
                err = proc.stderr.read() if proc.stderr else ""
                self._proc = None
                raise RuntimeError(f"aesthesis_engine closed unexpectedly: {err}")
            resp = json.loads(line)
            if not resp.get("ok"):
                raise ValueError(resp.get("error", "Unknown engine error"))
            return resp["result"]

    def close(self) -> None:
        with self._lock:
            if self._proc is not None:
                try:
                    self._proc.terminate()
                    self._proc.wait(timeout=2)
                except Exception:
                    pass
                self._proc = None

    # ---- High-level typed entry points ----

    def catalog(self) -> dict[str, Any]:
        return self.ask({"op": "catalog"})

    def tonnetz(
        self,
        word: str = "PLPLPL",
        root_pc: int = 0,
        mode: str = "major",
        system: str = "equal-12",
        ref_hz: float = 261.6255653,
    ) -> dict[str, Any]:
        return self.ask({
            "op": "tonnetz",
            "word": word,
            "root_pc": root_pc,
            "mode": mode,
            "system": system,
            "ref_hz": ref_hz,
        })

    def roughness(
        self,
        system: str = "meantone-1/4",
        ref_hz: float = 261.6255653,
        samples: int = 241,
        n_partials: int = 6,
        rolloff: float = 0.88,
    ) -> dict[str, Any]:
        return self.ask({
            "op": "roughness",
            "system": system,
            "ref_hz": ref_hz,
            "samples": samples,
            "n_partials": n_partials,
            "rolloff": rolloff,
        })

    def rhythm(self, cycles: list[dict[str, Any]]) -> dict[str, Any]:
        return self.ask({"op": "rhythm", "cycles": cycles})

    def counterpoint(
        self,
        cantus_firmus: list[int],
        counterpoint: list[int],
        voices: list[list[int]] | None = None,
        forbid_crossing: bool = True,
    ) -> dict[str, Any]:
        req: dict[str, Any] = {
            "op": "counterpoint",
            "cantus_firmus": cantus_firmus,
            "counterpoint": counterpoint,
            "forbid_crossing": forbid_crossing,
        }
        if voices is not None:
            req["voices"] = voices
        return self.ask(req)

    def rosetta(
        self,
        system_id: str = "H01",
        src: int = 0,
        dst: int = 2,
        hub: int = 1,
        custom_fibers: list[float] | None = None,
        int_trace: int | None = None,
    ) -> dict[str, Any]:
        req: dict[str, Any] = {"op": "rosetta", "system_id": system_id, "src": src, "dst": dst, "hub": hub}
        if custom_fibers is not None:
            req["custom_fibers"] = custom_fibers
        if int_trace is not None:
            req["int_trace"] = int_trace
        return self.ask(req)

    def values(self, payload: dict[str, Any] | None = None) -> dict[str, Any]:
        req = {"op": "values"}
        if payload:
            req.update(payload)
        return self.ask(req)

    def aesthetics(self, payload: dict[str, Any]) -> dict[str, Any]:
        req = {"op": "aesthetics"}
        req.update(payload)
        return self.ask(req)


_DEFAULT_ENGINE: AesthesisEngine | None = None


def default_engine() -> AesthesisEngine:
    global _DEFAULT_ENGINE
    if _DEFAULT_ENGINE is None:
        _DEFAULT_ENGINE = AesthesisEngine()
    return _DEFAULT_ENGINE
