"""The author's prospective, optional charter-origination round for the registered climate study."""
from datetime import datetime, timezone
from hashlib import sha256
import json
from pathlib import Path
import re

from energy_charter_mandates import seat_rights
from energy_deliberation import snapshot
from energy_manuscript import CHARTER, HOLDING, SERIES, encoded
from energy_progression import current_phase, phase_four_release
from energy_roster import COMMUNITIES, MATTER
from energy_withholding import withheld_trial
from koinonia.energy_phase_access import STUDY, allocation
from science import communities as api


ROUND = "charter-origin-1"
SEAL = re.compile(r"[0-9a-f]{64}")
ORIGIN = re.compile(ROUND + r"-([0-9a-f]{64})")


def authorization(study=STUDY):
    path = study / "charter-origin-round.json"
    if not path.is_file():
        return None
    record = json.loads(path.read_bytes())
    if record.get("enabled") is False:
        return None
    authorized_at = datetime.fromisoformat(record["authorizedAt"])
    if (record.get("enabled") is not True or record.get("format") != "noetarium.energy-charter-origin-round/1"
            or record.get("round") != ROUND or record.get("authorized") != "Authorize one optional round"
            or not SEAL.fullmatch(record.get("registration", "")) or authorized_at.tzinfo is None
            or authorized_at > datetime.now(timezone.utc)):
        raise ValueError("The charter-origination round has no valid prospective authorization.")
    return record


def task_key(release_seal):
    if not SEAL.fullmatch(release_seal):
        raise ValueError("A charter-origination opportunity needs its registered release seal.")
    return ROUND + "-" + release_seal


def receipts(people, history):
    """Recover delivered authoring opportunities, including a completed turn that declined or produced no act."""
    from energy_reconciliation import provider
    from energy_charter_origin_eligibility import origination_task
    from energy_run import read
    offered = set()
    for person in people:
        who = person["agent"]
        for path, row in history.get(who, {}).items():
            key = row.get("task", "")
            if row["state"] != "completed" or not origination_task(key):
                continue
            digest = sha256(("manuscript\0" + key + "\0" + who).encode()).hexdigest()[:32]
            actor, pid, _ = provider(path, row, person, states=("completed",))
            if (read(path.parent/"scheduler.json").get("lane") != "manuscript" or path.parent.parent.parent.name != digest
                    or path.parent.name != who or row["community"] != person["community"] or row["hostPid"] != pid
                    or row["session"].get("thread") != actor["thread_id"] or row["session"].get("turn") != actor["turn_id"]
                    or row["session"].get("model") != person["model"]):
                raise ValueError("A prior charter-writing invitation has conflicting evidence for " + who)
            offered.add((who, key))
    return offered


def unavailable(people, history):
    return {person["agent"] for person in people for r in history.get(person["agent"],{}).values()
            if r["state"] in ("submitted","needs reconciliation") or r.get("protectedMutations")}


def invitation(person, trial, release):
    route = "/c/" + person["community"]
    fields = {"matter":MATTER, "series":SERIES, "release":release["seal"], "registration":release["registration"],
              "round":ROUND, "within":HOLDING, "kind":"document", "document":"charter", "topic":"charter",
              "digest":"sha256:body"}
    decline = {k:fields[k] for k in ("matter","registration","release","round")}
    decline["choice"] = "decline charter origination"
    message = (
        f"You are {person['agent']}, a serving enquirer of {person['community']}. "
        "This is one optional invitation from the author to originate your own charter for the five homes' possible "
        "editorial conference. It was authorized after the study was registered. You may end this turn without acting. "
        "No charter, nominations or agreement are expected. Other participants' earlier charters and decisions stand. "
        f"You may read your home briefing at {route}/briefing, your trial's public records and the public conference "
        "instrument at @conference-instrument. Use only your own trial's public sources. "
        "If you choose to offer a genuinely distinct charter of your own, explain its terms in your own words. "
        f"Use the eight JSON string fields {', '.join(CHARTER)}. Keep others' names off a slate and leave each home's "
        "future decisions to its members. To ask the homes to consider nominations for this text, add the JSON property "
        "\"consult nominations\":true. You may instead leave your text open without this request. "
        f"To publish this charter, use community_act at {route}/acts with kind 'deposit', fields {encoded(fields)} "
        "and a unique short holding name in the fields. Supply your JSON document as the body string. Include "
        "\"publish\":true only if you authorize public peer reading, unedited quotation and publication under CC BY 3.0 IGO. "
        f"If you prefer to record a refusal, use a home say at {route}/acts with fields {encoded(decline)}. "
        "Ending the turn without a deposit or recorded refusal also closes this invitation."
    )
    return {"key":task_key(release["seal"]), "one opportunity":True, "spare capacity only":True, "prompt":message}


def reading(people, *, stores, cache=None, leaving=()):
    """Describe eligibility today, independent of earlier votes on any particular author's charter."""
    from energy_charter_origin_eligibility import exclusion
    cache = {} if cache is None else cache
    trials = {f"{p['arm']}-{p['replication']}" for p in people}
    if len(trials) != 1 or len(people) != 25 or len({p["agent"] for p in people}) != 25 or any(
            p["provider"] != "openai" for p in people) or any(sum(p["community"] == h for p in people) != 5 for h in COMMUNITIES):
        raise ValueError("Read one enrolled 25-member trial for a charter round.")
    trial = trials.pop()
    _,_,registration = allocation(STUDY, trial)
    info = {"trial":trial, "registration":registration, "release":None, "state":"awaiting prospective authorization",
            "eligible":[], "exclusions":{}, "candidates":0}
    record = authorization()
    if not record:
        return info,[]
    if record["registration"] != registration:
        raise ValueError("The charter-origination round belongs to a different registration.")
    phase = current_phase(trial, stores, registration)
    if phase != 4:
        info["state"] = "phase four has not opened" if phase < 4 else "phase four has closed"
        return info,[]
    if withheld_trial(trial, stores, cache) or (Path(stores)/trial/"conference-incorporation.json").exists():
        info["state"] = "withdrawn or already incorporated"
        return info,[]
    release = phase_four_release(trial, stores)
    if (not release or release["registration"] != registration or set(release["heads"]) != set(COMMUNITIES)
            or not SEAL.fullmatch(release.get("seal", ""))):
        raise ValueError("The trial's phase-four registration or home coverage differs.")
    info.update(state="phase four open",release=release["seal"])
    delivered = cache.get("delivered_tasks", ())
    jobs = []
    for home in COMMUNITIES:
        raw, folded = snapshot(stores, trial, home, cache)
        mark = release["heads"][home]
        n = mark["size"]
        if type(n) is not int or not 0 < n <= len(raw["seals"]):
            raise ValueError("The phase-four release has no matching home prefix.")
        proof = (home, raw["seals"][n-1], mark["root"], release["seal"])
        if proof not in cache:
            prefix = api.run(raw["constitution"], [], raw["record"][:n], seals=raw["seals"][:n])
            if not prefix["replays"] or prefix["head"] != mark:
                raise ValueError("The phase-four release has no matching native home head.")
            cache[proof] = True
        local = [p for p in people if p["community"] == home]
        rights = seat_rights(raw,folded,local)
        for p in local:
            reason = exclusion(p, raw, folded, registration, delivered=delivered, leaving=leaving)
            if reason:
                info["exclusions"][p["agent"]] = reason
            elif "deposit" not in rights.get(p["agent"], ()):
                info["exclusions"][p["agent"]] = "no currently presented deposit mandate"
            elif p["agent"] in cache.get("unavailable", ()):
                info["exclusions"][p["agent"]] = "unresolved submission or community operation"
            else:
                info["eligible"].append(p["agent"])
                jobs.append((p, invitation(p, trial, release)))
    info["candidates"] = len(jobs)
    return info, jobs


def pending(people, *, stores, cache=None, leaving=()):
    return reading(people, stores=stores, cache=cache, leaving=leaving)[1]


def trial_plan(people, history, *, stores, cache=None, leaving=(), damaged=()):
    cache = {} if cache is None else cache
    cache["delivered_tasks"] = receipts(people, history)
    cache["unavailable"] = unavailable(people, history) | set(damaged)
    status, jobs = reading(people, stores=stores, cache=cache, leaving=leaving)
    status["completedOpportunities"] = sum(bool(ORIGIN.fullmatch(key)) for _,key in cache["delivered_tasks"])
    return status, jobs


def verified_invitation(person, task, *, root, stores):
    """Recheck an actual recipient against current home acts and prior turns at the subscription boundary."""
    from energy_home_exit import opportunity
    from energy_roster import roster
    from energy_run import receipt_index
    who = person["agent"]
    history = receipt_index(root, {who:person})
    paths = history[who]
    if unavailable([person], history):
        raise ValueError("The participant has an unresolved submission or community operation.")
    leaving = set()
    cache = {"delivered_tasks":receipts([person], history)}
    opportunity(person, paths, stores, root, cache, pending=leaving)
    group = [p for p in roster() if p["port"] == person["port"]]
    for p,entry in pending(group, stores=stores, cache=cache, leaving=leaving):
        if p == person and entry["key"] == task:
            return entry["prompt"]
    raise ValueError("The optional charter-origination invitation no longer applies to this participant.")
