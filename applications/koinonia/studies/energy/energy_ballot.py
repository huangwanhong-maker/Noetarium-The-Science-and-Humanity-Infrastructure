"""Check the actual delivery of an invitation to a particular community ballot."""

import hashlib
import json
from pathlib import Path
import re

import energy_deliberation as assemblies
from energy_reconciliation import HEX, provider, time
from energy_roster import target_for


def delivered_before(source, person, task, lane, cutoff, *, not_before=None):
    """Match one completed typed task, its original host events and the frozen clock."""
    name = person["agent"]
    if not re.fullmatch(r"energy-gpt-[0-9]{3}", name):
        return False
    digest = hashlib.sha256((lane + "\0" + task + "\0" + name).encode()).hexdigest()
    directory = Path(source) / "tasks" / digest[:32]
    target = target_for(person)
    for path in directory.glob("*/" + name + "/turn.json"):
        if not re.fullmatch("[1-9][0-9]*", path.parent.parent.name):
            continue
        try:
            receipt = json.loads(path.read_bytes())
            if (receipt.get("task") != task or receipt.get("community") != person["community"]
                    or receipt.get("node") != target.origin or not HEX.fullmatch(receipt.get("prompt_sha256", ""))
                    or time(receipt["ended"]) > time(cutoff)
                    or not_before is not None and time(receipt["submitted"]) < time(not_before)):
                continue
            actor, pid, _ = provider(path, receipt, person, states=("completed",))
            session = receipt["session"]
            if (receipt["hostPid"] != pid or session["thread"] != actor["thread_id"]
                    or session["model"] != person["model"] or session.get("turn", actor["turn_id"]) != actor["turn_id"]
                    or time(actor["ended"]) > time(receipt["ended"])
                    or any((path.parent / "request-state").rglob("*.inflight"))):
                continue
            from energy_run import received_limit
            if not received_limit(path, person):
                return True
        except (OSError, TypeError, KeyError, ValueError):
            continue
    return False


def ballot_opportunity(raw, folded, members, proposal, *, trial, phase, scope=None):
    """The exact invitation and the native electorate's recorded responses at this home prefix."""
    if (len(members) != 5 or not all(f"{p['arm']}-{p['replication']}" == trial and p["community"] == raw["name"]
                                     for p in members)):
        return None
    active = assemblies.electorate(raw, folded, members)
    if not active:
        return None
    responded = active & assemblies.responses(raw, proposal)
    task = f"{trial}-{raw['name']}-p{phase}" + ("-" + scope if scope else "") + "-vote-" + proposal["ref"]["seal"]
    return {"electorate": sorted(active), "responded on record": sorted(responded),
            "invited without a recorded response": sorted(active-responded), "task": task}


def verify_opportunity(raw, folded, members, proposal, *, trial, phase, source, cutoff, opportunity=None,
                       scope=None, lane="deliberation", not_before=None):
    """Verify the native decision together with each remaining member's own opportunity."""
    expected = ballot_opportunity(raw, folded, members, proposal, trial=trial, phase=phase, scope=scope)
    if expected is None or proposal["decision"]["passes"] is not True:
        return False
    silent = expected["invited without a recorded response"]
    if opportunity is None:
        return not silent
    if opportunity != expected:
        return False
    return all(delivered_before(source, p, expected["task"], lane, cutoff, not_before=not_before)
               for p in members if "author/" + p["agent"] in silent)
