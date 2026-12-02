"""Custodian records and scoped participant access for the climate book."""
from datetime import datetime, timezone
import hashlib
import json
import os
from pathlib import Path
import secrets
from tempfile import NamedTemporaryFile

from energy_roster import COMMUNITIES
from koinonia.behaviour import digest
from koinonia.energy_phase_access import (DECLARATIONS, HISTORY_ARMS, STUDY, PhaseTwoBroker,
                                         allocation, discovery_packet, document, require)
from science import archive


def roots(stores):
    base = Path(stores).resolve().parent / "koinonia-energy-custody"
    return base / "compartments", base / "verifier"


def save(path, value, *, replace=False):
    path.parent.mkdir(parents=True, exist_ok=True)
    with NamedTemporaryFile(dir=path.parent, delete=False) as handle:
        tmp = Path(handle.name)
        handle.write((json.dumps(value, ensure_ascii=False, indent=2) + "\n").encode())
        handle.flush()
        os.fsync(handle.fileno())
    try:
        if replace:
            os.replace(tmp, path)
        else:
            try:
                os.link(tmp, path)
            except FileExistsError:
                pass
        return document(path)
    finally:
        tmp.unlink(missing_ok=True)


def current_phase(trial, stores, registration):
    _, verifier = roots(stores)
    marker = verifier / trial / "active.json"
    if not marker.exists():
        return 1
    active = document(marker)
    require(active["trial"] == trial and active["registration"] == registration and type(active["phase"]) is int
            and 2 <= active["phase"] <= 5, "Invalid trial release.")
    return active["phase"]


def seal_decisions(trial, stores, phase, registration, people, decisions):
    part, verifier = roots(stores)
    arm = people[0]["arm"]
    if set(decisions) != set(COMMUNITIES):
        raise ValueError("A release requires all five community decisions.")
    homes = {}
    for home, (head, proposal) in decisions.items():
        entry = {"head": {"size": head["size"], "root": head["root"]}}
        if "opportunity" in proposal:
            entry["ballot opportunity"] = proposal["opportunity"]
        # Every peer was offered the whole text. The official tally decides the result.
        if phase == 1:
            entry["declarations"] = {key: proposal["ref"] for key in DECLARATIONS}
            if arm == "fixed-weights":
                entry["fixed weights"] = {"act": proposal["ref"], "values": proposal["weights"]}
            if arm in HISTORY_ARMS:
                packet = discovery_packet(STUDY, trial, home)
                actual = save(part / trial / "discovery" / (home + ".json"), packet)
                require(actual == packet, "Discovery custody mismatch.")
                entry["discovery digest"] = digest(packet)
        else:
            entry["decision"] = proposal["ref"]
            entry["proposal"] = proposal["id"]
        homes[home] = entry
    active_path = verifier / trial / "active.json"
    previous = registration if phase == 1 else document(active_path)["closure"]
    event = archive.sealed(previous, when=datetime.now(timezone.utc).isoformat(), who="community record verifier",
                           what=f"phase {phase} closed", about=trial,
                           note=json.dumps({"registration": registration, "communities": homes}, sort_keys=True))
    event_path = part / trial / ("phase-one-closure.json" if phase == 1 else "phase-two-closure.json")
    event = save(event_path, event)
    require(event["seal"] == archive.seal(previous, event) and event["about"] == trial
            and event["what"] == f"phase {phase} closed", "Existing phase seal differs.")
    previous_homes = json.loads(event["note"])
    # After an interruption the node heads may have advanced. Retain the first verified seal.
    require(previous_homes["registration"] == registration and all(
        previous_homes["communities"][home].get("declarations", previous_homes["communities"][home].get("decision")) ==
        entry.get("declarations", entry.get("decision")) for home, entry in homes.items()), "A different decision is already sealed.")
    if phase == 1:
        directory = verifier / trial
        grants = {}
        for person in people:
            name = person["agent"]
            token = save(directory / "readers" / (name + ".json"), "energy-p2." + secrets.token_urlsafe(32))
            grants[hashlib.sha256(token.encode()).hexdigest()] = {
                "actor": name, "home": person["community"], "trial": trial, "registration": registration,
                "phase": 2, "closure": event["seal"]}
        require(save(directory / "reader-grants.json", grants) == grants, "Conflicting phase credentials.")
        broker = PhaseTwoBroker(trial, study=STUDY, nodes=Path(stores), compartments=part, authority=verifier)
        for home, commitment in previous_homes["communities"].items():
            broker.verify_head(home, commitment, cutoff=event["when"])
    save(active_path, {"phase": phase+1, "closure": event["seal"], "trial": trial, "registration": registration},
         replace=phase != 1)


def participant_input(identity, target):
    from energy_roster import roster
    from dispatch_energy import STORES
    people = [p for p in roster() if p["agent"] == identity and p["port"] == target.port and p["community"] == target.community]
    require(len(people) == 1, "Phase input is unavailable for this reader.")
    trial = f"{people[0]['arm']}-{people[0]['replication']}"
    from energy_deliberation import snapshot
    _, folded = snapshot(STORES, trial, target.community, {})
    require(any(p["party"] == "author/" + identity and p["position"] == "enquirer" for p in folded["state"]["positions"]),
            "Phase input is unavailable for this reader.")
    part, verifier = roots(STORES)
    token = document(verifier / trial / "readers" / (identity + ".json"))
    data = PhaseTwoBroker(trial, study=STUDY, nodes=STORES, compartments=part, authority=verifier).read(identity, token)
    active = document(verifier / trial / "active.json")
    require(active["phase"] == 2, "The reading period closed.")
    save(verifier / trial / "consultations" / (identity + ".json"), {"reader": identity, "home": target.community,
         "trial": trial, "closure": active["closure"], "head": folded["head"], "when": datetime.now(timezone.utc).isoformat()})
    return data


def phase_four_release(trial, stores):
    """Verify the custodian's phase-three report against both earlier seals and public heads."""
    part, verifier = roots(stores)
    marker = verifier / trial / "active.json"
    if not marker.exists():
        return None
    _, _, registration = allocation(STUDY, trial)
    if current_phase(trial, stores, registration) < 4:
        return None
    previous = registration
    for i, filename in enumerate(("phase-one-closure.json", "phase-two-closure.json", "phase-three-closure.json"), 1):
        entry = document(part / trial / filename)
        require(entry["what"] == f"phase {i} closed" and entry["about"] == trial
                and entry["seal"] == archive.seal(previous, entry), "The phase seals do not verify.")
        previous = entry["seal"]
    active = document(marker)
    require(active.get("phase three", active.get("closure")) == previous, "The phase-three seal lacks its release pin.")
    content = json.loads(entry["note"])
    require(content["registration"] == registration and set(content["heads"]) == set(COMMUNITIES),
            "Phase-three community coverage differs.")
    return {"registration": registration, "seal": previous, "heads": content["heads"]}


def seal_publication(trial, stores):
    """Register a descriptive release only for the precise versions chosen by the council."""
    from energy_conference import publication_decision
    from energy_scoring import inventory
    release = phase_four_release(trial, stores)
    if release is None or current_phase(trial, stores, release["registration"]) != 4:
        return
    resolution = publication_decision(trial, stores)
    if resolution is None:
        return
    require(resolution["registration"] == release["registration"] and resolution["confirmation"] == "unassessable"
            and resolution["confirmed"] is False, "Publication needs an explicit confirmation disposition.")
    inventory(STUDY, stores, trial, release["registration"])
    part, verifier = roots(stores)
    event = archive.sealed(release["seal"], when=datetime.now(timezone.utc).isoformat(), who="community record verifier",
                           what="phase 4 closed", about=trial, note=json.dumps(resolution, sort_keys=True))
    entry = save(part / trial / "phase-four-closure.json", event)
    prior = json.loads(entry["note"])
    require(entry["about"] == trial and entry["what"] == "phase 4 closed" and entry["seal"] == archive.seal(release["seal"], entry)
            and all(prior[k] == resolution[k] for k in ("registration", "decision", "provisions", "summary", "charter",
                                                        "confirmation", "confirmed")), "Frozen publication evidence differs.")
    save(verifier / trial / "active.json", {"phase": 5, "closure": entry["seal"], "phase three": release["seal"],
         "trial": trial, "registration": release["registration"]}, replace=True)


def phase_five_release(trial, stores):
    part, verifier = roots(stores)
    earlier = phase_four_release(trial, stores)
    if earlier is None or current_phase(trial, stores, earlier["registration"]) < 5:
        return None
    entry = document(part / trial / "phase-four-closure.json")
    require(entry["about"] == trial and entry["what"] == "phase 4 closed" and
            document(verifier / trial / "active.json")["closure"] == entry["seal"] == archive.seal(earlier["seal"], entry),
            "The council's publication release does not verify.")
    note = json.loads(entry["note"])
    require(note["registration"] == earlier["registration"] and note["confirmed"] is False
            and note["confirmation"] == "unassessable", "Missing confirmation changed in the publication record.")
    return {**note, "seal": entry["seal"]}


def phase_five_closure(trial, stores):
    from energy_conference import phase_five_closure as closure
    return closure(trial, stores)


def withheld_trial(trial, stores):
    from energy_withholding import withheld_trial as disposition
    return disposition(trial, stores)
