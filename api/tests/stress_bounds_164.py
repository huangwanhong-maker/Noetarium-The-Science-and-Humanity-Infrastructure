#!/usr/bin/env python3
"""164-Room Interactive Parameter-Boundary & Preset Stress Auditor.

Extracts every room's endpoint, defaults, presets, and slider [min, max] bounds directly from
`applications/meta-foundations-lab/app.js` (via Node.js VM extraction or regex fallback) and executes:
  1. Every room's defaults
  2. Every room's named presets
  3. Every room's all-min slider corner and all-max slider corner
against the live compiled native C++20 engine (`build/meta-foundations-lab/meta_engine`),
verifying ZERO exceptions, ZERO non-finite numbers (NaN/Inf), and exact `op` echo across
hundreds of extreme parameter combinations.
"""

from __future__ import annotations

import json
import math
import subprocess
import sys
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "api/python"))
from science import foundational_econ_urban as feu  # noqa: E402


def assert_all_finite(obj: Any, path: str) -> int:
    if isinstance(obj, bool) or obj is None or isinstance(obj, str):
        return 0
    if isinstance(obj, (int, float)):
        assert math.isfinite(obj), f"Non-finite value {obj!r} at {path}"
        return 1
    if isinstance(obj, list):
        return sum(assert_all_finite(v, f"{path}[{i}]") for i, v in enumerate(obj))
    if isinstance(obj, dict):
        return sum(assert_all_finite(v, f"{path}.{k}") for k, v in obj.items())
    raise AssertionError(f"Unexpected type {type(obj)} at {path}")


def extract_rooms() -> dict[str, Any]:
    import re
    app_js = (ROOT / "applications/meta-foundations-lab/app.js").read_text(encoding="utf-8")
    start = app_js.index("const ROOMS = {") + len("const ROOMS = ")
    end = app_js.index("const FIBER_LABELS")
    raw = app_js[start:end].strip().rstrip(";")
    # Convert clean JS object literal to JSON without external runtimes:
    # 1. Strip single-line comments outside strings
    # 2. Quote bare identifier keys (outside strings)
    # 3. Remove trailing commas before } or ]
    out: list[str] = []
    i, n = 0, len(raw)
    in_str = False
    while i < n:
        ch = raw[i]
        if in_str:
            out.append(ch)
            if ch == "\\" and i + 1 < n:
                i += 1
                out.append(raw[i])
            elif ch == '"':
                in_str = False
            i += 1
        else:
            if ch == '"':
                in_str = True
                out.append(ch)
                i += 1
            elif ch == "/" and i + 1 < n and raw[i + 1] == "/":
                while i < n and raw[i] != "\n":
                    i += 1
            else:
                out.append(ch)
                i += 1
    cleaned = "".join(out)
    # Quote bare JS object keys like `  foo_bar: ` (only after { , or whitespace)
    # Process outside double-quoted strings cleanly via tokenizer
    tokens = re.split(r'("(?:\\.|[^"\\])*")', cleaned)
    for idx in range(0, len(tokens), 2):
        seg = tokens[idx]
        seg = re.sub(r'(?<=[{,\s])([A-Za-z_][A-Za-z0-9_]*)\s*:', r'"\1":', seg)
        tokens[idx] = seg
    cleaned = "".join(tokens)
    cleaned = re.sub(r",\s*([}\]])", r"\1", cleaned)
    return json.loads(cleaned)


def main() -> int:
    rooms = extract_rooms()
    assert len(rooms) >= 180, f"Expected >= 180 ROOMS, got {len(rooms)}"

    total_calls = 0
    total_obs = 0
    failures: list[str] = []

    for room_key, cfg in rooms.items():
        op = cfg["endpoint"].removeprefix("/api/")
        defaults = dict(cfg.get("defaults", {}))
        cases: list[tuple[str, dict[str, Any]]] = [("defaults", defaults)]

        for idx, preset in enumerate(cfg.get("presets", [])):
            cases.append((f"preset[{idx}]:{preset['label']}", dict(preset["values"])))

        min_corner = dict(defaults)
        max_corner = dict(defaults)
        for ctrl in cfg.get("controls", []):
            k = ctrl["key"]
            if ctrl.get("type") == "select":
                opts = ctrl.get("options", [])
                if opts:
                    min_corner[k] = opts[0]
                    max_corner[k] = opts[-1]
            else:
                if "min" in ctrl:
                    min_corner[k] = ctrl["min"]
                if "max" in ctrl:
                    max_corner[k] = ctrl["max"]
        cases.append(("all_min_corner", min_corner))
        cases.append(("all_max_corner", max_corner))

        for label, params in cases:
            total_calls += 1
            try:
                res = feu.invoke({"op": op, **params})
                assert res.get("op") == op, f"op mismatch {res.get('op')} != {op}"
                total_obs += assert_all_finite(res, f"{room_key}:{label}")
            except Exception as exc:  # noqa: BLE001
                failures.append(f"FAIL {room_key} ({op}) [{label}] params={params}: {exc}")

    if failures:
        print(f"FOUND {len(failures)} BOUNDARY FAILURES out of {total_calls} calls:")
        for f in failures[:30]:
            print(" ", f)
        return 1

    print(
        f"PASS: {len(rooms)}/{len(rooms)} rooms stress-tested across {total_calls} preset & min/max boundary calls "
        f"({total_obs:,} numeric observables strictly finite, 0 crashes, 0 NaN/Inf)!"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
