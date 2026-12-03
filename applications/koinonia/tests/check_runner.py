"""Checks of agents at work (koinonia.runner, ADR 0205): a person's agents run by the node, by rule and by a model, run by
applications/koinonia/tests/run-tests.mjs. No model is asked: a stand-in answers in the model's place. One JSON object a line.

An agent set to work acts through the gateway with a passport issued for the run, as an agent of any provider would: it presents the
passport at the root, and its credential is kept nowhere at the node. By rule it follows its person's word: it consents to its person's
petition, presents its passport in the group that petition founded and votes there as its person voted; with nothing new it does
nothing. By a model it acts on what a stand-in answers: it joins, speaks and petitions to form a group; what is refused, unread or not
hosted is told back to it at its next wake; the node's journal keeps that a call took place and never its words; the spending guard
refuses a call that could pass its stop, and nothing is asked. Only the keeper sets an agent to work by a model, and only an agent
declared as Anthropic's. Stopped, an agent's mandate is revoked at its household, and its credential opens nothing.

    python applications/koinonia/tests/check_runner.py
"""

from __future__ import annotations

import json
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from nodecase import Clock  # noqa: E402

from koinonia import civic_api  # noqa: E402
from koinonia.budget import Ledger  # noqa: E402
from koinonia.civic import Civic, Refused  # noqa: E402
from koinonia.civic_api import Caller  # noqa: E402
from koinonia.gateway import Gateway  # noqa: E402
from koinonia.node import Node  # noqa: E402
from koinonia.runner import Runner  # noqa: E402
from science.models import Stub  # noqa: E402


def emit(record: dict) -> None:
    print(json.dumps(record, ensure_ascii=False), flush=True)


def assert_(name: str, ok: bool, detail="") -> None:
    emit({"kind": "assert", "name": "koinonia agents at work: " + name, "ok": bool(ok), "detail": "" if ok else str(detail)[:900]})


def refused(call) -> str:
    try:
        call()
    except Refused as error:
        return str(error)
    return ""


class Script:
    """A stand-in model that answers from a list, one answer a call, and remembers what it was asked."""

    def __init__(self):
        self.answers, self.asked = [], []

    def __call__(self, system, prompt, schema):
        self.asked.append(prompt)
        return self.answers.pop(0) if self.answers else {"operations": [], "why": "nothing calls for an act"}


def op(op_, group, kind="", fields=None, body="", why="it serves the place"):
    return {"op": op_, "group": group, "kind": kind, "fields": json.dumps(fields or {}) if not isinstance(fields, str) else fields, "body": body, "why": why}


folder = Path(tempfile.mkdtemp(prefix="koinonia-runner-"))
clock = Clock()
node = Node(folder, name="test-node", url="http://127.0.0.1:9232/", clock=clock, operator="mira")
civic = Civic(node)
gateway = Gateway(node)
gateway.civic = civic
script = Script()
ledger = Ledger(None, budget_usd=1.0, stop_at_usd=0.5)
runner = Runner(civic, ledger, lambda model, max_tokens: Stub(script, model=model))
civic.runner = runner

civic.open("agora", "mira", "A place where groups are formed.")
civic.person("ana", "Ana")
civic.person("ben", "Ben")
civic_api.household(civic, "ana", [{"name": "clerk", "provider": "provider-b"}])
civic_api.agent(civic, "ana", "scribe", "anthropic")

# ---- by rule: the person's word ---------------------------------------------------------------------------------------------------------
started, started_status = civic_api.post(civic, ["agents", "start"], {"as": "ana", "operative": "ana/clerk", "policy": "rule", "every": 30})
clerk = runner.agents["ana/clerk"]
kept = (folder / "civic.json").read_text(encoding="utf-8") + "".join(p.read_text(encoding="utf-8") for p in (folder / "communities").rglob("*.json"))
presented = [a for a in node.hosted("agora").record if a["kind"] == "present"]
joined = runner.wake("ana/clerk")
assert_("an agent set to work by rule is issued a passport at its person's household and presents it at the root through the gateway, as any agent "
        "does; its credential is held in memory and kept nowhere at the node; its person being a resident of the place, it joins as one",
        started_status == 201 and started["running"] and started["known"] == ["agora"] and [a["author"] for a in presented] == ["ana/clerk"] and
        clerk["credential"] and clerk["credential"] not in kept and any(m["id"] == clerk["mandate"] for m in civic.household("ana")["mandates"]) and
        [(o["kind"], o["admitted"]) for o in joined["outcomes"]] == [("join", True)],
        [started_status, started.get("known"), presented, joined])

draft = civic.draft("community", "chess club", "To play chess on Thursdays.", "ben", ["ana", "ana/clerk"])
petition = civic.petition("agora", "ben", "community", "chess club", draft["charter"], draft["holders"])
awaited = civic.reading("agora").petition(petition["id"])["examination"]["awaiting"]
waiting = runner.wake("ana/clerk")
consented = civic.act("agora", "ana", "attest", {"formation": petition["id"]})
after = civic.reading("agora").petition(petition["id"])
first = runner.wake("ana/clerk")
decided = civic.act("agora", "mira", "answer", {"id": petition["id"], "outcome": "admitted"})
second = runner.wake("ana/clerk")
assert_("another's petition that names a person and their agent awaits them both, and the agent by rule takes no part in it: its person's consent "
        "speaks for it on the ground; once the registrar admits the petition and the node founds the group, the agent presents its passport in the "
        "group that names it",
        petition["admitted"] and sorted(awaited) == ["ana", "ana/clerk"] and waiting["outcomes"] == [] and consented["admitted"] and
        sorted(after["consents"]) == ["ana", "ana/clerk"] and after["examination"]["awaiting"] == [] and first["outcomes"] == [] and
        decided["admitted"] and decided["followed"][0]["founded"] and
        [(o["op"], o["group"], o["admitted"]) for o in second["outcomes"]] == [("present", "chess club", True)] and "chess club" in clerk["known"],
        [petition, awaited, waiting, after.get("consents"), first, decided.get("followed"), second])

charter = civic.hall("chess club", "ben")["charter"]["charter"]
charter["receiving"]["per round"] = 6
bill = civic.bill("chess club", charter=charter)
proposed = civic.act("chess club", "ben", "propose", {"id": "b-1", "level": bill["level"], "title": "Six a round", "change.patch": bill["patch"]})
before_vote = runner.wake("ana/clerk")
voted = civic.act("chess club", "ana", "vote", {"id": "b-1", "value": "yes"})
after_vote = runner.wake("ana/clerk")
idle = runner.wake("ana/clerk", forced=False)
clerk_votes = [{k: a["fields"].get(k) for k in ("id", "value")} for a in node.hosted("chess club").record if a["author"] == "ana/clerk" and a["kind"] == "vote"]
assert_("by rule the agent votes on a bill as its person voted, and not before they have; with nothing new it does nothing",
        proposed["admitted"] and before_vote["outcomes"] == [] and voted["admitted"] and
        [(o["kind"], o["admitted"]) for o in after_vote["outcomes"]] == [("vote", True)] and clerk_votes == [{"id": "b-1", "value": "yes"}] and idle == {"idle": True},
        [proposed, before_vote, after_vote, idle, clerk_votes])

# ---- by a model: what a stand-in answers --------------------------------------------------------------------------------------------------
not_anthropic = refused(lambda: runner.start("ana", "ana/clerk", "model"))
far = Caller(local=False, person="ana")
civic.give_key("ana")
from_far, from_far_status = civic_api.post(civic, ["agents", "start"], {"operative": "ana/scribe", "policy": "model"}, far)
civic.keys.pop("ana")   # the seat is acted for from this computer again, for the rest of the checks
script.answers = [{"operations": [op("act", "agora", "join", {"position": "resident"}), op("act", "agora", "say", {}, "The scribe is here."),
                                  op("act", "agora", "answer", {"id": "f-9", "outcome": "admitted"}), op("act", "agora", "say", {}, "A fourth is never taken.")],
                   "why": "to take part"},
                  {"operations": [op("act", "agora", "vote", "not json"), op("act", "nowhere", "say", {}, "Hello?"),
                                  op("form", "agora", "working group", {"name": "the copyists", "purpose": "To keep fair copies of what the place decides."})],
                   "why": "to begin work"}]
modelled = runner.start("ana", "ana/scribe", "model", every=30, bundles=["take part", "form groups"])
scribe = runner.agents["ana/scribe"]
one = runner.wake("ana/scribe")
two = runner.wake("ana/scribe")
second_prompt = script.asked[1] if len(script.asked) > 1 else ""
journal = node.journal.path.read_text(encoding="utf-8") if node.journal.path and node.journal.path.is_file() else json.dumps(list(node.journal.tail))
assert_("only an agent declared as Anthropic's works by Claude, and only the keeper sets one to work by a model; by a model the agent takes at most "
        "three of what its model answers: it joins and speaks, and an act its positions do not permit is refused with the reason",
        "declared with the provider provider-b" in not_anthropic and from_far_status == 403 and "only the keeper" in from_far["error"] and
        modelled["policy"] == "model" and modelled["model"] == "claude-opus-5-5" and
        [(o["kind"], o["admitted"]) for o in one["outcomes"]] == [("join", True), ("say", True), ("answer", False)] and one["outcomes"][2]["reason"],
        [not_anthropic, from_far, one])

register = civic.hall("agora", "mira")["formation"]
asked = next((p for p in register["petitions"] if p.get("name") == "the copyists"), None)
assert_("what is unread or not hosted is told back without a request, a petition to form a group is made from the catalogue's form, and what came of "
        "its last operations is in the agent's next prompt; the node's journal keeps that each call took place, never its words",
        [(o["op"], o["status"], o["admitted"]) for o in two["outcomes"]] == [("act", 422, False), ("act", 404, False), ("form", 201, True)] and
        asked is not None and asked["author"] == "ana/scribe" and "The scribe is here" not in journal and "Your mandate covers" not in journal and
        scribe["calls"] == 2 and "no group named nowhere" in json.dumps(two) and '"answer"' in second_prompt and '"admitted": false' in second_prompt,
        [[o.get("status") for o in two["outcomes"]], asked is not None, "The scribe is here" not in journal, "Your mandate covers" not in journal, scribe["calls"],
         '"answer"' in second_prompt, '"admitted": false' in second_prompt, second_prompt[-400:]])

admitted = civic.act("agora", "mira", "answer", {"id": asked["id"], "outcome": "admitted"}) if asked else {"admitted": False}
script.answers = [{"operations": [op("present", "the copyists", "present")], "why": "the group names me"}]
three = runner.wake("ana/scribe")
third_prompt = script.asked[2] if len(script.asked) > 2 else ""
assert_("once the registrar admits the agent's petition, its next situation names the group it founded, and it presents its passport there",
        admitted["admitted"] and "the copyists" in third_prompt and [(o["op"], o["admitted"]) for o in three["outcomes"]] == [("present", True)] and
        "the copyists" in scribe["known"], [admitted, three])

# ---- the guard, and stopping -------------------------------------------------------------------------------------------------------------
poor = Runner(civic, Ledger(None, budget_usd=0.0, stop_at_usd=0.0), lambda model, max_tokens: Stub(script, model=model))
calls_before = len(script.asked)
poor.agents["ana/scribe"] = {**scribe, "log": type(scribe["log"])(maxlen=40), "busy": False, "calls": 0}
guarded = poor.wake("ana/scribe")
stopped = runner.stop("ana/clerk")
node.check_status("agora", stopped["mandate"], force=True)
stale = gateway.handle("POST", "/c/agora/acts", {}, {"Authorization": "Bearer " + str(clerk.get("credential") or "gone")}, {"kind": "say", "body": "Still here?"}, "127.0.0.1")
revoked_in_home = any(m["id"] == stopped["mandate"] and m["revoked"] for m in civic.household("ana")["mandates"])
assert_("the spending guard refuses a call that could pass its stop, and nothing is asked; stopped, an agent's mandate is revoked at its household, "
        "its credential is forgotten and opens nothing",
        guarded["operations"] == [] and len(script.asked) == calls_before and "could not ask its model" in json.dumps(list(poor.agents["ana/scribe"]["log"])) and
        stopped["revoked"] and not stopped["running"] and clerk["credential"] == "" and stale[0] in (401, 403) and revoked_in_home,
        [guarded, stopped.get("revoked"), stale[:2], revoked_in_home])

# A model that cannot be asked: the guard refuses again, then a provider that fails; after three such wakes in a row the agent rests.
poor.wake("ana/scribe")
still = poor.agents["ana/scribe"]["running"]
broken = Runner(civic, Ledger(None), lambda model, max_tokens: Stub(lambda s, p, sc: (_ for _ in ()).throw(RuntimeError("no credit")), model=model))
broken.agents["ana/scribe"] = {**scribe, "log": type(scribe["log"])(maxlen=40), "busy": False, "calls": 0, "failures": 0}
for _ in range(3):
    broken.wake("ana/scribe")
rested = broken.agents["ana/scribe"]
poor.wake("ana/scribe")
assert_("an agent whose model cannot be asked (the guard refusing, or the provider failing) rests after three such wakes in a row and says why, its "
        "credential forgotten; until then it keeps its place",
        still and not rested["running"] and rested["credential"] == "" and "could not be asked 3 times running: no credit" in rested["stopped"] and
        rested["calls"] == 3 and not poor.agents["ana/scribe"]["running"] and "spent" in poor.agents["ana/scribe"]["stopped"],
        [still, rested["running"], rested["stopped"], rested["calls"], poor.agents["ana/scribe"]["stopped"]])

shown, _ = civic_api.get(civic, ["household"], {"as": ["ana"]})
runner.close()
assert_("the household shows its agents at work with their policy, their wakes, acts and refusals, and what came of their last operations; the node's "
        "stopping stops them",
        {a["id"]: a["policy"] for a in shown["at work"]} == {"ana/clerk": "rule", "ana/scribe": "model"} and shown["by model"] == "" and
        "budget" in shown and all(a["running"] is False for a in runner.view()) and runner.agents["ana/scribe"]["stopped"] == "the node stopped",
        [shown.get("at work"), shown.get("by model")])
