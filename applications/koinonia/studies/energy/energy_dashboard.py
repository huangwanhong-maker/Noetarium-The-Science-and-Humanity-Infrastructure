"""Public, read-only Book 2 overview from subscription receipts and replayed participant acts."""

from collections import Counter
from datetime import datetime, timedelta, timezone
import hashlib
from heapq import nlargest
import json
from operator import itemgetter
from pathlib import Path
import sys
from threading import Lock
import time

sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "api/python"))
from energy_roster import COMMUNITIES, CONFERENCE, TITLE, roster
from koinonia.energy_phase_access import STUDY, allocation, document, require
from science import archive, communities as api

RECENT_LIMIT = 40
TRIAL_RECENT_LIMIT = 12
COMMUNITY_RECENT_LIMIT = 3


def provider_lifecycle(folder, name, model, provider):
    """Read the provider's identified turn, independently of the local transport and host PID."""
    try:
        snapshot = folder / "recovery-status.json"
        if snapshot.is_file():
            agent = json.loads(snapshot.read_bytes())["agents"][name]
        else:
            # Earlier hosts flushed lifecycle events immediately and wrote the summary only on exit.
            people = json.loads((folder / "roster.json").read_bytes())
            if len(people) != 1 or people[0].get("agent") != name or people[0].get("provider") != provider:
                return "unverified"
            agent = {"provider": provider}
            for line in (folder / "recovery-events.jsonl").read_bytes().splitlines():
                event = json.loads(line)
                if event.get("agent") != name:
                    return "unverified"
                if event.get("state") == "starting-turn":
                    agent = {"provider": provider}
                for key in ("thread_id", "turn_id", "resolved_model", "state", "ended"):
                    if key in event:
                        agent[key] = event[key]
        if (isinstance(agent, dict) and agent.get("thread_id") and agent.get("turn_id") and agent.get("resolved_model") == model
                and agent.get("provider") == provider):
            if agent.get("ended") and agent.get("state") in ("completed", "failed", "interrupted", "cancelled"):
                return "ended"
            if agent.get("state") in ("working", "dispatched", "waiting"):
                return "started"
    except (OSError, KeyError, TypeError, ValueError):
        pass
    return "unverified"


def verified_acts(path, allowed, cache):
    raw = json.loads(path.read_bytes())
    if raw["name"] != path.parent.name:
        raise ValueError("Community identity mismatch")
    record, seals = raw["record"], raw["seals"]
    journal = raw.get("journal")
    conduct_fault = archive.first_journal_fault(journal) if isinstance(journal, list) else 1
    # Native replay retains insertion order inside structured act fields.
    signature = hashlib.sha256(json.dumps([allowed, raw["constitution"], record, seals]).encode()).digest()
    cached = cache.get(path)
    if cached and cached[0] == signature:
        return cached[1], conduct_fault
    replay = api.run(raw["constitution"], [], record, seals=seals)
    if len(seals) != len(record) or not replay.get("replays") or replay["head"]["size"] != len(record):
        raise ValueError("Community replay failed")
    valid = {p["id"] for p in replay["state"]["declared"]
             if p["kind"] == "operative" and p.get("controller") == "author" and p["id"].startswith("author/")
             and p["id"][7:] in allowed and allowed[p["id"][7:]] == p.get("provider")}
    collected = [(n, act["author"][7:], act["kind"], act.get("when", "")) for n, act in enumerate(record, 1)
                 if act["author"] in valid]
    cache[path] = signature, collected
    return collected, conduct_fault


def study_phase(stores, trial, founding):
    """Read only the registered allocation, release pointer and public closure certificates."""
    from energy_progression import roots
    from energy_withholding import CLOSE, previous_seal
    _, _, registration = allocation(STUDY, trial)
    require(founding.get("registration seal") == registration, "Unverified trial registration.")
    compartments, verifier = roots(stores)
    folder = compartments / trial
    marker = verifier / trial / "active.json"
    active = document(marker) if marker.is_file() else None
    phase = 1
    seal = registration
    if active is not None:
        require(active["trial"] == trial and active["registration"] == registration
                and type(active["phase"]) is int and 2 <= active["phase"] <= 5, "Unverified trial release.")
        phase = active["phase"]
        seal = previous_seal(trial, stores, phase, registration)
        require(active["closure"] == seal, "The release differs from its closure chain.")
    result = {"phase": phase, "status":"active", "seal":seal}
    closed, withheld = folder/"phase-five-closure.json", folder/"trial-withdrawal.json"
    if closed.is_file() or withheld.is_file():
        require(not (closed.is_file() and withheld.is_file()), "Contradictory trial closures.")
        withdrawal = withheld.is_file()
        event = document(withheld if withdrawal else closed)
        note = json.loads(event["note"])
        kind = "trial closed without publication" if withdrawal else "phase 5 closed"
        require(event["what"] == kind and event["about"] == trial and event["seal"] == archive.seal(seal, event)
                and note["registration"] == registration, "Unverified trial closure.")
        if withdrawal:
            require(note["phase"] == phase and note["previous"] == seal and note["reason"] == CLOSE
                    and set(note["communities"]) == set(COMMUNITIES), "Incomplete trial withdrawal certificate.")
        else:
            require(phase == 5, "Incomplete final closure chain.")
        result.update(status="withheld" if withdrawal else "closed", seal=event["seal"])
    return result


def build_energy(run, stores, *, people=None, cache=None):
    people = {p["agent"]:p for p in (roster() if people is None else people)}
    cache = {} if cache is None else cache
    rows = {}
    trials = {}
    for person in people.values():
        name = person["agent"]
        trial = f"{person['arm']}-{person['replication']}"
        rows[name] = {"id": name, "provider": person["provider"], "role": person["role"], "trial": trial, "port": person["port"],
                      "home": person["community"], "leader": person["convener"] and person["model"] == "gpt-6.2-astra",
                      "model": person["model"], "turns": Counter(), "acts": 0, "lastAct": "", "latestAct": None, "lastTurn": ""}
        trials.setdefault(trial, {"id": trial, "port": person["port"], "people": [], "registered": 0, "acts": 0,
                                  "missing": 0, "faults": 0})["people"].append(name)
    recent = []
    # The node assigns UTC timestamps and local act numbers. Other keys only break ties between independent chronicles.
    chronology = itemgetter("when", "trial", "community", "n")
    for trial in trials.values():
        communities = [{"id": name, "status": "missing", "acts": None, "actors": None, "recentActs": []} for name in COMMUNITIES]
        trial.update(communities=communities, recentActs=[], study={"phase":None,"status":"unverified"},
                     proposals=None, votes=None)
        folder = stores / trial["id"]
        receipt = folder / "book-two-founding.json"
        if receipt.is_file():
            try:
                data = json.loads(receipt.read_bytes())
                expected_url = f"http://127.0.0.1:{trial['port']}/"
                if (data.get("url") != expected_url or data.get("scope") != "energy and climate"
                        or f"{data['arm']}-{data['replicate']}" != trial["id"]):
                    raise ValueError("Trial identity mismatch")
                trial["registered"] = sum(ent["verification"]["status"] == "current" and ent["registry entry"]["status"] == "listed"
                                          for name, ent in data["registry"].items() if name in COMMUNITIES)
            except (KeyError, ValueError, OSError, TypeError):
                trial["faults"] += 1
                for community in communities:
                    community["status"] = "unverified"
                continue
        else:
            trial["missing"] = len(COMMUNITIES)
            continue
        try:
            trial["study"] = study_phase(stores, trial["id"], data)
        except (OSError, ValueError, KeyError, TypeError):
            trial["faults"] += 1
        allowed = {name: rows[name]["provider"] for name in trial["people"]}
        if (folder / "communities" / CONFERENCE / "hosted.json").is_file():
            communities.append({"id": CONFERENCE, "status": "missing", "acts": None, "actors": None, "recentActs": []})
        trial_recent = []
        for community in communities:
            path = folder / "communities" / community["id"] / "hosted.json"
            if not path.is_file():
                trial["missing"] += 1
                continue
            try:
                acts, conduct_fault = verified_acts(path, allowed, cache)
            except (OSError, KeyError, ValueError, RuntimeError, TypeError):
                trial["faults"] += 1
                community["status"] = "unverified"
                continue
            community.update(status="verified", acts=len(acts), actors=len({agent for _, agent, _, _ in acts}))
            trial["proposals"] = (trial["proposals"] or 0) + sum(kind == "propose" for _, _, kind, _ in acts)
            trial["votes"] = (trial["votes"] or 0) + sum(kind == "vote" for _, _, kind, _ in acts)
            if conduct_fault is not None:
                community["firstJournalFault"] = conduct_fault
                trial["faults"] += 1
            trial["acts"] += len(acts)
            events = []
            for number, name, kind, when in acts:
                event = {"agent": name, "kind": kind, "n": number, "when": when,
                         "community": community["id"], "trial": trial["id"]}
                row = rows[name]
                row["acts"] += 1
                if row["latestAct"] is None or chronology(event) > chronology(row["latestAct"]):
                    row.update(lastAct=kind, latestAct=event)
                events.append(event)
            community["recentActs"] = events[-COMMUNITY_RECENT_LIMIT:][::-1]
            trial_recent.extend(nlargest(RECENT_LIMIT, events, key=chronology))
        newest = nlargest(RECENT_LIMIT, trial_recent, key=chronology)
        trial["recentActs"] = newest[:TRIAL_RECENT_LIMIT]
        recent.extend(newest)
    counts = Counter()
    lifecycles = Counter()
    latest = {}
    invalid = 0
    for p in run.rglob("turn.json") if run.exists() else []:
        try:
            data = json.loads(p.read_bytes())
            name = p.parent.name
            row = rows[name]
            if (data["agent"] != name or data["provider"] != row["provider"] or data["node"] != f"http://127.0.0.1:{row['port']}"
                    or data.get("community") not in (*COMMUNITIES, CONFERENCE)):
                raise ValueError("Receipt identity mismatch")
            state = data.get("state")
            if state not in {"completed", "submitted", "needs reconciliation", "preflight failed", "subscription refused"}:
                raise ValueError("Unknown receipt")
            if state == "completed" and (not data.get("submitted") or not data.get("ended") or not data.get("session")):
                raise ValueError("Incomplete provider turn receipt")
            if state == "subscription refused":
                from energy_reconciliation import reconcile_usage_limit
                if not reconcile_usage_limit(p,data,people[name],persist=False):
                    raise ValueError("Incomplete subscription refusal evidence")
            if state in ("submitted", "needs reconciliation"):
                lifecycles[provider_lifecycle(p.parent, name, row["model"], row["provider"])] += 1
            row["turns"][state] += 1
            counts[state] += 1
            when = data.get("ended") or data.get("submitted") or ""
            if name not in latest or when >= latest[name]:
                latest[name] = when
                row["lastTurn"] = state
        except (OSError, KeyError, ValueError, TypeError):
            invalid += 1
    confirmed = sum(t["acts"] for t in trials.values())
    faults = sum(t["faults"] for t in trials.values()) + invalid
    submitted = counts["submitted"] + counts["needs reconciliation"]
    if counts["completed"] or confirmed:
        status = "Participation recorded"
    elif submitted:
        status = "Awaiting confirmed provider results"
    elif counts["subscription refused"]:
        status = "Subscription refused"
    elif faults or counts["preflight failed"]:
        status = "Check run records"
    else:
        status = "Not started"
    providers = {}
    for row in rows.values():
        group = providers.setdefault(row["provider"], {"roster": 0, "completed": 0, "registeredActors": 0})
        group["roster"] += 1
        group["completed"] += row["turns"]["completed"]
        group["registeredActors"] += row["acts"] > 0
    phase_counts = Counter(str(t["study"]["phase"]) if t["study"]["status"] == "active" else t["study"]["status"]
                           for t in trials.values())
    return {"title": TITLE, "asOf": datetime.now(timezone(timedelta(hours=9))).isoformat(timespec="seconds"),
            "phaseCounts":phase_counts,
            "status": status, "roster": len(rows), "providers": providers, "turns": counts, "providerLifecycle": lifecycles, "acts": confirmed,
            "actors": sum(r["acts"] > 0 for r in rows.values()), "faults": faults, "invalidReceipts": invalid,
            "trials": list(trials.values()), "agents": list(rows.values()), "recentActs": nlargest(RECENT_LIMIT, recent, key=chronology)}


def overnight_reading(run, observed_at):
    """Publish the supervisor's aggregate counts and age without exposing its internal diagnostics."""
    path = run / 'overnight-status.json'
    try:
        data = json.loads(path.read_bytes())
        observed = datetime.fromisoformat(data['observed'])
        if observed.tzinfo is None:
            return None
        age = (observed_at - observed).total_seconds()
        states = {'Provider result pending', 'Receipt reconciliation required', 'Dispatch preflight fault', 'Recoverable opening presentations',
                  'Presentation repair requires inspection', 'Invitations awaiting OpenAI', 'Invitations awaiting Anthropic', 'Eligible requests exhausted',
                  'Observation incomplete'}
        pending = data.get('pendingInvitations') or {}
        completion = data.get('completion')
        def count(value):
            return value if type(value) is int and value >= 0 else None
        return {'observed': observed.isoformat(), 'fresh': 0 <= age <= 300,
                'state': data['state'] if data['state'] in states else 'Monitoring book progress',
                'completion': completion if completion in ('unfinished: no conference founded', 'closure not verified') else None,
                'conferencesObserved': count(data.get('conferencesObserved')),
                'pendingInvitations': {k: count(pending.get(k)) for k in ('openai', 'anthropic')},
                'recoverablePresentations': count(data.get('recoverablePresentations'))}
    except (OSError, ValueError, KeyError, TypeError, AttributeError):
        return None


def dispatch_reading(run, observed_at, counts, lifecycle):
    path = run / "energy-run-status.json"
    if not path.exists():
        return None
    try:
        data = json.loads(path.read_bytes())
        observed = datetime.fromisoformat(data["observed"])
        seconds = (observed_at - observed).total_seconds()
        state = data["state"]
        active = counts.get("submitted", 0)
        subscription = {}
        from energy_household_status import public_summary, trial_groups
        raw_petitions = data.get("householdPetitions")
        household = (public_summary(raw_petitions["trials"],trial_groups(roster()))
                     if isinstance(raw_petitions,dict) and isinstance(raw_petitions.get("trials"),dict) else None)
        round_status = data.get("charterOriginRound")
        charter_round = None
        if isinstance(round_status, dict) and round_status.get("round") == "charter-origin-1":
            limits = {"eligibleNow":200, "completedOpportunities":200, "verifiedTrials":8, "phaseFourTrials":8}
            if (all(type(round_status.get(k)) is int and 0 <= round_status[k] <= limit for k, limit in limits.items())
                    and round_status["phaseFourTrials"] <= round_status["verifiedTrials"]):
                charter_round = {k: round_status[k] for k in limits}
        if state == "waiting for subscription capacity":
            stamp = data.get("subscription")
            next_check = stamp.get("nextCheck") if isinstance(stamp,dict) else None
            if isinstance(next_check,str):
                try:
                    when = datetime.fromisoformat(next_check)
                    if when.tzinfo is not None:
                        subscription["nextCheck"] = when.astimezone(timezone.utc).isoformat()
                except ValueError:
                    pass
        elif lifecycle.get("ended") and not lifecycle.get("started") and not lifecycle.get("unverified"):
            state = "Model turns ended. Community receipts are being reconciled"
        elif state == "observation deferred":
            state = "Opening dispatcher has the four slots" if active and "owns its lock" in data.get("diagnostic", "") else "Checking dispatcher availability"
        elif state in ("edition exported", "edition and run archived"):
            state = "Edition and run archived" if state.endswith("archived") else "Edition exported"
        elif state in ("drained and exited", "draining active turns"):
            state = "Dispatcher drained for maintenance" if state == "drained and exited" else "Finishing active turns for maintenance"
        elif active:
            state = "Awaiting provider or community receipts"
        elif (state == "waiting for community records" and data.get("liveSubmitted") == 0
              and data.get("tasks") == {} and data.get("plannerFaults") == {}
              and data.get("providerPending") == [] and data.get("unreconciled") == [] and not data.get("blocked")):
            if charter_round and charter_round["eligibleNow"]:
                state = "Eligible members await optional charter invitations"
            elif household and household["verifiedOutstanding"]:
                state = "No eligible model assignments. Household petitions remain open"
            elif not household or household["outstanding"] is None:
                state = "No eligible model assignments. Household petition status is incomplete"
            else:
                state = "No eligible assignments. Watching for new community decisions"
        else:
            state = "Checking for eligible community work"
        tasks = data.get("tasks", {})
        return {"observed": observed.isoformat(), "fresh": 0 <= seconds <= 300, "state": state,
                **({"householdPetitions":household} if household is not None else {}),
                **({"charterOriginRound":charter_round} if charter_round is not None else {}),
                **({"subscription":subscription} if subscription else {}),
                "submitted": active, "tasks": {k: v for k, v in tasks.items() if k in
                ("opening", "membership", "deliberation", "manuscript", "notice", "conference") and type(v) is int and v >= 0}}
    except (OSError, KeyError, ValueError, TypeError, AttributeError):
        return None


def published_pdf(directory):
    pointer = directory / "final-edition.json"
    if not pointer.is_file():
        return None
    receipt = json.loads(pointer.read_bytes())
    version = receipt["version"]
    if not isinstance(version, str) or len(version) != 64 or any(c not in "0123456789abcdef" for c in version):
        raise ValueError("Invalid edition digest")
    folder = directory / version
    if folder.resolve().parent != directory.resolve():
        raise ValueError("Edition outside publication directory")
    manifest = folder / "edition.json"
    if manifest.is_symlink() or hashlib.sha256(manifest.read_bytes()).hexdigest() != version:
        raise ValueError("Edition manifest disagrees with publication receipt")
    if receipt.get("book") is False and receipt.get("pdf") is None:
        return None
    pdf = folder / "book.pdf"
    if pdf.is_symlink() or hashlib.sha256(pdf.read_bytes()).hexdigest() != receipt["pdf_sha256"]:
        raise ValueError("Book differs from its verified publication receipt")
    return pdf


class EnergyMonitor:
    def __init__(self, run, stores):
        self.run, self.stores = run, stores
        self.cache, self.last = {}, None
        self.next = 0
        self.lock = Lock()

    def read(self):
        with self.lock:
            if time.monotonic() >= self.next:
                reading = build_energy(self.run, self.stores, cache=self.cache)
                clock = datetime.now(timezone.utc)
                reading['dispatcher'] = dispatch_reading(self.run, clock, reading["turns"], reading["providerLifecycle"])
                try:
                    reading['bookAvailable'] = published_pdf(STUDY / "edition") is not None
                except (OSError, KeyError, ValueError):
                    reading['bookAvailable'] = None
                reading['overnight'] = overnight_reading(self.run, clock) if not reading['dispatcher'] else None
                self.last = json.dumps(reading, ensure_ascii=False).encode()
                self.next = time.monotonic() + 5
            return self.last
