"""Schedule subscription turns for the climate book from its participants' actual records."""

import argparse
import asyncio
from collections import Counter, defaultdict, deque
from dataclasses import dataclass
from datetime import datetime, timezone
import hashlib
import http.client
import importlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys

import studypath  # noqa: E402,F401
import dispatch_energy as dispatch
from energy_dashboard import api, provider_lifecycle
from energy_quota import allowance
from energy_roster import CONFERENCE, roster, target_for
from koinonia.dispatch.host import save
from koinonia.dispatch_waits import dispatcher_locks, host_alive, now


PUBLICATION = Path(__file__).resolve().parents[4] / "research/experiments/2026-11-28-urban-energy-climate/edition"
FAULTS = (OSError, ValueError, RuntimeError, KeyError, TypeError, http.client.HTTPException)
LANES = ("opening", "deliberation", "opening", "manuscript", "membership", "conference", "notice", "withholding")
DRAIN = "drain-supervisor"
RELOAD = "reloading dispatcher code"


def source_versions():
    """A planner and its imported helpers must come from the same interpreter generation."""
    here = Path(__file__).resolve().parent  # this study's scripts, named as they are
    app = here.parents[1]  # applications/koinonia, where the package is
    versions = {}
    for base, files in ((here, [*here.glob("energy_*.py"), here / "dispatch_energy.py"]),
                        (app, [*app.glob("koinonia/energy_*.py"), *app.glob("koinonia/dispatch/*.py")])):
        for path in files:
            stat = path.stat()
            versions[path.relative_to(base).as_posix()] = (stat.st_mtime_ns, stat.st_size)
    return versions


@dataclass
class Job:
    lane: str
    person: dict
    run: Path
    prompt: str = ""
    key: str = ""
    notice: dict | None = None
    conference: bool = False
    home_round: int = 0
    spare_capacity: bool = False

    @property
    def receipt(self):
        return self.run / self.person["agent"] / "turn.json"


def read(path):
    return json.loads(path.read_bytes())


def validate_roster(people):
    if (len(people) != 200 or len({p["agent"] for p in people}) != 200
            or any(p["provider"] != "openai" or not re.fullmatch(r"energy-gpt-\d{3}", p["agent"]) for p in people)):
        raise ValueError("The active roster must contain 200 distinct OpenAI Book 2 operatives.")
    groups = Counter(p["port"] for p in people)
    if (sorted(groups.values()) != [25] * 8 or any(sum(bool(p["convener"]) for p in people if p["port"] == port) != 1
                                                  for port in groups)):
        raise ValueError("Each sealed trial requires its 25 participants and one convener.")


def public_participants(people, stores, cache):
    from energy_deliberation import snapshot
    grouped = defaultdict(list)
    for p in people:
        grouped[(p["arm"], p["replication"], p["community"])].append(p)
    present, seated, withdrawn, rounds = set(), set(), set(), {}
    for (arm, replication, home), members in grouped.items():
        raw, fold = snapshot(stores, f"{arm}-{replication}", home, cache)
        names = {"author/" + p["agent"] for p in members}
        known = {x["id"] for x in fold["state"]["declared"] if x["id"] in names and x.get("kind") == "operative"
                 and x.get("controller") == "author" and x.get("provider") == "openai"}
        holders = {x["party"] for x in fold["state"]["positions"] if x["position"] == "enquirer"} & known
        seated.update(x[7:] for x in holders)
        for a in raw["record"]:
            if a["author"] in known:
                if a["kind"] == "present":
                    present.add(a["author"][7:])
                elif a["kind"] == "leave" and a["author"] not in holders:
                    withdrawn.add(a["author"][7:])
        rounds.update(dict.fromkeys((x[7:] for x in names), int(raw["turn"])))
    return present, seated, withdrawn, rounds


def recorded_requests(group, stores, cache):
    from energy_deliberation import snapshot
    trial = group[0]["arm"] + "-" + str(group[0]["replication"])
    def public_speech(target, home):
        require_port = group[0]["port"]
        if target.port != require_port:
            raise ValueError("The coordination reader changed trials.")
        raw, _ = snapshot(stores, trial, home, cache)
        return ({**a, "n": n, "seal": raw["seals"][n-1]} for n,a in enumerate(raw["record"], 1) if a["kind"] == "say")
    return dispatch.addressed_requests(group, record_reader=public_speech)


async def responsive_trials(people, timeout=4, *, checked=None):
    representatives = {p["port"]:p for p in people}
    async def probe(port, person):
        target = target_for(person)
        try:
            head = await asyncio.to_thread(dispatch.read_node, target, target.base+"/head", timeout=timeout)
            if not isinstance(head.get("head", {}).get("size"), int):
                raise ValueError("Missing public head.")
            return port, None
        except FAULTS as exc:
            return port, type(exc).__name__
    unavailable = {port:why for port,why in await asyncio.gather(*(probe(port,p) for port,p in representatives.items())) if why}
    if checked is not None:
        checked.difference_update({identity for identity in checked if identity[0] in unavailable})
    return unavailable


def receipt_index(root, members, *, quarantine=None):
    history = defaultdict(dict)
    for path in root.rglob("turn.json"):
        name = path.parent.name
        if name not in members:
            continue
        person = members[name]
        try:
            value = read(path)
            if ((value.get("agent"), value.get("node"), value.get("provider")) !=
                    (name, target_for(person).origin, "openai") or
                    value.get("community") not in (person["community"], CONFERENCE) or
                    value.get("state") not in {"completed", "preflight failed", "submitted", "needs reconciliation", "subscription refused"}):
                raise ValueError("Misbound or malformed participant receipt: " + name)
            if value["state"] == "subscription refused":
                from energy_reconciliation import reconcile_usage_limit
                if not reconcile_usage_limit(path, value, person, persist=False):
                    raise ValueError("Incomplete subscription refusal evidence: " + name)
            if value["state"] == "completed" and (not value.get("ended") or not value.get("submitted") or not value.get("session")):
                raise ValueError("Incomplete result receipt: " + name)
        except (ValueError, OSError, AttributeError, KeyError) as exc:
            if quarantine is None:
                raise
            quarantine[name] = type(exc).__name__
            continue
        history[name][path] = value
    return history


def reconcile(path, receipt, person, *, stores=None, root=None):
    """Classify a terminal submission only from its provider and community evidence."""
    directory = path.parent
    if stores is not None and root is not None and (directory / "recovery-events.jsonl").exists():
        status = directory / "recovery-status.json"
        actor = read(status).get("agents", {}).get(person["agent"], {}) if status.exists() else {}
        if actor.get("state") == "failed" and (actor.get("error") or {}).get("codexErrorInfo") == "usageLimitExceeded":
            from energy_reconciliation import reconcile_usage_limit
            return reconcile_usage_limit(path, receipt, person)
        if actor.get("state") != "completed":
            return False
        from energy_reconciliation import recover
        return recover(path, receipt, person, stores, root)
    if list((directory / "request-state").rglob("*.inflight")):
        return False
    status = directory / "recovery-status.json"
    if not status.is_file():
        return False
    actor = read(status).get("agents", {}).get(person["agent"], {})
    if (actor.get("state") != "completed" or actor.get("resolved_model") != person["model"]
            or not actor.get("thread_id") or not actor.get("turn_id") or not actor.get("ended")
            or datetime.fromisoformat(actor["ended"]) < datetime.fromisoformat(receipt["submitted"])):
        return False
    log = directory / "io-log" / (person["agent"] + ".jsonl")
    seals = set()
    if log.is_file():
        for line in log.read_text(encoding="utf-8").splitlines():
            row = json.loads(line)
            if row.get("method") == "POST":
                if type(row.get("status")) is not int or row["status"] >= 500:
                    return False
                if row.get("admitted") is True:
                    if not re.fullmatch(r"[0-9a-f]{64}", row.get("seal", "")):
                        return False
                    seals.add(row["seal"])
    target = target_for(person, conference=receipt["community"] == CONFERENCE)
    acts = dispatch.read_node(target, target.base + "/acts?after=" + str(receipt["before"]), timeout=4)["acts"]
    mine = [a for a in acts if a["author"] == "author/" + person["agent"]]
    if {a["seal"] for a in mine} != seals:
        return False
    save(path, {**receipt, "state": "completed", "ended": actor["ended"], "reconciled": now(),
                "session": {"thread": actor["thread_id"], "model": actor["resolved_model"]},
                "acts": [{k: a[k] for k in ("kind", "n", "seal")} for a in mine]})
    return True


def retry_ready(path, home_round, *, limited=False):
    if list((path.parent / "request-state").rglob("*.inflight")):
        return False
    stamp = path.parent / "scheduler.json"
    age = datetime.now(timezone.utc).timestamp() - path.stat().st_mtime
    if limited:
        return home_round > read(stamp)["homeRound"] if stamp.exists() else age >= 600
    return age >= 90


def enquiry_writes(task):
    """Native actions offered by these registered seal-bound tasks, including a signed decline."""
    match = re.fullmatch(r"home-enquiry-(?:vote-([a-f0-9]{64})|[a-f0-9]{64}-(personal|post|take-.+|report-.+|deliver-[a-f0-9]{64}))", task or "")
    if not match:
        return None
    if match[1]:
        return {"vote", "say", "leave"}
    stage = match[2].split("-", 1)[0]
    action = {"personal":"deposit", "post":"request", "take":"commit", "report":"deposit", "deliver":"deliver"}[stage]
    return {action, "say", "leave"}


def received_limit(path, person, *, task=None):
    kinds = enquiry_writes(task)
    if kinds:
        return dispatch.only_refused_mutations(path, person, target_for(person), "/acts", task=task, kinds=kinds)
    log = path.parent / "io-log" / (person["agent"] + ".jsonl")
    if not log.is_file():
        return False
    return any(row.get("method") == "POST" and row.get("status") == 429 and row.get("admitted") is False
               for row in (json.loads(line) for line in log.read_text(encoding="utf-8").splitlines()))


def opening_job(root, person, paths, home_round):
    rounds = []
    for path in paths:
        group = path.parent.parent
        match = re.fullmatch(r"community-([1-9][0-9]*)", group.name) if group.parent == root else None
        if match:
            rounds.append((int(match[1]), path))
    if not rounds:
        return Job("opening", person, root / "community-1", home_round=home_round), None
    limit, path = max(rounds)
    if paths[path]["state"] == "subscription refused":
        return Job("opening", person, root / f"community-{limit + 1}", home_round=home_round), None
    if paths[path]["state"] == "preflight failed":
        if retry_ready(path, home_round):
            return Job("opening", person, path.parent.parent, home_round=home_round), None
        return None, "preflight cooldown"
    retryable = dispatch.only_refused_presentations(path, person, target_for(person))
    if retryable and retry_ready(path, home_round, limited=True):
        return Job("opening", person, root / f"community-{limit + 1}", home_round=home_round), None
    return None, "home receiving limit" if retryable else "completed opening without a verified presentation"


def role_job(root, lane, person, task, paths, home_round):
    key, prompt = task["key"], task["prompt"]
    if not isinstance(key, str) or not key.strip() or not isinstance(prompt, str) or not prompt.strip():
        raise ValueError("Empty community task identity or instructions")
    conference = task.get("community", person["community"]) == CONFERENCE
    if task.get("community", person["community"]) not in (person["community"], CONFERENCE):
        raise ValueError("A task addressed the wrong home")
    digest = hashlib.sha256((lane + "\0" + key + "\0" + person["agent"]).encode()).hexdigest()
    folder = root / "tasks" / digest[:32]
    attempts = sorted((int(path.parent.parent.name), path) for path in paths if path.parent.parent.parent == folder)
    optional = task.get("one opportunity")
    if optional and any(paths[path]["state"] == "completed" and (not enquiry_writes(key) or
                        not received_limit(path, person, task=key)) for _,path in attempts):
        return None, "the participant already received the optional invitation"
    attempt = 1
    if attempts:
        attempt, path = attempts[-1]
        if paths[path].get("task") != key:
            raise ValueError("The persisted task and its identifier differ")
        limited = received_limit(path, person, task=key)
        refused = paths[path]["state"] == "subscription refused"
        if not refused and not retry_ready(path, home_round, limited=limited):
            return None, "home receiving limit" if limited else "retry cooldown"
        if paths[path]["state"] != "preflight failed":
            completed_attempts = sum(paths[p]["state"] == "completed" and not received_limit(p, person, task=key) for _, p in attempts)
            if completed_attempts >= 2:
                return None, "two completed turns without the requested record"
            attempt += 1
            if optional and limited:
                prompt += ("\nThe home declined the earlier action at its receiving limit. A new home round is open. "
                           "Read your own current record and decide whether to act. You may end this turn without acting.")
            elif not optional and not refused:
                prompt += ("\nThe earlier turn ended and the required record is still missing or incomplete. "
                           "Inspect your own earlier acts first. Repair only the missing part, or record a reason for dissent.")
    return Job(lane, person, folder / str(attempt), prompt, key, conference=conference, home_round=home_round,
               spare_capacity=task.get("spare capacity only") is True), None


def repeat_charter_offer(job, origin_recipients):
    """Generic draft or slate invitations end at the member's optional round. Their own consultations continue."""
    return (job.person["agent"] in origin_recipients and
            (job.key == "charter-draft" or job.key.startswith(("charter-draft-", "charter-alternative-"))))


def fair_wave(jobs, cap, cursor):
    """Rotate lanes and trials; issue at most one concurrent turn to any operative or home."""
    queues = defaultdict(deque)
    ports = sorted({j.person["port"] for j in jobs if not j.spare_capacity} or {j.person["port"] for j in jobs})
    if not ports:
        return []
    ports = ports[cursor % len(ports):] + ports[:cursor % len(ports)]
    rank = {port: n for n, port in enumerate(ports)}
    for j in sorted(jobs, key=lambda j: (j.lane=="opening" and j.run.name!="community-1",
                                         not j.person["convener"], rank.get(j.person["port"], len(rank)), j.person["agent"])):
        queues["spare" if j.spare_capacity else j.lane].append(j)
    lanes = LANES[cursor % len(LANES):] + LANES[:cursor % len(LANES)]
    selected, homes, actors = [], set(), set()
    while len(selected) < cap:
        before = len(selected)
        for lane in lanes:
            while queues[lane]:
                j = queues[lane].popleft()
                home = (j.person["port"], CONFERENCE if j.conference else j.person["community"])
                if home not in homes and j.person["agent"] not in actors:
                    selected.append(j)
                    homes.add(home)
                    actors.add(j.person["agent"])
                    break
            if len(selected) == cap:
                break
        if before == len(selected):
            if not queues["spare"]:
                break
            lanes = ("spare",)
    return selected


def planner(name, cache):
    """Load only a complete planner interface, retrying after its source is installed or updated."""
    path = Path(__file__).with_name(name + ".py")
    if not path.is_file():
        return None
    stamp = (path.stat().st_mtime_ns, path.stat().st_size)
    key = ("module", name)
    if key not in cache or cache[key][0] != stamp:
        importlib.invalidate_caches()
        module = importlib.reload(sys.modules[name]) if name in sys.modules else importlib.import_module(name)
        required = ("pending", "edition", "export") if name == "energy_manuscript" else ("pending",)
        if not all(callable(getattr(module, method, None)) for method in required):
            return None
        cache[key] = stamp, module
        cache.pop(name.removeprefix("energy_"), None)
    return cache[key][1]


def plan(people, root, stores, cache, *, repair=False, active_actors=()):
    members = {p["agent"]: p for p in people}
    damaged = {}
    history = receipt_index(root, members, quarantine=damaged)
    groups = defaultdict(list)
    for p in people:
        groups[p["port"]].append(p)
    installed, faults = {}, {"receipt-" + who: what for who, what in damaged.items()}
    present, seated, withdrawn, rounds = set(), set(), set(), {}
    for port, group in groups.items():
        try:
            entered, current, left, turns = public_participants(group, stores, cache.setdefault("acts", {}))
            present.update(entered)
            seated.update(current)
            withdrawn.update(left)
            rounds.update(turns)
        except FAULTS as exc:
            faults["home-record-" + str(port)] = type(exc).__name__
    blocked, uncertain, provider_pending, jobs = Counter(), set(damaged), set(), []
    refusal_times, success_times = [], []
    for who, receipts in history.items():
        for path, receipt in receipts.items():
            if receipt["state"] in {"submitted", "needs reconciliation"}:
                try:
                    restored = repair and who not in active_actors and reconcile(path, receipt, members[who], stores=stores, root=root)
                except FAULTS as exc:
                    restored = False
                    faults["reconciliation-" + who] = type(exc).__name__
                if restored:
                    receipts[path] = read(path)
                else:
                    uncertain.add(who)
                    snapshot = path.parent / "recovery-status.json"
                    if snapshot.exists():
                        failed = read(snapshot).get("agents", {}).get(who, {})
                        if (failed.get("state") == "failed" and isinstance(failed.get("error"), dict)
                                and failed["error"].get("codexErrorInfo") == "usageLimitExceeded" and failed.get("ended")):
                            refusal_times.append(failed["ended"])
                    if receipt["state"] == "submitted" and (who in active_actors or
                            host_alive(receipt.get("hostPid")) and host_alive(receipt.get("sessionPid"))):
                        p = members[who]
                        if provider_lifecycle(path.parent, who, p["model"], p["provider"]) != "ended":
                            provider_pending.add(who)
            elif repair and receipt.get("protectedMutations"):
                try:
                    from energy_reconciliation import settle
                    if settle(path, receipt, members[who], stores, root):
                        receipts[path] = read(path)
                except FAULTS as exc:
                    faults["reconciliation-" + who] = type(exc).__name__
            current = receipts[path]
            if current["state"] == "completed":
                success_times.append(current["submitted"])
            elif current["state"] == "subscription refused":
                refusal_times.append(current["ended"])
    def append(result):
        job, reason = result
        if job:
            jobs.append(job)
        elif reason:
            blocked[reason] += 1
    protected = {who: sorted({(m["community"], m["kind"]) for r in receipts.values()
                              for m in r.get("protectedMutations", [])})
                 for who, receipts in history.items() if any(r.get("protectedMutations") for r in receipts.values())}
    leaving = set()
    for p in people:
        who = p["agent"]
        if who not in rounds:
            continue
        if who in seated - uncertain:
            try:
                from energy_home_exit import opportunity
                task = opportunity(p, history[who], stores, root, cache.setdefault("acts", {}), advance=repair, pending=leaving)
                if task:
                    append(role_job(root, "deliberation", p, task, history[who], rounds[who]))
            except FAULTS as exc:
                faults["exit-" + who] = type(exc).__name__
        elif who not in present and who not in uncertain:
            append(opening_job(root, p, history[who], rounds[who]))
        elif who in present - seated - withdrawn - uncertain:
            if (p["community"], "apply") in protected.get(who, ()):
                blocked["prior home application awaiting transport reconciliation"] += 1
                continue
            application = {"key":"unfilled-enquirer-position", "id":"enquire-"+who}
            for receipt in history[who].values():
                settlement = receipt.get("settledAtCutover", [])
                for row in ([settlement] if isinstance(settlement, dict) else settlement):
                    if (row.get("kind") == "apply" and row.get("community", p["community"]) == p["community"]
                            and re.fullmatch(r"[0-9a-f]{64}", row.get("cutoverSeal",""))
                            and re.fullmatch(r"enquire-"+re.escape(who)+r"-after-[0-9a-f]{12}",row.get("freshApplicationId",""))):
                        application = {"key":"unfilled-enquirer-position-"+row["cutoverSeal"],"id":row["freshApplicationId"]}
            task = {"key": application["key"], "prompt": (
                "Your passport is recorded, and the current home fold shows no enquirer position. Read your "
                "credentialed briefing. If you wish to participate, POST kind 'apply' with fields "
                f"id='{application['id']}', position='enquirer', matter='energy and climate'. Verify the returned position. You may decline "
                "and end this invitation. A voluntary exit is respected.")}
            job, reason = role_job(root, "opening", p, task, history[who], rounds[who])
            if job:
                job.lane = "membership"
            append((job, reason))
    completed = Counter((who, receipt["task"]) for who, receipts in history.items() for path, receipt in receipts.items()
                        if receipt["state"] == "completed" and receipt.get("task") and not received_limit(path, members[who], task=receipt["task"]))
    delivered = set(completed)
    exhausted = {key for key, n in completed.items() if n >= 2}
    withheld = set()
    for lane, name in (("withholding", "energy_withholding"), ("deliberation", "energy_deliberation"),
                       ("manuscript", "energy_manuscript"), ("conference", "energy_conference")):
        try:
            module = planner(name, cache)
            installed[lane] = module is not None
            if not module:
                faults[lane] = "planner interface unavailable"
                continue
        except (ImportError, AttributeError, SyntaxError, *FAULTS) as exc:
            faults[lane] = type(exc).__name__
            continue
        for port, group in groups.items():
            if port in withheld or not all(p["agent"] in rounds for p in group):
                continue
            try:
                options = {"advance": repair} if lane in ("deliberation", "conference", "withholding") else {}
                lane_cache = cache.setdefault(lane, {})
                lane_cache["exhausted_tasks"] = exhausted
                lane_cache["delivered_tasks"] = delivered
                if lane == "manuscript" and callable(getattr(module, "reading", None)):
                    reading, invitations = module.reading(group, stores=stores, cache=lane_cache)
                    if reading["faults"]:
                        faults[lane + "-" + str(port)] = "public manuscript validation failed"
                        continue
                else:
                    invitations = module.pending(group, stores=stores, cache=lane_cache, **options)
                if lane == "withholding":
                    import energy_progression
                    trial = group[0]["arm"] + "-" + str(group[0]["replication"])
                    if energy_progression.withheld_trial(trial, stores):
                        withheld.add(port)
                        continue
                for person, task in invitations:
                    who = person["agent"]
                    if person != members.get(who) or person["port"] != port:
                        raise ValueError("A planner returned a participant outside this trial")
                    if who in seated - uncertain - leaving:
                        append(role_job(root, lane, person, task, history[who], rounds[who]))
            except (ImportError, AttributeError, SyntaxError, *FAULTS) as exc:
                faults[lane + "-" + str(port)] = type(exc).__name__
    notices = []
    for port in sorted({p["port"] for p in people}):
        try:
            notices.extend(recorded_requests(groups[port], stores, cache.setdefault("acts", {})))
        except FAULTS as exc:
            faults["notices-" + str(port)] = type(exc).__name__
    for p, notice in notices:
        who = p["agent"]
        if who in seated - uncertain - leaving and p["port"] not in withheld:
            run = root / "notices" / str(p["port"]) / notice["community"] / notice["seal"]
            run = dispatch.notice_attempt(run, who, lambda path: history[who].get(path, {}).get("state"))
            path = run / who / "turn.json"
            if path not in history[who] or history[who][path]["state"] == "preflight failed" and retry_ready(path, rounds[who]):
                jobs.append(Job("notice", p, run, notice=notice, home_round=rounds[who]))
    from energy_charter_origin_eligibility import origination_task
    from energy_charter_round import ORIGIN, ROUND, trial_plan
    origin_status = {"round":ROUND, "eligibleNow":0, "verifiedTrials":0, "phaseFourTrials":0, "completedOpportunities":0}
    earlier_offers = {j.person["agent"] for j in jobs if origination_task(j.key)}
    origin_recipients = set()
    for port, group in groups.items():
        if len(group) != 25 or not all(p["agent"] in rounds for p in group):
            continue
        try:
            observed, offers = trial_plan(group, history, stores=stores, cache=cache.setdefault("charter-origin", {}),
                                          leaving=leaving, damaged=damaged)
            origin_status["verifiedTrials"] += 1
            origin_status["phaseFourTrials"] += observed["state"] == "phase four open"
            origin_status["eligibleNow"] += observed["candidates"]
            origin_status["completedOpportunities"] += observed["completedOpportunities"]
            origin_recipients.update(who for who,key in cache["charter-origin"]["delivered_tasks"] if ORIGIN.fullmatch(key))
            for p, task in offers:
                who = p["agent"]
                if who in seated - uncertain - leaving - earlier_offers:
                    append(role_job(root, "manuscript", p, task, history[who], rounds[who]))
        except FAULTS as exc:
            faults["charter-origin-" + str(port)] = type(exc).__name__
    jobs = [j for j in jobs if not repeat_charter_offer(j, origin_recipients)]
    result = {"participants": len(people), "present": len(present), "enquirers": len(seated), "withdrawn": len(withdrawn),
              "charterOriginRound":origin_status,
              "withheldTrials": sorted(withheld),
              "tasks": dict(Counter(j.lane for j in jobs)),
              "blocked": dict(blocked), "unreconciled": sorted(uncertain-provider_pending),
              "providerPending": sorted(provider_pending), "externallyPending": sorted(provider_pending - set(active_actors)),
              "protectedMutations":protected,
              "planners": installed, "plannerFaults": faults,
              "lastSubscriptionRefusal": max(refusal_times, key=datetime.fromisoformat, default=None),
              "lastSuccessfulSubmission": max(success_times, key=datetime.fromisoformat, default=None),
              "receipts": dict(Counter(r["state"] for rows in history.values() for r in rows.values()))}
    from energy_household_status import overview
    result["householdPetitions"] = overview(people, stores, cache.setdefault("deliberation", {}))
    return jobs, result


def persist(root, summary, state, active=(), *, unknown=False):
    active = tuple(active)
    submitted = None
    if not unknown:
        external = set(summary.get("externallyPending", []))
        owned = {j.person["agent"] for j in active if j.receipt.is_file() and read(j.receipt).get("state") == "submitted"
                 and provider_lifecycle(j.receipt.parent, j.person["agent"], j.person["model"], j.person["provider"]) != "ended"}
        submitted = len(owned | external)
    save(root / "energy-run-status.json", {**summary, "observed": now(), "pid": os.getpid(), "state": state,
                                          "activeAssignments": [j.person["agent"] for j in active],
                                          "liveSubmitted": submitted})


def external_status(root, people):
    prior = root / "energy-run-status.json"
    summary = read(prior) if prior.exists() else {}
    damaged = {}
    by_name = {p["agent"]: p for p in people}
    history = receipt_index(root, by_name, quarantine=damaged)
    total = sum(r["state"] == "submitted" for rows in history.values() for r in rows.values())
    submitted = [r for who, rows in history.items() for path, r in rows.items() if r["state"] == "submitted"
                 and provider_lifecycle(path.parent, who, by_name[who]["model"], by_name[who]["provider"]) != "ended"]
    checked = [r for r in submitted if r.get("hostPid") and r.get("sessionPid")]
    observed = [r["agent"] for r in checked if host_alive(r["hostPid"]) and host_alive(r["sessionPid"])]
    save(prior, {**summary, "observed": now(), "pid": os.getpid(), "state": "another dispatcher owns the cohort",
                 "activeAssignments": sorted(observed), "liveSubmitted": len(observed) if len(checked) == len(submitted) else None,
                 "submittedReceipts": total, "providerEndedAwaitingGateway": total - len(submitted),
                 "unverifiedSessionPids": len(submitted) - len(checked),
                 "invalidExternalReceipts": sorted(damaged)})


async def run_wave(jobs, root, summary, checked, *, refill=None, cap=4):
    async def one(j):
        p = j.person
        target = target_for(p, conference=j.conference)
        identity = (p["port"], target.community)
        if identity not in checked:
            await asyncio.to_thread(dispatch.verify_node, p, target, timeout=5)
            checked.add(identity)
        if (root / DRAIN).exists():
            return
        j.receipt.parent.mkdir(parents=True, exist_ok=True)
        save(j.receipt.parent / "scheduler.json", {"lane": j.lane, "homeRound": j.home_round, "at": now()})
        await dispatch.run_one(p, j.run, j.conference, j.notice, guidance=j.prompt or None, task=j.key or None)
    active = {asyncio.create_task(one(j)): j for j in jobs}
    failures = {}
    ended = set()
    next_scan = 0
    try:
        while active:
            draining = (root / DRAIN).exists()
            persist(root, summary, "draining active turns" if draining else "working", active.values())
            done, _ = await asyncio.wait(active, timeout=12, return_when=asyncio.FIRST_COMPLETED)
            for task in done:
                j = active.pop(task)
                ended.add(j.receipt)
                try:
                    task.result()
                except FAULTS as exc:
                    failures[j.person["agent"]] = type(exc).__name__
            if (active and len(active) < cap and refill and not (root / DRAIN).exists()
                    and asyncio.get_running_loop().time() >= next_scan):
                # A slow participant owns one slot. Its peers can use each other slot as it opens.
                try:
                    extra = await refill(list(active.values()), ended, cap-len(active))
                    for j in extra:
                        active[asyncio.create_task(one(j))] = j
                except FAULTS as exc:
                    summary["refillFault"] = type(exc).__name__
                next_scan = asyncio.get_running_loop().time() + 25
    finally:
        # Retain the cohort lock through every submitted turn even if the observation or reporter fails.
        if active:
            await asyncio.gather(*active, return_exceptions=True)
    return failures


async def supervise(people, root, stores, cap, interval, destination):
    cursor, cache, checked = 0, {}, set()
    versions = source_versions()
    prior = root / "energy-run-status.json"
    if prior.exists() and read(prior).get("state") == "edition and run archived":
        return
    while True:
        progress = False
        if (root / DRAIN).exists():
            persist(root, read(prior) if prior.exists() else {}, "drained and exited")
            return
        if source_versions() != versions:
            persist(root, read(prior) if prior.exists() else {}, RELOAD)
            return RELOAD
        try:
            with dispatcher_locks(root, ["energy-cohort"]):
                jobs, result = await asyncio.to_thread(plan, people, root, stores, cache, repair=True)
                result["lastSuccessfulObservation"] = now()
                module = cache.get(("module", "energy_manuscript"), (None, None))[1]
                substantive = any(j.lane != "notice" for j in jobs)
                if (module and not substantive and result["present"] == len(people)
                        and not result["unreconciled"] and not result["providerPending"] and not result["plannerFaults"]):
                    edition = module.edition(people, stores=stores, cache=cache.setdefault("manuscript", {}))
                    if (edition["complete"] or edition.get("all_withheld")) and not edition.get("faults"):
                        from energy_archive import archive_run
                        module.export(people, destination, stores=stores, cache=cache["manuscript"])
                        archived = archive_run(people, destination, stores=stores, cache=cache["manuscript"])
                        persist(root, {**result, "edition": str(destination), "archive": archived}, "edition and run archived")
                        return
                gate = await allowance(root, result) if jobs else {"slots": 4}
                result["subscription"] = gate
                # A quiet queue can still conceal a disconnected community.
                unavailable = await responsive_trials(people, checked=checked)
                result["unreachableTrials"] = unavailable
                free = max(0, min(cap,gate["slots"]) - len(result["providerPending"]))
                wave = [] if (root / DRAIN).exists() else fair_wave([j for j in jobs if j.person["port"] not in unavailable], free, cursor)
                if wave:
                    async def refill(active, ended, vacancies):
                        nonlocal cursor
                        if source_versions() != versions:
                            return []
                        people_busy = {j.person["agent"] for j in active}
                        options, refreshed = await asyncio.to_thread(plan, people, root, stores, cache, repair=True, active_actors=people_busy)
                        if refreshed.get("lastSubscriptionRefusal") and (
                            not refreshed.get("lastSuccessfulSubmission") or
                            datetime.fromisoformat(refreshed["lastSubscriptionRefusal"]) >=
                            datetime.fromisoformat(refreshed["lastSuccessfulSubmission"])):
                            result.update(refreshed)
                            return []
                        unavailable = await responsive_trials(people, checked=checked)
                        refreshed["unreachableTrials"] = unavailable
                        refreshed["lastSuccessfulObservation"] = now()
                        homes_busy = {(j.person["port"], CONFERENCE if j.conference else j.person["community"]) for j in active}
                        eligible = [j for j in options if j.receipt not in ended and j.person["agent"] not in people_busy
                                    and j.person["port"] not in unavailable
                                    and (j.person["port"], CONFERENCE if j.conference else j.person["community"]) not in homes_busy]
                        result.update(refreshed)
                        cursor += 1
                        external = set(refreshed["providerPending"]) - people_busy
                        return fair_wave(eligible, min(vacancies, max(0, cap-len(people_busy)-len(external))), cursor)
                    failures = await run_wave(wave, root, result, checked, refill=refill, cap=cap)
                    if failures:
                        result["turnFaults"] = failures
                    cursor += 1
                    progress = len(failures) < len(wave)
                    persist(root, result, "checking community records")
                else:
                    if unavailable:
                        state = "trial gateway unavailable"
                    elif not gate["slots"]:
                        state = "waiting for subscription capacity"
                    else:
                        state = "waiting for community records"
                    persist(root, result, state)
        except FAULTS as exc:
            # A lock held by another dispatch or an unavailable node is recoverable and never licenses a second turn.
            if isinstance(exc, RuntimeError) and isinstance(exc.__cause__, OSError) and "energy-cohort dispatcher" in str(exc):
                external_status(root, people)
            else:
                prior = root / "energy-run-status.json"
                last = read(prior) if prior.exists() else {}
                persist(root, {**last, "reason": type(exc).__name__, "diagnostic": str(exc)[:220]},
                        "observation deferred", unknown=True)
        if not (root / DRAIN).exists():
            await asyncio.sleep(1 if progress else interval)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--status", action="store_true", help="Read the current plans and the latest supervisor observation.")
    mode.add_argument("--watch", action="store_true", help="Continuously advance eligible community turns and export a verified edition.")
    mode.add_argument("--drain", action="store_true", help="Stop new assignments and let subscribed turns finish before the supervisor exits.")
    parser.add_argument("--resume", action="store_true", help="Clear a prior drain only after a new --watch owns the supervisor lock.")
    parser.add_argument("--max-active", type=int, choices=range(1, 5), default=4)
    parser.add_argument("--interval", type=int, default=45)
    parser.add_argument("--destination", type=Path, default=PUBLICATION)
    args = parser.parse_args()
    if args.resume and not args.watch:
        parser.error("--resume accompanies --watch.")
    if args.interval < 1:
        parser.error("Use a positive polling interval.")
    root, stores = dispatch.ROOT, dispatch.STORES
    if args.drain:
        root.mkdir(parents=True, exist_ok=True)
        save(root / DRAIN, {"requested":now()})
        print(json.dumps({"drainRequested":True}))
        return
    people = roster()
    validate_roster(people)
    api.ENGINE.keep(1)
    if args.status:
        _, result = plan(people, root, stores, {})
        saved = root / "energy-run-status.json"
        print(json.dumps({**result, "monitor": read(saved) if saved.exists() else None}, ensure_ascii=False))
    else:
        root.mkdir(parents=True, exist_ok=True)
        with dispatcher_locks(root, ["energy-run-supervisor"]):
            if args.resume:
                status = root / "energy-run-status.json"
                if status.exists() and read(status).get("state") == "drained and exited":
                    persist(root, read(status), "starting dispatcher")
                (root / DRAIN).unlink(missing_ok=True)
            finished = asyncio.run(supervise(people, root, stores, args.max_active, args.interval, args.destination))
        if finished == RELOAD and not (root / DRAIN).exists():
            # Re-open all module imports after every active turn and both locks have finished.
            # A late human maintenance drain must survive the handover.
            argv = [sys.executable, "-B", "-u", *[a for a in sys.argv if a != "--resume"]]
            if os.name == "nt":
                argv = [subprocess.list2cmdline([a]) for a in argv]
            os.execv(sys.executable, argv)


if __name__ == "__main__":
    main()
