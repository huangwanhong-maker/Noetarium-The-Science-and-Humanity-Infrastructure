"""Checks of the society's record of events and its spin-labelled spacetime at the API's edge (api/cpp/science/communities.hpp's
communities.events and communities.spacetime, api/python/science/communities.py's events and spacetime; the communities domain's events,
ADR 0207), run by api/tests/run-tests.mjs. The engine is the API's own, built where a C++ compiler is found.

Two groups are founded from the community form, a square and a workshop, their sessions stepped at instants that interleave: ben joins
both and is admitted a member of the square, each act constituted by an episode of conduct; ben's attempt to admit cy in the square is
refused; cy's reading in the workshop is observed and constitutes no act. The society's record holds every admitted act and every episode
that constituted none, in the order of the instants, sealed, its head the same whichever order the sessions are given in; it is selected
by participant, group and kind. Its spacetime has a face for each meeting of a pair at an event, every face's spin decodes to the event
that opened it, and the network just after ben's admission carries, on the link between ben and the square, the atom →holds=member.
One JSON object a line, as check_client.py reports.

    python api/tests/check_events.py
"""

from __future__ import annotations

import json
import sys
from itertools import combinations
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import communities  # noqa: E402
from science.engines import toolchain  # noqa: E402


def emit(record: dict) -> None:
    print(json.dumps(record, ensure_ascii=False), flush=True)


def assert_(name: str, ok: bool, detail="") -> None:
    emit({"kind": "assert", "name": "events: " + name, "ok": bool(ok), "detail": "" if ok else str(detail)[:900]})


def at(minute: int, second: int = 0) -> str:
    return f"2026-12-03T10:{minute:02d}:{second:02d}Z"


def act(author: str, kind: str, turn: int, when: str, fields: dict | None = None, holders: list | None = None) -> dict:
    a = {"author": author, "kind": kind, "turn": turn, "when": when, "fields": fields or {}}
    if holders:
        a["holders"] = holders
    return a


def conduct(a: dict) -> dict:
    """An act with the episode of conduct that constitutes it."""
    return dict(a, conduct={"party": a["author"], "operation": "act", "turn": a["turn"], "begun": a["when"], "ended": a["when"],
                            "features": {"act": a["kind"]}})


PEOPLE = [{"id": "ana", "kind": "person"}, {"id": "ben", "kind": "person"}, {"id": "cy", "kind": "person"}]


def found(name: str, steward: str, when: str) -> communities.Session:
    c = communities.charter_from("community", name, "To keep a place together.")
    parties = PEOPLE + [{"id": name, "kind": "group"}]
    return communities.Session(c, acts=[act(steward, "found", 0, when, {"community": name, "parties": parties}, [[steward, "steward"]])])


if not toolchain():
    emit({"kind": "skip", "name": "events: the engine (no C++ compiler here)"})
    sys.exit(0)

square = found("square", "ana", at(0))
workshop = found("workshop", "cy", at(0, 30))
lived = [square.step([conduct(act("ben", "join", 1, at(1), {"position": "visitor"}))]),
         workshop.step([conduct(act("ben", "join", 1, at(1, 30), {"position": "visitor"}))]),
         square.step([conduct(act("ana", "admit", 2, at(2), {"whom": "ben", "position": "member"}))])]
refused = square.step([conduct(act("ben", "admit", 2, at(2, 30), {"whom": "cy", "position": "member"}))])
observed = workshop.step([{"observe": {"party": "cy", "operation": "reading", "turn": 1, "begun": at(3), "ended": at(3)}, "at": at(3)}])
assert_("ben joins the square and the workshop and is admitted a member of the square, each act constituted by an episode; ben's own admission of cy "
        "is refused; cy's reading in the workshop is observed",
        all(o["admitted"] for r in lived for o in r["outcomes"]) and not refused["outcomes"][0]["admitted"] and observed["outcomes"][0].get("observed"),
        [r["outcomes"] for r in lived] + [refused["outcomes"], observed["outcomes"]])

r = communities.events([square, workshop])
events = r["events"]
by_source = {s: sum(1 for e in events if e["source"] == s) for s in ("act", "refused", "observed")}
assert_("the society's record holds the 5 admitted acts of the two groups, the refused request and the observation: 7 events, in the order of their "
        "instants, the journal verified",
        r["format"] == "noetarium.events/1" and r["size"] == 7 and by_source == {"act": 5, "refused": 1, "observed": 1} and
        [e["when"] for e in events] == sorted(e["when"] for e in events) and r["verified"] and not r["faults"] and r["replayed"],
        [r.get("size"), by_source, [(e["group"], e["kind"], e["when"]) for e in events], r.get("faults")])
assert_("the groups interleave as their instants do: the square's founding, the workshop's, ben's two joins, ben's admission, the refusal, the reading",
        [(e["group"], e["kind"], e["source"]) for e in events] ==
        [("square", "found", "act"), ("workshop", "found", "act"), ("square", "join", "act"), ("workshop", "join", "act"),
         ("square", "admit", "act"), ("square", "admit", "refused"), ("workshop", "reading", "observed")],
        [(e["group"], e["kind"], e["source"]) for e in events])
admit = events[4]
no = events[5]
assert_("an admitted act constituted by an episode carries its seal and the episode's digest, and the positions it left ben holding (a member, and still a visitor); the refused "
        "request carries its reason and no seal",
        admit["seal"] and admit["episode"] and admit["wrote"].get("ben") == ["member", "visitor"] and
        any(a["who"] == "ben" and a["role"] == "named:whom" for a in admit["attendants"]) and
        no["reason"] and not no["seal"] and no["author"] == "ben",
        [admit, no])

again = communities.events([workshop, square])
assert_("the record's head and root are the same whichever order the sessions are given in", again["head"] == r["head"] and again["root"] == r["root"],
        [r["head"], again["head"]])

ben = communities.events([square, workshop], who="ben")
admits = communities.events([square, workshop], kind="admit")
paged = communities.events([square, workshop], group="square", offset=1, limit=2)
assert_("selected by participant (ben attends 4 events across both groups: two joins, the admission and the refused request), by kind (2 admissions, one refused) and by group with a page, the head "
        "always the whole record's",
        ben["selected"] == 4 and all(any(a["who"] == "ben" for a in e["attendants"]) for e in ben["events"]) and admits["selected"] == 2 and
        {e["source"] for e in admits["events"]} == {"act", "refused"} and paged["selected"] == 4 and len(paged["events"]) == 2 and
        paged["events"][0]["kind"] == "join" and ben["head"] == r["head"],
        [ben.get("selected"), admits.get("selected"), paged.get("selected"), [e["kind"] for e in paged.get("events", [])]])

st = communities.spacetime([square, workshop], after=4)
names = [p["name"] for p in st["participants"]]
meetings = sum(len(list(combinations(sorted({a["who"] for a in e["attendants"]}), 2))) for e in events)
assert_("the spacetime: a vertex for each event and its moment, a face for each meeting of a pair at an event (Proposition 1), χ = V − E + F",
        st["format"] == "noetarium.spacetime/1" and len(st["vertices"]) == 8 and st["vertices"][-1]["moment"] and len(st["faces"]) == meetings and
        st["euler"] == len(st["vertices"]) - len(st["segments"]) + len(st["faces"]) and st["head"] == r["head"],
        [len(st.get("vertices", [])), len(st.get("faces", [])), meetings, st.get("euler")])

decoded_ok = True
for v, vertex in enumerate(st["vertices"][:-1]):
    e = events[v]
    for f in st["faces"]:
        if f["from"] != v:
            continue
        atoms = set(communities.decode_spin(st, f["spin"]))
        outcome = {"act": "admitted", "refused": "refused", "observed": "observed"}[e["source"]]
        decoded_ok = decoded_ok and f"kind={e['kind']}" in atoms and f"in={e['group']}" in atoms and any(a.startswith("outcome=") for a in atoms) and \
            any(a.startswith("first=") for a in atoms) and any(a.startswith("second=") for a in atoms)
assert_("every face's spin names the event that opened it: its kind, its group, its outcome and the roles of the pair", decoded_ok)

net = st["network"]
b, sq = names.index("ben"), names.index("square")
link = [l for l in net["links"] if {l["a"], l["b"]} == {b, sq}]
assert_("the network just after ben's admission: a link between ben and the square whose spin carries →holds=member, and every node's defect the "
        "⊕ of its links' spins",
        net["after"] == 4 and len(link) == 1 and "→holds=member" in communities.decode_spin(st, link[0]["spin"]) and
        all(sorted(set().union(*[set()] + [set(l["spin"]) for l in net["links"] if n["participant"] in (l["a"], l["b"])]) -
                   {x for x in range(len(st["atoms"])) if sum(x in l["spin"] for l in net["links"] if n["participant"] in (l["a"], l["b"])) % 2 == 0})
            == n["defect"] for n in net["nodes"]),
        [net.get("after"), link, [communities.decode_spin(st, l["spin"]) for l in link]])

early = communities.spacetime([square, workshop], instant=at(1, 15))
assert_("a network asked at an instant is the one just after the last event at or before it (ben's join of the square, event 2)",
        early["network"] and early["network"]["after"] == 2, early.get("network"))

seen = communities.events([square, workshop], sources=["act"], authors=["cy"])
seen_st = communities.spacetime([square, workshop], sources=["act"], authors=["cy"], hidden=["square"])
held_square = [l for f in seen_st["faces"] for l in [f] if names.index("square") in f["pair"] and
               any(a.endswith("holds=member") or a.endswith("holds=visitor") for a in communities.decode_spin(seen_st, f["spin"]))]
assert_("a reader's view: cy sees every admitted act and cy's own reading but not ben's refused request (1 withheld), the head the whole record's; with the "
        "square's holders hidden, no face to the square carries a position",
        seen["size"] == 6 and seen["withheld"] == 1 and all(e["source"] != "refused" for e in seen["events"]) and seen["head"] == r["head"] and
        seen_st["withheld"] == 1 and not held_square and len(seen_st["vertices"]) == 7,
        [seen.get("size"), seen.get("withheld"), seen_st.get("withheld"), held_square[:2]])
