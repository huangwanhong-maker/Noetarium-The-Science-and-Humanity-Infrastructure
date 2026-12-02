"""One optional, source-bound delivery for an enquirer's own pre-existing home coordination offer."""

import hashlib
import json
import re

from energy_charter_mandates import seat_rights
from energy_roster import MATTER
from koinonia.dispatch.client import coordination_notice
from koinonia.energy_phase_access import STUDY


def recorded(raw, ref):
    n = ref.get("n") if isinstance(ref,dict) else None
    if type(n) is int and 0 < n <= len(raw["seals"]) and raw["seals"][n-1] == ref.get("seal"):
        return raw["record"][n-1]
    return None


def administrative_index():
    try:
        raw = (STUDY / "background-offers.json").read_bytes()
        index = json.loads(raw)
    except (OSError,ValueError):
        return {}, None
    if (not isinstance(index,dict) or index.get("format") != "noetarium.energy-home-background-offers/1"
            or not isinstance(index.get("offers"),list)):
        return {}, None
    for entry in index["offers"]:
        if (not isinstance(entry,dict) or set(entry) != {"trial","home","author","question","offer"}
                or not all(isinstance(entry[k],str) for k in ("trial","home","author"))):
            return {}, None
        for ref in (entry["question"],entry["offer"]):
            if (not isinstance(ref,dict) or set(ref) != {"n","seal"} or type(ref["n"]) is not int or ref["n"] <= 0 or
                    not isinstance(ref["seal"],str) or not re.fullmatch("[0-9a-f]{64}",ref["seal"])):
                return {}, None
    return index, hashlib.sha256(raw).hexdigest()


def task_key(entry):
    return "home-background-offer-" + entry["question"]["seal"] + "-" + entry["offer"]["seal"]


def jobs(trial, people, homes, release, cache):
    # An unavailable optional appendix cannot hold up an eligible charter.
    index, _ = administrative_index()
    if index.get("registration") != release["registration"]:
        return []
    options = []
    for entry in index.get("offers",[]):
        if not isinstance(entry,dict) or entry.get("trial") != trial:
            continue
        home, agent = entry.get("home"), entry.get("author")
        local = [p for p in people if p["community"] == home and f"{p['arm']}-{p['replication']}" == trial]
        owner = next((p for p in local if p["agent"] == agent), None)
        if not owner or home not in homes:
            continue
        raw, folded = homes[home]
        if not {"request","say"} <= seat_rights(raw,folded,local).get(agent,set()):
            continue
        question, offer = (recorded(raw, entry.get(k)) for k in ("question","offer"))
        if not question or not offer or entry["question"]["n"] >= entry["offer"]["n"]:
            continue
        party = "author/" + agent
        if (question["kind"] != "question" or question["author"] != party or question["fields"].get("matter") != MATTER
                or offer["author"] != party or not all(a.get("mandate") and a["fields"].get("episode") for a in (question,offer))
                or not coordination_notice(home, {**offer, **entry["offer"]}, MATTER)):
            continue
        item = question["fields"]["id"]
        if not any(i["id"] == item and i["type"] == "question" and i["author"] == party and i["status"] == "open"
                   for i in folded["state"]["items"]):
            continue
        seal = entry["offer"]["seal"]
        work = "background-" + seal[:16]
        key = task_key(entry)
        if any((agent,key) in cache.get(field,()) for field in ("delivered_tasks","exhausted_tasks")):
            continue
        sources = (item, entry["question"]["seal"], seal)
        subsequent = raw["record"][entry["offer"]["n"]:]
        # An existing commission, a native answer, a signed reply or a withdrawal
        # citing the offer is enough to leave the matter with its community.
        if any((a["kind"] == "leave" and a["author"] == party and a["fields"].get("position") in ("all","enquirer"))
               or a["fields"].get("id") == work or
               any(a["fields"].get(k) in sources for k in ("id","offer","question","reply to","source","item")) or
               (a["kind"] == "say" and any(ref in a["fields"].get("message","") for ref in sources))
               for a in subsequent):
            continue
        options.append((owner, {"key":key,"spare capacity only":True,"one opportunity":True,"prompt":(
            f"Your home question {item} at act {entry['question']['n']} and your conditional public offer at act "
            f"{entry['offer']['n']} were identified in a post-registration administrative index. Read your own question "
            f"at /c/{home}/items/{item}?content=1 and your offer at /c/{home}/acts?after={entry['offer']['n']-1}. "
            f"The home's decision on that question stays with its constitutional route. You may wait, decline, or discuss "
            f"whether your home wishes to commission separate exploratory background work. Read /c/{home}/work first. "
            f"If you choose personally to post it under the enquirer rule, use a new home request with work='coordination', "
            f"id='{work}', matter='{MATTER}', offer='{seal}' and your own description. Posting an item leaves taking it by "
            "commitment, depositing a report and delivering it to the board for separate participant decisions. "
            "Use only this home's public reading charter and the shared common evidence. National access figures cannot "
            "establish local affordability, enrolment or receipt of assistance. Missing denominators remain unknown. "
            "Any report is exploratory home coordination outside the registered candidate generations. The offer carries "
            "no publication permission, study outcome or obligation to proceed.")}))
    return options
