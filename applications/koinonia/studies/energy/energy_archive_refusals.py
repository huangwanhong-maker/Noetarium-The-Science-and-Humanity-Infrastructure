"""Preserve terminal provider refusals privately and recheck them without the dispatcher."""

import json
from pathlib import Path
from tempfile import TemporaryDirectory

from energy_archive import encoded, require, sha, write_once
from energy_reconciliation import usage_limit_evidence


PRIVATE = "provider-refusal-evidence.json"
PUBLIC = "provider-refusals.json"
CODE = "usageLimitExceeded"


def verify_row(row, members, tmp):
    person = members.get(row["agent"])
    require(person is not None and set(row) == {"agent", "attempt", "turnUtf8", "certificateUtf8"},
            "Unrecognised provider refusal custody row.")
    cert = json.loads(row["certificateUtf8"])
    original = cert["originalUtf8"].encode("utf-8")
    receipt = json.loads(original)
    require(set(receipt) <= {"agent", "provider", "node", "community", "request", "task", "state", "submitted",
                              "hostPid", "sessionPid", "before", "prompt_sha256", "error"}
            and ("request" not in receipt or set(receipt["request"]) == {"community","author","n","seal"}),
            "Unexpected private input in a provider refusal receipt.")
    sources = cert["sourceUtf8"]
    filenames = {"roster.json", "recovery-status.json", "recovery-events.jsonl"}
    if "task" in receipt:
        filenames.add("scheduler.json")
    require(set(sources) == filenames, "Unexpected source in a provider refusal certificate.")
    status = json.loads(sources["recovery-status.json"])
    require(set(status) == {"at","pid","counts","agents"}, "Unexpected provider recovery document.")
    error = status["agents"][person["agent"]]["error"]
    require(set(error) <= {"message","codexErrorInfo","additionalDetails"} and
            (error.get("additionalDetails") is None or isinstance(error["additionalDetails"], str)),
            "Unexpected provider failure document.")
    if "task" in receipt:
        scheduler = json.loads(sources["scheduler.json"])
        require(set(scheduler) <= {"lane","at","homeRound"} and type(row["attempt"]) is int and row["attempt"] > 0,
                "Invalid private scheduler evidence.")
        lane = "opening" if scheduler["lane"] == "membership" else scheduler["lane"]
        identity = sha(("\0".join((lane, receipt["task"], person["agent"]))).encode())[:32]
        tmp = tmp / "tasks" / identity / str(row["attempt"])
    else:
        require(row["attempt"] is None, "An untyped refusal acquired a scheduler attempt.")
    folder = tmp / person["agent"]
    folder.mkdir(parents=True)
    for name in filenames:
        (folder / name).write_bytes(sources[name].encode("utf-8"))
    for name in ("io-log", "request-state", "wait-state", "workdir"):
        (folder / name).mkdir()
    # Process liveness was checked by the collector. Historical PIDs can be reused.
    # Recheck the provider and transport evidence against the byte-exact receipt separately.
    historical = original
    if receipt["state"] == "submitted":
        historical = encoded({**receipt, "state":"needs reconciliation"}).encode()
    evidence = usage_limit_evidence(folder / "turn.json", historical, person)
    evidence.update(originalUtf8=original.decode("utf-8"), sha256=sha(original))
    require(cert == evidence, "Private provider evidence disagrees with its native sources.")
    updated = {**receipt, **evidence["terminal"], "originalReceiptSha256":sha(original)}
    if "error" in updated:
        updated["priorTransportError"] = updated.pop("error")
    require(json.loads(row["turnUtf8"]) == updated, "The corrected turn receipt disagrees with the refusal.")
    session = updated["session"]
    return (person["provider"], session["thread"], session["turn"])


def public_summary(raw, people):
    bundle = json.loads(raw)
    require(set(bundle) == {"format","rows"} and bundle["format"] == "noetarium.energy-private-provider-refusals/1",
            "Invalid private provider refusal inventory.")
    members = {p["agent"]:p for p in people}
    identities = set()
    hashes = []
    with TemporaryDirectory() as scratch:
        for n, row in enumerate(bundle["rows"]):
            identity = verify_row(row, members, Path(scratch) / str(n))
            require(identity not in identities, "A provider turn appears twice in the refusal inventory.")
            identities.add(identity)
            hashes.append({"certificate_sha256":sha(row["certificateUtf8"].encode()),
                           "receipt_sha256":sha(row["turnUtf8"].encode())})
    return {"format":"noetarium.energy-provider-refusals/1", "provider":"openai", "code":CODE,
            "count":len(hashes), "private_sha256":sha(raw), "certificates":hashes}


def capture_refusals(private, dispatch, people):
    from energy_run import receipt_index
    dest = private / PRIVATE
    if dest.exists():
        return public_summary(dest.read_bytes(), people)
    require(dispatch.is_dir(), "The dispatcher evidence is unavailable for initial provider refusal collection.")
    members = {p["agent"]:p for p in people}
    history = receipt_index(dispatch, members)
    sidecars = set()
    rows = []
    for agent, attempts in sorted(history.items()):
        for path, receipt in sorted(attempts.items()):
            if receipt["state"] != "subscription refused":
                continue
            proof = path.with_name("subscription-refusal.json")
            sidecars.add(proof)
            rows.append({"agent":agent, "attempt":int(path.parent.parent.name) if "task" in receipt else None,
                         "turnUtf8":path.read_bytes().decode("utf-8"), "certificateUtf8":proof.read_bytes().decode("utf-8")})
    require(sidecars == {p for p in dispatch.rglob("subscription-refusal.json") if p.parent.name in members},
            "A provider refusal certificate lacks a reconciled participant turn.")
    raw = encoded({"format":"noetarium.energy-private-provider-refusals/1", "rows":rows}).encode()
    summary = public_summary(raw, people)
    write_once(dest, raw)
    return summary


def check_report(summary, report):
    from energy_archive import SHA
    require(set(summary) == {"format","provider","code","count","private_sha256","certificates"} and
            summary["format"] == "noetarium.energy-provider-refusals/1" and summary["provider"] == "openai"
            and summary["code"] == CODE and type(summary["count"]) is int and summary["count"] == len(summary["certificates"])
            and SHA.fullmatch(summary["private_sha256"]) and all(set(c) == {"certificate_sha256","receipt_sha256"}
            and all(SHA.fullmatch(d) for d in c.values()) for c in summary["certificates"])
            and len({c["receipt_sha256"] for c in summary["certificates"]}) == summary["count"],
            "Invalid public provider refusal inventory.")
    states = report.get("execution", {}).get("providers", {}).get("openai", {}).get("receipt_states")
    require(isinstance(states, dict) and summary["count"] == states.get("subscription refused",0),
            "The verified provider refusal count differs from the frozen run report.")
