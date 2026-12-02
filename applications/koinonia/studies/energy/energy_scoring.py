"""Release a descriptive continuation only after the five frozen home assemblies choose it.

The original registration bound no scorer archive. This reader uses public custody
receipts, never private observations. A future independently committed archive
requires its own scoring path; it cannot be silently substituted for this inventory.
"""

from datetime import datetime, timezone
import json
from pathlib import Path

import energy_deliberation as assemblies
import energy_progression as progress
from energy_ballot import verify_opportunity
from energy_roster import COMMUNITIES
from koinonia.energy_phase_access import STUDY, allocation, document, require
from science import archive, communities as api


FIELDS = ("frozen", "inventory", "predictive validity", "confirmation", "continuation", "reason")
CONTINUE = "continue descriptively"
HOLD = "hold for evidence"
MISSING = "unassessable"
RECEIPTS = ("scorer-commitment.json", "held-back-commitment.json", "confirmation-commitment.json")


def inventory(study, stores, trial, registration):
    evidence = document(study / "scorer-inventory.json")
    finding = json.loads(evidence["note"])
    require(evidence["what"] == "scorer custody inventory" and evidence["about"] == registration
            and evidence["seal"] == archive.seal(registration, evidence)
            and finding["registration"] == registration
            and finding["held-back commitment"] is None and finding["confirmation commitment"] is None,
            "No matching custody inventory for this registration.")
    _, verifier = progress.roots(stores)
    if any((root / name).exists() for name in RECEIPTS for root in (study, verifier / trial)):
        raise ValueError("A scorer commitment receipt requires reconciliation with the earlier custody inventory.")
    return evidence["seal"]


def frozen_record(stores, trial, registration):
    part, verifier = progress.roots(stores)
    active = document(verifier / trial / "active.json")
    require(active["trial"] == trial and active["phase"] == 3 and active["registration"] == registration,
            "A phase-three release requires an active trial with frozen phase-two decisions.")
    prev = registration
    for phase, filename in ((1, "phase-one-closure.json"), (2, "phase-two-closure.json")):
        event = document(part / trial / filename)
        require(event["what"] == f"phase {phase} closed" and event["about"] == trial
                and event["seal"] == archive.seal(prev, event), "The phase freeze is unverified.")
        note = json.loads(event["note"])
        require(note["registration"] == registration and set(note["communities"]) == set(COMMUNITIES),
                "The phase freeze omits a community.")
        prev = event["seal"]
    require(active["closure"] == prev, "The released freeze and its custodian pin differ.")
    return prev, note["communities"], event["when"]


def qualification(boundary, frozen, inventory_seal):
    def eligible(n, fields):
        return (n > boundary and fields["frozen"] == frozen and fields["inventory"] == inventory_seal
                and fields["predictive validity"] == fields["confirmation"] == MISSING
                and fields["continuation"] in (CONTINUE, HOLD))
    return eligible


def verify_frozen_home(raw, freeze, members, registration, arm, cache, *, trial, source, cutoff):
    head = freeze["head"]
    n = head["size"]
    require(type(n) is int and 0 < n <= len(raw["record"]), "A frozen home record is incomplete.")
    # The phase-three electorate cannot change the meaning of the earlier prediction.
    actors = {"author/" + p["agent"] for p in members}
    key = ("scoring prefix", raw["name"], head["root"], raw["seals"][n-1], freeze["proposal"],
           freeze["decision"]["n"], freeze["decision"]["seal"], registration, tuple(sorted(actors)))
    replay = cache.get(key)
    if replay is None:
        replay = api.run(raw["constitution"], [], raw["record"][:n], seals=raw["seals"][:n])
        cache[key] = replay
    require(replay["replays"] and replay["head"] == head, "The trial's frozen head failed replay.")
    frozen = {**raw, "record": raw["record"][:n], "seals": raw["seals"][:n]}
    accepted = [p for p in assemblies.proposals(frozen, replay, 2, arm, registration, actors)
                if p["id"] == freeze["proposal"] and p["ref"] == freeze["decision"] and p["decision"]["passes"]
                and verify_opportunity(frozen, replay, members, p, trial=trial, phase=2, source=source,
                                       cutoff=cutoff, opportunity=freeze.get("ballot opportunity"))]
    require(len(accepted) == 1 and len(actors) == 5, "The freeze lacks an endorsed prediction and test.")


def repair_reference(raw, folded, members, registration, freeze, frozen, inventory_seal, cache):
    """One voluntary correction for a proposal's reference when its sole sponsor has already tried."""
    from energy_charter_mandates import seat_rights
    rights = seat_rights(raw, folded, members)
    eligible = [p for p in members if "propose" in rights.get(p["agent"], ())]
    if len(eligible) != 1:
        return []
    sponsor = eligible[0]
    party = "author/" + sponsor["agent"]
    trials = [p for p in assemblies.proposals(raw, folded, 3, sponsor["arm"], registration, {party}, fields_required=FIELDS)
              if p["ref"]["n"] > freeze["head"]["size"]]
    if len(trials) != 1:
        return []
    original = trials[0]
    fields = original["act"]["fields"]
    if (fields["predictive validity"] != MISSING or fields["confirmation"] != MISSING
            or fields["continuation"] not in (CONTINUE, HOLD)
            or (fields["frozen"], fields["inventory"]) == (frozen, inventory_seal)):
        return []
    key = "scoring-reference-" + frozen + "-" + original["ref"]["seal"]
    if (sponsor["agent"], key) in cache.get("delivered_tasks", ()):
        return []
    repaired = "scoring-reference-" + original["ref"]["seal"][:16]
    if any(p["id"] == repaired for p in folded["state"]["proposals"]):
        return []
    return [(sponsor, {"key": key, "prompt": (
        f"Your own phase-three motion {original['id']} at home act {original['ref']['n']} names a different "
        "freeze or inventory reference from the registered one. Read that act first. If you still support its terms, "
        "you can sponsor one new motion in your own words carrying your chosen disposition and reason. If you wish, "
        f"use kind propose, id='{repaired}', decision='coordinate enquiry', matter='energy and climate', "
        f"registration='{registration}', stage='3', frozen='{frozen}', inventory='{inventory_seal}', "
        f"'predictive validity'='{MISSING}', confirmation='{MISSING}', continuation='{CONTINUE}' or '{HOLD}', "
        "and reason=your judgement. You may leave the existing record as it stands. This invitation carries no vote.")})]


def release(stores, trial, registration, frozen, evidence, heads, decisions):
    part, verifier = progress.roots(stores)
    note = {"registration": registration, "frozen": frozen, "inventory": evidence, "heads": heads, "decisions": decisions,
            "status": "descriptive continuation authorised by five home assemblies",
            "predictive validity": {"status": MISSING, "observed tests": 0, "score": None, "e-value": None},
            "confirmation": {"status": MISSING, "observations accessed": 0, "result": None},
            "stability": {"status": "no registered resampling result recorded at this cutoff", "estimate": None}}
    event = archive.sealed(frozen, when=datetime.now(timezone.utc).isoformat(), who="community record verifier",
                           what="phase 3 closed", about=trial, note=json.dumps(note, sort_keys=True))
    path = part / trial / "phase-three-closure.json"
    existing = progress.save(path, event)
    require(existing["seal"] == archive.seal(frozen, existing) and existing["about"] == trial
            and existing["what"] == event["what"], "Conflicting third-phase record.")
    saved = json.loads(existing["note"])
    # After a crash the current community heads may have advanced. Retain the first
    # sealed cutoff and only accept the exact same decision, inventory and outcomes.
    require({k: v for k, v in saved.items() if k != "heads"} == {k: v for k, v in note.items() if k != "heads"}
            and set(saved["heads"]) == set(COMMUNITIES), "The sealed deviation and current decisions differ.")
    for home, head in saved["heads"].items():
        require(head["size"] <= heads[home]["size"] and (head["size"] < heads[home]["size"] or head == heads[home]),
                "The preservation cutoff differs from the sealed home.")
        if head["size"] < heads[home]["size"]:
            raw = document(Path(stores) / trial / "communities" / home / "hosted.json")
            n = head["size"]
            check = api.run(raw["constitution"], [], raw["record"][:n], seals=raw["seals"][:n])
            require(check["replays"] and check["head"] == head, "The prior closure cutoff failed an independent replay.")
    marker = verifier / trial / "active.json"
    active = document(marker)
    require(active == {"phase": 3, "trial": trial, "registration": registration, "closure": frozen},
            "Another release changed the trial while voting.")
    progress.save(marker, {"phase": 4, "trial": trial, "registration": registration,
                          "closure": existing["seal"], "phase three": existing["seal"]}, replace=True)


def pending(people, trial, stores, cache, *, advance=False):
    row, _, registration = allocation(STUDY, trial)
    arm, replica = row["arm"], row["replicate"]
    members = [p for p in people if p["arm"] == arm and p["replication"] == replica]
    require(len(members) == len({p["agent"] for p in members}) == 25, "The trial electorate is incomplete.")
    if progress.current_phase(trial, stores, registration) != 3:
        return []
    freeze_seal, homes, freeze_time = frozen_record(stores, trial, registration)
    source = Path(stores).resolve().parent / "koinonia-energy-dispatch"
    evidence = inventory(STUDY, stores, trial, registration)
    actions, decisions, heads, dispositions = [], {}, {}, {}
    for home in COMMUNITIES:
        local = [p for p in members if p["community"] == home]
        raw, folded = assemblies.snapshot(stores, trial, home, cache)
        freeze = homes[home]
        verify_frozen_home(raw, freeze, local, registration, arm, cache, trial=trial, source=source, cutoff=freeze_time)
        remit = (f"Your home froze its prediction and test at admitted act {freeze['decision']['n']}. "
                 "The registered run has no independently bound held-back or confirmation inputs in its custody inventory. "
                 "No predictive score, confirmatory test, e-value or empirical confirmation is available. "
                 "Discuss whether to proceed with descriptive proposals and disclose this deviation, or to hold for evidence. "
                 f"If sponsoring a proposal set frozen='{freeze_seal}', inventory='{evidence}', "
                 f"'predictive validity'='{MISSING}', confirmation='{MISSING}', and continuation='{CONTINUE}' or '{HOLD}'. "
                 "Give your own substantive reason. You may also decline or dissent. ")

        from energy_sponsorship import book_home_sponsors, route
        sponsors = book_home_sponsors(raw, folded, local)
        eligible = qualification(freeze["head"]["size"], freeze_seal, evidence)
        invitations = []
        if not sponsors and not any(assemblies.proposals(raw, folded, 3, arm, registration,
                {"author/" + p["agent"] for p in local}, fields_required=FIELDS, eligible=eligible)):
            new, invitations = route(raw, folded, local, registration, freeze_seal, evidence, freeze["head"]["size"], cache)
            sponsors.update(new)

        jobs, chosen = assemblies.work_in_home(local, raw, folded, 3, arm, registration, fields_required=FIELDS,
                                               eligible=eligible, scope=freeze_seal, remit=remit, home_sponsors=sponsors,
                                               exhausted=cache.get("exhausted_tasks", ()),
                                               delivered=cache.get("delivered_tasks", ()))
        if chosen:
            require(verify_opportunity(raw, folded, local, chosen, trial=trial, phase=3, source=source,
                                       scope=freeze_seal, cutoff=datetime.now(timezone.utc).isoformat(),
                                       opportunity=chosen["opportunity"]), "Unverified phase-three ballot invitation.")
        elif not jobs:
            jobs = repair_reference(raw, folded, local, registration, freeze, freeze_seal, evidence, cache)
            if not jobs and sponsors and not any(assemblies.proposals(raw, folded, 3, arm, registration,
                    {"author/"+p["agent"] for p in local}, fields_required=FIELDS, eligible=eligible)):
                from energy_scoring_brief import invitation
                jobs = invitation(raw, folded, local, sponsors, registration, freeze_seal, evidence, freeze["head"]["size"], cache)
        actions.extend(jobs + invitations)
        dispositions[home] = ({"decision": chosen["act"]["fields"]["continuation"], "act": chosen["ref"]}
                              if chosen else {"decision": "awaiting a recorded home decision"})
        if chosen and chosen["act"]["fields"]["continuation"] == CONTINUE:
            electorate = assemblies.electorate(raw, folded, local)
            assigned = {"author/" + p["agent"] for p in local}
            decisions[home] = {"id": chosen["id"], "act": chosen["ref"], "frozen decision": freeze["decision"],
                               "votes": chosen["decision"]["votes"], "active electorate": sorted(electorate),
                               "ballot opportunity": chosen["opportunity"],
                               "outside the active electorate": sorted(assigned - electorate)}
            heads[home] = {k: folded["head"][k] for k in ("size", "root")}
    if advance:
        _, verifier = progress.roots(stores)
        path = verifier / trial / "phase-three-deliberation.json"
        status = {"trial": trial, "registration": registration, "frozen": freeze_seal, "inventory": evidence,
                  "predictive validity": MISSING, "confirmation": MISSING, "dispositions": dispositions}
        if not path.exists() or document(path) != status:
            progress.save(path, status, replace=True)
    if advance and set(decisions) == set(COMMUNITIES):
        # Recheck the independent inventory after the last constituency's reading.
        require(inventory(STUDY, stores, trial, registration) == evidence, "Scoring custody changed during deliberation.")
        release(stores, trial, registration, freeze_seal, evidence, heads, decisions)
    return actions
