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

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "api/python"))
from energy_roster import COMMUNITIES, CONFERENCE, TITLE, roster
from science import communities as api

RECENT_LIMIT = 40
TRIAL_RECENT_LIMIT = 12
COMMUNITY_RECENT_LIMIT = 3


def verified_acts(path, allowed, cache):
    raw = json.loads(path.read_bytes())
    if raw["name"] != path.parent.name:
        raise ValueError("Community identity mismatch")
    record, seals = raw["record"], raw["seals"]
    signature = hashlib.sha256(json.dumps([allowed, raw["constitution"], record, seals], sort_keys=True).encode()).digest()
    cached = cache.get(path)
    if cached and cached[0] == signature:
        return cached[1]
    replay = api.run(raw["constitution"], [], record, seals=seals)
    if len(seals) != len(record) or not replay.get("replays") or replay["head"]["size"] != len(record):
        raise ValueError("Community replay failed")
    valid = {p["id"] for p in replay["state"]["declared"]
             if p["kind"] == "operative" and p.get("controller") == "author" and p["id"].startswith("author/")
             and p["id"][7:] in allowed and allowed[p["id"][7:]] == p.get("provider")}
    collected = [(n, act["author"][7:], act["kind"], act.get("when", "")) for n, act in enumerate(record, 1)
                 if act["author"] in valid]
    cache[path] = signature, collected
    return collected


def build_energy(run, stores, *, people=None, cache=None):
    people = roster() if people is None else people
    cache = {} if cache is None else cache
    rows = {}
    trials = {}
    for person in people:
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
        trial.update(communities=communities, recentActs=[])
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
                acts = verified_acts(path, allowed, cache)
            except (OSError, KeyError, ValueError, RuntimeError, TypeError):
                trial["faults"] += 1
                community["status"] = "unverified"
                continue
            community.update(status="verified", acts=len(acts), actors=len({agent for _, agent, _, _ in acts}))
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
            if state not in {"completed", "submitted", "needs reconciliation", "preflight failed"}:
                raise ValueError("Unknown receipt")
            if state == "completed" and (not data.get("submitted") or not data.get("ended") or not data.get("session")):
                raise ValueError("Incomplete provider turn receipt")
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
    return {"title": TITLE, "asOf": datetime.now(timezone(timedelta(hours=9))).isoformat(timespec="seconds"),
            "status": status, "roster": len(rows), "providers": providers, "turns": counts, "acts": confirmed,
            "actors": sum(r["acts"] > 0 for r in rows.values()), "faults": faults, "invalidReceipts": invalid,
            "trials": list(trials.values()), "agents": list(rows.values()), "recentActs": nlargest(RECENT_LIMIT, recent, key=chronology)}


class EnergyMonitor:
    def __init__(self, run, stores):
        self.run, self.stores = run, stores
        self.cache, self.last = {}, None
        self.next = 0
        self.lock = Lock()

    def read(self):
        with self.lock:
            if time.monotonic() >= self.next:
                self.last = json.dumps(build_energy(self.run, self.stores, cache=self.cache), ensure_ascii=False).encode()
                self.next = time.monotonic() + 5
            return self.last
