"""Observe the energy book or supervise the lifetime of its four-slot subscription dispatcher."""

import argparse
from collections import Counter
from datetime import datetime, timezone
import http.client
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import time

import studypath  # noqa: E402,F401
import dispatch_energy as dispatch
from energy_roster import COMMUNITIES, CONFERENCE, TITLE, roster
from koinonia.dispatch.host import save
from koinonia.dispatch_waits import dispatcher_locks, host_alive, now


APP = Path(__file__).resolve().parent
INTERVAL = 90
STALE_SECONDS = 270
SUBMISSION_REVIEW_SECONDS = 15 * 60
MAX_LAUNCH_ATTEMPTS = 3  # Bounded CLI preflights. A target with any round-two receipt cannot submit again.
PROVIDERS = ("openai", "anthropic")
RESULTS = {"completed", "submitted", "needs reconciliation", "preflight failed", "subscription refused"}
OBSERVATION_ERRORS = (OSError, ValueError, TypeError, KeyError, RuntimeError, http.client.HTTPException)


def read_json(path):
    try:
        value = json.loads(path.read_bytes())
    except FileNotFoundError:
        return {}
    if not isinstance(value, dict):
        raise ValueError("Expected an observation object")
    return value


def cached_reading(path):
    try:
        return read_json(path)
    except OBSERVATION_ERRORS:
        return {}


def timestamp(value):
    date = datetime.fromisoformat(str(value).replace("Z", "+00:00"))
    if date.tzinfo is None:
        raise ValueError("Missing timestamp timezone")
    return date.astimezone(timezone.utc)


def age(observed, stamp):
    try:
        return (timestamp(observed) - timestamp(stamp)).total_seconds()
    except (TypeError, ValueError):
        return float("inf")


def read_feed():
    conn = http.client.HTTPConnection("127.0.0.1", 9430, timeout=25)
    try:
        conn.request("GET", "/api/status", headers={"Accept": "application/json"})
        res = conn.getresponse()
        if res.status != 200:
            raise ValueError("Energy observation unavailable")
        return json.loads(res.read())
    finally:
        conn.close()


def receipts(root, people, observed):
    states = Counter()
    by_path = {}
    last = []
    overdue = []
    assigned = {p["agent"]: p for p in people}
    for path in root.rglob("turn.json"):
        row = read_json(path)
        person = assigned[path.parent.name]
        state = row["state"]
        if (row["agent"] != person["agent"] or row["provider"] != person["provider"] or
                row["node"] != "http://127.0.0.1:" + str(person["port"]) or state not in RESULTS):
            raise ValueError("Invalid receipt identity or state")
        if state == "completed" and (not row.get("ended") or not row.get("submitted") or not row.get("session")):
            raise ValueError("Incomplete result receipt")
        if state == "submitted" and not row.get("submitted"):
            raise ValueError("Undated provider submission")
        if state == "submitted" and age(observed, row["submitted"]) >= SUBMISSION_REVIEW_SECONDS:
            overdue.append(person["agent"])
        states[state] += 1
        by_path[path] = state
        for field in ("submitted", "ended"):
            if row.get(field):
                last.append(timestamp(row[field]))
    return dict(states), by_path, max(last, default=None), sorted(overdue)


def invitation_counts(root, notices, states):
    pending = dict.fromkeys(PROVIDERS, 0)
    waiting = pending.copy()
    seen = set()
    for person, event in notices:
        who = person["agent"]
        signal = root / "notices" / str(person["port"]) / event["community"] / event["seal"]
        receipt = dispatch.notice_attempt(signal, who, states.get) / who / "turn.json"
        if receipt in seen:
            continue
        seen.add(receipt)
        if states.get(receipt) in {"completed", "submitted", "needs reconciliation"}:
            continue
        pending[person["provider"]] += 1
        if states.get(root / "community-1" / who / "turn.json") != "completed":
            waiting[person["provider"]] += 1
    return pending, waiting


def notice_status(root, observed):
    heartbeat = read_json(root / "notice-watch.json")
    last = heartbeat.get("observed")
    last = timestamp(last).isoformat() if last else None
    fresh = -10 <= age(observed, last) <= STALE_SECONDS
    state = heartbeat.get("state")
    if state not in {"watching addressed requests", "waiting for cohort or trial nodes"}:
        state = "unavailable"
        fresh = False
    return {"observed": last, "fresh": fresh, "state": state}


def classify(result):
    turns = result.get("turns") or {}
    if result["faults"]:
        return "Observation incomplete"
    if turns.get("needs reconciliation") or result.get("overdueSubmissions"):
        return "Receipt reconciliation required"
    if turns.get("submitted"):
        return "Provider result pending"
    if turns.get("preflight failed"):
        return "Dispatch preflight fault"
    if result["recoverablePresentations"]:
        return "Recoverable opening presentations"
    if result.get("deferredRecoveryAgents"):
        return "Presentation repair requires inspection"
    if result["pendingInvitations"]["openai"]:
        return "Invitations awaiting OpenAI"
    if result["pendingInvitations"]["anthropic"]:
        return "Invitations awaiting Anthropic"
    return "Eligible requests exhausted"


def observe(root, previous, *, people=None, instant=None):
    observed = instant or now()
    people = roster() if people is None else people
    # Retain independently timestamped old readings when a monitor or trial is unavailable.
    result = {**previous, "observed": observed, "faults": [], "completion": "observation unavailable",
              "conferencesObserved": None,
              "lastGoodObserved": previous.get("observed"), "state": "Observation incomplete"}
    for key, default in (("turns", None), ("pendingInvitations", None), ("waitingForOpening", None),
                         ("recoverablePresentations", None), ("recoveryAgents", []), ("lastActivity", None),
                         ("acts", None), ("actors", None), ("overdueSubmissions", []), ("deferredRecoveryAgents", [])):
        result.setdefault(key, default)
    activity = []
    try:
        feed = read_feed()
        expected = {(p["arm"] + "-" + str(p["replication"]), p["port"]) for p in people}
        trials = feed["trials"]
        if (feed["title"] != TITLE or feed["roster"] != len(people) or len(trials) != len(expected) or
                {(t["id"], t["port"]) for t in trials} != expected or not -10 <= age(observed, feed["asOf"]) <= STALE_SECONDS):
            raise ValueError("Stale or mismatched energy feed")
        # A healthy directory lists every opening community and appends its conference only once it exists.
        homes = set(COMMUNITIES)
        lists = [t["communities"] for t in trials]
        ids = [{c["id"] for c in communities} for communities in lists]
        intact = all(len(names) == len(communities) and names in (homes, homes | {CONFERENCE}) and
                     all(c["status"] == "verified" for c in communities) for names, communities in zip(ids, lists))
        if not intact or feed["faults"] or feed["invalidReceipts"] or any(t["missing"] or t["faults"] for t in trials):
            result["faults"].append("energy records incomplete")
        else:
            count = sum(CONFERENCE in names for names in ids)
            result.update(conferencesObserved=count,
                          completion="closure not verified" if count else "unfinished: no conference founded")
        result.update(acts=feed["acts"], actors=feed["actors"])
        activity.extend(timestamp(act["when"]) for act in feed["recentActs"] if act.get("when"))
    except OBSERVATION_ERRORS:
        result["faults"].append("energy feed unavailable")
    try:
        result["noticeWorker"] = notice_status(root, observed)
    except OBSERVATION_ERRORS:
        result["noticeWorker"] = {"observed": None, "fresh": False, "state": "unavailable"}
    try:
        turns, states, latest, overdue = receipts(root, people, observed)
        result.update(turns=turns, overdueSubmissions=overdue)
        if latest:
            activity.append(latest)
        pending, waiting = invitation_counts(root, dispatch.addressed_requests(people), states)
        result.update(pendingInvitations=pending, waitingForOpening=waiting)
    except OBSERVATION_ERRORS:
        result["faults"].append("receipts or invitations unavailable")
    try:
        candidates = dispatch.limited_presentations([p for p in people if p["provider"] == "openai"], 2, root=root)
        attempts = read_json(root / "overnight-launches.json")
        names = sorted(p["agent"] for p in candidates)
        deferred = [name for name in names if ticket(attempts, name)[0] >= MAX_LAUNCH_ATTEMPTS]
        result["deferredRecoveryAgents"] = deferred
        result["recoveryAgents"] = [name for name in names if name not in deferred]
        result["recoverablePresentations"] = len(result["recoveryAgents"])
    except OBSERVATION_ERRORS:
        result["faults"].append("presentation evidence unavailable")
    if previous.get("lastActivity"):
        try:
            activity.append(timestamp(previous["lastActivity"]))
        except (TypeError, ValueError):
            pass
    if activity:
        result["lastActivity"] = max(activity).isoformat()
    result["state"] = classify(result)
    if not result["faults"]:
        result["lastGoodObserved"] = observed
    return result


def spawn_dispatch(args):
    # The child CLI independently authenticates and rechecks eligibility under the shared four-turn lock.
    return subprocess.Popen([sys.executable, "-B", "-u", str(APP / "dispatch_energy.py"), *args],
                            stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0)).pid


def spawn_supervisor():
    """Only the rolling supervisor reconciles receipts, selects participants and launches turns."""
    return subprocess.Popen([sys.executable, "-B", "-u", str(APP / "energy_run.py"), "--watch", "--max-active", "4"],
                            stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0)).pid


def guard_supervisor(root, *, instant=None, destination=None):
    from energy_run import DRAIN, PUBLICATION, provider_lifecycle, receipt_index
    observed = instant or now()
    status = read_json(root / "energy-run-status.json")
    launches = root / "dispatcher-watch-launches.json"
    history = read_json(launches)
    last, count = history.get("observed"), history.get("consecutive", 0)
    if type(count) is not int or count < 0:
        raise ValueError("Invalid supervisor restart history")
    def report(state, **details):
        return {"observed": observed, "pid": os.getpid(), "state": state, "consecutiveLaunches": count, **details}
    if (root / DRAIN).exists() or status.get("state") == "drained and exited":
        return report("manual drain")
    if status.get("state") == "edition and run archived":
        return report("run archived")
    try:
        with dispatcher_locks(root, ["energy-run-supervisor"]):
            # A contender can take the singleton between this probe and launch. The child must
            # obtain its own singleton and cohort locks. It never clears a concurrent manual drain.
            if (root / DRAIN).exists():
                return report("manual drain")
            status = read_json(root / "energy-run-status.json")
            if status.get("state") in ("edition and run archived", "drained and exited"):
                return report("run archived" if status["state"] == "edition and run archived" else "manual drain")
            edition = destination or PUBLICATION
            receipt = read_json(edition / "final-edition.json")
            if receipt:
                version = receipt.get("version", "")
                if not isinstance(version, str) or not re.fullmatch("[0-9a-f]{64}", version):
                    return report("edition receipt requires inspection")
                bag = edition.parent / "run-archive" / version
                if bag.is_dir():
                    from energy_archive import verify_public
                    tag = verify_public(bag)
                    if read_json(bag / "data/index.json").get("version") != version:
                        return report("archive and edition versions differ")
                    return report("run archived", version=version, tagmanifest_sha256=tag)
            if not status.get("lastSuccessfulObservation") or status.get("participants") != 200:
                return report("awaiting first successful dispatcher observation")
            if count >= MAX_LAUNCH_ATTEMPTS:
                return report("restart limit reached")
            if last and age(observed, last) < STALE_SECONDS:
                return report("startup cooldown")
            people = {p["agent"]:p for p in roster()}
            if len(people) != 200 or any(p["provider"] != "openai" for p in people.values()):
                raise ValueError("The subscription supervisor requires its 200 OpenAI identities")
            with dispatcher_locks(root, ["energy-cohort"]):
                damage = {}
                turns = receipt_index(root, people, quarantine=damage)
                if damage:
                    return report("unreadable submission receipts", actors=sorted(damage))
                for who, rows in turns.items():
                    for path, turn in rows.items():
                        if turn["state"] not in ("submitted", "needs reconciliation"):
                            continue
                        p = people[who]
                        if provider_lifecycle(path.parent, who, p["model"], p["provider"]) == "ended":
                            continue
                        pid = turn.get("sessionPid")
                        if type(pid) is not int or pid < 1 or host_alive(pid):
                            return report("awaiting a prior subscription session", actor=who)
                if (root / DRAIN).exists():
                    return report("manual drain")
                count += 1
                save(launches, {"consecutive":count,"observed":observed})
    except RuntimeError as exc:
        if not isinstance(exc.__cause__, OSError):
            raise
        if "energy-run-supervisor dispatcher" in str(exc):
            # A singleton lock proves ownership even if its owner spends a long time in a real turn.
            # Reset a crash streak only after the new worker has made and kept a successful observation.
            if (count and last and age(observed, last) >= 2 * INTERVAL and
                    0 <= age(status.get("lastSuccessfulObservation"), last) <= age(observed, last) and
                    0 <= age(observed, status.get("observed")) <= STALE_SECONDS):
                count = 0
                save(launches, {"consecutive":0,"observed":None})
            return report("dispatcher owns its singleton", workerObserved=status.get("observed"),
                          heartbeatStale=not -10 <= age(observed, status.get("observed")) <= STALE_SECONDS)
        return report("another process owns the cohort")
    try:
        return report("dispatcher restart submitted", workerPid=spawn_supervisor())
    except OSError as exc:
        return report("dispatcher launch failed", fault=type(exc).__name__)


def guard_tick(root):
    latest = root / "dispatcher-watch-status.json"
    try:
        result = guard_supervisor(root)
    except OBSERVATION_ERRORS as exc:
        result = {"observed":now(), "pid":os.getpid(), "state":"observation deferred", "fault":type(exc).__name__}
    prior = cached_reading(latest)
    if prior.get("state") != result["state"] or result["state"] in ("dispatcher restart submitted","dispatcher launch failed"):
        with (root / "dispatcher-watch-history.jsonl").open("a", encoding="utf-8") as stream:
            stream.write(json.dumps(result) + "\n")
    save(latest, result)
    return result


def ticket(attempts, name):
    row = attempts.get(name)
    if row is None:
        return 0, None
    if isinstance(row, str):  # A startup reserved by the first supervisor version.
        return 1, timestamp(row).isoformat()
    if not isinstance(row, dict) or type(row.get("count")) is not int or row["count"] < 1:
        raise ValueError("Invalid recovery ticket")
    return row["count"], timestamp(row["observed"]).isoformat()


def recover(root, result):
    if result["faults"] or any((result["turns"] or {}).get(s) for s in ("submitted", "needs reconciliation", "preflight failed")):
        return None
    observed = result["observed"]
    journal = root / "overnight-launches.json"
    if not result["recoveryAgents"] and result["noticeWorker"]["fresh"]:
        return None
    # Other hosts can finish, lose a result, or take the cohort lock after the observation.
    # Refresh the receipt guard and reserve the startup under that lock. Child dispatch rechecks eligibility.
    action = args = None
    try:
        with dispatcher_locks(root, ["energy-cohort"]):
            people = roster()
            turns, _, _, _ = receipts(root, people, observed)
            if any(turns.get(s) for s in ("submitted", "needs reconciliation", "preflight failed")):
                return {"action": "deferred for newer receipt"}
            attempts = read_json(journal)
            if not result["noticeWorker"]["fresh"] and age(observed, ticket(attempts, "notice watcher")[1]) >= STALE_SECONDS:
                try:
                    with dispatcher_locks(root, ["energy-notice-watcher-openai", "energy-notice-watcher-all"]):
                        if not notice_status(root, observed)["fresh"]:
                            args = ["--watch-notices", "--provider", "openai", "--max-active", "4"]
                            action = {"action": "notice watcher started"}
                            name = "notice watcher"
                except RuntimeError:
                    pass
            if not args:
                selected = {p["agent"]: p for p in people if p["provider"] == "openai"}
                for name in result["recoveryAgents"]:
                    count, last = ticket(attempts, name)
                    if name not in selected or count >= MAX_LAUNCH_ATTEMPTS or age(observed, last) < STALE_SECONDS:
                        continue
                    if not dispatch.limited_presentations([selected[name]], 2, root=root):
                        continue
                    args = ["--retry-limited-presentations", "--provider", "openai", "--agent", name,
                            "--round", "2", "--max-active", "1", "--dispatch"]
                    action = {"action": "presentation repair requested", "agent": name}
                    break
            if not args:
                return None
            attempts[name] = {"observed": observed, "count": ticket(attempts, name)[0] + 1}
            save(journal, attempts)
    except RuntimeError as exc:
        if isinstance(exc.__cause__, OSError):
            return {"action": "cohort lock busy"}
        raise
    action["pid"] = spawn_dispatch(args)
    return action


def signature(result):
    # Heartbeats refresh even when the observed work and the state of the worker do not change.
    return {key: result.get(key) for key in ("state", "turns", "acts", "lastActivity", "pendingInvitations",
                                              "waitingForOpening", "recoveryAgents", "overdueSubmissions",
                                              "deferredRecoveryAgents", "faults", "completion", "conferencesObserved")} | {
        "workerFresh": result.get("noticeWorker", {}).get("fresh")}


def tick(root, allow_recovery):
    previous = cached_reading(root / "overnight-last-good.json")
    result = observe(root, previous)
    action = None
    if allow_recovery:
        try:
            action = recover(root, result)
        except OBSERVATION_ERRORS:
            action = {"action": "recovery launcher unavailable"}
    if action:
        result["action"] = action
    else:
        result.pop("action", None)
    if not result["faults"]:
        save(root / "overnight-last-good.json", result)
    latest = root / "overnight-status.json"
    if action or signature(result) != signature(cached_reading(latest)):
        with (root / "overnight-history.jsonl").open("a", encoding="utf-8") as stream:
            stream.write(json.dumps(result, ensure_ascii=False) + "\n")
    save(latest, result)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--watch", action="store_true", help="Persist a heartbeat and state changes every 90 seconds")
    parser.add_argument("--watch-supervisor", action="store_true", help="Observe the rolling OpenAI dispatcher and restart a missing owner under its singleton lock")
    parser.add_argument("--recover-openai", action="store_true", help="Maintain the OpenAI notice worker and repair failed opening presentations once")
    args = parser.parse_args()
    if args.watch_supervisor and (args.watch or args.recover_openai):
        parser.error("--watch-supervisor is a separate mode")
    if args.recover_openai and not args.watch:
        parser.error("Unattended OpenAI recovery requires --watch.")
    root = dispatch.ROOT
    if not args.watch and not args.watch_supervisor:
        print(json.dumps(observe(root, cached_reading(root / "overnight-last-good.json"))))
        return
    root.mkdir(parents=True, exist_ok=True)
    with dispatcher_locks(root, ["energy-overnight-supervisor"]):
        while True:
            try:
                if args.watch_supervisor:
                    state = guard_tick(root)["state"]
                    if state == "run archived":
                        return
                else:
                    tick(root, args.recover_openai)
            except OBSERVATION_ERRORS as exc:
                # Keep watching through a transient local write fault; no submitted turn is retried here.
                print("Observation deferred (" + type(exc).__name__ + ")", file=sys.stderr, flush=True)
            time.sleep(INTERVAL)


if __name__ == "__main__":
    main()
