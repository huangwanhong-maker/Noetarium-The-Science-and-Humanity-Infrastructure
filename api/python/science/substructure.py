"""Substructures and influence: what one system's structure at t says about another's at t + ℓ (kinesis's decision 0010).

The problem is kinesis/substructure's (hypotheses, their assessment on the discovery part of a record, the space's operators,
the path down the source's alphabet, the confirmation part read once); the search is any of heuresis's algorithms, composed in
``api/cpp/science/substructure.hpp`` and asked through its engine. The algorithm is a parameter: the result has the same form
whichever one ran.

    from science import substructure
    setting = substructure.setting(source=[x], target=[y], discovery_end=600)
    found = substructure.search(setting, algorithm="genetic", evaluations=400, confirm={"shifts": 199})
    for c in found["confirmations"]:
        print(c["verdict"], c["sentence"])

Gains a search reports are of the discovery part and are biased upward by the choosing; only ``confirm`` (or a search's
``confirm``) reads the confirmation part.
"""

from __future__ import annotations

from typing import Any, Iterable, Sequence

from .engines import ROOT, Engine

ENGINE = Engine(
    "api/substructure",
    source=ROOT / "api" / "cpp" / "engines" / "substructure" / "main.cpp",
    env="NOETARIUM_SUBSTRUCTURE_ENGINE",
)

ALGORITHMS = ("exhaustive", "random", "genetic", "nsga2", "map_elites", "annealing")


def build(log=print) -> bool:
    """Compile the engine if stale; True when ready."""
    return ENGINE.build(log=log)


def ask(op: str, **kwargs: Any) -> dict[str, Any]:
    """Send `{op, ...}` to the engine and return its result."""
    if not ENGINE.program.exists():
        build(log=lambda *_: None)
    return ENGINE.ask(op, **kwargs)


def _channels(x: Any) -> list[list[float]]:
    """A record as a list of channels: one sequence of numbers is one channel."""
    xs = list(x)
    if xs and not isinstance(xs[0], (list, tuple)) and not hasattr(xs[0], "__len__"):
        return [[float(v) for v in xs]]
    return [[float(v) for v in ch] for ch in xs]


def setting(source: Any, target: Any, condition: Any = None, discovery_end: int | None = None, folds: int = 4,
            concentration: float = 1.0, min_visits: int = 10, bounds: dict[str, Any] | None = None) -> dict[str, Any]:
    """A setting: the source's and target's records (and a condition's), the discovery part [0, discovery_end)."""
    s: dict[str, Any] = {"source": _channels(source), "target": _channels(target), "folds": folds,
                         "concentration": concentration, "min_visits": min_visits}
    if condition is not None:
        s["condition"] = _channels(condition)
    if discovery_end is not None:
        s["discovery_end"] = int(discovery_end)
    if bounds:
        s["bounds"] = dict(bounds)
    return s


def structure(family: str = "cells", channels: Sequence[int] = (0,), order: int = 2, delay: int = 1,
              centres: Sequence[int] = (), transition: bool = False, blocks: Sequence[int] = ()) -> dict[str, Any]:
    """A structure map: cells (order = bins), ordinal (order = m) or regions (order = E, with centres)."""
    st: dict[str, Any] = {"family": family, "channels": list(channels), "order": order, "delay": delay, "transition": transition}
    if centres:
        st["centres"] = list(centres)
    if blocks:
        st["blocks"] = list(blocks)
    return st


def hypothesis(source: dict, target: dict, lag: int = 1, history: int = 1, condition: dict | None = None,
               condition_lag: int = 1) -> dict[str, Any]:
    h: dict[str, Any] = {"source": source, "target": target, "lag": lag, "history": history}
    if condition is not None:
        h["condition"] = condition
        h["condition_lag"] = condition_lag
    return h


def algorithms() -> dict[str, Any]:
    return ask("substructure.algorithms")


def assess(setting: dict, hypothesis: dict) -> dict[str, Any]:
    return ask("substructure.assess", setting=setting, hypothesis=hypothesis)


def agglomerate(setting: dict, hypothesis: dict) -> dict[str, Any]:
    return ask("substructure.agglomerate", setting=setting, hypothesis=hypothesis)


def confirm(setting: dict, hypotheses: Iterable[dict], **options: Any) -> dict[str, Any]:
    return ask("substructure.confirm", setting=setting, hypotheses=list(hypotheses), options=options)


def search(setting: dict, algorithm: str = "genetic", everything: bool = False, confirm: dict | None = None,
           **options: Any) -> dict[str, Any]:
    """A search by the named algorithm (see ALGORITHMS); options are the algorithm's (evaluations, seed, population, …)."""
    if algorithm not in ALGORITHMS:
        raise ValueError(f"no algorithm {algorithm!r}; one of {', '.join(ALGORITHMS)}")
    request: dict[str, Any] = {"setting": setting, "algorithm": {"name": algorithm, **options}, "everything": everything}
    if confirm is not None:
        request["confirm"] = confirm
    return ask("substructure.search", **request)


def compare(setting: dict, algorithms: Sequence[str] = ("random", "genetic", "nsga2", "map_elites", "annealing"),
            seeds: Sequence[int] = (1, 2, 3), **options: Any) -> list[dict[str, Any]]:
    """The same budget given to several algorithms and seeds: each run's best discovery gain and how soon it came."""
    rows = []
    for name in algorithms:
        for seed in seeds:
            r = search(setting, algorithm=name, seed=seed, **options)
            best = r["best"][0] if r["best"] else None
            rows.append({"algorithm": name, "seed": seed, "assessments": r["assessments"], "calls": r["calls"],
                         "best_gain": best["assessment"]["gain"] if best else None,
                         "best": best["hypothesis"]["text"] if best else None,
                         "first_reached": r["progress"][-1][0] if r["progress"] else None,
                         "front": len(r["front"])})
    return rows
