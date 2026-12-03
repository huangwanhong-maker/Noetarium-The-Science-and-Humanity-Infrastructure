"""The civic layer's routes for the page (``/api/civic/...``), served by ``serve.py``. Each handler answers (body, status).

    GET  state | society | forms | gazette | desk?as= | registry?as= | household?as= | draft?kind=&name=&purpose=&as=&others= | pulse
         groups/<group>?as= | groups/<group>/petitions/<id> | groups/<group>/tally/<proposal>?method= | groups/<group>/ventures?value=…
         groups/<group>/ledger?as=
    POST open | persons | act | examine | petition | bill | consult | keep | households | agents | passports | revoke | works | labels | tick
         keys | keys/take | keys/mine | ventures/realise | ventures/pay | ventures/receive

Who asks is a ``Caller``: whether the request came from this computer's own address, and the person whose key it carried. Public
readings (the society, the gazette, a hall read as a stranger) are answered to anyone the server lets in. What is read or done as a
person is answered only to the page at this computer, for the keeper and for the seats that have no key of their own, or to the
bearer of that person's key, from any address. The keeper's own changes (the root, seats, keys, labels, works, a round) come only
from this computer.

A person's agents live in the person's household, from whose record their passports are issued (thesmos's decision 0007). A passport
from here names the root and every group formed within it, so that an agent enters the groups it helps to form with the passport it
holds. Its bearer credential is shown once, in the answer to the request that issued it, and is kept nowhere at the node.
"""

from __future__ import annotations

from urllib.parse import unquote

from science.engines import EngineError

from . import passports
from .behaviour import episode
from .civic import NAME, Civic, Refused, page_route

# What a person lets an agent do, in bundles the page offers; a mandate lists the kinds of act it covers.
BUNDLES = {
    "take part": ["present", "join", "apply", "say", "acknowledge", "vote", "propose", "attest", "consult", "use", "deposit", "commit", "deliver", "hand over",
                  "question", "petition", "claim", "leave", "report"],
    "form groups": ["request", "found", "cancel"],
    "hold office": ["answer", "admit", "amend", "assess", "accept", "take", "release", "grant", "recognise"],
}
AGENT = NAME  # an agent's own name, after its person's: "<person>/<name>"


def one(query: dict, key: str, default: str = "") -> str:
    v = query.get(key)
    return (v[0] if isinstance(v, list) else v) if v else default


class Caller:
    """Who asks: ``local`` when the request came from this computer's own address (and from no proxy), ``person`` the seat whose key it
    carried, ``unknown`` when it carried a key that opens no seat."""

    def __init__(self, local: bool = True, person: str = "", unknown: bool = False):
        self.local, self.person, self.unknown = local, person, unknown

    @property
    def via(self) -> dict:
        """How an act it takes came, for the act's episode."""
        return {"address": "local" if self.local else "remote", "key": bool(self.person)}


HERE = Caller()


def refusal(civic: Civic, caller: Caller, who: str, reading: bool = False) -> str:
    """Why ``caller`` may not act (or read) as ``who``, or nothing. A key acts for its person alone; the page at this computer acts for
    the keeper and for every seat that has no key of its own; from another address nothing is done or read as a person without a key."""
    if caller.unknown:
        return "this key opens no seat here: it was taken back, or it was never given"
    if caller.person:
        if who and who != caller.person:
            return f"this key is {caller.person}'s, and {'reads' if reading else 'acts'} for {caller.person} alone"
        return ""
    if not caller.local:
        return "from another address a person " + ("reads what is theirs" if reading else "acts") + " with a key of their own"
    if who and civic.keyed(who):
        return f"{who} {'reads' if reading else 'acts'} here with a key of their own"
    return ""


def keeper_only(civic: Civic, caller: Caller) -> str:
    """Why ``caller`` may not make the keeper's own changes, or nothing: they come from this computer, with no key or the keeper's."""
    if caller.unknown:
        return "this key opens no seat here: it was taken back, or it was never given"
    if not caller.local or (caller.person and caller.person != civic.keeper):
        return "this is done only at the computer that keeps the place"
    return ""


def state(civic: Civic, caller: Caller = HERE) -> dict:
    """What the page needs before anything else: whether the node has its root, who has a seat (and which seats are their persons' own,
    acted for with a key), who the caller is, the kinds of group one may form."""
    from science import communities as api
    node = civic.node
    return {"opened": bool(civic.root), "root": civic.root, "keeper": civic.keeper,
            "seats": [{"id": s, "label": civic.label(s), **({"key": civic.key_state(s)} if civic.key_state(s) else {})} for s in civic.seats],
            "you": caller.person, "local": caller.local, "key": "unknown" if caller.unknown else "yours" if caller.person else "",
            "node": {"name": node.name, "url": node.url, "notary": node.notary}, "bundles": BUNDLES,
            "kinds": [{k: f.get(k) for k in ("kind", "title", "note", "founder", "others", "root")} for f in api.forms()],
            "groups": len(node.communities), "notes": civic.notes[-10:]}


def pulse(civic: Civic) -> dict:
    """A cheap reading the page polls: it changes whenever any record at the node grows or a round passes."""
    node = civic.node
    return {"acts": sum(len(h.record) for h in node.communities.values()), "groups": len(node.communities),
            "turns": sum(h.turn for h in node.communities.values()), "notes": len(civic.notes)}


def get(civic: Civic, parts: list[str], query: dict, caller: Caller = HERE) -> tuple[dict, int]:
    parts = [unquote(p) for p in parts]
    # A reading as a person (what awaits them, their household, a hall as they may see it) is theirs: the key's person is read for
    # where no one is named, and no one else is.
    # A key that opens no seat is no one's: what anyone may read is read, and the state says so, that the page may let the key go.
    reader = one(query, "as") or (caller.person if parts in (["desk"], ["household"], ["registry"], ["events"], ["spacetime"]) else "")
    if reader:
        why = refusal(civic, caller, reader, reading=True)
        if why:
            return {"error": why}, 401 if caller.unknown else 403
    try:
        if parts == ["state"]:
            return state(civic, caller), 200
        if parts == ["pulse"]:
            return pulse(civic), 200
        if parts == ["society"]:
            return civic.society(), 200
        if parts == ["forms"]:
            return {"forms": civic.forms()}, 200
        if parts == ["gazette"]:
            return civic.gazette(int(one(query, "limit", "120") or 120)), 200
        if parts in (["events"], ["spacetime"]):
            # The society's record and its spacetime (ADR 0207), in the reader's view: every event for the keeper at the computer that
            # keeps the place, reading as the keeper; else the admitted acts, with a person's own refused requests and readings.
            keeper = not keeper_only(civic, caller) and reader in ("", civic.keeper)
            if parts == ["events"]:
                return civic.events(reader, keeper, one(query, "who"), one(query, "group"), one(query, "kind"), int(one(query, "offset", "0") or 0),
                                    int(one(query, "limit", "200") or 200)), 200
            after = one(query, "after")
            return civic.spacetime(reader, keeper, int(after) if after.lstrip("-").isdigit() else None, one(query, "instant")), 200
        if parts == ["desk"]:
            return civic.desk(reader), 200
        if parts == ["household"]:
            out = civic.household(reader)
            runner = getattr(civic, "runner", None)
            if runner is not None:
                # The agents at work for this person; and whether this page may set one to work by a model, which only the keeper
                # does, at the computer that keeps the place, since the key and the budget are the keeper's.
                out["at work"] = runner.view(reader)
                out["by model"] = runner.can_model() or (BY_MODEL if keeper_only(civic, caller) else "")   # why not, or nothing
                if not out["by model"]:
                    out["budget"] = runner.ledger.summary()
            return out, 200
        if parts == ["registry"]:
            return civic.registry(reader), 200
        if parts == ["draft"]:
            return civic.draft(one(query, "kind"), one(query, "name"), one(query, "purpose"), reader, [x for x in one(query, "others").split(",") if x]), 200
        if len(parts) == 2 and parts[0] == "groups":
            return civic.hall(parts[1], reader), 200
        if len(parts) == 3 and parts[0] == "groups" and parts[2] == "ventures":
            # A reading: a value made together with the group, divided down the groups by their charters. "with" lists contributors as
            # party:measure, comma-separated; "work" counts the group's accepted posted work.
            given = []
            for x in [x for x in one(query, "with").split(",") if x.strip()]:
                party, _, measure = x.strip().partition(":")
                given.append({"party": party.strip(), "measure": measure.strip() or "1"})
            return civic.ventures(parts[1], one(query, "value", "100") or "100", one(query, "method", "proportional"), one(query, "unit"), given,
                                  one(query, "work") in ("1", "yes", "true"), reader), 200
        if len(parts) == 3 and parts[0] == "groups" and parts[2] == "ledger":
            # Value made together realised, divided and paid as acts (ADR 0209), as it concerns the group.
            return civic.ledger(parts[1], reader), 200
        if len(parts) == 4 and parts[0] == "groups" and parts[2] in ("petitions", "tally"):
            if parts[1] not in civic.node.communities:
                return {"error": f"no group named {parts[1]} is hosted here"}, 404
            s = civic.reading(parts[1])
            return (s.petition(parts[3]) if parts[2] == "petitions" else s.tally(parts[3], one(query, "method"))), 200
    except Refused as error:
        return {"error": str(error)}, 400
    except (ValueError, KeyError) as error:
        return {"error": str(error)[:400]}, 400
    except EngineError as error:
        return {"error": f"the engine refused the request: {str(error)[:300]}"}, 500
    return {"error": "no such route"}, 404


KEEPERS = (["open"], ["persons"], ["keys"], ["keys", "take"], ["works"], ["labels"], ["tick"])   # the keeper's own changes, from this computer alone
AS_PERSON = (["act"], ["examine"], ["petition"], ["consult"], ["keep"], ["households"], ["agents"], ["passports"], ["revoke"], ["keys", "mine"],
             ["agents", "start"], ["agents", "stop"], ["agents", "wake"], ["ventures", "realise"], ["ventures", "pay"], ["ventures", "receive"])


def post(civic: Civic, parts: list[str], body: dict, caller: Caller = HERE) -> tuple[dict, int]:
    parts = [unquote(p) for p in parts]
    text = lambda k, d="": str(body.get(k, d) or d).strip()  # noqa: E731
    node = civic.node
    if caller.unknown:
        return {"error": refusal(civic, caller, "")}, 401
    if parts in KEEPERS:
        why = keeper_only(civic, caller)
        if why:
            return {"error": why}, 403
    elif not caller.local and not caller.person:
        return {"error": refusal(civic, caller, "")}, 403
    if parts in AS_PERSON:
        if caller.person and not text("as"):
            body = {**body, "as": caller.person}   # a key acts for its person, who need not be named
        why = refusal(civic, caller, text("as"))
        if why:
            return {"error": why}, 403
    via = caller.via
    try:
        if parts == ["open"]:
            return civic.open(text("name"), text("keeper"), text("purpose"), text("label")), 201
        if parts == ["persons"]:
            return civic.person(text("name"), text("label")), 201
        if parts == ["keys"]:
            # A key for a person: a seat is given first to one who has none. The key is in this answer alone.
            if text("name") not in civic.seats:
                civic.person(text("name"), text("label"))
            return {**civic.give_key(text("name")), "note": "shown once; the node keeps only its SHA-256"}, 201
        if parts == ["keys", "take"]:
            return civic.take_key(text("name")), 201
        if parts == ["keys", "mine"]:
            if not caller.person:
                return {"error": "a new key is given here to one who holds a key: the keeper gives the first"}, 403
            return {**civic.give_key(caller.person), "note": "shown once; the key it replaces opens nothing any more"}, 201
        if parts == ["act"]:
            fields = body.get("fields") if isinstance(body.get("fields"), dict) else {}
            out = civic.act(text("group"), text("as"), text("kind"), fields, body=str(body.get("body", "") or ""), holders=body.get("holders") or None,
                            mandate=text("mandate"), via=via)
            return out, 201 if out["admitted"] else 200
        if parts == ["ventures", "realise"]:
            # A value made together realised: a deposit into the group's fund naming the venture (ADR 0209).
            amount = text("amount")
            if not amount.isdigit() or int(amount) <= 0:
                return {"error": "a value realised is a whole number of the fund's units, more than nought"}, 400
            out = civic.realise(text("group"), text("as"), text("venture"), int(amount), via=via)
            return out, 201 if out["admitted"] else 200
        if parts == ["ventures", "pay"]:
            # What the group owes of the division paid, each due a withdrawal its norms of access decide.
            out = civic.pay(text("group"), text("as"), via=via)
            return out, 201 if any(p["admitted"] for p in out["paid"]) else 200
        if parts == ["ventures", "receive"]:
            # What was paid to the group recorded in its fund, each payment a deposit naming its seal.
            out = civic.receive(text("group"), text("as"), via=via)
            return out, 201 if any(p["admitted"] for p in out["received"]) else 200
        if parts == ["examine"]:
            return civic.examine(text("group"), text("as"), text("kind"), text("name"), body.get("charter") or {}, list(body.get("holders") or []),
                                 revises=text("revises")), 200
        if parts == ["petition"]:
            out = civic.petition(text("group"), text("as"), text("kind"), text("name"), body.get("charter") or {}, list(body.get("holders") or []), id=text("id"),
                                 via=via)
            return out, 201 if out["admitted"] else 200
        if parts == ["bill"]:
            if ("charter" in body) == ("patch" in body):
                return {"error": "a bill is drafted from an edited charter or judged from a patch, one of the two"}, 400
            return civic.bill(text("group"), charter=body.get("charter"), patch=body.get("patch")), 200
        if parts == ["consult"]:
            out = civic.consult(text("group"), text("as"), text("holding"), text("purpose"), via=via)
            return out, 201 if out["admitted"] else 200
        if parts == ["keep"]:
            out = civic.keep(text("group"), text("as"), text("holding"), str(body.get("text", "") or ""), within=text("within"), licence=text("licence"), via=via)
            return out, 201 if out["admitted"] else 200
        if parts == ["households"]:
            return household(civic, text("as"), list(body.get("agents") or []), via), 201
        if parts == ["agents"]:
            return agent(civic, text("as"), text("name"), text("provider"), text("model"), via), 201
        if parts == ["passports"]:
            return passport(civic, text("as"), body, via), 201
        if parts[:1] == ["agents"] and len(parts) == 2:
            return at_work(civic, caller, parts[1], body, text)
        if parts == ["revoke"]:
            civic.seated(text("as"))
            home = civic.household(text("as"))["home"]
            if not home:
                return {"error": f"{text('as')} keeps no household here"}, 400
            o = passports.revoke(node, home, text("as"), text("mandate"), address=via["address"])
            return {"admitted": bool(o.get("admitted")), "reason": o.get("reason", "")}, 201 if o.get("admitted") else 200
        if parts == ["works"]:
            group = text("group")
            if group not in node.communities or not text("title") or not text("href"):
                return {"error": "a work attached to a group names the group, a title and an address"}, 400
            with civic.lock:
                works = [w for w in civic.works.get(group, []) if w.get("href") != text("href")]
                if not body.get("remove"):
                    works.append({"title": text("title"), "href": text("href"), "note": text("note")})
                civic.works[group] = works
                civic.save()
            return {"works": civic.works.get(group, [])}, 201
        if parts == ["labels"]:
            if not text("name"):
                return {"error": "a label names what it is the label of"}, 400
            with civic.lock:
                if text("label"):
                    civic.labels[text("name")] = text("label")[:80]
                else:
                    civic.labels.pop(text("name"), None)
                civic.save()
            return {"label": civic.label(text("name"))}, 201
        if parts == ["tick"]:
            groups = [text("group")] if text("group") else list(node.communities)
            turns = {g: node.tick(g) for g in groups if g in node.communities}
            for g in turns:
                civic.after(g)
            return {"turns": turns}, 201
    except Refused as error:
        return {"error": str(error)}, 400
    except (ValueError, KeyError, TypeError) as error:
        return {"error": str(error)[:400]}, 400
    except EngineError as error:
        return {"error": f"the engine refused the request: {str(error)[:300]}"}, 500
    return {"error": "no such route"}, 404


# ---- agents at work ---------------------------------------------------------------------------------------------------------------------
BY_MODEL = "only the keeper sets an agent to work by a model, at the computer that keeps the place, since the key and the budget are the keeper's"


def at_work(civic: Civic, caller: Caller, what: str, body: dict, text) -> tuple[dict, int]:
    """An agent of a person's household set to work by the node (``start``), woken at once (``wake``) or stopped (``stop``). Its person
    starts it; by a model only the keeper does. Its person or the keeper, at this computer, wakes or stops it."""
    runner = getattr(civic, "runner", None)
    if runner is None:
        return {"error": "this node runs no agent"}, 400
    who, operative = text("as"), text("operative")
    if what == "start":
        if text("policy") == "model" and keeper_only(civic, caller):
            return {"error": BY_MODEL}, 403
        every = body.get("every") or 60
        out = runner.start(who, operative, text("policy") or "rule", text("model"), float(every) if isinstance(every, (int, float, str)) else 60.0,
                           [str(b) for b in body.get("bundles") or []] or None, caller.via)
        return out, 201
    if what in ("wake", "stop"):
        a = runner.agents.get(operative)
        if a is None:
            return {"error": f"{operative} is not at work"}, 400
        if a["person"] != who and not (who == civic.keeper and caller.local and not keeper_only(civic, caller)):
            return {"error": f"{operative} answers to {a['person']}, who wakes or stops it, or the keeper at the computer that keeps the place"}, 403
        if what == "stop":
            return runner.stop(operative, "stopped by its person" if a["person"] == who else "stopped by the keeper", caller.via), 201
        return {**runner.wake(operative), "agent": runner.view_one(a)}, 201
    return {"error": "no such route"}, 404


# ---- households, agents and passports ---------------------------------------------------------------------------------------------------
def agent_id(person: str, name: str) -> str:
    name = name.strip()
    if name.startswith(person + "/"):
        name = name[len(person) + 1:]
    if not AGENT.match(name):
        raise Refused("an agent's name is lower-case letters, digits, single spaces and hyphens; it is written after its person's, as person/name")
    return f"{person}/{name}"


def household(civic: Civic, person: str, agents: list, via: dict | None = None) -> dict:
    """A household for a person who has a seat: its principal the person, its agents those named ({name, provider})."""
    civic.seated(person)
    civic.rooted()
    if civic.household(person)["home"]:
        raise Refused(f"{person} keeps a household here already")
    operatives = [{"id": agent_id(person, str(a.get("name", ""))), "provider": str(a.get("provider", "") or "unstated")} for a in agents if isinstance(a, dict)]
    home = passports.found_household(civic.node, person, operatives, address=page_route(via)["address"])
    return {"home": home, **civic.household(person)}


def agent(civic: Civic, person: str, name: str, provider: str, model: str = "", via: dict | None = None) -> dict:
    """Another agent for a person's household: declared by its principal, who answers for it, and assigned as an agent there."""
    civic.seated(person)
    home = civic.household(person)["home"]
    if not home:
        raise Refused(f"{person} keeps no household here yet")
    ident = agent_id(person, name)
    node = civic.node
    if any(p["id"] == ident for p in node.known(home)):
        raise Refused(f"{ident} is an agent of this household already")
    declare = node.act(person, "report", {"parties": [{"id": ident, "kind": "operative", "controller": person, "provider": provider or "unstated"}]})
    declare["conduct"] = episode(person, "act", act="report", about=f"{ident}, an agent {person} answers for", **page_route(via))
    admit = node.act(person, "admit", {"position": "agent", "whom": ident})
    admit["conduct"] = episode(person, "act", act="admit", items=[ident], **page_route(via))
    outcomes = node.step(home, [declare, admit])["outcomes"]
    refused = next((o["reason"] for o in outcomes if not o.get("admitted")), "")
    if refused:
        raise Refused(f"the household did not take the agent: {refused}")
    return {"agent": ident, **civic.household(person)}


def passport(civic: Civic, person: str, body: dict, via: dict | None = None) -> dict:
    """A passport for one of a person's agents, issued at the person's household: by default it names the root and every group formed
    within it. The credential is in the answer and nowhere else."""
    civic.seated(person)
    civic.rooted()
    home = civic.household(person)["home"]
    if not home:
        raise Refused(f"{person} keeps no household here yet")
    kinds: list[str] = []
    for bundle in body.get("bundles") or ["take part"]:
        kinds += BUNDLES.get(str(bundle), [])
    kinds += [str(k) for k in body.get("kinds") or []]
    where = [str(c) for c in body.get("communities") or []] or [civic.root, f"within:{civic.root}"]
    request = {"operative": str(body.get("operative", "")), "model": str(body.get("model", "")), "label": str(body.get("label", "")),
               "kinds": sorted(set(kinds)), "communities": where, "matters": list(body.get("matters") or []), "term": dict(body.get("term") or {})}
    issued = passports.issue(civic.node, home, person, request, address=page_route(via)["address"])
    return {"passport": issued["passport"], "credential": issued["credential"], "mandate": issued["mandate"], "home": home, "communities": where,
            "note": "the credential is shown once and kept nowhere at this node; whoever holds it acts under this mandate",
            "prompt": prompt(civic, issued["passport"], where)}


def prompt(civic: Civic, document: dict, where: list[str]) -> str:
    """What the person gives the agent with its passport and credential: where the node is, how to read its guide, where it may act."""
    url = civic.node.url
    holder = (document.get("holder") or {}).get("id", "the agent")
    return (f"You are {holder}. A node of Noetarium is at {url}. Read its guide first: GET {url} with the header Accept: text/markdown. "
            f"Your passport (noetarium.passport/1) and its bearer credential are given to you with this note; send the credential as "
            f"Authorization: Bearer <credential> and never show it to anyone. Present the passport at {url}c/{civic.root}/present, read your briefing at "
            f"{url}c/{civic.root}/briefing, and act only by the routes the briefing lists. Your mandate may be used in: {', '.join(where)}. "
            f"Every request you make is recorded as conduct in the group's record; a refusal names its rule and the route for what you need.")
