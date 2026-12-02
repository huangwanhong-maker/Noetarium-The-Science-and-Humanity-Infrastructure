"""Checks of the small story of groups at every scale (applications/koinonia/groups_story.py; the design record of 2026-12-02, Stage
10), run by applications/koinonia/tests/run-tests.mjs. No model is asked. One JSON object a line.

The story runs from an empty node on a temporary store and is held to what it is meant to show: an agent's petition returned by a
person, revised and admitted; a group within a group formed by agents as of right; a bill adopted and a breach refused; a committee
chartered by the assembly's count, entered by a founder once its round has passed; a person admitted by an agent that holds office; a
mandate revoked by its person and the act under it refused; a group ended at its term and reported so; and the whole read again from
the store, every birth verified.

    python applications/koinonia/tests/check_groups_story.py
"""

from __future__ import annotations

import json
import sys
import tempfile
from pathlib import Path

APP = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(APP))

import groups_story  # noqa: E402


def emit(record: dict) -> None:
    print(json.dumps(record, ensure_ascii=False), flush=True)


def assert_(name: str, ok: bool, detail="") -> None:
    emit({"kind": "assert", "name": "koinonia story: " + name, "ok": bool(ok), "detail": "" if ok else str(detail)[:900]})


story = groups_story.run(Path(tempfile.mkdtemp(prefix="koinonia-story-")))
shown, steps, society = story["shown"], story["steps"], story["society"]
by_name = {g["name"]: g for g in society["groups"]}
refused = [s for s in steps if s["outcome"] == "refused"]

assert_("the story runs from an empty node with three persons and three agents and asks no model; every step is told with who took it, where, and whether the "
        "group's rules admitted it",
        story["models asked"] == 0 and story["cast"]["persons"] == ["mira", "ana", "ben"] and len(story["cast"]["agents"]) == 3 and
        story["counts"]["steps"] == len(steps) and story["counts"]["admitted"] + story["counts"]["refused"] == len(steps) and
        all(s["who"] and s["in"] and s["what"] for s in steps), story["counts"])

assert_("an agent's first draft breaks a requirement of the place and the examination says which; the person who answers for the agent may not decide its "
        "petition; the registrar returns it with what is to be mended; revised and consented to, its examination passes and a person admits it; the node "
        "founds the group",
        "claims.outsiders" in shown["the flawed draft's finding"][0] and shown["a founder's principal may not decide"] == "a party to the petition may not decide it" and
        shown["returned"] and shown["the examination after revision and consents"] == {"passes": True, "complete": True, "findings": [], "awaiting": []} and
        shown["admitted by a person"] and shown["founded on admission"][0]["group"] == "copyists circle" and shown["founded on admission"][0]["verified"],
        [shown["the flawed draft's finding"], shown["founded on admission"]])

assert_("within the group they formed, two agents form a working group as of right, with no person involved: three levels deep, its birth verified",
        shown["formed by rule with no person"][0]["group"] == "the indexers" and shown["formed by rule with no person"][0]["founded"] and
        by_name["the indexers"]["within"] == "copyists circle" and by_name["the indexers"]["depth"] == 2 and by_name["the indexers"]["verified"] and society["depth"] == 2,
        shown["formed by rule with no person"])

assert_("the group legislates by its own procedure: a bill at the operational level is drafted, voted by three agents and adopted, and stands in the statute book "
        "with its count, taken by origin, so that the two agents of one person carry one voice; a bill that would breach what the group was formed under is "
        "refused with the requirement named",
        shown["the bill"] == {"level": "operational", "parts": ["receiving"], "under": "amend operational", "fault": None} and
        shown["statute book of copyists circle"] == [{"number": 1, "title": "Six a round", "level": "operational", "favour": "2", "total": "2"}] and
        "would breach what the group was formed under" in shown["the breach refused"] and "amendment.parts" in shown["the breach refused"],
        [shown["the bill"], shown["statute book of copyists circle"], shown["the breach refused"]])

assert_("a committee is chartered by the assembly's count, in which its founders vote: the count is entered by a founder, and not before its round has passed",
        "ripe" in shown["the count entered too early"] or "round" in shown["the count entered too early"] or "tempo" in shown["the count entered too early"],
        shown["the count entered too early"])
assert_("once the round has passed the founder's entry stands, and the node founds the committee",
        shown["the count entered by a founder"] and shown["the count entered by a founder"][0]["group"] == "the selectors" and by_name["the selectors"]["verified"],
        shown["the count entered by a founder"])

members = {tuple(m) for m in by_name["copyists circle"]["members"]}
assert_("a person applies to a group that agents formed and is admitted by the agent that holds its steward's office, which names the person its deputy",
        ("ben", "member") in members and ("ben", "deputy") in members and ("ana/scribe", "steward") in members, sorted(members))

assert_("a person revokes the mandate of an agent she answers for: the group reads it as revoked, on the place's report, and the agent's next act is refused",
        shown["the revoked mandate as the group reads it"] == "revoked" and "revoked" in shown["the act under it"], [shown["the revoked mandate as the group reads it"], shown["the act under it"]])

assert_("rounds pass and the working group ends at the term it was formed for: its end is reported in the register of the group it was formed within, and the "
        "forest reads it as ended",
        shown["ended at its term"] and shown["ended at its term"][0] == {"group": "the indexers", "within": "copyists circle", "ended": True, "reported": True} and
        shown["register of copyists circle"] == {"the indexers": "ended", "the selectors": "founded"} and by_name["the indexers"]["status"] == "ended",
        [shown["ended at its term"], shown["register of copyists circle"]])

assert_("read again from the store, the society is one forest under the place with the two households beside it: every birth verifies, nothing is at fault, and "
        "the records read as a derivation of three steps",
        society["faults"] == [] and "meridian" in society["roots"] and all(g["verified"] for g in society["groups"] if g["within"]) and
        society["derivation"] == ["meridian ⊢ community(copyists circle) ← ana/scribe as steward, ben/reader as member, ana/clerk as member (by office)",
                                  "copyists circle ⊢ working group(the indexers) ← ben/reader as convener, ana/clerk as member (by rule)",
                                  "copyists circle ⊢ committee(the selectors) ← ben/reader as chair, ana/clerk as seat (by decision)"],
        [society["faults"], society["derivation"]])

assert_("every refusal in the story is one the story means to show, each with the reason its group's rules gave",
        len(refused) == 4 and all(s.get("reason") for s in refused), [(s["who"], s["what"], s.get("reason")) for s in refused])
