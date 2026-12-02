"""A terminal trial withdrawal requires five native decisions for the same explicit disposition."""

from datetime import datetime, timezone
import json
from pathlib import Path

import energy_deliberation as assemblies
import energy_progression as progress
from energy_roster import COMMUNITIES, MATTER, roster
from koinonia.energy_phase_access import STUDY, allocation, document, require
from science import archive, communities as api

STAGE = "publication-withholding"
CLOSE = "end this trial without publication"
WAIT = "keep this trial open"
REQUEST = "request collective withholding"
SCOPE = "this trial only, conditional on five affirmative enquirer assembly decisions"
FIELDS = ("disposition", "reason", "previous", "scope")
NAMES = ("one", "two", "three", "four")


def previous_seal(trial, stores, phase, registration):
    part, _ = progress.roots(stores)
    prev = registration
    require(type(phase) is int and 1 <= phase <= 5, "Invalid phase in trial withdrawal.")
    for i in range(1, phase):
        event = document(part / trial / ("phase-" + NAMES[i-1] + "-closure.json"))
        require(event["what"] == f"phase {i} closed" and event["about"] == trial and event["seal"] == archive.seal(prev, event),
                "Invalid phase chain for trial withdrawal.")
        prev = event["seal"]
    return prev


def fields_match(fields, previous):
    return (fields.get("disposition") in (CLOSE, WAIT) and fields.get("scope") == SCOPE
            and fields.get("previous") == previous)


def chosen(raw, fold, members, registration, previous, ref=None):
    people = {"author/" + p["agent"] for p in members}
    active = assemblies.electorate(raw, fold, members)
    if not active:
        return None
    options = assemblies.proposals(raw, fold, STAGE, "", registration, people, fields_required=FIELDS,
                                   eligible=lambda n, f: fields_match(f, previous))
    for proposal in reversed(list(options)):
        if ref and proposal["ref"] != ref:
            continue
        if (proposal["decision"]["passes"] is True and active <= assemblies.responses(raw, proposal)
                and proposal["act"].get("mandate") and proposal["act"]["fields"].get("episode")):
            fields = proposal["act"]["fields"]
            return {"id": proposal["id"], **proposal["ref"], "head": {k: fold["head"][k] for k in ("size", "root")},
                    "reason": fields["reason"], "disposition": fields["disposition"]}
    return None


def inspection(trial, stores, people, cache):
    members = [p for p in people if f"{p['arm']}-{p['replication']}" == trial]
    _, _, registration = allocation(STUDY, trial)
    phase = progress.current_phase(trial, stores, registration)
    previous = previous_seal(trial, stores, phase, registration)
    rows, trigger = {}, False
    for home in COMMUNITIES:
        local = [p for p in members if p["community"] == home]
        raw, fold = assemblies.snapshot(stores, trial, home, cache)
        assigned = {"author/" + p["agent"] for p in local}
        if any(a["author"] in assigned and a["kind"] == "say" and a.get("mandate") and
               a["fields"].get("choice") == REQUEST and a["fields"].get("registration") == registration
               and a["fields"].get("matter") == MATTER for a in raw["record"]):
            trigger = True
        if phase == 3:
            from energy_scoring import FIELDS as SCORING, HOLD
            for motion in assemblies.proposals(raw, fold, 3, members[0]["arm"], registration, assigned, fields_required=SCORING):
                if motion["decision"]["passes"] is True and motion["act"]["fields"].get("continuation") == HOLD:
                    trigger = True  # A hold only opens the option of considering a distinct terminal motion.
        rows[home] = raw, fold, local
    return rows, trigger, registration, phase, previous


def suggested(trial, stores, cache):
    """Skip the extra forty replays when no participant has raised the option.

    This lookup can only avoid or request a replay. It cannot recognise a political decision.
    """
    for home in COMMUNITIES:
        path = Path(stores) / trial / "communities" / home / "hosted.json"
        stat = path.stat()
        stamp = stat.st_mtime_ns, stat.st_size
        key = ("withdrawal possibility", path)
        if key not in cache or cache[key][0] != stamp:
            raw = path.read_bytes()
            cache[key] = stamp, b"request collective withholding" in raw or b"hold for evidence" in raw
        if cache[key][1]:
            return True
    return False


def withheld_trial(trial, stores, cache=None):
    stores, cache = Path(stores), {} if cache is None else cache
    part, _ = progress.roots(stores)
    path = part / trial / "trial-withdrawal.json"
    if not path.exists():
        return None
    event = document(path)
    note = json.loads(event["note"])
    _, _, registration = allocation(STUDY, trial)
    previous = previous_seal(trial, stores, note["phase"], registration)
    require(note["registration"] == registration and note["previous"] == previous and
            event["about"] == trial and event["what"] == "trial closed without publication"
            and event["seal"] == archive.seal(previous, event) and set(note["communities"]) == set(COMMUNITIES)
            and note["reason"] == CLOSE, "Unverified trial withdrawal.")
    require(not (part / trial / "phase-five-closure.json").exists(), "Contradictory terminal trial dispositions.")
    founding = document(stores / trial / "book-two-founding.json")
    require(founding["registration seal"] == registration and f"{founding['arm']}-{founding['replicate']}" == trial,
            "Withdrawal refers to a different community trial.")
    members = [p for p in roster() if f"{p['arm']}-{p['replication']}" == trial]
    for home, ref in note["communities"].items():
        raw, _ = assemblies.snapshot(stores, trial, home, cache)
        n = ref["head"]["size"]
        require(type(n) is int and 0 < n <= len(raw["record"]) and type(ref["n"]) is int and 0 < ref["n"] <= n
                and raw["seals"][ref["n"]-1] == ref["seal"], "Missing local withholding decision.")
        key = ("withdrawal prefix", home, raw["seals"][n-1], ref["head"]["root"], event["seal"])
        if key in cache:
            continue
        subset = {**raw, "record": raw["record"][:n], "seals": raw["seals"][:n]}
        fold = api.run(raw["constitution"], [], subset["record"], seals=subset["seals"])
        require(fold["replays"] is True and fold["head"]["root"] == ref["head"]["root"],
                "Withdrawal prefix does not replay.")
        verified = chosen(subset, fold, [p for p in members if p["community"] == home], registration, previous,
                          {k: ref[k] for k in ("n", "seal")})
        require(verified == ref and verified["disposition"] == CLOSE, "A home has not adopted the terminal disposition.")
        cache[key] = True
    return {**note, "seal": event["seal"]}


def pending(people, *, stores, cache=None, advance=False):
    jobs, cache = [], {} if cache is None else cache
    part, _ = progress.roots(stores)
    for trial in sorted({f"{p['arm']}-{p['replication']}" for p in people}):
        folder = part / trial
        if (folder / "phase-five-closure.json").exists() or withheld_trial(trial, stores, cache) or not suggested(trial, stores, cache):
            continue
        rows, trigger, registration, phase, previous = inspection(trial, stores, people, cache)
        if not trigger:
            continue
        decisions = {}
        for home, (raw, fold, local) in rows.items():
            done = chosen(raw, fold, local, registration, previous)
            if done:
                if done["disposition"] == CLOSE:
                    decisions[home] = done
                continue
            remit = ("A participant or a recorded hold opened a question about permanent trial withdrawal. "
                     "Continuing to wait for evidence preserves the run. A separate, freely chosen decision from every home "
                     "is required to end the trial. The members can explicitly withhold every manuscript and close this trial, "
                     "or keep it open. A live research hold alone can never withdraw this book trial. If you sponsor a motion, "
                     f"use exact fields previous='{previous}', scope='{SCOPE}', disposition='{CLOSE}' OR '{WAIT}', "
                     "and reason=your substantive judgement. A negative vote or an explicit abstention is welcome. ")
            work, _ = assemblies.work_in_home(local, raw, fold, STAGE, local[0]["arm"], registration,
                                              fields_required=FIELDS, remit=remit,
                                              eligible=lambda n,f: fields_match(f,previous), scope=previous,
                                              exhausted=cache.get("exhausted_tasks", ()))
            jobs.extend(work)
        if advance and set(decisions) == set(COMMUNITIES):
            note = {"registration": registration, "phase": phase, "previous": previous, "reason": CLOSE, "communities": decisions}
            evt = archive.sealed(previous, when=datetime.now(timezone.utc).isoformat(), who="community record verifier",
                                 what="trial closed without publication", about=trial, note=json.dumps(note, sort_keys=True))
            progress.save(folder / "trial-withdrawal.json", evt)
            withheld_trial(trial, stores, cache)
    return jobs
