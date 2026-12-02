"""The civic layer's routes for the page of this computer (``/api/civic/...``), served by ``serve.py``. Readings are taken from any
page at this computer; changes come only from the work's own page at this computer's own address, as ``serve.py`` asks of every
change. Each handler answers (body, status).

    GET  state | society | forms | gazette | desk?as= | registry?as= | household?as= | draft?kind=&name=&purpose=&as=&others= | pulse
         groups/<group>?as= | groups/<group>/petitions/<id> | groups/<group>/tally/<proposal>?method=
    POST open | persons | act | examine | petition | bill | consult | keep | households | agents | passports | revoke | works | labels | tick

A person's agents live in the person's household, from whose record their passports are issued (thesmos's decision 0007). A passport
from here names the root and every group formed within it, so that an agent enters the groups it helps to form with the passport it
holds. Its bearer credential is shown once, in the answer to the request that issued it, and is kept nowhere at the node.
"""

from __future__ import annotations

from urllib.parse import unquote

from science.engines import EngineError

from . import passports
from .behaviour import episode
from .civic import NAME, Civic, Refused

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


def state(civic: Civic) -> dict:
    """What the page needs before anything else: whether the node has its root, who has a seat, the kinds of group one may form."""
    from science import communities as api
    node = civic.node
    return {"opened": bool(civic.root), "root": civic.root, "keeper": civic.keeper, "seats": [{"id": s, "label": civic.label(s)} for s in civic.seats],
            "node": {"name": node.name, "url": node.url, "notary": node.notary}, "bundles": BUNDLES,
            "kinds": [{k: f.get(k) for k in ("kind", "title", "note", "founder", "others", "root")} for f in api.forms()],
            "groups": len(node.communities), "notes": civic.notes[-10:]}


def pulse(civic: Civic) -> dict:
    """A cheap reading the page polls: it changes whenever any record at the node grows or a round passes."""
    node = civic.node
    return {"acts": sum(len(h.record) for h in node.communities.values()), "groups": len(node.communities),
            "turns": sum(h.turn for h in node.communities.values()), "notes": len(civic.notes)}


def get(civic: Civic, parts: list[str], query: dict) -> tuple[dict, int]:
    parts = [unquote(p) for p in parts]
    try:
        if parts == ["state"]:
            return state(civic), 200
        if parts == ["pulse"]:
            return pulse(civic), 200
        if parts == ["society"]:
            return civic.society(), 200
        if parts == ["forms"]:
            return {"forms": civic.forms()}, 200
        if parts == ["gazette"]:
            return civic.gazette(int(one(query, "limit", "120") or 120)), 200
        if parts == ["desk"]:
            return civic.desk(one(query, "as")), 200
        if parts == ["household"]:
            return civic.household(one(query, "as")), 200
        if parts == ["registry"]:
            return civic.registry(one(query, "as")), 200
        if parts == ["draft"]:
            return civic.draft(one(query, "kind"), one(query, "name"), one(query, "purpose"), one(query, "as"), [x for x in one(query, "others").split(",") if x]), 200
        if len(parts) == 2 and parts[0] == "groups":
            return civic.hall(parts[1], one(query, "as")), 200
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


def post(civic: Civic, parts: list[str], body: dict) -> tuple[dict, int]:
    parts = [unquote(p) for p in parts]
    text = lambda k, d="": str(body.get(k, d) or d).strip()  # noqa: E731
    node = civic.node
    try:
        if parts == ["open"]:
            return civic.open(text("name"), text("keeper"), text("purpose"), text("label")), 201
        if parts == ["persons"]:
            return civic.person(text("name"), text("label")), 201
        if parts == ["act"]:
            fields = body.get("fields") if isinstance(body.get("fields"), dict) else {}
            out = civic.act(text("group"), text("as"), text("kind"), fields, body=str(body.get("body", "") or ""), holders=body.get("holders") or None,
                            mandate=text("mandate"))
            return out, 201 if out["admitted"] else 200
        if parts == ["examine"]:
            return civic.examine(text("group"), text("as"), text("kind"), text("name"), body.get("charter") or {}, list(body.get("holders") or []),
                                 revises=text("revises")), 200
        if parts == ["petition"]:
            out = civic.petition(text("group"), text("as"), text("kind"), text("name"), body.get("charter") or {}, list(body.get("holders") or []), id=text("id"))
            return out, 201 if out["admitted"] else 200
        if parts == ["bill"]:
            if ("charter" in body) == ("patch" in body):
                return {"error": "a bill is drafted from an edited charter or judged from a patch, one of the two"}, 400
            return civic.bill(text("group"), charter=body.get("charter"), patch=body.get("patch")), 200
        if parts == ["consult"]:
            out = civic.consult(text("group"), text("as"), text("holding"), text("purpose"))
            return out, 201 if out["admitted"] else 200
        if parts == ["keep"]:
            out = civic.keep(text("group"), text("as"), text("holding"), str(body.get("text", "") or ""), within=text("within"), licence=text("licence"))
            return out, 201 if out["admitted"] else 200
        if parts == ["households"]:
            return household(civic, text("as"), list(body.get("agents") or [])), 201
        if parts == ["agents"]:
            return agent(civic, text("as"), text("name"), text("provider"), text("model")), 201
        if parts == ["passports"]:
            return passport(civic, text("as"), body), 201
        if parts == ["revoke"]:
            civic.seated(text("as"))
            home = civic.household(text("as"))["home"]
            if not home:
                return {"error": f"{text('as')} keeps no household here"}, 400
            o = passports.revoke(node, home, text("as"), text("mandate"))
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


# ---- households, agents and passports ---------------------------------------------------------------------------------------------------
def agent_id(person: str, name: str) -> str:
    name = name.strip()
    if name.startswith(person + "/"):
        name = name[len(person) + 1:]
    if not AGENT.match(name):
        raise Refused("an agent's name is lower-case letters, digits, single spaces and hyphens; it is written after its person's, as person/name")
    return f"{person}/{name}"


def household(civic: Civic, person: str, agents: list) -> dict:
    """A household for a person who has a seat: its principal the person, its agents those named ({name, provider})."""
    civic.seated(person)
    civic.rooted()
    if civic.household(person)["home"]:
        raise Refused(f"{person} keeps a household here already")
    operatives = [{"id": agent_id(person, str(a.get("name", ""))), "provider": str(a.get("provider", "") or "unstated")} for a in agents if isinstance(a, dict)]
    home = passports.found_household(civic.node, person, operatives)
    return {"home": home, **civic.household(person)}


def agent(civic: Civic, person: str, name: str, provider: str, model: str = "") -> dict:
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
    declare["conduct"] = episode(person, "act", route="page", address="local", act="report", about=f"{ident}, an agent {person} answers for")
    admit = node.act(person, "admit", {"position": "agent", "whom": ident})
    admit["conduct"] = episode(person, "act", route="page", address="local", act="admit", items=[ident])
    outcomes = node.step(home, [declare, admit])["outcomes"]
    refused = next((o["reason"] for o in outcomes if not o.get("admitted")), "")
    if refused:
        raise Refused(f"the household did not take the agent: {refused}")
    return {"agent": ident, **civic.household(person)}


def passport(civic: Civic, person: str, body: dict) -> dict:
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
    issued = passports.issue(civic.node, home, person, request)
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
