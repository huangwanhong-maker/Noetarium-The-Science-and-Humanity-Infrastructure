"""Checks of groups at every scale at the API's edge (api/cpp/science/communities.hpp, api/python/science/communities.py; thesmos's
decisions 0016 to 0019, the communities domain's forms, society and tellers), run by api/tests/run-tests.mjs. The engine is the API's
own, built where a C++ compiler is found.

The catalogue of forms is read and a charter made from a form. A host is founded by its keeper from no registry; a resident's draft is
examined before any petition is made; the petition is consented to, admitted by the registrar and by no party to it, and the group is
founded in a record of its own from its certificate, its birth verified against the host's record. Within that group a working group
forms as of right and a committee by the assembly's count, in which its founders vote; the records read as one forest and as a
derivation of the grammar of formation, and at a later turn a group whose term has passed reads as ended. A bill is drafted from an edited charter, proposed, voted and adopted, and the charter in force
moves; a bill that would breach what the group was formed under is named before it is proposed. An abstention counts toward a quorum
and for no side; a steward past the term holds over; under a decision attested by an office a teller's recount is what the office
attests; a petition returned is examined again as its own revision. One JSON object a line, as check_client.py reports.

    python api/tests/check_groups.py
"""

from __future__ import annotations

import copy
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
    emit({"kind": "assert", "name": "groups: " + name, "ok": bool(ok), "detail": "" if ok else str(detail)[:900]})


def told(result: dict) -> list:
    """Each outcome of a step as (admitted, reason)."""
    return [(o["admitted"], o["reason"]) for o in result["outcomes"]]


def act(author: str, kind: str, turn: int, fields: dict | None = None, holders: list | None = None) -> dict:
    a = {"author": author, "kind": kind, "turn": turn, "fields": fields or {}}
    if holders:
        a["holders"] = holders
    return a


def asked(briefing: dict, kind: str, id: str) -> str:
    return next((w["what"] for w in briefing.get("work", []) if w["kind"] == kind and w["id"] == id), "")


# ---- without the engine -----------------------------------------------------------------------------------------------------------
catalogue = communities.forms()
kinds = [f["kind"] for f in catalogue]
drafted = communities.charter_from("community", "readers circle", "To read one book a month and say what it changed.")
try:
    communities.form("fellowship")
    unknown = False
except ValueError:
    unknown = True
assert_("the catalogue lists twelve forms of group, the host the one root; a charter is made from a form under a name and a purpose, with the first holders the "
        "form gives; a kind the catalogue does not hold is refused",
        len(catalogue) == 12 and [f["kind"] for f in catalogue if f.get("root")] == ["host"] and drafted["name"] == "readers circle" and
        drafted["order"] == "community" and "one book a month" in drafted["purpose"] and
        communities.first_holders("community", "ana", ["ben", "ana"]) == [["ana", "steward"], ["ben", "member"]] and unknown, kinds)

# ---- the engine -------------------------------------------------------------------------------------------------------------------
if not toolchain():
    emit({"kind": "skip", "name": "groups: the engine (no C++ compiler here)"})
    sys.exit(0)

unstaffed = communities.viability(communities.charter_from("guild", "the binders"), [["ana", "applicant"]])
staffed = communities.viability(communities.charter_from("guild", "the binders"), communities.first_holders("guild", "ana"))
assert_("a charter with its first holders is asked whether it can keep itself staffed: a guild whose one founder is an applicant can never fill its offices, each "
        "named, and the first holders its form gives can",
        not unstaffed["viable"] and any("steward can never come to be held" in f for f in unstaffed["findings"]) and unstaffed["fillable"] == ["applicant"] and
        staffed["viable"] and not staffed["findings"] and "steward" in staffed["fillable"], unstaffed)

group_draft = communities.charter_from("working group", "the indexers", "To index the library by the end of the term.")
holds = communities.requirement("claims.outsiders is 'true' and not formation is present", group_draft)
fails = communities.requirement("formation is present", group_draft)
unread = communities.requirement("claims.outsiders equals yes")
assert_("a requirement of an upstream group is read and held against a charter: it holds, it fails at a named place, or it does not read, with the column and "
        "what was expected",
        holds["reads"] and holds["holds"] and fails["reads"] and not fails["holds"] and "fails at formation" in fails["why"] and not unread["reads"] and
        "column 18" in unread["error"], [holds, fails, unread])

runoff = communities.tell("instant runoff", {"v1": "a > b > c", "v2": "a > b > c", "v3": "a > c > b", "v4": "a > b > c", "v5": "b > c > a", "v6": "b > c > a",
                                              "v7": "b > a > c", "v8": "c > b > a", "v9": "c > b > a"})
acclaimed = communities.tell("acclamation", {"v1": "a"})
assert_("a teller counts ballots as written by a named method: the leader on first preferences, with 4 of 9, loses an instant runoff to the option with 5; a "
        "method no teller counts is refused, the methods counted named",
        runoff["ok"] and runoff["winners"] == ["b"] and runoff["scores"] == {"a": 4, "b": 5, "c": 0} and runoff["counted"] == 9 and not acclaimed["ok"] and
        "acclamation" in acclaimed["reason"] and acclaimed["methods"] == ["approval", "borda", "condorcet", "instant runoff", "plurality"], [runoff, acclaimed])

# ---- a host, a petition, a birth ----------------------------------------------------------------------------------------------------
persons = [{"id": p, "kind": "person"} for p in ("keeper", "ana", "ben", "cy")]
host = communities.Session(communities.form("host")["template"], [],
                           [act("keeper", "found", 0, {"community": "host", "parties": persons + [{"id": "host", "kind": "group"}]}, [["keeper", "registrar"]])])
joined = host.step([act(p, "join", 1, {"position": "resident"}) for p in ("ana", "ben", "cy")])
rules = host.formation()["rules"]
charter = host.charter()
assert_("a host is founded by its keeper from no registry and residents join; it forms every kind the catalogue offers below the root, each decided by its "
        "registrar; its charter is kept as a document with a digest, the level of every part and the decision that amends at each level",
        not host.opened["refused"] and host.community == "host" and all(a for a, _ in told(joined)) and
        sorted(rules["kinds"]) == sorted(k for k in kinds if k != "host") and all(r["by"] == "office" for r in rules["kinds"].values()) and
        rules["registrar"] == "registrar" and len(charter["digest"]) == 64 and charter["charter"]["order"] == "host" and
        charter["levels"]["receiving"] == "operational" and charter["levels"]["formation"] == "collective choice" and
        charter["levels"]["amendment"] == "constitutional" and charter["by level"]["constitutional"] == "amend constitutional", [told(joined), rules.get("registrar")])

holders = communities.first_holders("community", "ana", ["ben"])
examined = host.examine("community", "readers circle", drafted, holders, "ana", trial=True)
breaking = copy.deepcopy(drafted)
breaking["claims"]["outsiders"] = False
broken = host.examine("community", "readers circle", breaking, holders, "ana")
strange = host.examine("fellowship", "the fellows", drafted, holders, "ana")
assert_("a draft is examined before any petition is made, against the rule of its kind: the form's template passes, awaits its other founder's consent and would "
        "be received; a draft that breaks the host's requirement is told which and where; a kind the host does not form is named; the draft is read on its own "
        "for admission, viability and what it would itself form",
        examined["passes"] and not examined["complete"] and examined["awaiting"] == ["ben"] and examined["would admit"] and examined["rule"]["by"] == "office" and
        examined["draft"]["reads"] and examined["draft"]["viable"] and not examined["draft"]["faults"] and len(examined["draft"]["productions"]) == 2 and
        not broken["passes"] and "claims.outsiders" in broken["findings"][0] and not strange["passes"] and "forms no groups of kind fellowship" in strange["findings"][0],
        [examined["findings"], broken["findings"], strange["findings"]])

petitioned = host.step([act("ana", "request", 2, {"type": "formation", "id": "f-1", "kind": "community", "name": "readers circle", "charter": drafted}, holders)])
waiting = host.petition("f-1")
consented = host.step([act("ben", "attest", 2, {"formation": "f-1"})])
ready = host.petition("f-1")
work = asked(host.briefing("keeper"), "decide", "f-1")
decided = host.step([act("ana", "answer", 2, {"id": "f-1", "outcome": "admitted"}), act("keeper", "answer", 2, {"id": "f-1", "outcome": "admitted"})])
certificate = host.certificate("readers circle")
taken = host.examine("community", "readers circle", drafted, holders, "cy")
assert_("a resident petitions with the whole charter and the first holders; the other founder consents; the registrar is told that the petition awaits a "
        "decision; a founder's own answer is refused and the registrar's admits it; the certificate names the act that admitted it, the charter's digest and the "
        "requirements the group was formed under; the name is then taken",
        told(petitioned) == [(True, "admitted")] and waiting["status"] == "open" and waiting["decided by"] == "registrar" and
        waiting["examination"]["awaiting"] == ["ben"] and told(consented) == [(True, "admitted")] and ready["examination"]["complete"] and
        "awaits a decision: its examination passes" in work and told(decided)[0] == (False, "a party to the petition may not decide it") and told(decided)[1][0] and
        certificate["certificate"]["format"] == "noetarium.certificate/1" and certificate["certificate"]["charter"] == ready["digest"] and
        certificate["certificate"]["seal"] == decided["outcomes"][1]["seal"] and certificate["certificate"]["lineage"] == ["host"] and
        [q["text"] for q in certificate["certificate"]["requirements"]] == ["claims.outsiders is 'true'", "amendment.parts is present"] and
        certificate["status"] == "admitted" and not taken["passes"] and "is taken" in taken["findings"][0], [told(decided), work, taken["findings"]])

known = persons + [{"id": "host", "kind": "group"}, {"id": "readers circle", "kind": "group"}]
founding = communities.founding_within(host, "readers circle", known)
circle = communities.Session(founding["constitution"], [], [founding["act"]])
birth = communities.verify_birth(host, circle)
reported = host.step([act("keeper", "report", 2, {"formed": "readers circle", "status": "founded"})])
origin = circle.formation()["origin"]
register = host.formation()["register"]
assert_("the group is founded in a record of its own, its founding authored by the group it was formed within and carrying the certificate; its birth verifies "
        "against the host's record; the registrar reports it founded; the group's own record says what it was formed within and under which requirements",
        founding["act"]["author"] == "host" and not circle.opened["refused"] and circle.community == "readers circle" and birth["holds"] and
        told(reported) == [(True, "admitted")] and register[0]["name"] == "readers circle" and register[0]["status"] == "founded" and register[0]["by"] == "office" and
        origin["within"] == "host" and origin["lineage"] == ["host"] and origin["seal"] == certificate["certificate"]["seal"] and
        origin["requirements"] == ["claims.outsiders is 'true'", "amendment.parts is present"], [birth, origin])

# ---- groups within the group ------------------------------------------------------------------------------------------------------
by_right = circle.step([act("ana", "request", 1, {"type": "formation", "id": "w-1", "kind": "working group", "name": "the indexers", "charter": group_draft},
                            [["ana", "convener"], ["ben", "member"]]),
                        act("ben", "attest", 1, {"formation": "w-1"})])
founding = communities.founding_within(circle, "the indexers", known + [{"id": "the indexers", "kind": "group"}])
indexers = communities.Session(founding["constitution"], [], [founding["act"]])
nothing = indexers.examine("working group", "a deeper group", group_draft, [["ana", "convener"]], "ana")
committee_draft = communities.charter_from("committee", "the selectors", "To choose the books of the year.")
chartering = circle.step([act("ana", "request", 1, {"type": "formation", "id": "c-1", "kind": "committee", "name": "the selectors", "charter": committee_draft},
                              [["ana", "chair"], ["ben", "seat"]]),
                          act("ben", "attest", 1, {"formation": "c-1"})])
awaited = asked(circle.briefing("ben"), "decide", "c-1")
counting = circle.step([act("ana", "propose", 1, {"id": "p-c1", "decision": "charter a group", "change.form": "c-1"}),
                        act("ana", "answer", 1, {"id": "c-1", "outcome": "admitted"})])
vote_asked = asked(circle.briefing("ben"), "vote", "p-c1")
counting["outcomes"] += circle.step([act("ana", "vote", 1, {"id": "p-c1", "value": "yes"}), act("ben", "vote", 1, {"id": "p-c1", "value": "yes"})])["outcomes"]
unripe = asked(circle.briefing("ben"), "decide", "c-1")   # the count has its votes and is not yet ripe: nothing is asked
circle.step([act("ben", "say", 2)])
carried = asked(circle.briefing("ben"), "decide", "c-1")
entered = circle.step([act("ben", "answer", 2, {"id": "c-1", "outcome": "admitted", "proposal": "p-c1"})])
founding = communities.founding_within(circle, "the selectors", known + [{"id": "the selectors", "kind": "group"}])
selectors = communities.Session(founding["constitution"], [], [founding["act"]])
formed = {g["name"]: g for g in circle.formation()["register"]}
assert_("within the group two members form a working group as of right, admitted by the record at the second founder's consent, with the term its rule gives; a "
        "working group forms nothing within itself. A committee is chartered by the assembly's count: every member is told what the petition awaits of the "
        "body, the founders vote in the count as the members they are, a judgment of one's own is still refused, and once the count has passed a founder enters it",
        all(a for a, _ in told(by_right)) and formed["the indexers"]["by"] == "rule" and formed["the indexers"]["term"] == 60 and not indexers.opened["refused"] and
        not nothing["passes"] and "forms no groups" in nothing["findings"][0] and all(a for a, _ in told(chartering)) and
        "awaits a proposal under charter a group that forms it" in awaited and told(counting)[0][0] and
        "the proposal to form the selectors, a group of kind committee," in vote_asked and
        told(counting)[1] == (False, "a party to the petition may not decide it") and told(counting)[2][0] and told(counting)[3][0] and
        unripe == "" and "was carried under charter a group by the proposal p-c1" in carried and told(entered) == [(True, "admitted")] and formed["the selectors"]["by"] == "decision" and
        not selectors.opened["refused"], [told(by_right), told(chartering), awaited, vote_asked, told(counting), carried, told(entered)])

forest = communities.society([host, circle, indexers, selectors])
by_name = {g["name"]: g for g in forest["groups"]}
assert_("the records of the four groups read as one forest: the host its root, the community formed within it, a working group and a committee within the "
        "community, three levels deep, every birth verified against its upstream record, a person holding positions in several groups; and as a derivation of "
        "the grammar of formation, one step for each group formed, with its first holders and how it was admitted",
        forest["roots"] == ["host"] and forest["depth"] == 2 and not forest["faults"] and len(forest["groups"]) == 4 and
        by_name["the indexers"]["lineage"] == ["host", "readers circle"] and by_name["the indexers"]["kind"] == "working group" and
        all(g["verified"] for g in forest["groups"] if g["within"]) and
        sum(1 for m in forest["memberships"] if m["party"] == "ana") == 4 and
        forest["derivation"] == ["host ⊢ community(readers circle) ← ana as steward, ben as member (by office)",
                                 "readers circle ⊢ working group(the indexers) ← ana as convener, ben as member (by rule)",
                                 "readers circle ⊢ committee(the selectors) ← ana as chair, ben as seat (by decision)"], forest["derivation"])

# Rounds pass with no act: the forest read at turns, one beside each session.
head_before = dict(indexers.head)
in_term = {g["name"]: g for g in communities.society([host, circle, indexers, selectors], turns=[None, None, 60, None])["groups"]}
past_term = communities.society([host, circle, indexers, selectors], turns=[None, None, 61, None])
after_term = {g["name"]: g for g in past_term["groups"]}
try:
    communities.society([host, circle], turns=[3])
    uneven = ""
except Exception as error:  # the engine's refusal, as the API raises it
    uneven = str(error)
assert_("a forest is read at the turns its records stand at: the working group, formed for a term of sixty rounds with no act after its founding, stands at its "
        "last act and in the last round of its term, and reads as ended in the round after, its birth still verified, nothing at fault and its record "
        "untouched; a reading that names fewer turns than sessions is refused",
        by_name["the indexers"]["status"] == "standing" and in_term["the indexers"]["status"] == "standing" and after_term["the indexers"]["status"] == "ended" and
        after_term["the indexers"]["verified"] and after_term["the selectors"]["status"] == "standing" and not past_term["faults"] and
        dict(indexers.head) == head_before and "one turn beside each session" in uneven,
        [by_name["the indexers"]["status"], in_term["the indexers"]["status"], after_term["the indexers"]["status"], uneven])

# ---- legislation ------------------------------------------------------------------------------------------------------------------
before = circle.charter()
edited = copy.deepcopy(before["charter"])
edited["receiving"]["per round"] = 7
bill = circle.bill(charter=edited)
breach = circle.bill(patch=[{"op": "remove", "path": "/amendment/parts"}])
entrenched = copy.deepcopy(before["charter"])
entrenched["claims"]["outsiders"] = False
closed = circle.bill(charter=entrenched)
refused = circle.step([act("ana", "propose", 2, {"id": "x-1", "level": "constitutional", "title": "No levels", "change.patch": [{"op": "remove", "path": "/amendment/parts"}]})])
assert_("a bill is drafted from an edited charter as a guarded patch: it names the parts and the places it changes, the level they ask and the decisions that "
        "may adopt it, the lowest first; a bill that would breach what the group was formed under is named before it is proposed, and the fold refuses its "
        "proposal for the same reason; a change to an entrenched part does not apply",
        bill["applies"] and bill["patch"] == [{"op": "test", "path": "/receiving/per round", "value": 12}, {"op": "replace", "path": "/receiving/per round", "value": 7}] and
        bill["parts"] == ["receiving"] and bill["places"] == ["/receiving/per round"] and bill["level"] == "operational" and
        [d["level"] for d in bill["decisions"]] == ["operational", "collective choice", "constitutional"] and bill["under"] == "amend operational" and
        bill["fault"] is None and bill["charter"]["receiving"]["per round"] == 7 and breach["applies"] and breach["level"] == "constitutional" and
        "would breach what the group was formed under" in (breach["fault"] or "") and told(refused)[0] == (False, breach["fault"]) and
        not closed["applies"] and "entrenches" in closed["why"], [bill.get("decisions"), breach.get("fault"), closed.get("why"), told(refused)])

proposed = circle.step([act("ana", "propose", 2, {"id": "b-1", "level": bill["level"], "title": "A smaller receiving capacity", "change.patch": bill["patch"]})])
open_bill = circle.legislation("ana")["bills"][0]
vote_work = asked(circle.briefing("ben"), "vote", "b-1")
adopted = circle.step([act("ana", "vote", 2, {"id": "b-1", "value": "yes"}), act("ben", "vote", 2, {"id": "b-1", "value": "yes"}), act("ana", "amend", 2, {"id": "b-1"})])
after = circle.charter()
book = circle.legislation()["enactments"]
assert_("the bill is proposed and shown with its title, level, decision and the turn at which it lapses; a member is told it awaits a vote; the members vote and "
        "the adoption changes the charter in force: its digest moves, the document reads the new value, and the statute book keeps the enactment with its "
        "count and the digest of the charter it left",
        told(proposed) == [(True, "admitted")] and open_bill["title"] == "A smaller receiving capacity" and open_bill["decision"] == "amend operational" and
        open_bill["lapses"] == 22 and "the bill A smaller receiving capacity before assembly" in vote_work and all(a for a, _ in told(adopted)) and
        after["digest"] != before["digest"] and after["charter"]["receiving"]["per round"] == 7 and after["enactments"] == 1 and len(book) == 1 and
        book[0]["number"] == 1 and book[0]["proposal"] == "b-1" and book[0]["favour"] == "2" and book[0]["total"] == "2" and book[0]["charter"] == after["digest"],
        [told(proposed), open_bill, told(adopted), book])

longer = [{"op": "test", "path": "/formation/term", "value": 3}, {"op": "replace", "path": "/formation/term", "value": 4}]
abstained = circle.step([act("ana", "propose", 3, {"id": "q-1", "level": "collective choice", "title": "A longer term for petitions", "change.patch": longer}),
                         act("ana", "vote", 3, {"id": "q-1", "value": "abstain"}),
                         act("ana", "amend", 4, {"id": "q-1"})])
shown = next(b for b in circle.legislation("ana")["bills"] if b["id"] == "q-1")
decisions = circle.decisions()
assert_("an abstention counts toward the quorum and for no side: with one of two members abstaining the bill has its quorum of a half and does not pass; the "
        "decisions are shown with their bodies' members, their rules, their quorums and the levels they amend",
        told(abstained)[0][0] and told(abstained)[1][0] and told(abstained)[2] == (False, "the proposal has not passed under the rule in force") and
        shown["abstained"] == 1 and shown["quorum"] == "1/2" and shown["present"] == "1" and shown["members"] == "2" and not shown["passing"] and
        decisions["amend rules"]["quorum"] == "1/2" and decisions["amend rules"]["amends"] == ["collective choice"] and
        decisions["amend rules"]["members"] == ["ana", "ben"] and decisions["admit"]["members"] == ["ana"], [told(abstained), shown])

# ---- continuity -------------------------------------------------------------------------------------------------------------------
early = circle.continuity()
circle.step([act("ben", "say", 45)])
late = circle.continuity()
profile = circle.profile()
state = circle.state()
assert_("past the steward's term the steward holds over, and is shown so, until the assembly elects; the charter in force is viable and names its residual "
        "decision; the public profile shows what the group was formed within, as what, its lineage and the groups formed within it; the state carries the "
        "statute book, the register, the origin and the charter's digest",
        early["acting"] == [] and early["viable"] and early["residual"] == "fill a vacancy" and "deputy" in early["vacant"] and
        late["acting"] == [{"position": "steward", "party": "ana", "how": "held over"}] and not late["ended"] and
        profile["formed within"] == "host" and profile["formed as"] == "community" and profile["lineage"] == ["host"] and
        sorted(g["name"] for g in profile["groups"]) == ["the indexers", "the selectors"] and len(state["enactments"]) == 1 and len(state["formed"]) == 2 and
        state["origin"]["within"] == "host" and state["charter digest"] == after["digest"], [early, late, profile.get("groups")])

# ---- a decision attested by an office -----------------------------------------------------------------------------------------------
variant = communities.charter_from("community", "the choosers")
variant["aggregation"]["choose"] = {"body": "assembly", "rule": "attested", "attested by": "deputy", "method": "instant runoff", "count by": "person", "tempo": "operative"}
variant["amendment"]["operational"] = "choose"
choosers = communities.Session(variant, [], [act("ana", "found", 0, {"community": "the choosers", "parties": persons}, [["ana", "steward"], ["ben", "deputy"], ["cy", "member"]])])
cast = choosers.step([act("ana", "propose", 1, {"id": "c-1", "level": "operational", "title": "The receiving capacity", "change.receiving": "9"}),
                      act("ana", "vote", 1, {"id": "c-1", "value": "9 > 12 > 6"}),
                      act("cy", "vote", 1, {"id": "c-1", "value": "12 > 9 > 6"}),
                      act("ben", "vote", 1, {"id": "c-1", "value": "9 > 6 > 12"}),
                      act("ana", "amend", 1, {"id": "c-1"})])
recount = choosers.tally("c-1")
attest_work = asked(choosers.briefing("ben"), "attest", "c-1")
attested = choosers.step([act("cy", "attest", 1, {"proposal": "c-1", "outcome": "passed", "tally": recount["text"]}),
                          act("ben", "attest", 1, {"proposal": "c-1", "outcome": "passed", "tally": recount["text"], "method": recount["method"]}),
                          act("ana", "amend", 1, {"id": "c-1"})])
kept = choosers.legislation("ana")["enactments"][0]
assert_("under a decision attested by an office the ballots are kept as written and counted by no rule of the ground: the adoption waits for the attestation; a "
        "teller recounts the ballots by the declared method, here an instant runoff that 9 wins with 2 of 3; the office's holder is told, attests the outcome "
        "with that tally, and no other party does; the statute book keeps the attested outcome, its tally and the ballots counted",
        not choosers.opened["refused"] and [a for a, _ in told(cast)] == [True, True, True, True, False] and "awaits its attestation by the office deputy" in told(cast)[4][1] and
        recount["ok"] and recount["method"] == "instant runoff" and recount["winners"] == ["9"] and recount["counted"] == 3 and recount["attested"] is None and
        "by the method instant runoff: 3 ballots are cast" in attest_work and not told(attested)[0][0] and told(attested)[1][0] and told(attested)[2][0] and
        choosers.tally("c-1")["attested"] == {"outcome": "passed", "by": "ben", "method": "instant runoff", "tally": recount["text"]} and
        kept["favour"] == "passed" and kept["total"] == recount["text"] and kept["counted"] == 3 and
        choosers.charter()["charter"]["receiving"]["per round"] == 9, [told(cast), recount, told(attested), kept])

# ---- a petition returned and revised ----------------------------------------------------------------------------------------------
menders = communities.charter_from("guild", "the menders", "To mend books by a tried method.")
menders_first = communities.first_holders("guild", "cy")
made = host.step([act("cy", "request", 3, {"type": "formation", "id": "f-9", "kind": "guild", "name": "the menders", "charter": menders}, menders_first),
                  act("keeper", "answer", 3, {"id": "f-9", "outcome": "returned", "finding": "say in the purpose who may bring books"})])
sent_back = host.petition("f-9")
mended = {**menders, "purpose": "To mend the books that any resident brings, by a tried method."}
size_before = host.head["size"]
as_new = host.examine("guild", "the menders", mended, menders_first, "cy", trial=True)
as_revision = host.examine("guild", "the menders", mended, menders_first, "cy", revises="f-9")
by_another = host.examine("guild", "the menders", mended, menders_first, "ana", revises="f-9")
try:
    host.examine("guild", "the menders", mended, menders_first, "cy", revises="f-404")
    no_such = ""
except Exception as error:  # the engine's refusal, as the API raises it
    no_such = str(error)
size_after = host.head["size"]
revised = host.step([act("cy", "request", 3, {"type": "formation", "revises": "f-9", "charter": mended}, menders_first)])
open_again = host.petition("f-9")
assert_("a petition returned with what is to be mended is examined again as its own revision: examined as a new draft it is found to ask for a name its own "
        "petition asks for, and in the place of that petition it passes and would be admitted; a revision by another than its petitioner would be refused, "
        "and a draft that revises no petition is refused outright; no examination adds an act. The revision is then admitted, and the petition is open again "
        "with the mended charter",
        [a for a, _ in told(made)] == [True, True] and sent_back["status"] == "returned" and "who may bring books" in (sent_back.get("finding") or "") and
        not as_new["passes"] and any("asked for by the earlier petition f-9" in f for f in as_new["findings"]) and as_new["would admit"] is False and
        as_revision["passes"] and as_revision["would admit"] is True and as_revision["revises"] == "f-9" and
        by_another["would admit"] is False and "by its petitioner" in by_another["reason"] and "revises no petition" in no_such and
        size_after == size_before and told(revised) == [(True, "admitted")] and open_again["status"] == "open" and open_again["revisions"] == 1 and
        "any resident" in open_again["charter"]["purpose"],
        [told(made), sent_back.get("finding"), as_new.get("findings"), as_new.get("reason"), as_revision, by_another.get("reason"), no_such, told(revised)])

for s in (host, circle, indexers, selectors, choosers):
    s.close()
