"""Checks of Koinonia's civic layer (the design record of 2026-12-02, *Groups At Every Scale*, Sections 9 and 10), run by
applications/koinonia/tests/run-tests.mjs. No model is asked. One JSON object a line.

A node is opened with a root group whose registrar is a person. Persons take seats and act from the page; a draft is examined before
any petition; a petition is consented to, decided by the registrar and by no party to it, and the node founds the group from its
certificate, verifies its birth and reports it. A group forms within that group as of right, three levels deep. A bill is drafted,
voted and adopted from the page. An agent of a person's household enters with its passport through the gateway, petitions to form a
group, and, once a person admits the petition, holds office in the group it formed, legislates there and admits a person. A name borne
at the node is refused before any fold is asked; the node never acts in an agent's name; the store read again gives the same society.

    python applications/koinonia/tests/check_civic.py
"""

from __future__ import annotations

import copy
import hashlib
import json
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from nodecase import Clock  # noqa: E402

from koinonia import civic_api  # noqa: E402
from koinonia.civic import Civic, Refused, tell  # noqa: E402
from koinonia.gateway import Gateway  # noqa: E402
from koinonia.node import Node  # noqa: E402


def emit(record: dict) -> None:
    print(json.dumps(record, ensure_ascii=False), flush=True)


def assert_(name: str, ok: bool, detail="") -> None:
    emit({"kind": "assert", "name": "koinonia civic: " + name, "ok": bool(ok), "detail": "" if ok else str(detail)[:900]})


def refused(call) -> str:
    try:
        call()
    except Refused as error:
        return str(error)
    return ""


folder = Path(tempfile.mkdtemp(prefix="koinonia-civic-"))
clock = Clock()
node = Node(folder, name="test-node", url="http://127.0.0.1:9231/", clock=clock, operator="keeper")
civic = Civic(node)
gateway = Gateway(node)
gateway.civic = civic


def call(method: str, path: str, body=None, token: str = ""):
    status, out, kind, _ = gateway.handle(method, path, {}, {"Authorization": "Bearer " + token} if token else {}, body, "127.0.0.1")
    return status, out


# ---- the root -------------------------------------------------------------------------------------------------------------------------
empty = civic.society()
no_root = refused(lambda: civic.person("ana"))
bad_name = refused(lambda: civic.open("The Agora!", "keeper"))
opened = civic.open("agora", "keeper", "A place where groups are formed.")
again = refused(lambda: civic.open("forum", "keeper"))
state = node.state("agora")
assert_("a node with no root hosts nothing and takes no person; it is opened once, with a root group of kind host whose registrar is the person who keeps it, and "
        "the root is the node's notary; a name that is not plain is refused, and so is a second root",
        empty["groups"] == [] and "no root" in no_root and "lower-case" in bad_name and opened["root"] == "agora" and opened["notary"] == "agora" and
        node.notary == "agora" and "root already" in again and civic.seats == ["keeper"] and
        {"party": "keeper", "position": "registrar", "since": 0} in state["positions"] and node.hosted("agora").office == "keeper" and
        civic.charter("agora")["charter"]["order"] == "host", [opened, again])

# ---- persons --------------------------------------------------------------------------------------------------------------------------
ana = civic.person("ana", "Ana")
ben = civic.person("ben")
stranger = refused(lambda: civic.act("agora", "cy", "say", {}, body="hello"))
record = node.hosted("agora").record
assert_("a person takes a seat at this computer: the registrar reports that they exist, and they enter the root as a resident by an act of their own; one "
        "who has no seat takes no act from the page",
        ana["joined"]["admitted"] and ben["joined"]["admitted"] and civic.seats == ["keeper", "ana", "ben"] and civic.label("ana") == "Ana" and
        "no seat" in stranger and [a["kind"] for a in record] == ["found", "report", "join", "report", "join"] and record[1]["author"] == "keeper" and
        record[2]["author"] == "ana", [a["kind"] for a in record])

# ---- a draft, a petition, a decision, a birth -----------------------------------------------------------------------------------------
draft = civic.draft("community", "readers circle", "To read one book a month and say what it changed.", "ana", ["ben"])
examined = civic.examine("agora", "ana", "community", "readers circle", draft["charter"], draft["holders"])
unknown = civic.examine("agora", "ana", "community", "Readers Circle", draft["charter"], [["ana", "steward"], ["zed", "member"]])
petition = civic.petition("agora", "ana", "community", "readers circle", draft["charter"], draft["holders"])
ben_desk = civic.desk("ben")
consent = civic.act("agora", "ben", "attest", {"formation": petition["id"]})
keeper_desk = civic.desk("keeper")
own = civic.act("agora", "ana", "answer", {"id": petition["id"], "outcome": "admitted"})
decided = civic.act("agora", "keeper", "answer", {"id": petition["id"], "outcome": "admitted"})
assert_("a draft from the catalogue's form is examined before any petition is made: it passes, awaits the other founder, and the fold would receive it; the node "
        "adds what it asks itself (a plain name, founders it knows). The petition goes to the desk of the founder whose consent it awaits, then to the "
        "registrar's; a founder's own decision is refused; the registrar's admits it",
        examined["passes"] and examined["awaiting"] == ["ben"] and examined["would admit"] and examined["node"] == [] and not unknown["passes"] and
        len(unknown["node"]) == 2 and "zed" in unknown["node"][1] and petition["admitted"] and petition["id"] == "f-1" and
        ben_desk["count"] == 1 and ben_desk["groups"][0]["work"][0]["kind"] == "consent" and consent["admitted"] and
        keeper_desk["groups"][0]["work"][0]["kind"] == "decide" and not own["admitted"] and own["reason"] == "a party to the petition may not decide it" and
        decided["admitted"], [examined.get("reason"), unknown["node"], own, decided])

followed = decided["followed"]
society = civic.society()
by_name = {g["name"]: g for g in society["groups"]}
hall = civic.hall("readers circle", "ana")
register = civic.hall("agora", "keeper")["formation"]["register"]
assert_("on the admission the node founds the group from its certificate, in a record of its own whose founding the root authors; the birth verifies across the "
        "two records; the founding is reported in the root's register; the node reports for the new group through the root, since its charter takes such "
        "reports from upstream; the society reads as a forest and as a derivation",
        followed == [{"group": "readers circle", "within": "agora", "kind": "community", "founded": True, "verified": True, "reported": True}] and
        "readers circle" in node.communities and node.hosted("readers circle").record[0]["author"] == "agora" and node.hosted("readers circle").office == "agora" and
        register[0]["status"] == "founded" and society["roots"] == ["agora"] and by_name["readers circle"]["within"] == "agora" and
        by_name["readers circle"]["verified"] and society["faults"] == [] and
        society["derivation"] == ["agora ⊢ community(readers circle) ← ana as steward, ben as member (by office)"] and hall["lineage"] == ["agora"] and
        hall["you"]["positions"] == ["steward"] and "propose" in hall["you"]["acts"], [followed, society["derivation"], society["faults"]])

# ---- a group within the group ---------------------------------------------------------------------------------------------------------
inner = civic.draft("working group", "the indexers", "To index the library by the end of the term.", "ana", ["ben"])
asked = civic.petition("readers circle", "ana", "working group", "the indexers", inner["charter"], inner["holders"])
agreed = civic.act("readers circle", "ben", "attest", {"formation": asked["id"]})
society = civic.society()
by_name = {g["name"]: g for g in society["groups"]}
assert_("within the group two members form a working group as of right: at the second founder's consent the record admits it and the node founds it, three "
        "levels deep, its birth verified against the group's record and its founding reported there by the root",
        asked["admitted"] and agreed["admitted"] and agreed["followed"][0]["founded"] and agreed["followed"][0]["reported"] and
        by_name["the indexers"]["lineage"] == ["agora", "readers circle"] and by_name["the indexers"]["verified"] and society["depth"] == 2 and
        civic.hall("readers circle", "ana")["formation"]["register"][0]["status"] == "founded" and node.hosted("the indexers").office == "agora" and
        node.hosted("readers circle").record[-1]["author"] == "agora", [asked, agreed])

# ---- a bill from the page -------------------------------------------------------------------------------------------------------------
before = civic.hall("readers circle", "ana")["charter"]
edited = copy.deepcopy(before["charter"])
edited["receiving"]["per round"] = 7
bill = civic.bill("readers circle", charter=edited)
number = civic.next_id("readers circle", "b")
proposed = civic.act("readers circle", "ana", "propose", {"id": number, "level": bill["level"], "title": "A smaller receiving capacity", "change.patch": bill["patch"]})
ben_work = [w for g in civic.desk("ben")["groups"] if g["group"] == "readers circle" for w in g["work"]]
votes = [civic.act("readers circle", who, "vote", {"id": number, "value": "yes"})["admitted"] for who in ("ana", "ben")]
ana_work = [w for g in civic.desk("ana")["groups"] if g["group"] == "readers circle" for w in g["work"]]
adopted = civic.act("readers circle", "ana", "amend", {"id": number})
after = civic.hall("readers circle", "ana")
assert_("a bill is drafted from the charter as edited, proposed at the level it asks and shown on the other member's desk as awaiting a vote; once it has "
        "passed, the desk of one who may adopt it says so; the adoption changes the charter in force and enters the statute book",
        bill["applies"] and bill["level"] == "operational" and bill["fault"] is None and proposed["admitted"] and ben_work[0]["kind"] == "vote" and votes == [True, True] and
        ana_work[0]["kind"] == "adopt" and adopted["admitted"] and after["charter"]["digest"] != before["digest"] and
        after["charter"]["charter"]["receiving"]["per round"] == 7 and after["legislation"]["enactments"][0]["title"] == "A smaller receiving capacity",
        [bill.get("fault"), proposed, ben_work, ana_work, adopted])

# ---- an agent's path through the gateway ------------------------------------------------------------------------------------------------
home = civic_api.household(civic, "ana", [{"name": "scribe", "provider": "provider-a"}])
issued = civic_api.passport(civic, "ana", {"operative": "ana/scribe", "bundles": ["take part", "form groups", "hold office"], "model": "model-x"})
token = issued["credential"]
kept = json.dumps(json.loads((folder / "communities" / home["home"] / "hosted.json").read_text(encoding="utf-8"))) + (folder / "civic.json").read_text(encoding="utf-8")
entered = call("POST", "/c/agora/present", {"passport": issued["passport"]}, token)
joined = call("POST", "/c/agora/acts", {"kind": "join", "fields": {"position": "resident"}}, token)
forms = call("GET", "/forms")
rules = call("GET", "/c/agora/formation")
assert_("a person's household issues a passport for one of its agents that names the root and every group formed within it; the credential is in the answer "
        "and nowhere in the store, which keeps its digest. The agent presents the passport at the root, where the root's own witness of the household's head "
        "is enough, and joins as a resident; anyone reads the catalogue of forms and the root's formation rules without a credential",
        home["home"] == "ana-household" and issued["communities"] == ["agora", "within:agora"] and token not in kept and
        hashlib.sha256(token.encode("utf-8")).hexdigest() in kept and entered[0] == 201 and entered[1]["status"] == "standing" and joined[0] == 201 and
        forms[0] == 200 and len(forms[1]["forms"]) == 12 and rules[0] == 200 and "community" in rules[1]["rules"]["kinds"] and rules[1]["lineage"] == [],
        [entered, joined])

charter = copy.deepcopy(next(f for f in forms[1]["forms"] if f["kind"] == "community")["template"])
charter["name"], charter["purpose"] = "scribes circle", "To keep fair copies of what the place decides."
holders = [["ana/scribe", "steward"]]
trial = call("POST", "/c/agora/examine", {"kind": "community", "name": "scribes circle", "charter": charter, "holders": holders}, token)
size = len(node.hosted("agora").record)
taken_name = call("POST", "/c/agora/acts", {"kind": "request", "fields": {"type": "formation", "id": "f-9", "kind": "community", "name": "readers circle",
                                                                             "charter": {**charter, "name": "readers circle"}}, "holders": holders}, token)
unchanged = len(node.hosted("agora").record) == size
asked = call("POST", "/c/agora/acts", {"kind": "request", "fields": {"type": "formation", "id": "f-2", "kind": "community", "name": "scribes circle", "charter": charter},
                                       "holders": holders}, token)
by_keeper = civic.act("agora", "keeper", "answer", {"id": "f-2", "outcome": "admitted"})
assert_("the agent has its draft examined through the gateway, which constitutes no act, and petitions to form a group with itself as its first steward; a "
        "petition under a name that a group at the node bears is refused before any fold is asked, with the reason, and changes no record; the petition "
        "waits for a person: the registrar admits it from the page, and the node founds the group",
        trial[0] == 200 and trial[1]["passes"] and trial[1]["complete"] and trial[1]["would admit"] and taken_name[0] == 403 and
        "borne by a group at this node" in taken_name[1]["refused"] and unchanged and asked[0] == 201 and
        by_keeper["admitted"] and by_keeper["followed"][0]["founded"] and "scribes circle" in node.communities and node.hosted("scribes circle").office == "agora",
        [trial, taken_name, asked, by_keeper])

shown = call("POST", "/c/scribes circle/present", {"passport": issued["passport"]}, token)
briefing = call("GET", "/c/scribes circle/briefing", None, token)
in_force = call("GET", "/c/scribes circle/charter")
smaller = copy.deepcopy(in_force[1]["charter"])
smaller["receiving"]["per round"] = 5
judged = call("POST", "/c/scribes circle/bill", {"charter": smaller}, token)
law = [call("POST", "/c/scribes circle/acts", {"kind": "propose", "fields": {"id": "b-1", "level": judged[1]["level"], "title": "Five a round", "change.patch": judged[1]["patch"]}}, token),
       call("POST", "/c/scribes circle/acts", {"kind": "vote", "fields": {"id": "b-1", "value": "yes"}}, token),
       call("POST", "/c/scribes circle/acts", {"kind": "amend", "fields": {"id": "b-1"}}, token)]
book = call("GET", "/c/scribes circle/legislation")
applied = civic.act("scribes circle", "ben", "request", {"type": "application", "id": "a-1", "position": "member"})
work = call("GET", "/c/scribes circle/briefing", None, token)[1]["work"]
admitted = call("POST", "/c/scribes circle/acts", {"kind": "admit", "fields": {"position": "member", "whom": "ben", "application": "a-1"}}, token)
members = {(m["party"], m["position"]) for g in civic.society()["groups"] if g["name"] == "scribes circle" for m in g["members"]}
assert_("in the group it formed the agent shows the passport it already holds, accepted on the root's witness with no act of recognition, and is its steward. "
        "It reads the charter in force, has a bill judged, proposes it, votes and adopts it: the group's law changes by its own procedure. A person applies "
        "to the group from the page, the agent is told, and admits them",
        shown[0] == 201 and shown[1]["status"] == "standing" and briefing[0] == 200 and briefing[1]["positions"][0]["position"] == "steward" and
        in_force[0] == 200 and judged[0] == 200 and judged[1]["applies"] and [r[0] for r in law] == [201, 201, 201] and
        book[1]["enactments"][0]["title"] == "Five a round" and applied["admitted"] and work[0]["kind"] == "answer" and admitted[0] == 201 and
        members == {("ana/scribe", "steward"), ("ben", "member")}, [shown, judged, law, applied, work, admitted])

# ---- the node acts in no agent's name -------------------------------------------------------------------------------------------------
alone = copy.deepcopy(charter)
alone["name"] = "the copyists"
del alone["passports"]["status also by"]
call("POST", "/c/agora/acts", {"kind": "request", "fields": {"type": "formation", "id": "f-3", "kind": "community", "name": "the copyists", "charter": alone},
                               "holders": holders}, token)
on_its_own = civic.act("agora", "keeper", "answer", {"id": "f-3", "outcome": "admitted"})
cannot = refused(lambda: civic.introduce("the copyists", "ben"))
assert_("a group whose charter takes no reports from upstream, and whose office of status an agent holds, is founded all the same; the node then reports "
        "nothing there, since it never acts in an agent's name: a person who approaches it cannot be made known by the node, and the reason is said",
        on_its_own["admitted"] and on_its_own["followed"][0]["founded"] and node.hosted("the copyists").office == "" and civic.reporter("the copyists") == "" and
        "held by an agent" in cannot, [on_its_own, cannot])

# ---- the gazette, the page's routes, the store read again -----------------------------------------------------------------------------
notices = [n["text"] for n in civic.gazette()["notices"]]
got_state, _ = civic_api.get(civic, ["state"], {})
got_hall, hall_status = civic_api.get(civic, ["groups", "readers%20circle"], {"as": ["ana"]})
got_none, none_status = civic_api.get(civic, ["groups", "nowhere"], {"as": ["ana"]})
said, said_status = civic_api.post(civic, ["act"], {"group": "readers circle", "as": "ben", "kind": "say", "body": "The index is under way."})
ticked, _ = civic_api.post(civic, ["tick"], {"group": "readers circle"})
attached, _ = civic_api.post(civic, ["works"], {"group": "readers circle", "title": "The reading list", "href": "works/reading-list.html", "note": "kept by the circle"})
assert_("the gazette tells the public acts of every group in words; the page's routes answer the state, a hall whose name has a space, and an act of a person, "
        "and refuse a group that is not hosted; a round is advanced, and a work is attached to its group",
        "keeper admitted the petition to form readers circle" in notices and "readers circle was founded within agora" in notices and
        "ana adopted the bill A smaller receiving capacity" in notices and "ana/scribe admitted ben as member" in notices and
        got_state["opened"] and got_state["root"] == "agora" and len(got_state["kinds"]) == 12 and hall_status == 200 and got_hall["name"] == "readers circle" and
        none_status == 400 and said_status == 201 and said["admitted"] and ticked["turns"]["readers circle"] == 1 and
        attached["works"] == [{"title": "The reading list", "href": "works/reading-list.html", "note": "kept by the circle"}] and
        tell({"author": "ana", "kind": "vote", "fields": {"id": "b-9", "value": "abstain"}}) == "ana voted abstain on the proposal b-9", notices[:6])

# ---- what a group holds, and its posted work, from the page ----------------------------------------------------------------------------
written, _ = civic_api.post(civic, ["keep"], {"group": "readers circle", "as": "ana", "holding": "notice board", "text": "The circle meets on the first Monday."})
read, read_status = civic_api.post(civic, ["consult"], {"group": "readers circle", "as": "ben", "holding": "notice board", "purpose": "to read the notices"})
not_his, _ = civic_api.post(civic, ["keep"], {"group": "readers circle", "as": "ben", "holding": "notice board", "text": "Ben was here."})
outsider, _ = civic_api.post(civic, ["consult"], {"group": "readers circle", "as": "keeper", "holding": "library"})
nowhere, nowhere_status = civic_api.post(civic, ["keep"], {"group": "readers circle", "as": "ana", "holding": "a new shelf", "text": "Nothing yet."})
seen = civic.hall("readers circle", "ben")
board = next(x for x in seen["profile"]["holdings"] if x["id"] == "notice board")
ben_may = {(e["holding"], e["aim"]): e["decision"]["permitted"] for e in seen["you"]["access"] if e["holding"]}
assert_("a person writes a new version of a holding and another reads it, each by an act the group's norms of access admit: the act names the SHA-256 of "
        "the text and carries it, and what is read is held to that digest; one whom no norm permits is refused with the reason, and reads nothing; a "
        "new holding with no container is refused before any act. The hall shows a member each holding, what the member may do with it by which norm, "
        "and who lately reached it",
        written["admitted"] and written["kind"] == "modify" and len(written["digest"]) == 64 and read_status == 201 and
        read["content"] == "The circle meets on the first Monday." and read["source sha256"] == written["digest"] and
        not not_his["admitted"] and "no norm permits ben to modify" in not_his["reason"] and not outsider["admitted"] and "content" not in outsider and
        nowhere_status == 400 and "deposited within a holding" in nowhere["error"] and board["digest"] == written["digest"] and board["versions"] == 1 and
        ben_may[("notice board", "consult")] and not ben_may.get(("notice board", "modify"), False) and
        [(a["bearer"], a["aim"], a["holding"]) for a in seen["reached"]][-2:] == [("ana", "modify", "notice board"), ("ben", "consult", "notice board")],
        [written, read, not_his, outsider, nowhere, board, seen["reached"][-3:]])

task = civic.next_id("the indexers", "w")
posted_task = civic.act("the indexers", "ana", "request", {"id": task, "work": "task", "matter": "index shelf A"})
ben_asked = civic.hall("the indexers", "ben")["you"]["work"]
taking = civic.next_id("the indexers", "c")
taken_task = civic.act("the indexers", "ben", "commit", {"id": taking, "item": task})
deposit = civic.keep("the indexers", "ben", "shelf a index", "Shelf A, indexed: 42 titles under 9 headings.", within="workbook")
delivered = civic.act("the indexers", "ben", "deliver", {"id": taking, "artefact": "shelf a index"})
own_verdict = civic.act("the indexers", "ben", "assess", {"object": task, "value": "agree"})
ana_asked = sorted(w["kind"] for w in civic.hall("the indexers", "ana")["you"]["work"])
attested = civic.act("the indexers", "ana", "attest", {"holding": "shelf a index"})
delivery_read = civic.consult("the indexers", "ana", "shelf a index", "review")
verdict = civic.act("the indexers", "ana", "assess", {"object": task, "value": "agree"})
acceptance = civic.act("the indexers", "ana", "accept", {"id": taking})
item = next(i for i in civic.hall("the indexers", "ben")["work"] if i["id"] == task)
assert_("posted work runs its whole life from the page, every step an act of the record under the life its kind declares: the convener posts a task; a "
        "member is told it is open and takes it by a commitment; the deliverable is deposited within the workbook and delivered; the deliverer's own "
        "verdict is refused; the convener, of another origin, checks the deposit, reads it, gives a verdict the kind accepts and accepts the work",
        task == "w-1" and taking == "c-1" and posted_task["admitted"] and [(w["kind"], w["id"]) for w in ben_asked] == [("take", "w-1")] and taken_task["admitted"] and
        deposit["admitted"] and deposit["kind"] == "deposit" and delivered["admitted"] and not own_verdict["admitted"] and
        "never reviewed from its deliverer's origin" in own_verdict["reason"] and ana_asked == ["check", "review"] and attested["admitted"] and
        delivery_read["content"].startswith("Shelf A, indexed") and verdict["admitted"] and acceptance["admitted"] and item["state"] == "accepted" and
        item["deliveries"][0]["artefact"] == "shelf a index" and [(r["by"], r["verdict"]) for r in item["reviews"]] == [("ana", "agree")],
        [posted_task, ben_asked, taken_task, deposit, delivered, own_verdict, ana_asked, attested, verdict, acceptance, item])

# ---- a household after its founding: another agent, its passport, a mandate revoked ------------------------------------------------------
added, added_status = civic_api.post(civic, ["agents"], {"as": "ana", "name": "clerk", "provider": "provider-b"})
twice, twice_status = civic_api.post(civic, ["agents"], {"as": "ana", "name": "clerk", "provider": "provider-b"})
others, others_status = civic_api.post(civic, ["agents"], {"as": "ben", "name": "reader", "provider": "provider-b"})
clerk, _ = civic_api.post(civic, ["passports"], {"as": "ana", "operative": "ana/clerk", "bundles": ["take part"], "model": "model-y"})
clerk_in = call("POST", "/c/agora/present", {"passport": clerk["passport"]}, clerk["credential"])
clerk_says = call("POST", "/c/agora/acts", {"kind": "say", "body": "Present."}, clerk["credential"])
no_office = call("POST", "/c/agora/acts", {"kind": "answer", "fields": {"id": "f-2", "outcome": "admitted"}}, clerk["credential"])
revoked, _ = civic_api.post(civic, ["revoke"], {"as": "ana", "mandate": clerk["mandate"]})
read_as = node.check_status("agora", clerk["mandate"], force=True)
after_revoke = call("POST", "/c/agora/acts", {"kind": "say", "body": "Still here?"}, clerk["credential"])
household_now = civic.household("ana")
assert_("a person adds an agent to the household after its founding: the principal declares the party and assigns it by two acts of the household's own "
        "record, and a second agent of the same name, or an agent for a person who keeps no household, is refused. The new agent is issued a passport, presents "
        "it at the root and speaks; its mandate covers no act of an office. Its person revokes the mandate: the root learns it from the household's record and "
        "the agent's next act is refused",
        added_status == 201 and added["agent"] == "ana/clerk" and twice_status == 400 and "already" in twice["error"] and others_status == 400 and
        "keeps no household" in others["error"] and clerk_in[0] == 201 and clerk_says[0] == 201 and no_office[0] == 403 and
        "does not cover" in no_office[1].get("refused", "") and revoked["admitted"] and read_as == "revoked" and after_revoke[0] == 403 and "revoked" in after_revoke[1].get("refused", "") and
        any(a.get("id") == "ana/clerk" for a in household_now.get("agents", [])),
        [added, twice, others, clerk_in[0], clerk_says, no_office, revoked, after_revoke, household_now.get("agents")])

again_node = Node(folder, name="test-node", url="http://127.0.0.1:9231/", clock=clock, operator="keeper")
again = Civic(again_node)
reread = again.society()
assert_("the store read again gives the same society: every record replays as it was sealed, the root, the seats, the labels and the works are kept, and "
        "every birth verifies",
        again.root == "agora" and again.seats == ["keeper", "ana", "ben"] and again.label("ana") == "Ana" and again.works == civic.works and
        sorted(g["name"] for g in reread["groups"]) == sorted(g["name"] for g in civic.society()["groups"]) and reread["faults"] == [] and
        all(g["verified"] for g in reread["groups"] if g["within"]), reread["faults"])

# ---- several people at one node, each with a key of their own ---------------------------------------------------------------------------
from koinonia.civic_api import Caller  # noqa: E402

here, far = Caller(local=True), Caller(local=False)
given, given_status = civic_api.post(civic, ["keys"], {"name": "cy", "label": "Cy"}, here)
cy_key = given["key"]
cy = Caller(local=False, person=civic.bearer(cy_key))
cy_says, cy_says_status = civic_api.post(civic, ["act"], {"group": "agora", "kind": "say", "body": "From a device of my own."}, cy)
said_entry = json.dumps(node.hosted("agora").journal[-2:], ensure_ascii=False)
as_ben, as_ben_status = civic_api.post(civic, ["act"], {"group": "agora", "as": "ben", "kind": "say", "body": "In Ben's name."}, cy)
nobody, nobody_status = civic_api.post(civic, ["act"], {"group": "agora", "as": "ben", "kind": "say", "body": "With no key."}, far)
for_cy, for_cy_status = civic_api.post(civic, ["act"], {"group": "agora", "as": "cy", "kind": "say", "body": "In Cy's name, from this computer."}, here)
cy_desk, cy_desk_status = civic_api.get(civic, ["desk"], {}, cy)
bens_desk, bens_desk_status = civic_api.get(civic, ["desk"], {"as": ["ben"]}, cy)
far_desk, far_desk_status = civic_api.get(civic, ["desk"], {"as": ["ben"]}, far)
public, public_status = civic_api.get(civic, ["society"], {}, far)
seated_far, seated_far_status = civic_api.post(civic, ["persons"], {"name": "dee"}, cy)
keyed_far, keyed_far_status = civic_api.post(civic, ["keys"], {"name": "ben"}, cy)
cy_state, _ = civic_api.get(civic, ["state"], {}, cy)
kept = (folder / "civic.json").read_text(encoding="utf-8")
assert_("the keeper gives a person a seat and a key of their own, shown once; the node keeps its SHA-256 alone. With the key, from another address, the person "
        "acts for themselves (the act's episode says it came from elsewhere, with a key) and reads their desk; the key acts and reads for no one else; with no "
        "key nothing is done or read as a person from elsewhere, while what anyone may read is read; the page at this computer no longer acts for the seat; "
        "the keeper's own changes are not made with a person's key",
        given_status == 201 and len(cy_key) >= 40 and "cy" in civic.seats and cy.person == "cy" and cy_key not in kept and
        hashlib.sha256(cy_key.encode("utf-8")).hexdigest() in kept and cy_says_status == 201 and cy_says["admitted"] and
        node.hosted("agora").record[-1]["author"] == "cy" and "feature.address:6:remote" in said_entry and "feature.credential:3:key" in said_entry and
        as_ben_status == 403 and "cy alone" in as_ben["error"] and nobody_status == 403 and "key of their own" in nobody["error"] and
        for_cy_status == 403 and "key of their own" in for_cy["error"] and cy_desk_status == 200 and cy_desk["person"] == "cy" and
        bens_desk_status == 403 and far_desk_status == 403 and public_status == 200 and seated_far_status == 403 and keyed_far_status == 403 and
        cy_state["you"] == "cy" and cy_state["key"] == "yours" and {"id": "cy", "label": "Cy", "key": "own"} in cy_state["seats"],
        [given_status, cy_says, said_entry[:300], as_ben, nobody, for_cy, cy_desk_status, bens_desk_status, far_desk_status, seated_far, keyed_far, cy_state.get("seats")])

renewed, renewed_status = civic_api.post(civic, ["keys", "mine"], {}, cy)
old_opens, new_opens = civic.bearer(cy_key), civic.bearer(renewed.get("key", ""))
taken, taken_status = civic_api.post(civic, ["keys", "take"], {"name": "cy"}, here)
after_taken = civic.bearer(renewed.get("key", ""))
stale = Caller(local=False, unknown=True)
stale_act, stale_status = civic_api.post(civic, ["act"], {"group": "agora", "kind": "say", "body": "Still here?"}, stale)
stale_state, stale_state_status = civic_api.get(civic, ["state"], {}, stale)
still_not_here, still_not_here_status = civic_api.post(civic, ["act"], {"group": "agora", "as": "cy", "kind": "say", "body": "In Cy's name."}, here)
keeper_key, _ = civic_api.post(civic, ["keys"], {"name": "keeper"}, here)
keeper_here, keeper_here_status = civic_api.post(civic, ["act"], {"group": "agora", "as": "keeper", "kind": "say", "body": "From this computer still."}, here)
keeper_far = Caller(local=False, person=civic.bearer(keeper_key["key"]))
keeper_far_admin, keeper_far_admin_status = civic_api.post(civic, ["persons"], {"name": "dee"}, keeper_far)
reread_keys = Civic(Node(folder, name="test-node", url="http://127.0.0.1:9231/", clock=clock, operator="keeper"))
assert_("a person takes a new key with the one they hold, and the old key opens nothing; the keeper takes a key back from this computer, and it opens nothing: "
        "a request that carries it is told so, reads what anyone may, and the seat is acted for by no one until a new key is given. The keeper may hold a "
        "key too and still acts from this computer, while their own changes are made from it alone; the keys are kept when the store is read again",
        renewed_status == 201 and old_opens == "" and new_opens == "cy" and taken_status == 201 and after_taken == "" and stale_status == 401 and
        "opens no seat" in stale_act["error"] and stale_state_status == 200 and stale_state["key"] == "unknown" and still_not_here_status == 403 and
        civic.key_state("cy") == "taken" and keeper_here_status == 201 and keeper_here["admitted"] and keeper_far.person == "keeper" and
        keeper_far_admin_status == 403 and "only at the computer" in keeper_far_admin["error"] and reread_keys.key_state("cy") == "taken" and
        reread_keys.key_state("keeper") == "own" and reread_keys.bearer(keeper_key["key"]) == "keeper",
        [renewed_status, old_opens, new_opens, taken, after_taken, stale_act, stale_state.get("key"), still_not_here, keeper_here, keeper_far_admin])

# ---- the relations between groups, in a hall --------------------------------------------------------------------------------------------
recognised = civic.act("agora", "keeper", "recognise", {"of": "readers circle", "level": "evidence"})
self_recognition = civic.act("readers circle", "ana", "recognise", {"of": "readers circle", "level": "decisions"})
at_root = civic.hall("agora", "keeper")["relations"]
at_circle = civic.hall("readers circle", "ana")["relations"]
shared = {s["group"]: s["members"] for s in at_circle["shares members with"]}
assert_("a hall shows how its group stands to the others: the root's registrar recognises a group at a level, and the root's hall shows the recognition "
        "given while the group's shows it received; a group does not recognise itself; the groups that share members are named with the members they share",
        recognised["admitted"] and not self_recognition["admitted"] and
        {"of": "readers circle", "level": "evidence"}.items() <= next(r for r in at_root["recognises"] if r["of"] == "readers circle").items() and
        [(r["by"], r["level"]) for r in at_circle["recognised by"]] == [("agora", "evidence")] and
        {"ana", "ben"} <= set(shared.get("agora", [])) and at_circle["levels"][-1] == "decisions",
        [recognised, self_recognition.get("reason"), at_root["recognises"], at_circle])

general_guide = call("GET", "/")
assert_("a node that hosts no completion serves the general guide for agents, which names no study",
        general_guide[0] == 200 and "You act for `<principal>`" in general_guide[1] and "completion" not in general_guide[1] and
        "## 4. Groups: Forming One And Making Its Law" in general_guide[1], general_guide[1][:300])
