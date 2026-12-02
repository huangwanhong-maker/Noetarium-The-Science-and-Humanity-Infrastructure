"""Watch a book community through its final local edition. Only an explicitly enabled steward starts model turns."""

import argparse
from collections import Counter
import http.client
import json
from pathlib import Path
import re
import subprocess
import time

import studypath  # noqa: E402,F401
import book_appointment
import book_office
from koinonia import book_final
from koinonia.book_roles import GPT_STEWARD, mandate_id
from koinonia.dispatch import office
from koinonia.dispatch.client import BASE, Community
from koinonia.dispatch.host import save
from koinonia.dispatch_waits import digest, dispatcher_locks, load, now


ROOT = book_appointment.ROOT
RUN = ROOT / "data/cache/koinonia-book-finish"
EDITION = ROOT / "data/cache/koinonia-editions/completed"


def task_versions(work, brief):
    """Schedule the office's own actionable items. The community alone admits each act."""
    board = {item["id"]: item for item in work}
    by_commitment = {taking["commitment"]: item for item in work for taking in item["takings"]}
    kinds = set(brief["you"]["mandate"]["kinds"])
    actions = {"answer": "answer", "check": "attest", "accept": "accept", "offer": "take", "award": "take", "vote": "vote"}
    tasks = {}
    for entry in brief["work"]:
        kind, name = entry["kind"], entry["id"]
        if actions.get(kind) not in kinds:
            continue
        item = board.get(name) or by_commitment.get(name)
        tasks[(kind, name)] = work_version(item) if item else None

    posted = {item["of"] for item in work if item["kind"] == "review"
              and item["state"] in {"open", "taken", "delivered", "reviewed"}}
    for item in work:
        if item["kind"] not in {"section", "overview"}:
            continue
        deliveries = item["deliveries"]
        if (item["state"] == "delivered" and deliveries and deliveries[-1]["check"] in {"passed", "none"}
                and item["id"] not in posted and "request" in kinds
                and not any(review["delivery"] == len(deliveries) - 1 for review in item["reviews"])):
            tasks[("post review", item["id"])] = work_version(item)
    return [(kind, name, version) for (kind, name), version in sorted(tasks.items())]


def work_version(item):
    return [item["state"], item["takings"], item["deliveries"], item["reviews"]]


def steward_brief(proposal):
    private = Community(book_appointment.NAME, book_office.ROOT)
    path = BASE + "/briefing"
    code, _, brief = private.request("GET", path, path, None)
    if code != 200:
        raise ValueError(f"Steward briefing returned HTTP {code}")
    who = brief["you"]
    grant = who["mandate"]
    if (who["party"] != GPT_STEWARD or grant.get("id") != mandate_id(proposal) or grant.get("status") != "standing"
            or not any(p["position"] == "steward" for p in brief["positions"])):
        return None
    return brief


def run_office(run, proposal, tasks):
    # A completed or interrupted submission for this exact actionable docket survives restarts.
    # Individual reads, unrelated acts and clock ticks do not justify another paid turn.
    key = digest([proposal, tasks])
    path = run / "office-turns" / (key + ".json")
    path.parent.mkdir(exist_ok=True)
    with book_office.exclusive(book_appointment.NAME):
        for previous in path.parent.glob("*.json"):
            receipt = load(previous)
            if receipt["state"] == "submitted":
                session = book_office.ROOT / receipt["session"]
                agent = load(session / "recovery-status.json").get("agents", {}).get(book_appointment.NAME, {})
                if agent.get("state") != "completed":
                    return "office turn requires reconciliation"
                save(previous, {**receipt, "state": "completed", "ended": agent.get("ended") or now()})
        if path.exists():
            return "waiting for docket change"
        packet = book_appointment.prepare(proposal)
        if packet["proposal_sha256"] != proposal:
            raise ValueError("The steward proposal changed. An updated principal decision is required.")
        office.ready(packet, book_appointment.local_passport(), "steward")
        def reserve(session):
            save(path, {"proposal": proposal, "docket": key, "tasks": len(tasks), "started": now(),
                        "state": "submitted", "session": session.name})

        office.launch(packet, "steward", book_office.ROOT, before_turn=reserve)
        save(path, {**load(path), "ended": now(), "state": "completed"})
    return "steward turn completed"


def cycle(run, directory, proposal=None):
    work = book_office.public("work")["work"]
    counts = dict(sorted(Counter(f"{i['kind']} {i['state']}" for i in work).items()))
    status = {"observed": now(), "work": counts}
    if book_final.ready(work):
        return {**status, "state": "final edition verified", "edition": book_final.build(directory)}
    if not proposal:
        return {**status, "state": "watching the community", "automatic steward": "disabled"}
    brief = steward_brief(proposal)
    if brief is None:
        return {**status, "state": "waiting for approved steward office"}
    tasks = task_versions(work, brief)
    outcome = run_office(run, proposal, tasks) if tasks else "waiting for community participants"
    return {**status, "state": outcome, "steward tasks": len(tasks)}


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--watch", action="store_true", help="Continue until the complete local edition verifies")
    parser.add_argument("--interval", type=int, default=90, help="Seconds between checks")
    parser.add_argument("--steward-approval", metavar="SHA256",
                        help="Enable subscription turns for this already-appointed steward only with the principal's authorization")
    args = parser.parse_args(argv)
    if args.interval < 1 or (args.steward_approval and not re.fullmatch("[a-f0-9]{64}", args.steward_approval)):
        parser.error("A positive interval and a full SHA-256 for any approved office are required")
    RUN.mkdir(parents=True, exist_ok=True)
    with dispatcher_locks(RUN, ("completion",)):
        while True:
            try:
                status = cycle(RUN, EDITION, args.steward_approval)
            except (OSError, ValueError, RuntimeError, subprocess.SubprocessError, http.client.HTTPException) as error:
                status = {"observed": now(), "state": "retrying infrastructure check", "error": type(error).__name__}
                save(RUN / "status.json", status)
                if not args.watch:
                    raise
            else:
                save(RUN / "status.json", status)
            if not args.watch or status["state"] == "final edition verified":
                print(json.dumps(status, ensure_ascii=False))
                return
            time.sleep(args.interval)


if __name__ == "__main__":
    main()
