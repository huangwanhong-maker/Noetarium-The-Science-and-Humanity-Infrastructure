"""Read the released home scoring record and answer a participant's request for procedural directions."""

import hashlib
import json

from energy_roster import MATTER, roster
from koinonia.energy_phase_access import STUDY, allocation, require


def procedure():
    data = (STUDY / "phase-three-proposal-procedure.json").read_bytes()
    guide = json.loads(data)
    require(guide["format"] == "noetarium.energy-home-scoring-procedure/1", "Unrecognised scoring procedure.")
    return guide, hashlib.sha256(data).hexdigest()


def home_grants(raw, folded, person, registration, frozen, inventory):
    from energy_sponsorship import has_presentation, petition_from_act
    from energy_sponsor_passport import mandate_id
    party = "author/" + person["agent"]
    rows = []
    for i, act in enumerate(raw["record"]):
        if act["author"] != party or act["kind"] != "petition":
            continue
        p = petition_from_act(raw, person, i+1, raw["seals"][i], registration, frozen, inventory)
        if not p or not has_presentation(raw, folded, person, p):
            continue
        ident = mandate_id(person,p)
        for j in range(len(raw["record"])-1, i, -1):
            a = raw["record"][j]
            if a["kind"] == "present" and a["author"] == party and a.get("mandate") == ident:
                rows.append({"id":ident, "kinds":["present","propose"], "scope":p["scope"], "community":raw["name"],
                             "matter":MATTER, "petition":p["source"], "presentation":{"n":j+1,"seal":raw["seals"][j]}})
                break
    return rows


def add_reading(brief, store, person, raw, folded):
    from energy_progression import current_phase, roots
    from energy_scoring import CONTINUE, HOLD, MISSING, frozen_record, inventory
    trial = f"{person['arm']}-{person['replication']}"
    if (store.name != trial or raw["name"] != person["community"] or
            brief.get("you",{}).get("party") != "author/" + person["agent"] or
            not any(p["position"] == "enquirer" for p in brief.get("positions",[])) or
            not any(p["party"] == brief["you"]["party"] and p["position"] == "enquirer" for p in folded["state"]["positions"])):
        return
    _, _, registration = allocation(STUDY, trial)
    withdrawn = roots(store.parent)[0] / trial / "trial-withdrawal.json"
    if current_phase(trial, store.parent, registration) != 3 or withdrawn.exists():
        return
    frozen, homes, _ = frozen_record(store.parent, trial, registration)
    evidence = inventory(STUDY, store.parent, trial, registration)
    home = raw["name"]
    ref = homes[home]["decision"]
    n = ref["n"]
    require(0 < n <= homes[home]["head"]["size"] <= len(raw["record"]) and raw["seals"][n-1] == ref["seal"]
            and raw["record"][n-1]["kind"] == "propose" and raw["record"][n-1]["fields"].get("id") == homes[home]["proposal"]
            and raw["record"][n-1]["fields"].get("registration") == registration,
            "The phase-three reading does not match the admitted home decision.")
    guide, digest = procedure()
    grants = home_grants(raw, folded, person, registration, frozen, evidence)
    if current_phase(trial, store.parent, registration) != 3 or withdrawn.exists():
        return
    brief["you"]["home proposal mandates"] = grants
    brief["phase three"] = {"procedure":guide,"procedure sha256":digest,"home":home, "home decision":ref,
        "source route":f"/c/{home}/acts?after={n-1}", "assembly rule":raw["constitution"]["aggregation"]["coordinate enquiry"],
        "proposal route":f"/c/{home}/acts", "proposal fields":{"decision":"coordinate enquiry", "matter":MATTER,"stage":"3",
        "registration":registration, "frozen":frozen, "inventory":evidence,"predictive validity":MISSING,"confirmation":MISSING},
        "participant fields":["id","continuation","reason"], "continuation choices":[CONTINUE,HOLD]}
    brief["next"].insert(0, {"route":f"GET /c/{home}/briefing", "why":"Read /phase three for the sealed home scoring record and proposal procedure."})


def gateway_reading(brief, node, community, party, state):
    # Existing gateways and client transports may be upgraded at different times.
    from energy_roster import COMMUNITIES
    if community not in COMMUNITIES or not party.startswith("author/energy-gpt-"):
        return
    person = next((p for p in roster() if "author/"+p["agent"] == party and p["community"] == community),None)
    if person:
        h = node.hosted(community)
        raw = {"name":community,"record":h.record,"seals":h.seals,"turn":h.turn,"constitution":h.constitution}
        try:
            add_reading(brief, node.folder, person, raw, {"state":state})
        except (OSError, KeyError, ValueError, TypeError):
            brief["phase three"] = {"status":"The released scoring records cannot currently be verified."}


def participant_reading(brief, person, target):
    """Also serve the same reading through a verified participant tool during rolling gateway upgrades."""
    from dispatch_energy import trial_store
    from energy_deliberation import snapshot
    from energy_progression import current_phase
    from energy_roster import target_for
    if target != target_for(person) or brief.get("you",{}).get("party") != "author/" + person["agent"]:
        return
    store = trial_store(person)
    try:
        _, _, registration = allocation(STUDY, store.name)
        if current_phase(store.name, store.parent, registration) == 3:
            raw, folded = snapshot(store.parent, store.name, target.community, {})
            add_reading(brief, store, person, raw, folded)
    except (OSError, KeyError, ValueError, TypeError):
        brief["phase three"] = {"status":"The released scoring records cannot currently be verified."}


def invitation(raw, folded, members, sponsors, registration, frozen, inventory, boundary, cache):
    from energy_charter_mandates import seat_rights
    from koinonia.dispatch.client import coordination_notice
    # Restrict this new delivery to an actual unanswered rule question after the grant was presented.
    for person in members:
        agent, party, home = person["agent"], "author/" + person["agent"], raw["name"]
        if agent not in sponsors:
            continue
        ident = "phase-three-proposal-route-" + agent
        questions = [(i, a) for i, a in enumerate(raw["record"][boundary:],boundary)
                     if a["kind"] == "question" and a["author"] == party and a.get("mandate")
                     and a["fields"].get("id") == ident and a["fields"].get("about") == "rule"
                     and a["fields"].get("matter") == MATTER and a["fields"].get("episode")]
        if not questions:
            continue
        i, _ = questions[0]
        if any(a["kind"] == "answer" and a["fields"].get("id") == ident for a in raw["record"][i+1:]):
            continue
        grants = [g for g in home_grants(raw,folded,person,registration,frozen,inventory) if g["presentation"]["n"] <= i]
        if not grants:
            continue
        grant = grants[-1]
        _, digest = procedure()
        trial = f"{person['arm']}-{person['replication']}"
        key = f"{trial}-{home}-p3-{frozen}-propose-procedure-{raw['seals'][i]}-{digest}"
        if any((agent,key) in cache.get(field, ()) for field in ("delivered_tasks","exhausted_tasks")):
            continue
        peer = ""
        rights = seat_rights(raw,folded,members)
        for j, a in enumerate(raw["record"][i+1:],i+1):
            if a["author"] == party and a["kind"] == "say":
                notice = coordination_notice(home, {**a,"n":j+1,"seal":raw["seals"][j]}, MATTER)
                if notice and any(m["agent"] == notice["recipient"] for m in members):
                    name = notice["recipient"]
                    peer = f" You addressed {name} at act {j+1}."
                    if name in rights:
                        peer += " You may continue that conversation. They can act only under their own mandate and the constitutional route."
                    elif not any(p["party"] == "author/"+name for p in folded["state"]["positions"]):
                        left = [k+1 for k,a in enumerate(raw["record"]) if a["author"] == "author/"+name and a["kind"] == "leave"]
                        if left:
                            peer += f" Their latest departure is home act {left[-1]}. They currently hold no home position."
                    break
        return [(person, {"key":key, "prompt":(
            f"Your procedural question at home act {i+1} has a new technical reading. Use community_read on /c/{home}/briefing "
            f"with select '/phase three' for the registered freeze, inventory, dispositions and actual assembly rule. "
            f"The procedure SHA-256 is {digest}. Read '/you/home proposal mandates' for your own scoped grant, "
            f"requested at act {grant['petition']['n']} and presented at act {grant['presentation']['n']}. "
            "If you choose to sponsor a proposal, use the normal home /acts tool. It selects your supplemental credential "
            "for this task. The disposition, words and reason remain yours. You may decline or await a formal answer." + peer)})]
    return []
