"""Recheck one-time community follow-ups before delivering their original, narrowly scoped prompts."""

import re

from energy_roster import roster
from koinonia.energy_phase_access import STUDY, allocation


TASK = re.compile(r"(opening-commitment-delivery|convener-publication-notice|source-consultation-notice)-[0-9a-f]{64}")


def lane(match):
    return "deliberation" if match[1] == "opening-commitment-delivery" else "manuscript"


def verified_prompt(person, task, *, root, stores):
    from energy_charter_round import unavailable
    from energy_home_exit import opportunity
    from energy_progression import current_phase
    from energy_run import receipt_index

    match = TASK.fullmatch(task)
    people = [p for p in roster() if p["port"] == person["port"]]
    if not match or person not in people:
        raise ValueError("Unknown community follow-up or participant.")
    trial = f"{person['arm']}-{person['replication']}"
    _, _, registration = allocation(STUDY, trial)
    who = person["agent"]
    history = receipt_index(root, {who:person})
    if current_phase(trial, stores, registration) != 4 or unavailable([person], history):
        raise ValueError("The participant has no open turn for this phase-four follow-up.")
    leaving = set()
    cache = {"delivered_tasks":{(who,r["task"]) for r in history[who].values()
                                if r["state"] == "completed" and r.get("task")}}
    opportunity(person, history[who], stores, root, cache, pending=leaving)
    if who in leaving or (who, task) in cache["delivered_tasks"]:
        raise ValueError("The participant has left or already received the follow-up.")
    if lane(match) == "deliberation":
        from energy_home_open_commitment import jobs
        offers = jobs(trial, people, stores, registration, cache)
    else:
        from energy_manuscript import trial_reading
        _, offers = trial_reading(trial, people, stores, cache)
    for recipient, offer in offers:
        if recipient == person and offer["key"] == task:
            return offer["prompt"]
    raise ValueError("The native record no longer supports this community follow-up.")
