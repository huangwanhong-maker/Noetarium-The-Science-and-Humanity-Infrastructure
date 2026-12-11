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

Since ADR 0224 an account may also be booked on a system of devices (``noetarium.hardware/1``: an environment, thermal
zones, and devices of declared kinds, each with its parameters, supply, zone and stage; ``computer/hardware/``). Devices
may name presets from the domain's catalogues (``domains/physical-computing/devices/``, ``noetarium.devices/1``), and
example systems stand under ``domains/physical-computing/systems/``:

    s = pc.system("photonics.bench")                         # resolved: presets merged
    pc.system_account(s, workload={...})                     # the hardware account, a superset of a profile's
    pc.run_system("photonics.mesh", {"modes": 16}, s)        # a run booked on the system
    pc.sweep(s, "environment.ambient_temperature", [280, 300, 320], experiment="photonics.mesh")
    pc.translate(pc.profile("photonics.mesh"))               # the system whose account is the profile's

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
DEVICES = DOMAIN / "devices"
SYSTEMS = DOMAIN / "systems"
SOURCES = ROOT / "api" / "cpp" / "engines" / "physical-computing"
FORMAT = "noetarium.energy-profile/1"
DEVICES_FORMAT = "noetarium.devices/1"
HARDWARE_FORMAT = "noetarium.hardware/1"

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
        req.update(_baseline(profile_of(base, baseline_overrides) if baseline_overrides else base))
    if rule:
        req["rule"] = rule
    req["utilisations"] = utilisations or [0.01, 0.02, 0.05, 0.1, 0.2, 0.3, 0.5, 0.7, 0.9, 1.0]
    return ask(fam, "run_account", **req)


def profile_of(p: dict | str, overrides: dict | None = None) -> dict:
    if isinstance(p, str):
        return profile(p, overrides)
    return profile(p, overrides) if overrides else p


# ---- systems of devices (ADR 0224) --------------------------------------------------------------------------------------

_DEVICES: dict[str, dict] | None = None
_DEVICES_STAMP: tuple | None = None
_SYSTEMS: dict[str, dict] | None = None
_SYSTEMS_STAMP: tuple | None = None


def _stamp(folder: Path) -> tuple[list[Path], tuple]:
    files = sorted(folder.glob("*.json")) if folder.is_dir() else []
    return files, tuple((f.name, f.stat().st_mtime_ns) for f in files)


def devices(reload: bool = False) -> dict[str, dict]:
    """Every device preset of the domain's catalogues by its id, each with its group and its file."""
    global _DEVICES, _DEVICES_STAMP
    files, stamp = _stamp(DEVICES)
    if _DEVICES is not None and stamp == _DEVICES_STAMP and not reload:
        return _DEVICES
    out: dict[str, dict] = {}
    for f in files:
        doc = json.loads(f.read_text(encoding="utf-8"))
        if doc.get("format") != DEVICES_FORMAT:
            raise ValueError(f"{f.name} is not {DEVICES_FORMAT}")
        for d in doc.get("devices", []):
            if d["id"] in out:
                raise ValueError(f"two device presets named {d['id']}")
            out[d["id"]] = {**d, "group": doc.get("group", f.stem), "file": f.relative_to(ROOT).as_posix()}
    _DEVICES, _DEVICES_STAMP = out, stamp
    return out


def systems(reload: bool = False) -> dict[str, dict]:
    """Every example system by its id, unresolved (its devices may name presets), each with its file."""
    global _SYSTEMS, _SYSTEMS_STAMP
    files, stamp = _stamp(SYSTEMS)
    if _SYSTEMS is not None and stamp == _SYSTEMS_STAMP and not reload:
        return _SYSTEMS
    out: dict[str, dict] = {}
    for f in files:
        doc = json.loads(f.read_text(encoding="utf-8"))
        for s in doc.get("systems", [doc]):
            if s.get("format", doc.get("format")) != HARDWARE_FORMAT:
                raise ValueError(f"{f.name} is not {HARDWARE_FORMAT}")
            if s["id"] in out:
                raise ValueError(f"two systems named {s['id']}")
            out[s["id"]] = {**s, "format": HARDWARE_FORMAT, "file": f.relative_to(ROOT).as_posix()}
    _SYSTEMS, _SYSTEMS_STAMP = out, stamp
    return out


def _quantity(old: Any, v: Any, where: str) -> dict:
    """An override of a quantity: a dict is merged over the old one; a bare value keeps the old unit and law, is graded C
    and says what it replaced."""
    base = dict(old) if isinstance(old, dict) else ({"value": old} if old is not None else {})
    if isinstance(v, dict):
        base.update(v)
        return base
    was = base.get("value")
    base.update({"value": v, "grade": "C", "source": f"set here ({where}" + (f"; was {was}, {base.get('source', '')}" if was is not None else "") + ")"})
    base.pop("reason", None)
    return base


_PRESET_FIELDS = ("kind", "role", "stage", "carries", "supplies", "always_on", "title")


def resolve(system: dict | str) -> dict:
    """A system with every device's preset merged in: the preset gives the kind, role, stage and parameters, the device's
    own fields and parameters prevail, and each parameter taken from a preset says so in its source."""
    s = copy.deepcopy(systems()[system] if isinstance(system, str) else system)
    s.pop("file", None)
    presets = devices()
    for d in s.get("devices", []):
        pid = d.get("preset")
        if not pid:
            continue
        if pid not in presets:
            raise ValueError(f"device {d.get('id')} names the preset {pid}, which no catalogue under {DEVICES.relative_to(ROOT).as_posix()} holds")
        pre = presets[pid]
        if d.get("kind") and d["kind"] != pre["kind"]:
            raise ValueError(f"device {d.get('id')} is a {d['kind']} but its preset {pid} is a {pre['kind']}")
        for k in _PRESET_FIELDS:
            if k in pre and k not in d:
                d[k] = pre[k]
        params: dict[str, Any] = {}
        for k, q in pre.get("parameters", {}).items():
            q = dict(q) if isinstance(q, dict) else {"value": q}
            q["source"] = f"preset {pid}: " + q.get("source", "")
            params[k] = q
        for k, v in (d.get("parameters") or {}).items():
            if v is None:
                params.pop(k, None)
            elif isinstance(v, dict) and "value" in v and "source" in v:
                params[k] = v
            else:
                params[k] = _quantity(params.get(k), v, f"over preset {pid}")
        d["parameters"] = params
    return s


def system(id: dict | str, overrides: dict[str, Any] | None = None) -> dict:
    """A system, resolved, with variables overridden by their ids: environment.<name>, operation.<name>,
    zone.<id>.temperature, device.<id>.<key>; a value of None removes a parameter."""
    s = resolve(id)
    for var, v in (overrides or {}).items():
        head, _, rest = var.partition(".")
        if head in ("environment", "operation"):
            part = s.setdefault(head, {})
            if v is None:
                part.pop(rest, None)
            else:
                part[rest] = _quantity(part.get(rest), v, var)
        elif head == "zone":
            zid, _, key = rest.rpartition(".")
            z = next((z for z in s.get("zones", []) if z["id"] == zid), None)
            if z is None or key != "temperature":
                raise ValueError(f"no zone variable {var}")
            z["temperature"] = "ambient" if v == "ambient" else _quantity(z.get("temperature") if isinstance(z.get("temperature"), dict) else None, v, var)
        elif head == "device":
            did, _, key = rest.rpartition(".")
            d = next((d for d in s.get("devices", []) if d["id"] == did), None)
            if d is None:
                raise ValueError(f"no device named {did} (from {var})")
            params = d.setdefault("parameters", {})
            if v is None:
                params.pop(key, None)
            else:
                params[key] = _quantity(params.get(key), v, var)
        else:
            raise ValueError(f"a variable is environment.<n>, operation.<n>, zone.<id>.temperature or device.<id>.<key>, not {var}")
    return s


def system_of(s: dict | str, overrides: dict | None = None) -> dict:
    return system(s, overrides) if (isinstance(s, str) or overrides or any(d.get("preset") for d in s.get("devices", []))) else s


def kinds() -> list[dict]:
    """The kinds of device a system may use, with their inputs (units, directions, admissible ranges)."""
    return ask("ledger", "kinds")["kinds"]


def translate(profile: dict | str) -> dict:
    """The system of devices whose account is the profile's, stage for stage."""
    return ask("ledger", "translate", profile=profile_of(profile))["system"]


def system_account(system: dict | str, workload: dict, rule: str = "none", baseline: dict | str | None = None,
                   baseline_workload: dict | None = None, utilisations: list[float] | None = None,
                   overrides: dict | None = None, cells: int | None = None, **kwargs: Any) -> dict:
    """The hardware account of one verified result of `workload` on `system`; a baseline may be a profile or a system
    (an id names a system where one is declared under it, else a profile)."""
    req: dict[str, Any] = {"system": system_of(system, overrides), "workload": workload, "rule": rule}
    if baseline is not None:
        req.update(_baseline(baseline))
    if baseline_workload is not None:
        req["baseline_workload"] = baseline_workload
    if utilisations is not None:
        req["utilisations"] = utilisations
    if cells is not None:
        req["cells"] = cells
    req.update(kwargs)
    return ask("ledger", "account", **req)


def _baseline(b: dict | str) -> dict:
    if isinstance(b, str):
        return {"baseline_system": system(b)} if b in systems() else {"baseline": profile(b)}
    return {"baseline_system": system_of(b)} if b.get("format") == HARDWARE_FORMAT or "devices" in b else {"baseline": b}


def run_system(experiment: str, params: dict | None = None, system: dict | str | None = None, baseline: dict | str | None = None,
               overrides: dict | None = None, rule: str | None = None, utilisations: list[float] | None = None,
               cells: int | None = None) -> dict:
    """A run and the hardware account of its result on `system` (the translation of the experiment's own profile when
    none is given), against the experiment's matched baseline unless another is given."""
    fam = family_of(experiment)
    desc = next((e for e in catalogue([fam]) if e["id"] == experiment), None)
    if desc is None:
        raise EngineError(f"no experiment named {experiment}")
    sysj = system_of(system, overrides) if system is not None else translate(desc["profile"])
    if system is None and overrides:
        sysj = globals()["system"](sysj, overrides)
    req: dict[str, Any] = {"experiment": experiment, "params": params or {}, "system": sysj}
    base = baseline or desc.get("baseline")
    if base:
        req.update(_baseline(base))
    if rule:
        req["rule"] = rule
    if cells is not None:
        req["cells"] = cells
    req["utilisations"] = utilisations or [0.01, 0.02, 0.05, 0.1, 0.2, 0.3, 0.5, 0.7, 0.9, 1.0]
    return ask(fam, "run_account", **req)


def sweep(system: dict | str, variable: str, values: list[float], workload: dict | None = None, experiment: str | None = None,
          params: dict | None = None, rule: str = "none", overrides: dict | None = None, cells: int | None = None) -> dict:
    """The account with one variable of the system held at each value in turn: on a given workload, or on the workload of
    an experiment's run."""
    req: dict[str, Any] = {"system": system_of(system, overrides), "variable": variable, "values": list(values), "rule": rule}
    if cells is not None:
        req["cells"] = cells
    if experiment is not None:
        req.update({"experiment": experiment, "params": params or {}})
        return ask(family_of(experiment), "sweep", **req)
    if workload is None:
        raise ValueError("sweep: a workload, or an experiment whose run gives one")
    req["workload"] = workload
    return ask("ledger", "sweep", **req)
