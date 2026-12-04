"""Checks of scrutiny at the API's edge (api/cpp/science/scrutiny.hpp through the legislation engine; api/python/science/
legislation.py's scrutinise, scrutiny_example and scrutiny_strategies; the legislation domain's scrutiny, ADR 0211), run by
api/tests/run-tests.mjs. The engine is built where a C++ compiler is found.

The engine names its strategies of emergence (declared, argued, conventional; dynamics, equilibria), its six measures, its amendments
and set orders. The invented relief on tips comes back as a declaration with the notice that it is invented; the declaration
scrutinised gives the digest the example's own run gives (the declaration says everything the computation reads). A law declared from
nothing: drivers who may keep to a limit or speed, the limit "posted" or "advisory", a capacity of enforcement that speeding can swamp.
As enacted, breach turns on the reading of the limit and on history; the limit fixed as posted, it turns on history alone; with the
penalty raised, it is clear; the frontier and the covering relation as the declarations imply; each criterion's space with the theories
it establishes (a chain a total order; a share's reals a total order, not a monoid); the pure equilibria as regimes. Refusals: an
unknown strategy, an unknown amendment, a threshold that is not a value of its space. One JSON object a line, as check_client.py reports.

    python api/tests/check_scrutiny.py
"""

from __future__ import annotations

import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import legislation  # noqa: E402
from science.engines import EngineError, toolchain  # noqa: E402


def emit(record: dict) -> None:
    print(json.dumps(record, ensure_ascii=False), flush=True)


def assert_(name: str, ok: bool, detail="") -> None:
    emit({"kind": "assert", "name": "scrutiny: " + name, "ok": bool(ok), "detail": "" if ok else str(detail)[:900]})


def refused(declaration: dict, needle: str) -> bool:
    try:
        legislation.scrutinise(declaration)
    except EngineError as error:
        return needle in str(error)
    return False


if not toolchain():
    emit({"kind": "skip", "name": "scrutiny: the engine (no C++ compiler here)"})
    sys.exit(0)

legislation.build(log=lambda *_: None)

known = legislation.scrutiny_strategies()
assert_("the engine names its strategies, measures, amendments and set orders",
        [s["name"] for s in known["interpretive"]] == ["argued", "conventional", "declared"]
        and [s["name"] for s in known["conduct"]] == ["dynamics", "equilibria"]
        and known["measures"] == ["alike", "amount", "breach", "payoffs", "reached", "share"]
        and known["set_orders"] == ["best", "worst", "both", "every"], known)

example = legislation.scrutiny_example(run=True)
again = legislation.scrutinise(example["declaration"])
assert_("the invented example comes with its notice, and its declaration scrutinised gives the example's own digest",
        "invented" in example["notice"] and again["digest"] == example["report"]["digest"] and len(again["digest"]) == 64,
        (example["report"]["digest"], again["digest"]))
assert_("the example's frontier and loopholes as the domain's checks find them",
        sorted(again["frontier"]) == ["closed, heavier", "credit", "listed", "no service charges"] and len(again["loopholes"]) == 10,
        again["frontier"])

DRIVERS = {
    "world": {
        "id": "a road",
        "kinds": [{"id": "drivers", "mass": 1, "actions": ["keep", "speed"], "base": [0, 0.5], "scruple": 0}],
        "enforcement": {"capacity": 0.3, "floor": 0},
        "eta": 0.05,
    },
    "law": {
        "id": "a limit",
        "terms": [{"id": "limit", "text": "the limit", "readings": ["posted", "advisory"]}],
        "rules": [{"id": "S1", "kind": "drivers", "action": "speed", "when": [["limit", "posted"]], "prohibits": True, "sanction": 1}],
    },
    "variants": [
        {"id": "enacted"},
        {"id": "posted", "amendments": [{"op": "fix", "target": "limit", "value": "posted", "words": "the limit is the posted one"}]},
        {"id": "posted, heavier", "amendments": [{"op": "fix", "target": "limit", "value": "posted"},
                                                 {"op": "set", "target": "S1", "value": "sanction", "number": 2}]},
    ],
    "histories": [{"id": "careful", "state": [[0.95, 0.05]]}, {"id": "fast", "state": [[0.1, 0.9]]}],
    "criteria": [
        {"id": "breach", "purpose": "how many break the limit", "declared_by": "the police",
         "measure": {"kind": "breach", "cuts": [0.05, 0.3], "levels": ["widespread", "some", "none"]}, "better": "greater", "threshold": "some"},
        {"id": "speed", "purpose": "how many drive fast", "declared_by": "a road safety analyst",
         "measure": {"kind": "share", "conduct": [["drivers", "speed"]]}, "better": "lesser"},
    ],
    "conduct": {"strategy": "dynamics", "settings": {"draws": 32}},
}
r = legislation.scrutinise(DRIVERS)
by = {(s["variant"], s["criterion"]): s for s in r["summaries"]}
assert_("as enacted, breach is arguable, turning on the reading of the limit and on history",
        by[("enacted", "breach")]["standing"] == "arguable" and by[("enacted", "breach")]["pivots"] == ["limit"]
        and by[("enacted", "breach")]["turns_on_history"], by[("enacted", "breach")])
assert_("the limit fixed as posted, breach turns on history alone: careful drivers keep to it, fast ones swamp the police",
        by[("posted", "breach")]["standing"] == "arguable" and by[("posted", "breach")]["pivots"] == []
        and by[("posted", "breach")]["turns_on_history"], by[("posted", "breach")])
assert_("with the penalty raised, breach is clear and one regime remains",
        by[("posted, heavier", "breach")]["standing"] == "clear" and not by[("posted, heavier", "breach")]["turns_on_history"],
        by[("posted, heavier", "breach")])
assert_("the frontier is the heavier penalty, and each variant covers the one before",
        r["frontier"] == ["posted, heavier"] and sorted(map(tuple, r["covers"])) == [("enacted", "posted"), ("posted", "posted, heavier")], (r["frontier"], r["covers"]))
spaces = {c["id"]: {t["theory"]: t["established"] for t in c["theories"]} for c in r["criteria"]}
assert_("each space with the theories it establishes: the ladder a total order, a share's reals a total order and no monoid",
        spaces["breach"]["total_order"] and spaces["speed"]["total_order"] and not spaces["speed"]["ordered_commutative_monoid"], spaces)

eq = dict(DRIVERS, conduct={"strategy": "equilibria"}, variants=[{"id": "posted", "amendments": [{"op": "fix", "target": "limit", "value": "posted"}]}])
e = legislation.scrutinise(eq)
kinds = sorted(g["kind"] for o in e["outcomes"] for g in o["regimes"])
assert_("as pure equilibria, the posted limit has two regimes, everyone keeping to it and everyone speeding", kinds == ["pure equilibrium", "pure equilibrium"]
        and sorted(o["regimes"][i]["state"][0][1] for o in e["outcomes"] for i in range(2)) == [0, 1], e["outcomes"])

assert_("refusals: an unknown strategy, an unknown amendment, a threshold not a value of its space",
        refused(dict(DRIVERS, interpretation={"strategy": "oracle"}), "no interpretive strategy oracle")
        and refused(dict(DRIVERS, variants=[{"id": "x", "amendments": [{"op": "repeal"}]}]), "no amendment repeal")
        and refused(dict(DRIVERS, criteria=[dict(DRIVERS["criteria"][0], threshold="{a}")]), "threshold"))
