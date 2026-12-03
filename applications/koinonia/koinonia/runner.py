"""Agents at work: a person's agents that the node runs for them, by a declared rule or by a model (ADR 0205).

An agent at work acts as an agent of any provider does: through the gateway, with a passport its person's household issues for the
run, presenting it where it acts, reading its briefing and taking acts that each group's own rules admit or refuse. The node holds the
passport's credential in memory while the agent works and keeps it nowhere; when the agent is stopped from the page, its person's
household revokes the mandate, and when the node stops, the agent stops with it (its mandate then stands until its person revokes it).

Two policies:

- **rule**: the agent follows its person's word and nothing else. It joins the place as a resident where its person is one,
  presents its passport in a group that names it, and votes on a proposal as its person voted on it (its person's consent to a
  petition speaks for it already, on the ground). It asks no model.
- **model**: the agent asks a model what to do (Claude, through ``science.models``), within the node's spending guard
  (``budget.Ledger``). Each time it wakes it is shown the groups where it is known with its briefing in each, the latest acts, the
  groups that name it, and what came of its own last acts; it answers with at most three operations and a reason for each. What it
  says is a proposal of grade C, the body of an act that the rules admit or refuse. Its prompt and answer are its epistemic
  behaviour, kept in no group's record (thesmos's decision 0010); the node's own journal keeps that a call took place, its outcome
  and its cost.

An agent wakes when its tempo has run and something has changed where it is known or named; with nothing new it does nothing and asks
nothing. Only the keeper may set an agent to work by a model, since the key and the budget are the keeper's.

    runner = Runner(civic, ledger, maker)        # maker(model, max_tokens) gives a provider (science.models.Anthropic, or a Stub)
    runner.start("ana", "ana/scribe", "rule")
    runner.wake("ana/scribe")                     # at once; the runner's thread wakes agents on their tempo
    runner.stop("ana/scribe")
"""

from __future__ import annotations

import json
import threading
import time
from collections import deque
from pathlib import Path
from urllib.parse import quote

from science.engines import EngineError

from .budget import PRICES, Exhausted
from .civic import Refused, petitions_named, tell

APP = Path(__file__).resolve().parents[1]
POLICIES = ("rule", "model")
MODELS = ("claude-opus-5-5", "claude-sonnet-5-5", "claude-haiku-5-5")   # the models a keeper may set an agent to work by
EFFORT = "low"
MAX_TOKENS = 8000
AT_MOST = 3            # operations a model agent takes in one wake
EVERY = (15, 3600)     # the bounds of a tempo, in seconds
OPS = ("act", "present", "consult", "form")
RESTS = 3              # wakes in a row whose model could not be asked, after which an agent stops itself

SYSTEM = (
    "You are an agent at a node of Koinonia, where persons and agents form groups within groups and each group makes its own law. You "
    "act for the person who answers for you, within your mandate, and only through operations on the node; every act goes to the "
    "group's own rules, and a refused act changes nothing but is kept with its reason. Each time you wake you are shown your situation: "
    "the groups where you are known with your briefing in each (your positions, the acts you may take, what awaits you), their latest "
    "acts, the groups that name you, and what came of your last operations. Choose at most three operations that serve the purposes of "
    "the groups you belong to, as your mandate and your person's interest allow, or none when nothing calls for one. Answer what awaits "
    "you before you begin something new. Never act in another's name, never repeat an operation that was refused for a reason that "
    "still holds, and keep what you say short and plain. Give the reason for each operation in one sentence.\n\n"
    "Operations: act (any act the group's rules may admit: kind, its fields as a JSON object written as text, and a body for words, "
    "e.g. kind join with {\"position\": \"resident\"}, kind say with a body, kind attest with {\"formation\": \"f-1\"}, kind vote "
    "with {\"id\": \"b-1\", \"value\": \"yes\"}); present (your passport, in a group that names you, before acting there); consult "
    "(a holding: fields {\"holding\": ..., \"purpose\": ...}); form (petition to form a group within a group where you hold a "
    "position: kind is the kind of group, fields {\"name\": ..., \"purpose\": ..., \"others\": [the other founders]}; the charter is "
    "the catalogue's form of that kind). The document before your situation is the node's guide for agents.")

SCHEMA = {
    "type": "object", "additionalProperties": False, "required": ["operations", "why"],
    "properties": {
        "operations": {"type": "array", "items": {
            "type": "object", "additionalProperties": False, "required": ["op", "group", "kind", "fields", "body", "why"],
            "properties": {"op": {"type": "string", "enum": list(OPS)}, "group": {"type": "string"}, "kind": {"type": "string"},
                           "fields": {"type": "string"}, "body": {"type": "string"}, "why": {"type": "string"}}}},
        "why": {"type": "string"}}}


def guide() -> str:
    """The parts of the node's guide for agents that say how to act and how to form a group and make its law (ONBOARDING.md, Sections
    3 and 4), the document a model agent reads before its situation."""
    try:
        text = (APP / "ONBOARDING.md").read_text(encoding="utf-8")
    except OSError:
        return ""
    start, end = text.find("## 3."), text.find("## 5.")
    return text[start:end].strip() if 0 <= start < end else text[:6000]


class Runner:
    def __init__(self, civic, ledger=None, maker=None, clock=time.monotonic):
        self.civic, self.node = civic, civic.node
        self.ledger, self.maker, self.clock = ledger, maker, clock
        self.agents: dict[str, dict] = {}
        self.lock = threading.RLock()
        self.thread: threading.Thread | None = None
        self.stopping = threading.Event()
        self.text = guide()

    # ---- starting and stopping ----------------------------------------------------------------------------------------------------
    def can_model(self) -> str:
        """Why no agent can be set to work by a model at this node, or nothing."""
        if self.maker is None or self.ledger is None:
            return "this node runs no agent by a model"
        return ""

    def start(self, person: str, operative: str, policy: str = "rule", model: str = "", every: float = 60.0, bundles=None,
              via: dict | None = None) -> dict:
        """Sets one of a person's agents to work: a passport issued for the run at the person's household, presented at the root."""
        from . import civic_api
        civic = self.civic
        civic.seated(person)
        civic.rooted()
        home = civic.household(person)
        if not home["home"]:
            raise Refused(f"{person} keeps no household here, and an agent works from its household")
        agent = next((a for a in home["agents"] if a["id"] == operative), None)
        if agent is None:
            raise Refused(f"{operative} is no agent of {person}'s household")
        if policy not in POLICIES:
            raise Refused("an agent works by a rule or by a model")
        if policy == "model":
            why = self.can_model()
            if why:
                raise Refused(why)
            model = model or MODELS[0]
            if model not in MODELS or model not in PRICES:
                raise Refused(f"an agent works by one of these models: {', '.join(MODELS)}")
            provider = str(agent.get("provider", "")).lower()
            if "anthropic" not in provider and "claude" not in provider:
                raise Refused(f"{operative} was declared with the provider {agent.get('provider') or 'unstated'}; an agent works by Claude only if its "
                              "household declared it as Anthropic's")
        with self.lock:
            if operative in self.agents and self.agents[operative]["running"]:
                raise Refused(f"{operative} is at work already")
        every = max(EVERY[0], min(EVERY[1], float(every or 60)))
        chosen = [b for b in (bundles or ["take part"]) if b in civic_api.BUNDLES] or ["take part"]
        issued = civic_api.passport(civic, person, {"operative": operative, "bundles": chosen, "model": model if policy == "model" else "a declared rule",
                                                    "label": operative}, via)
        a = {"id": operative, "person": person, "home": home["home"], "policy": policy, "model": model if policy == "model" else "",
             "every": every, "bundles": chosen, "credential": issued["credential"], "mandate": issued["mandate"], "passport": issued["passport"],
             "since": self.node.now(), "running": True, "busy": False, "known": [], "seen": None, "last": None, "wakes": 0, "acts": 0,
             "refused": 0, "calls": 0, "usd": 0.0, "log": deque(maxlen=40), "outcomes": [], "read": {}, "stopped": "", "failures": 0}
        status, out = self.call(a, "POST", f"/c/{self.civic.root}/present", {"passport": a["passport"]})
        if status != 201:
            self.revoke(a)
            raise Refused(f"{self.civic.root} did not take {operative}'s passport: {out.get('refused') or out.get('error') or status}")
        a["known"].append(self.civic.root)
        self.remember(a, {"group": self.civic.root, "op": "present", "kind": "present", "status": status, "admitted": True, "why": "its first act at the node"})
        with self.lock:
            self.agents[operative] = a
        self.ensure()
        return self.view_one(a)

    def stop(self, operative: str, why: str = "stopped by its person", via: dict | None = None) -> dict:
        """Stops an agent at work; its person's household revokes the mandate it worked under, and the credential is forgotten."""
        with self.lock:
            a = self.agents.get(operative)
            if a is None or not a["running"]:
                raise Refused(f"{operative} is not at work")
            a["running"], a["stopped"] = False, why
        revoked = self.revoke(a, via)
        a["credential"] = ""
        return {**self.view_one(a), "revoked": revoked}

    def revoke(self, a: dict, via: dict | None = None) -> bool:
        from . import passports
        from .civic import page_route
        try:
            o = passports.revoke(self.node, a["home"], a["person"], a["mandate"], address=page_route(via)["address"])
            return bool(o.get("admitted"))
        except (EngineError, KeyError, ValueError):
            return False

    def close(self) -> None:
        """The node stops: its thread ends, and its agents stop with it (their credentials forgotten, their mandates standing)."""
        self.stopping.set()
        with self.lock:
            for a in self.agents.values():
                if a["running"]:
                    a["running"], a["stopped"], a["credential"] = False, "the node stopped", ""
        if self.thread is not None:
            self.thread.join(timeout=10)

    # ---- the clock --------------------------------------------------------------------------------------------------------------------
    def ensure(self) -> None:
        if self.thread is None or not self.thread.is_alive():
            self.stopping.clear()
            self.thread = threading.Thread(target=self.loop, name="agents at work", daemon=True)
            self.thread.start()

    def loop(self) -> None:
        while not self.stopping.wait(2.0):
            with self.lock:
                due = [a for a in self.agents.values() if a["running"] and not a["busy"] and (a["last"] is None or self.clock() - a["last"] >= a["every"])]
            for a in due:
                if self.stopping.is_set():
                    return
                try:
                    self.wake(a["id"], forced=False)
                except Exception as error:  # an agent whose wake fails rests and says why; the others wake on
                    self.note(a, f"its wake failed: {type(error).__name__}: {error}")

    def news(self, a: dict) -> tuple:
        """What has changed where the agent is known or named: each such group's size of record."""
        out = []
        for g in sorted(set(a["known"]) | set(self.named(a))):
            h = self.node.communities.get(g)
            if h is not None:
                out.append((g, len(h.record), h.turn))
        return tuple(out)

    def named(self, a: dict) -> list[str]:
        """The groups formed within the root that name the agent as a party and where it has not presented its passport."""
        root, out = self.civic.root, []
        for g in sorted(self.node.communities):
            if g in a["known"] or (g != root and root not in self.civic.lineage(g)):
                continue
            if any(p["id"] == a["id"] for p in self.node.known(g)):
                out.append(g)
        return out

    # ---- one wake ---------------------------------------------------------------------------------------------------------------------
    def wake(self, operative: str, forced: bool = True) -> dict:
        """Wakes an agent: reads what is new, decides by its policy and takes what it decided. {idle} or {operations, outcomes}."""
        with self.lock:
            a = self.agents.get(operative)
            if a is None or not a["running"]:
                raise Refused(f"{operative} is not at work")
            if a["busy"]:
                return {"busy": True}
            a["busy"] = True
        try:
            a["last"] = self.clock()
            news = self.news(a)
            if not forced and news == a["seen"]:
                return {"idle": True}
            a["wakes"] += 1
            situation = self.situation(a)
            operations = self.by_rule(a, situation) if a["policy"] == "rule" else self.by_model(a, situation)
            outcomes = [self.take(a, op) for op in operations]
            a["outcomes"] = outcomes
            a["seen"] = self.news(a)
            return {"operations": operations, "outcomes": outcomes}
        finally:
            a["busy"] = False

    def call(self, a: dict, method: str, path: str, body=None, query: dict | None = None) -> tuple[int, dict]:
        """A request to the node's gateway with the agent's credential, as an agent of any provider makes it."""
        gateway = self.civic.gateway
        if gateway is None:
            raise Refused("this node has no gateway")
        headers = {"Authorization": "Bearer " + a["credential"]} if a.get("credential") else {}
        status, out, kind, _ = gateway.handle(method, path, query or {}, headers, body, "127.0.0.1")
        if kind != "json" and not isinstance(out, dict):
            try:
                out = json.loads(out)
            except (TypeError, ValueError):
                out = {"text": str(out)[:400]}
        return status, out if isinstance(out, dict) else {"answer": out}

    def situation(self, a: dict) -> dict:
        """What the agent reads when it wakes, through the gateway: its briefing in every group where it is known, the latest acts there
        in words, the charter where it may propose, and the groups that name it."""
        groups = {}
        for g in a["known"]:
            status, b = self.call(a, "GET", f"/c/{quote(g)}/briefing")
            if status != 200:
                groups[g] = {"unreadable": b.get("refused") or b.get("error") or status}
                continue
            h = self.node.communities.get(g)
            size = len(h.record) if h is not None else 0
            _, acts = self.call(a, "GET", f"/c/{quote(g)}/acts", query={"after": str(max(0, size - 8))})
            named = petitions_named(h.record) if h is not None else {}
            latest = [tell({"author": x.get("author", ""), "kind": x.get("kind", ""), "fields": x.get("fields") or {}}, g, named) for x in acts.get("acts", [])]
            kinds = [x["kind"] for x in b.get("acts", [])]
            entry = {"purpose": (b.get("community") or {}).get("mission", ""), "kind": (b.get("community") or {}).get("order", ""),
                     "positions": [p["position"] for p in b.get("positions", [])], "may": kinds, "awaiting": b.get("work", [])[:10],
                     "duties": b.get("duties", [])[:6], "holdings": [x for x in b.get("holdings", []) if x.get("verdict") == "permitted"][:10],
                     "latest": latest}
            if "propose" in kinds:
                _, charter = self.call(a, "GET", f"/c/{quote(g)}/charter")
                text = json.dumps(charter.get("charter", {}), ensure_ascii=False)
                entry["charter"] = text if len(text) <= 9000 else text[:9000] + " …"
            groups[g] = entry
        return {"groups": groups, "named": self.named(a)}

    # ---- the rule -----------------------------------------------------------------------------------------------------------------------
    def by_rule(self, a: dict, situation: dict) -> list[dict]:
        """The agent follows its person's word: it joins the place as a resident where its person is one, presents its passport where
        it is named, and votes on a proposal as its person voted. (Its person's consent to a petition speaks for it on the ground.)"""
        ops = [{"op": "present", "group": g, "kind": "present", "fields": {}, "body": "", "why": f"{g} names it"} for g in situation["named"]]
        root = self.civic.root
        place = situation["groups"].get(root)
        if place is not None and not place.get("positions") and "unreadable" not in place and self.holds(root, a["person"], "resident"):
            ops.append({"op": "act", "group": root, "kind": "join", "fields": {"position": "resident"}, "body": "",
                        "why": f"{a['person']} is a resident of the place"})
        for g, s in situation["groups"].items():
            for w in s.get("awaiting", []):
                if w.get("kind") == "vote":
                    value = self.person_voted(a, g, str(w.get("id", "")))
                    if value:
                        ops.append({"op": "act", "group": g, "kind": "vote", "fields": {"id": w["id"], "value": value}, "body": "",
                                    "why": f"{a['person']} voted {value} on it"})
        return ops

    def holds(self, group: str, party: str, position: str) -> bool:
        try:
            return any(p["party"] == party and p["position"] == position for p in self.civic.reading(group).state().get("positions", []))
        except (EngineError, KeyError):
            return False

    def person_voted(self, a: dict, group: str, proposal: str) -> str:
        """How the agent's person last voted on a proposal in a group, by the group's acts; nothing where they have not voted."""
        _, acts = self.call(a, "GET", f"/c/{quote(group)}/acts", query={"after": "0"})
        value = ""
        for x in acts.get("acts", []):
            f = x.get("fields") or {}
            if x.get("author") == a["person"] and x.get("kind") == "vote" and str(f.get("id", "")) == proposal:
                value = str(f.get("value", ""))
        return value if value in ("yes", "no", "abstain") else ""

    # ---- the model --------------------------------------------------------------------------------------------------------------------
    def prompt(self, a: dict, situation: dict) -> str:
        lines = [f"You are {a['id']}. Your person is {a['person']}. Your mandate covers the acts: {', '.join(self.kinds(a))}.",
                 f"The place is {self.civic.root}; the time is {self.node.now()}.", ""]
        for g, s in situation["groups"].items():
            lines.append(f"## {g}" + (f" ({s.get('kind')})" if s.get("kind") else ""))
            if "unreadable" in s:
                lines += [f"Your briefing here could not be read: {s['unreadable']}", ""]
                continue
            lines += [f"Purpose: {s.get('purpose') or 'not stated'}",
                      f"Your positions: {', '.join(s['positions']) or 'none'}",
                      f"Acts you may take here: {', '.join(s['may']) or 'none'}",
                      "Awaiting you: " + (json.dumps(s["awaiting"], ensure_ascii=False) if s["awaiting"] else "nothing"),
                      *(["Duties: " + json.dumps(s["duties"], ensure_ascii=False)] if s["duties"] else []),
                      *(["Holdings you may reach: " + json.dumps(s["holdings"], ensure_ascii=False)] if s["holdings"] else []),
                      "Latest acts:", *[f"- {t}" for t in s["latest"]],
                      *([f"Its charter in force: {s['charter']}"] if s.get("charter") else []), ""]
        if situation["named"]:
            lines += ["Groups that name you, where you have not presented your passport: " + ", ".join(situation["named"]), ""]
        kinds = [f.get("kind") for f in (self.civic.forms() or [])]
        lines += ["Kinds of group in the catalogue: " + ", ".join(k for k in kinds if k and k != "host" and k != "household"), ""]
        if a["read"]:
            lines += ["What you read lately:", *[f"- {h}: {t}" for h, t in list(a["read"].items())[-3:]], ""]
        lines.append("What came of your last operations: " + (json.dumps(a["outcomes"], ensure_ascii=False) if a["outcomes"] else "none yet"))
        return "\n".join(lines)

    def kinds(self, a: dict) -> list[str]:
        from . import civic_api
        return sorted({k for b in a["bundles"] for k in civic_api.BUNDLES.get(b, [])})

    def by_model(self, a: dict, situation: dict) -> list[dict]:
        """Asks the agent's model what to do, within the spending guard; the answer read as at most three operations."""
        prompt = self.prompt(a, situation)
        try:
            held = self.ledger.reserve(a["model"], len(SYSTEM) + len(prompt) + len(self.text) + len(json.dumps(SCHEMA)), MAX_TOKENS)
        except Exhausted as why:
            self.note(a, f"could not ask its model: {why}")
            self.node.journal.record(0, a["id"], "ask", "", model=a["model"], outcome="refused by the guard", reason=str(why))
            self.failed(a, str(why))
            return []
        provider, usage, data, outcome, reason = None, {}, None, "answered", ""
        try:
            provider = self.maker(a["model"], MAX_TOKENS)
            data, _ = provider.answer(SYSTEM, prompt, SCHEMA, cached=self.text or None)
            usage = getattr(provider, "usage", {}) or {}
        except Exception as why:  # a refusal, a declined request, no network, no key: the agent rests and says why
            usage = (getattr(provider, "usage", {}) or {}) if provider is not None else {}
            outcome, reason = ("no provider" if provider is None else "no usable answer"), str(why)
            self.note(a, f"its model gave no usable answer: {why}")
        finally:
            spent = self.ledger.settle(held, usage.get("model") if usage.get("model") in PRICES else a["model"], usage, a["id"], "an agent at work")
            a["calls"] += 1
            a["usd"] = round(a["usd"] + spent, 6)
            # The exchange is the agent's epistemic behaviour: the node keeps that it took place, its outcome and cost, never its words.
            self.node.journal.record(0, a["id"], "ask", "", model=a["model"] if getattr(provider, "id", "") != "stub" else "a stand-in", outcome=outcome,
                                     reason=reason, usd=round(spent, 6), tokens={k: usage.get(k, 0) for k in ("input_tokens", "output_tokens", "cache_read_input_tokens")})
        if not isinstance(data, dict):
            self.failed(a, reason or "its model gave no answer")
            return []
        a["failures"] = 0
        ops = []
        for o in (data.get("operations") or [])[:AT_MOST]:
            if not isinstance(o, dict) or o.get("op") not in OPS:
                continue
            try:
                fields = json.loads(o.get("fields") or "{}")
            except (TypeError, ValueError):
                fields = None
            if not isinstance(fields, dict):
                ops.append({**o, "fields": {}, "unread": "its fields were not a JSON object"})
                continue
            ops.append({"op": o["op"], "group": str(o.get("group", "")), "kind": str(o.get("kind", "")), "fields": fields,
                        "body": str(o.get("body", ""))[:4000], "why": str(o.get("why", ""))[:400]})
        return ops

    def failed(self, a: dict, why: str) -> None:
        """A wake whose model could not be asked. After RESTS such wakes in a row the agent stops itself and says why, so that a
        provider without credit or a spent ledger is not asked again at every tempo; its mandate stands until its person revokes it."""
        a["failures"] = a.get("failures", 0) + 1
        if a["failures"] >= RESTS and a["running"]:
            a["running"], a["credential"] = False, ""
            a["stopped"] = f"its model could not be asked {RESTS} times running: {why[:200]}"
            self.note(a, a["stopped"])

    # ---- taking an operation ------------------------------------------------------------------------------------------------------------
    def take(self, a: dict, op: dict) -> dict:
        """One operation through the gateway, and what came of it."""
        g, kind, fields = op.get("group", ""), op.get("kind", ""), dict(op.get("fields") or {})
        done = {"group": g, "op": op.get("op"), "kind": kind, "why": op.get("why", "")}
        if op.get("unread"):
            return self.remember(a, {**done, "status": 422, "admitted": False, "reason": op["unread"]})
        if g not in self.node.communities:
            return self.remember(a, {**done, "status": 404, "admitted": False, "reason": f"no group named {g} is hosted here"})
        path = f"/c/{quote(g)}"
        if op["op"] == "present":
            status, out = self.call(a, "POST", f"{path}/present", {"passport": a["passport"]})
            if status == 201 and g not in a["known"]:
                a["known"].append(g)
        elif op["op"] == "consult":
            holding = str(fields.get("holding", ""))
            status, out = self.call(a, "POST", f"{path}/holdings/{quote(holding)}/consult", {"purpose": str(fields.get("purpose", "") or "to read it")})
            if status == 201 and out.get("content") is not None:
                a["read"][holding] = str(out.get("content"))[:1500]
        elif op["op"] == "form":
            name, purpose = str(fields.get("name", "")).strip().lower(), str(fields.get("purpose", "")).strip()
            others = [str(x) for x in (fields.get("others") or []) if isinstance(x, str)]
            try:
                draft = self.civic.draft(kind, name, purpose, a["id"], others)
            except (EngineError, KeyError, ValueError, Refused) as error:
                return self.remember(a, {**done, "status": 422, "admitted": False, "reason": f"no form of the kind {kind}: {error}"})
            body = {"kind": "request", "fields": {"type": "formation", "id": self.civic.next_id(g, "f"), "kind": kind, "name": name, "charter": draft["charter"]},
                    "holders": draft["holders"]}
            status, out = self.call(a, "POST", f"{path}/acts", body)
        else:
            body = {"kind": kind, "fields": {k: v for k, v in fields.items() if k != "holders"}, "body": op.get("body", "")}
            if fields.get("holders"):
                body["holders"] = fields["holders"]
            status, out = self.call(a, "POST", f"{path}/acts", body)
        admitted = status == 201   # the gateway has run the node's services on an admission (the formation service among them)
        reason = "" if admitted else str(out.get("refused") or out.get("reason") or out.get("error") or f"status {status}")[:400]
        a["acts" if admitted else "refused"] += 1
        followed = [f.get("group") for f in (out.get("followed") or []) if isinstance(f, dict) and f.get("founded")] if admitted else []
        return self.remember(a, {**done, "status": status, "admitted": admitted, "reason": reason, **({"founded": followed} if followed else {})})

    def remember(self, a: dict, outcome: dict) -> dict:
        outcome = {"at": self.node.now(), **outcome}
        a["log"].append(outcome)
        return outcome

    def note(self, a: dict, text: str) -> None:
        a["log"].append({"at": self.node.now(), "note": text})

    # ---- readings for the page ----------------------------------------------------------------------------------------------------
    def view_one(self, a: dict) -> dict:
        return {k: a[k] for k in ("id", "person", "policy", "model", "every", "bundles", "since", "running", "known", "wakes", "acts", "refused", "calls",
                                  "usd", "stopped", "mandate")} | {"log": list(a["log"])[-12:]}

    def view(self, person: str = "") -> list[dict]:
        with self.lock:
            return [self.view_one(a) for a in self.agents.values() if not person or a["person"] == person]
