"""Checks of ventures at the API's edge (api/cpp/science/communities.hpp's communities.ventures, api/python/science/communities.py's
ventures; the communities domain's ventures, ADR 0206), run by api/tests/run-tests.mjs. The engine is the API's own, built where a C++
compiler is found.

A studio and a guild are founded from the community form, each charter given a division in its payoff part; the guild holds the studio
as a member, the studio an operative whose controller is one of its persons. A piece of posted work is posted, taken, delivered and
accepted in the studio, and a venture's contributions are read from that record together with a group's own contribution. The value is
divided at the venture and down the groups: exact amounts, each operative's part to the person who answers for it, the studio's common
fund, the rules each group declares, conservation. A group passed a value its charter divides by a bill that changes its division
divides it by the new rule after the bill is adopted. A closed class of groups is refused. One JSON object a line, as check_client.py
reports.

    python api/tests/check_ventures.py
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
    emit({"kind": "assert", "name": "ventures: " + name, "ok": bool(ok), "detail": "" if ok else str(detail)[:900]})


def act(author: str, kind: str, turn: int, fields: dict | None = None, holders: list | None = None) -> dict:
    a = {"author": author, "kind": kind, "turn": turn, "fields": fields or {}}
    if holders:
        a["holders"] = holders
    return a


PEOPLE = [{"id": "ana", "kind": "person"}, {"id": "ben", "kind": "person"}, {"id": "cy", "kind": "person"}, {"id": "dee", "kind": "person"},
          {"id": "bot", "kind": "operative", "controller": "ben", "provider": "a provider"}]


def charter(name: str, division: dict | None, work: bool = False) -> dict:
    c = communities.charter_from("community", name, "To make things together and share what they yield.")
    c["payoff"] = {"returns": {"basis": "acknowledgement"}}
    if division is not None:
        c["payoff"]["division"] = division
    if work:
        c["work"] = {"kinds": {"piece": {"posted by": ["steward"], "taken by": "commit", "takers": 1, "eligible": {"who": "member"},
                                         "review": {"by": "none"}, "accepted by": "steward"}}}
    return c


def found(name: str, division: dict | None, holders: list, groups: tuple = (), work: bool = False) -> communities.Session:
    parties = PEOPLE + [{"id": name, "kind": "group"}] + [{"id": g, "kind": "group"} for g in groups]
    return communities.Session(charter(name, division, work), acts=[act(holders[0][0], "found", 0, {"community": name, "parties": parties}, holders)])


def ex(d: dict, part: str, key: str) -> str:
    return (d.get(part) or {}).get(key, {}).get("exact", "0")


if not toolchain():
    emit({"kind": "skip", "name": "ventures: the engine (no C++ compiler here)"})
    sys.exit(0)

studio = found("studio", {"retain": "1/10", "by": "position", "weights": {"steward": 2, "member": 1}},
               [["ana", "steward"], ["ben", "member"], ["bot", "member"]], work=True)
guild = found("guild", {"by": "equal"}, [["cy", "steward"], ["studio", "member"]], groups=("studio",))
steps = studio.step([act("ana", "request", 1, {"id": "p1", "work": "piece", "matter": "the poster"}),
                     act("ben", "commit", 2, {"id": "c1", "item": "p1"}),
                     act("ben", "deliver", 3, {"id": "c1", "artefact": "poster.svg"}),
                     act("ana", "accept", 4, {"id": "c1"})])
lived = [o["admitted"] for o in steps["outcomes"]]
assert_("a piece of posted work is posted by the studio's steward, taken and delivered by a member and accepted", all(lived), steps["outcomes"])

venture = {"id": "the exhibition", "value": 80, "unit": "credits", "method": "proportional",
           "contributions": [{"party": "guild", "what": "the catalogue", "measure": 2}, {"party": "dee", "what": "the photographs", "measure": 1}]}
d = communities.ventures(venture, [studio, guild], contributions_from=studio, kinds=["piece"])
read = [(c["party"], c["what"]) for c in d["contributions"]]
assert_("the contributions given and those read from the studio's accepted posted work stand together: ben's accepted piece counts 1",
        ("ben", "p1") in read and ("guild", "the catalogue") in read and len(read) == 3, read)
assert_("80 divided 2 : 1 : 1 among the guild, dee and ben; the guild divides its 40 equally between cy and the studio; the studio keeps 2 of its 20 and divides "
        "18 by 2 : 1 : 1, the operative's part to ben: cy 20, dee 20, ana 9, ben 20 + 9 = 29, the studio's fund 2, conserved exactly",
        d["ok"] and ex(d, "received", "cy") == "20" and ex(d, "received", "dee") == "20" and ex(d, "received", "ana") == "9" and
        ex(d, "received", "ben") == "29" and ex(d, "retained", "studio") == "2" and "bot" not in d["received"] and d["conserved"] and
        d["settled"]["exact"] == "80", d)
assert_("each group reached says the division its charter declares, and each hop says why",
        d["rules"]["studio"]["by"] == "position" and d["rules"]["studio"]["retain"] == "1/10" and d["rules"]["guild"]["by"] == "equal" and
        any(h["from"] == "studio" and h["to"] == "ben" and "operative" in h["why"] for h in d["hops"]), d["rules"])

# A bill changes the guild's division; the next reading divides by the rule in force.
amended = charter("guild", {"retain": "1/2", "by": "equal"})
drafted = guild.bill(charter=amended)
proposed = guild.step([act("cy", "propose", 1, {"id": "b1", "level": drafted.get("level", "operational"), "title": "Keep half for the guild's fund",
                                                 "change.patch": drafted.get("patch", [])})])
# The payoff part is amended at the constitutional level in the community form, whose tempo lets the bill ripen two turns after it is proposed.
adopted = guild.step([act("cy", "vote", 1, {"id": "b1", "value": "yes"}), act("cy", "amend", 3, {"id": "b1"})])
voted = adopted
after = communities.ventures({"id": "a second", "value": 60, "method": "equal", "contributions": [{"party": "guild"}]}, [studio, guild])
assert_("after the guild adopts a bill that keeps half of what reaches it, a value of 60 reaching it is divided by the rule in force: 30 kept, 15 to cy, 15 to the "
        "studio (whose fund keeps 3/2), the bill having been proposed at the constitutional level its payoff part asks",
        drafted.get("level") == "constitutional" and all(o["admitted"] for o in adopted["outcomes"]) and after["ok"] and ex(after, "retained", "guild") == "30" and ex(after, "received", "cy") == "15" and
        ex(after, "reaching", "studio") == "15" and ex(after, "retained", "studio") == "3/2" and after["conserved"],
        [proposed["outcomes"], voted["outcomes"], adopted["outcomes"], after.get("refused"), after.get("retained")])

shapley = communities.ventures({"id": "a duet", "value": "26", "method": "shapley", "contributions": [{"party": "ana"}, {"party": "dee"}, {"party": "cy"}],
                                "dividends": [{"coalition": ["ana"], "value": 10}, {"coalition": ["dee"], "value": 10}, {"coalition": ["ana", "dee"], "value": 6}]})
assert_("by the Shapley value of declared dividends, the synergy between ana and dee is theirs alone: 13 each, cy nothing",
        shapley["ok"] and ex(shapley, "received", "ana") == "13" and ex(shapley, "received", "dee") == "13" and "cy" not in shapley["received"], shapley)

a = found("alpha", {"by": "shares", "shares": {"beta": 1}}, [["ana", "steward"], ["beta", "member"]], groups=("beta",))
b = found("beta", {"by": "shares", "shares": {"alpha": 1}}, [["ben", "steward"], ["alpha", "member"]], groups=("alpha",))
closed = communities.ventures({"id": "a loop", "value": 10, "method": "equal", "contributions": [{"party": "alpha"}]}, [a, b])
try:
    communities.ventures({"id": "a decimal", "value": 2.5, "method": "equal", "contributions": [{"party": "ana"}]})
    decimal = ""
except communities.EngineError as e:
    decimal = str(e)
assert_("two groups passing all they receive to each other are refused, the class named; a value given as a decimal number asks for an exact rational",
        not closed["ok"] and "alpha" in closed["refused"] and "beta" in closed["refused"] and not closed["conserved"] and
        "exact rational" in decimal, [closed.get("refused"), decimal])
