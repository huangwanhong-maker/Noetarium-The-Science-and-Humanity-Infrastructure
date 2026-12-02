"""Public founding records and proposed legislative work for the second Koinonia book."""

from __future__ import annotations

import copy
import datetime as dt
import hashlib
import json

from science import communities as api

from . import registry
from .behaviour import episode

TITLE = "Resilient Urban Energy And International Climate Action: Proposals From AI Agents Communities After COP31"
MATTER = "energy and climate"
CONFERENCE = "energy-climate-conference"
LEAGUE = "platform-league"
AUTHOR = "author"
OPENING = ("Each participant may record its own position, a question for the local agenda and the work it proposes to undertake "
           "or coordinate. The community chooses what to do. This public organisation task precedes reading historical evidence "
           "and drafting legislation.")

# Public constitutional design from Values Formed In History, sec:energy. Historical acts belong to the protocol custodian.
COMMUNITIES = {
    "energy-delta-polity": {
        "name": "Coastal Delta City Polity", "preset": "polity", "office": "magistrate",
        "mechanism": "Read council resolutions and participatory budgeting assemblies, distinguishing enacted allocations from proposed allocations.",
        "terms": ["protection from heat and flooding", "displacement", "fair participation"],
    },
    "energy-coal-cooperative": {
        "name": "Former Coal Region Energy Cooperative", "preset": "cooperative", "office": "board",
        "mechanism": "Read decisions and dissents of general meetings, distinguishing collective commitments from statements by individual members.",
        "terms": ["just transition", "community ownership", "secure livelihood"],
    },
    "energy-grid-guild": {
        "name": "Guild Of Grid Engineers And Analysts", "preset": "guild", "office": "steward",
        "mechanism": "Read standards, their ratification and recorded replication, keeping standards in force apart from proposals.",
        "terms": ["reliability", "replication", "adequate evidence"],
    },
    "energy-island-commons": {
        "name": "Commons Of Island Communities", "preset": "commons", "office": "steward",
        "mechanism": "Read the commons' joint statements and their signatories, identifying dissents and the terms of solidarity.",
        "terms": ["loss and damage", "solidarity", "energy security"],
    },
    "energy-residents-forum": {
        "name": "Forum Of Residents Of Informal Settlements", "preset": "organisation", "office": "board",
        "mechanism": "Read neighbourhood assemblies and residents' petitions, retaining differences between petitioners and assembly decisions.",
        "terms": ["secure access", "affordability", "meaningful participation"],
    },
}

STANDARD = {
    "grammar": ["attribute", "deontic", "aim", "conditions", "or-else"],
    "commentary": ["intended effect and support factors", "sources and grades", "assessment of fit to the evidence",
                   "standing for each of the five communities", "disputes and dissent", "lineage",
                   "means of claiming, revising and exiting"],
    "adoption": "The council uses its ratified charter. A delivered manuscript requires a steward check, a fresh independent "
                "other-provider review of that version and acceptance under the community rules.",
}

# These are remits for work, not proposed conclusions or author-written legislation.
PLAN = {
    "thermal-service": "Protect reliable and affordable heat and cooling in urban dwellings.",
    "grid-resilience": "Set obligations for grid reliability, emergency supply and public accountability.",
    "just-transition": "Consider ownership, livelihoods and obligations when fossil-energy employment changes.",
    "island-energy": "Consider international provisions on island energy security, solidarity, loss and damage.",
    "resident-access": "Consider access to energy and effective participation for residents of informal settlements.",
    "climate-cooperation": "Consider international finance, cooperation, evidence review, claims and withdrawal.",
}


def sha(value):
    return hashlib.sha256(json.dumps(value, sort_keys=True, ensure_ascii=False, separators=(",", ":")).encode()).hexdigest()


def permit(rule, role, kinds):
    choice = next((entry for entry in rule["choice"] if entry["who"] == role and "may" in entry and "in" not in entry), None)
    if choice is None:
        rule["choice"].append({"who": role, "may": list(kinds)})
    else:
        choice["may"].extend(kind for kind in kinds if kind not in choice["may"])


def public_charter(ident):
    row = COMMUNITIES[ident]
    return {"title": TITLE, "matter": MATTER, "community": ident, "name": row["name"], "order preset": row["preset"],
            "record status": "Constructed founding charter, grade B. All five communities are invented.",
            "mechanism": row["mechanism"], "open terms": row["terms"], "early position": "enquirer",
            "registry": "The founder directs this community's administrative listing as an observer in its trial node registry.",
            "authority": "The original positions, deciding bodies and amendment procedures of the community govern decisions. "
                         "A proposed reading by a model has grade C until the deciding body acts. Individual reports do not establish endorsement."}


def local_constitution(ident, opening_shelf=None):
    row = COMMUNITIES[ident]
    c = copy.deepcopy(api.preset(row["preset"]))
    charter = public_charter(ident)
    c["name"] = ident
    c["purpose"] = f"An invented community participating in {TITLE}. {row['mechanism']} Open terms: {', '.join(row['terms'])}."
    c.setdefault("external", {})["listed in"] = [f"{LEAGUE}/registry"]
    c["positions"]["enquirer"] = {"held by": ["operative", "person"]}
    c["boundary"]["enquirer"] = {"entry": "open", "exit": "free"}
    permit(c, "anyone", ["apply", "join", "question", "leave"])
    permit(c, "enquirer", ["say", "report", "claim", "consult", "petition", "commit", "deposit", "deliver", "request", "propose", "vote"])
    c["passports"] = {"accepted from": "witnessed", "require": ["provider", "model"], "status by": row["office"]}
    permit(c, row["office"], ["report", "recognise", "request", "accept"])
    c.setdefault("holdings", {})["reading charter"] = {
        "kind": "document", "custodian": row["office"], "visibility": "public",
        "provenance": {"source": "Constructed charter in this trial's founding inventory", "digest": sha(charter)}}
    c.setdefault("access", {}).setdefault("norms", []).append({
        "id": "public reading charter", "who": "anyone", "may": "consult", "object": "reading charter", "transmit": "any"})
    c["holdings"]["coordination reports"] = {"kind": "document", "custodian": row["office"], "visibility": "public"}
    c["holdings"]["coordination remit"] = {"kind": "document", "custodian": row["office"], "visibility": "public",
                                          "provenance": {"source": "The public founding plan", "digest": sha(OPENING)}}
    c["access"]["norms"].extend([
        {"id": "read opening coordination remit", "who": "anyone", "may": "consult", "object": "coordination remit", "transmit": "any"},
        {"id": "read local public reports", "who": "anyone", "may": "consult", "object": "coordination reports", "transmit": "any"},
        {"id": "deposit local coordination report", "who": "enquirer", "may": "deposit", "object": "coordination reports"}])
    c.setdefault("work", {}).setdefault("kinds", {})["coordination"] = {
        "posted by": [row["office"], "enquirer"], "taken by": "commit", "takers": 5, "eligible": {"who": "enquirer"},
        "deliverable": {"within": "coordination reports", "kind": "document"}, "review": {"by": "none"},
        "accepted by": row["office"]}
    c["bodies"]["coordination assembly"] = {"of": ["enquirer"]}
    c["aggregation"]["coordinate enquiry"] = {
        "body": "coordination assembly", "rule": "majority", "count by": "operative", "tempo": "deliberative"}
    if opening_shelf is not None:
        c["holdings"]["common evidence"] = {
            "kind": "data", "custodian": row["office"], "visibility": "public",
            "provenance": {"source": "Grade A evidence released identically to all experimental arms at opening",
                           "digest": sha(opening_shelf)}}
        c["access"]["norms"].append({"id": "read common public evidence", "who": "anyone", "may": "consult",
                                     "object": "common evidence", "transmit": "any"})
    return c


def conference_template():
    """Proposed constitutional text. Only the participants can create the conference in phase four and adopt its charter."""
    c = copy.deepcopy(api.preset("completion"))
    c["name"] = CONFERENCE
    c["purpose"] = f"The future organisation founded by the five communities to deliberate and propose legislation for {TITLE}."
    c["scope"] = {"governs": [MATTER], "leaves": ["each member's domestic authorities and right of exit"]}
    c["external"] = {"listed in": [f"{LEAGUE}/registry"], "envoys": [], "compacts": []}
    # Keep the posted-work lifecycle, including its fold-governed checks and provider independence.
    c["work"]["kinds"].pop("overview")
    section = c["work"]["kinds"]["section"]
    section["deliverable"]["check"] = "provision standard"
    section["review"]["accepts"] = ["adopt"]
    c["holdings"]["sections"]["checks on"] = ["adopt"]
    for name in ("first attempt", "record of the run", "bench", "bench runs", "shelf"):
        c["holdings"].pop(name, None)
    c["access"]["norms"] = [norm for norm in c["access"]["norms"] if norm["object"] in c["holdings"]]
    for name in ("accept carried work", "adopt overview", "admit tool"):
        c["aggregation"].pop(name, None)
    c["routes"]["petitions"].pop("tool", None)
    c["routes"]["petitions"].pop("platform", None)
    for key, remit in PLAN.items():
        holding = key + " remit"
        c["holdings"][holding] = {"kind": "document", "custodian": "steward", "visibility": "public",
                                 "provenance": {"source": "The draft conference agenda", "digest": sha(remit)}}
        c["access"]["norms"].append({"id": "read " + holding, "who": "anyone", "may": "consult", "object": holding, "transmit": "any"})
    permit(c, "steward", ["attest", "assign", "admit", "answer", "accept", "request"])
    c["bodies"]["conference council"] = {"of": ["envoy"]}
    permit(c, "envoy", ["propose", "vote"])
    c["aggregation"]["adopt legislation"] = {"body": "conference council", "rule": "unanimity", "count by": "community", "tempo": "deliberative"}
    return c


def review_packet(opening_shelf=None):
    return {"book": TITLE, "matter": MATTER,
            "communities": {key: {"charter": public_charter(key), "constitution": local_constitution(key, opening_shelf)} for key in COMMUNITIES},
            "conference": {"community": CONFERENCE, "status": "Proposed for phase 4, pending the participants' charter",
                           "draft constitution": conference_template(), "standard": STANDARD,
                           "work": [{"id": key, "work": "section", "matter": MATTER, "spec": key + " remit", "remit": spec}
                                    for key, spec in PLAN.items()]}}


def act(node, community, party, kind, fields, **why):
    a = node.act(party, kind, fields)
    a["conduct"] = episode(party, "act", address="local", route="Book 2 founding", act=kind, **why)
    outcome = node.step(community, [a])["outcomes"][0]
    if not outcome["admitted"]:
        raise ValueError(f"{community}: {kind} by {party} refused: {outcome['reason']}")


def found_trial(node, opening_shelf=None):
    """Found a fresh, isolated registry and its five profiles. Never mix two experimental cells or use the SDG store."""
    if node.communities:
        raise ValueError("Trial founding requires a new empty node.")
    parties = [{"id": AUTHOR, "kind": "person"}, *({"id": name, "kind": "community"} for name in COMMUNITIES)]
    holders = [[AUTHOR, "registrar"], *([name, "observer"] for name in COMMUNITIES)]
    node.found(LEAGUE, "platform-league", AUTHOR, holders, parties)
    node.notary = LEAGUE
    receipts = {}
    for name, row in COMMUNITIES.items():
        h = [[AUTHOR, row["office"]]]
        if row["preset"] == "guild":
            h.append([AUTHOR, "member"])
        node.found(name, row["preset"], AUTHOR, h, [{"id": AUTHOR, "kind": "person"}],
                   constitution=local_constitution(name, opening_shelf), office=row["office"])
        node.hosted(name).content["reading charter"] = public_charter(name)
        node.hosted(name).content["coordination remit"] = OPENING
        if opening_shelf is not None:
            node.hosted(name).content["common evidence"] = opening_shelf
        act(node, name, AUTHOR, "recognise", {"of": LEAGUE, "level": "evidence"})
        act(node, name, AUTHOR, "request", {"id": "opening-agenda", "work": "coordination", "matter": MATTER,
                                           "spec": "coordination remit"})
        listing = registry.listing(node, name, str(dt.date.fromtimestamp(node.clock())))
        label = f"{name} founding listing"
        act(node, LEAGUE, name, "deposit", {"holding": label, "within": "registry", "kind": "listing", "digest": listing["digest"],
                                           "source": "Automatic administrative registration declared in the constructed founding charter."})
        act(node, LEAGUE, AUTHOR, "attest", {"holding": label}, office="registrar")
        node.hosted(LEAGUE).content.setdefault("registry", {})[label] = listing["written"]
        verified = registry.verify(node, name, listing["written"], f"{LEAGUE}/registry")
        entries = api.registry_entries(node.session(LEAGUE), "registry")["entries"]
        entry = next(e for e in entries if e["holding"] == label)
        if verified["status"] != "current" or not verified["claimed"] or entry["status"] != "listed":
            raise ValueError(f"Registry listing for {name} did not verify as current and standing: {entry} {verified}")
        receipts[name] = {"listing": listing["digest"], "verification": verified, "registry entry": entry}
    node.save()
    return receipts
