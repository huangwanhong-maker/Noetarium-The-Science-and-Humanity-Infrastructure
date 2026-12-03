"""Checks of norms read from the society's record at the API's edge (api/cpp/science/communities.hpp's communities.norms,
api/python/science/communities.py's norms; the communities domain's norms on nomos's norms, ADR 0210), run by api/tests/run-tests.mjs.
The engine is the API's own, built where a C++ compiler is found.

A square is founded from the community form, its steward ana. Ben, cy and dee join as visitors and ana admits ben and cy as members.
For forty turns ben and cy report (the charter gives reports to members, deputies and the steward), dee tries to report and is
refused, and ana acknowledges both reports (which anyone may); ben acknowledges at turns 8 and 30, and ana files a claim against him
the next turn. Every act is made through an episode, so that refusals are kept. Read as norms: one version of the charter; the rule on
reports profiled with no act done violating it and dee's 40 attempts refused, enforced and pressed against conduct, each window refused
and written (OM); no act done violates any carrier (Proposition 1); the rule on acknowledging, which anyone may, states no constraint;
acknowledgement by the steward found in use, unwritten, a custom, and a tacit norm once claims are declared to answer a breach; a
regularity no attempt breaks (every reporter still holds the visitor's position, which admission adds to and does not take away)
marked never broken, no norm asserted (Proposition 2); the windows asked for; a response that names no kind refused. One JSON object a
line, as check_client.py reports.

    python api/tests/check_norms.py
"""

from __future__ import annotations

import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import communities  # noqa: E402
from science.engines import toolchain  # noqa: E402


def emit(record: dict) -> None:
    print(json.dumps(record, ensure_ascii=False), flush=True)


def assert_(name: str, ok: bool, detail="") -> None:
    emit({"kind": "assert", "name": "norms: " + name, "ok": bool(ok), "detail": "" if ok else str(detail)[:900]})


def at(turn: int, k: int = 0) -> str:
    return f"2026-12-04T{turn // 60:02d}:{turn % 60:02d}:{k:02d}Z"


def act(author: str, kind: str, turn: int, fields: dict | None = None, holders: list | None = None, k: int = 0) -> dict:
    a = {"author": author, "kind": kind, "turn": turn, "when": at(turn, k), "fields": fields or {}}
    if holders:
        a["holders"] = holders
    return dict(a, conduct={"party": author, "operation": "act", "turn": turn, "begun": a["when"], "ended": a["when"],
                            "features": {"act": kind}})


if not toolchain():
    emit({"kind": "skip", "name": "norms: the engine (no C++ compiler here)"})
    sys.exit(0)

PEOPLE = [{"id": p, "kind": "person"} for p in ("ana", "ben", "cy", "dee")]
charter = communities.charter_from("community", "square", "To keep a place together.")
square = communities.Session(charter, acts=[act("ana", "found", 0, {"community": "square", "parties": PEOPLE + [{"id": "square", "kind": "group"}]},
                                                [["ana", "steward"]])])
outcomes = []
for i, who in enumerate(("ben", "cy", "dee")):
    outcomes += square.step([act(who, "join", 1, {"position": "visitor"}, k=i)])["outcomes"]
for i, who in enumerate(("ben", "cy")):
    outcomes += square.step([act("ana", "admit", 2, {"whom": who, "position": "member"}, k=i)])["outcomes"]
refusals = 0
claims = 0
BREACH = {8, 30}
for t in range(3, 43):
    step = [act("ben", "report", t, {"matter": "the well"}, k=0), act("cy", "report", t, {"matter": "the path"}, k=1),
            act("ana", "acknowledge", t, {"of": "ben"}, k=2), act("ana", "acknowledge", t, {"of": "cy"}, k=3),
            act("dee", "report", t, {"matter": "the gate"}, k=6)]
    if t in BREACH:
        step.append(act("ben", "acknowledge", t, k=4))
    if t - 1 in BREACH:
        claims += 1
        step.append(act("ana", "claim", t, {"id": f"k{claims}", "against": "ben"}, k=5))
    for o in square.step(step)["outcomes"]:
        outcomes.append(o)
        refusals += not o["admitted"]
assert_("the square lives through its forty turns as written: every act admitted but dee's 40 reports, refused",
        refusals == 40 and sum(1 for o in outcomes if o["admitted"]) == len(outcomes) - 40, [o for o in outcomes if not o["admitted"]][:3])

r = communities.norms([square])
form = r["form"]
reports = [rule for rule in form if any("kind=report" in reading.replace(" ", "") or "report" in reading for reading in rule["carrier"]["readings"])]
report = reports[0]["profiles"][0] if reports else {}
assert_("one version of the charter, its carriers in force from the founding; the record read with positions",
        r["format"] == "noetarium.norms/1" and len(r["versions"]) == 1 and r["versions"][0]["group"] == "square" and r["positions_read"] and
        len(r["versions"][0]["digest"]) == 64,
        [r.get("versions"), r.get("notes")])
assert_("the rule on reports: every report done complies, dee's 40 attempts refused; enforced and pressed against conduct",
        report.get("violations") == 0 and report.get("refused_violating") == 40 and report.get("enforced") and report.get("pressed") and
        "enforced" in report.get("marks", []) and "pressed against conduct" in report.get("marks", []),
        {k: report.get(k) for k in ("constraint", "applicable", "violations", "refused_violating", "marks")})
assert_("read in three registers, every window of the rule on reports is refused and written, pressed against (OM)",
        report.get("word") == ["OM"] * 4 and all(w["registers"] == "OM" for w in report.get("windows", [])), report.get("word"))
assert_("the fold as enforcer: no act done violates any carrier of the charter (Proposition 1)",
        len(form) > 3 and all(p["violations"] == 0 for rule in form for p in rule["profiles"]),
        [(rule["carrier"]["text"], p["violations"]) for rule in form for p in rule["profiles"] if p["violations"]])
assert_("what anyone may do (say, acknowledge, claim) states no constraint; what cannot be read as one is listed with its reason",
        not any("acknowledge" in reading for rule in form for reading in rule["carrier"]["readings"]) and r["unread"],
        [rule["carrier"]["readings"] for rule in form][:6])

acks = [u for u in r["use"] if "acknowledge" in u["constraint"] and "steward" in u["constraint"]]
ack = acks[0] if acks else {}
assert_("acknowledgement by the steward, found in use on the second half and confirmed: unwritten, broken twice, unanswered in this reading: a custom",
        ack.get("standing") == "unwritten" and ack["profile"]["violations"] == 2 and "custom" in ack["profile"]["marks"] and
        ack["found"]["adjusted"] < 0.05,
        [(u["constraint"], u["standing"], u["profile"]["marks"]) for u in r["use"]])
visitors = [u for u in r["use"] if "kind = report" in u["constraint"] and u["constraint"].endswith("position = visitor")]
assert_("a regularity no attempt breaks, every reporter still holding the visitor's position that admission does not take away: found, "
        "marked never broken, and no norm asserted (Proposition 2)",
        bool(visitors) and "never broken" in visitors[0]["profile"]["marks"] and visitors[0]["profile"]["violations"] == 0 and
        visitors[0]["profile"]["refused_violating"] == 0 and not any(m in visitors[0]["profile"]["marks"] for m in ("custom", "tacit norm")),
        [(u["constraint"], u["profile"]["marks"]) for u in r["use"]])
answered = communities.norms([square], response={"kind": "claim", "targeted": True, "window": 30})
acks2 = [u for u in answered["use"] if "acknowledge" in u["constraint"] and "steward" in u["constraint"]]
assert_("with claims declared to answer a breach, each breach answered by a claim against ben: a tacit norm",
        bool(acks2) and acks2[0]["profile"]["violations_answered"] == 2 and "tacit norm" in acks2[0]["profile"]["marks"],
        [(u["constraint"], u["profile"]["violations_answered"], u["profile"]["marks"]) for u in answered["use"]])

two = communities.norms([square], discover=False, windows=2)
two_report = [rule for rule in two["form"] if rule["carrier"]["id"] == reports[0]["carrier"]["id"]] if reports else []
assert_("without discovery no rule in use is read; two windows asked, two read",
        two["use"] == [] and bool(two_report) and len(two_report[0]["profiles"][0]["windows"]) == 2, [len(two["use"]), two_report[:1]])
try:
    communities.norms([square], response={"targeted": True})
    refused_well = False
except communities.EngineError as e:
    refused_well = "response.kind" in str(e)
assert_("a response that names no kind of act is refused, saying what it lacks", refused_well)
