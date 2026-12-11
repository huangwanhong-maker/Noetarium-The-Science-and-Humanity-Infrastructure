"""Physical computing: the domain's simulators run as experiments, and the energy of a verified result booked with every
overhead beside its physical floors (ADR 0223).

The domain composed in ``api/cpp/science/physical_computing.hpp``, behind one engine for each family of substrates
(``api/cpp/engines/physical-computing/<family>/main.cpp``, each around ``science/physical_computing/<family>.hpp``) and one
for the account alone (``ledger``), so that no engine holds every simulator and each builds in its own time. Profiles of
declared energy (``noetarium.energy-profile/1``) are the domain's data, under ``domains/physical-computing/profiles/``;
this module reads them and sends them whole, so that no engine reads a file.

    from science import physical_computing as pc
    pc.catalogue()                                   # every built family's experiments, with their parameters
    r = pc.run_account("photonics.mesh", {"modes": 16})
    r["energy"]["account"]["total"]                  # J per verified result, an interval
    r["energy"]["comparison"]["verdict"]             # against the matched digital baseline
    pc.account(pc.profile("photonics.mesh"), workload={...})
    pc.floors(temperature=300)

Everything the engines answer is computed by the domain and the foundations; nothing here computes energy.
"""

from __future__ import annotations

import copy
import json
from pathlib import Path
from typing import Any, Iterable

from .engines import ROOT, Engine, EngineError

DOMAIN = ROOT / "domains" / "physical-computing"
PROFILES = DOMAIN / "profiles"
SOURCES = ROOT / "api" / "cpp" / "engines" / "physical-computing"
FORMAT = "noetarium.energy-profile/1"

# The families, in the domain's order, by the name their adapter and engine carry.
FAMILIES = ["fluids", "chemical", "molecular", "photonics", "probabilistic", "analogue", "living", "learning", "spintronics",
            "memristive", "thermal", "geophysical", "plasma", "infrastructure", "quantum", "mechanical", "soft_matter", "language"]

_ENGINES: dict[str, Engine] = {}


def engine(name: str) -> Engine:
    """The engine of a family (or 'ledger'), built into data/cache/engines/api/physical-computing/<name>/."""
    if name not in _ENGINES:
        source = SOURCES / name / "main.cpp"
        if not source.exists():
            raise EngineError(f"no engine for {name}: {source.relative_to(ROOT)} is not written")
        # the families' headers stand one level deeper than the include directories science.engines finds
        extra = sorted(p for p in (DOMAIN / "substrates").glob("*/include") if p.is_dir())
        _ENGINES[name] = Engine(f"api/physical-computing/{name}", source=source, extra_includes=extra, env=f"NOETARIUM_PC_{name.upper()}_ENGINE")
    return _ENGINES[name]


def families() -> list[str]:
    """The families whose engine is written, in the domain's order."""
    return [f for f in FAMILIES if (SOURCES / f / "main.cpp").exists()]


def family_of(experiment: str) -> str:
    head = experiment.split(".", 1)[0]
    if head not in FAMILIES:
        raise EngineError(f"no family named {head} (from {experiment})")
    return head


def build(names: Iterable[str] | None = None, force: bool = False, log=print) -> bool:
    """Compile the ledger and the named families' engines (all written ones by default) if stale; True when all are ready."""
    ok = True
    for name in ["ledger", *(names if names is not None else families())]:
        ok = engine(name).build(force=force, log=log) and ok
    return ok


def status() -> dict[str, Any]:
    out = {}
    for name in ["ledger", *families()]:
        out[name] = engine(name).status()
    return {"built": all(s["built"] for s in out.values()), "current": all(s["current"] for s in out.values()), "engines": out}


def ask(name: str, op: str, timeout: float = 600.0, **kwargs: Any) -> dict[str, Any]:
    e = engine(name)
    if not e.program.exists():
        e.build(log=lambda *_: None)
    return e.ask(op, timeout=timeout, **kwargs)


# ---- profiles ---------------------------------------------------------------------------------------------------------

_PROFILES: dict[str, dict] | None = None
_STAMP: tuple | None = None


def profiles(reload: bool = False) -> dict[str, dict]:
    """Every declared profile by its id, each with its family and its file; read again when a file changes."""
    global _PROFILES, _STAMP
    files = sorted(PROFILES.glob("*.json"))
    stamp = tuple((f.name, f.stat().st_mtime_ns) for f in files)
    if _PROFILES is not None and stamp == _STAMP and not reload:
        return _PROFILES
    out: dict[str, dict] = {}
    for f in files:
        doc = json.loads(f.read_text(encoding="utf-8"))
        if doc.get("format") != FORMAT:
            raise ValueError(f"{f.name} is not {FORMAT}")
        for p in doc.get("profiles", []):
            if p["id"] in out:
                raise ValueError(f"two profiles named {p['id']}")
            out[p["id"]] = {**p, "family": doc.get("family", ""), "file": f.relative_to(ROOT).as_posix()}
    _PROFILES, _STAMP = out, stamp
    return out


def profile(id: str, overrides: dict[str, Any] | None = None) -> dict:
    """A profile by its id, with parameters overridden: {key: value | [lo, hi] | {value, grade, source} | None (removed)}.
    An override keeps the parameter's grade and source unless it gives its own, and says that it is an override."""
    p = copy.deepcopy(profiles()[id]) if isinstance(id, str) else copy.deepcopy(id)
    for key, v in (overrides or {}).items():
        params = p.setdefault("parameters", {})
        if v is None:
            params.pop(key, None)
            continue
        old = params.get(key, {})
        new = dict(old) if isinstance(old, dict) else {"value": old}
        if isinstance(v, dict):
            new.update(v)
        else:
            new["value"] = v
            new["grade"] = "C"
            new["source"] = "set here" + (f" (was {old.get('value')}, {old.get('source', '')})" if isinstance(old, dict) and old else "")
        params[key] = new
    return p


# ---- requests -----------------------------------------------------------------------------------------------------------

def catalogue(names: Iterable[str] | None = None) -> list[dict]:
    """The experiments of every built family (or the named ones), with their parameters and default profiles."""
    out: list[dict] = []
    for name in names if names is not None else families():
        e = engine(name)
        if not e.program.exists():
            continue
        out += e.ask("catalogue")["experiments"]
    return out


def keys() -> list[dict]:
    """The parameters a profile may declare, with their units, directions, admissible ranges and stages."""
    return ask("ledger", "keys")["keys"]


def floors(**kwargs: Any) -> dict:
    """The physical floors at a temperature (K), for b bits, a wavelength (m), a precision and a cold stage (K)."""
    return ask("ledger", "floors", **kwargs)


def account(profile: dict | str, workload: dict, rule: str = "none", baseline: dict | str | None = None,
            baseline_workload: dict | None = None, utilisations: list[float] | None = None, **kwargs: Any) -> dict:
    """The account of one verified result of `workload` under `profile`, and against a baseline where one is named."""
    req: dict[str, Any] = {"profile": profile_of(profile), "workload": workload, "rule": rule}
    if baseline is not None:
        req["baseline"] = profile_of(baseline)
    if baseline_workload is not None:
        req["baseline_workload"] = baseline_workload
    if utilisations is not None:
        req["utilisations"] = utilisations
    req.update(kwargs)
    return ask("ledger", "account", **req)


def run(experiment: str, params: dict | None = None) -> dict:
    """One run of an experiment."""
    return ask(family_of(experiment), "run", experiment=experiment, params=params or {})


def run_account(experiment: str, params: dict | None = None, profile: dict | str | None = None, baseline: dict | str | None = None,
                overrides: dict | None = None, baseline_overrides: dict | None = None, rule: str | None = None,
                utilisations: list[float] | None = None) -> dict:
    """A run and the account of its result: under the experiment's own profile unless another is given, against its own
    matched baseline unless another is given."""
    fam = family_of(experiment)
    desc = next((e for e in catalogue([fam]) if e["id"] == experiment), None)
    if desc is None:
        raise EngineError(f"no experiment named {experiment}")
    prof = profile_of(profile or desc["profile"], overrides)
    req: dict[str, Any] = {"experiment": experiment, "params": params or {}, "profile": prof}
    base = baseline or desc.get("baseline")
    if base:
        req["baseline"] = profile_of(base, baseline_overrides)
    if rule:
        req["rule"] = rule
    req["utilisations"] = utilisations or [0.01, 0.02, 0.05, 0.1, 0.2, 0.3, 0.5, 0.7, 0.9, 1.0]
    return ask(fam, "run_account", **req)


def profile_of(p: dict | str, overrides: dict | None = None) -> dict:
    if isinstance(p, str):
        return profile(p, overrides)
    return profile(p, overrides) if overrides else p
