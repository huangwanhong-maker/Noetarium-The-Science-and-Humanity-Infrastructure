"""Read a terminal Codex turn and protect an unanswered community mutation across fresh turns."""

from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "api/python"))
from energy_progression import save as keep
from energy_roster import CONFERENCE, target_for
from koinonia.dispatch.client import coordination_notice
from koinonia.dispatch.host import save
from koinonia.dispatch.transport import LoggedCommunity
from science import communities as api


HEX = re.compile("[0-9a-f]{64}")
RID = re.compile("[0-9a-f]{32}")
UNKNOWN = "Local node or storage did not answer. Check the item state before retrying a mutation."


def require(ok):
    if not ok:
        raise ValueError("Incomplete or inconsistent provider and transport evidence.")


def lines(path):
    return [json.loads(s) for s in path.read_text(encoding="utf-8").splitlines()]


def time(value):
    t = datetime.fromisoformat(value)
    require(t.tzinfo is not None)
    return t


def usage_limit_evidence(path, original, person):
    folder, name = path.parent, person["agent"]
    receipt = json.loads(original)
    target = target_for(person, conference=receipt["community"] == CONFERENCE)
    require(path.name == "turn.json" and folder.name == name and receipt["agent"] == name
            and receipt["provider"] == person["provider"] == "openai" and receipt["community"] == target.community
            and receipt["node"] == target.origin and HEX.fullmatch(receipt.get("prompt_sha256", ""))
            and type(receipt.get("before")) is int and receipt["before"] >= 0
            and type(receipt.get("hostPid")) is int and type(receipt.get("sessionPid")) is int
            and min(receipt["hostPid"], receipt["sessionPid"]) > 0 and receipt["hostPid"] != receipt["sessionPid"]
            and not any(k in receipt for k in ("acts","protectedMutations","unattributedActs","session","ended")))
    if receipt["state"] == "submitted":
        from koinonia.dispatch_waits import host_alive
        require(not host_alive(receipt["hostPid"]) and not host_alive(receipt["sessionPid"]))
    else:
        require(receipt["state"] == "needs reconciliation")
    empty_directories = ["io-log", "request-state", "wait-state", "workdir"]
    for name_on_disk in empty_directories:
        directory = folder / name_on_disk
        require(directory.is_dir() and not directory.is_symlink() and not any(directory.iterdir()))
    filenames = ["roster.json","recovery-status.json","recovery-events.jsonl"]
    if "task" in receipt:
        filenames.append("scheduler.json")
    documents = {n:(folder / n).read_bytes().decode("utf-8") for n in filenames}
    require(json.loads(documents["roster.json"]) == [person])
    if "task" in receipt:
        lane = json.loads(documents["scheduler.json"])["lane"]
        if lane == "membership":
            lane = "opening"
        require(lane in ("opening","notice","manuscript","deliberation","conference","withholding"))
        key = hashlib.sha256((lane + "\0" + receipt["task"] + "\0" + name).encode()).hexdigest()[:32]
        require(folder.parent.name.isascii() and folder.parent.name.isdigit() and int(folder.parent.name) > 0
                and folder.parent.parent.name == key and folder.parent.parent.parent.name == "tasks")
    snapshot = json.loads(documents["recovery-status.json"])
    require(snapshot["counts"] == {"failed":1} and set(snapshot["agents"]) == {name} and snapshot["pid"] == receipt["hostPid"])
    actor = snapshot["agents"][name]
    require(all(actor.get(k) == v for k,v in person.items()) and actor.get("state") == "failed"
            and actor["resolved_model"] == person["model"] and actor["turn_id"] == actor["completed_turn"]
            and all(isinstance(actor[k], str) and actor[k] for k in ("thread_id","turn_id"))
            and set(actor) <= set(person) | {"state","error","provider_error","thread_id","turn_id",
                "completed_turn","dispatched_at","resolved_model","ended"})
    error = actor["error"]
    require(isinstance(error, dict) and error.get("codexErrorInfo") == "usageLimitExceeded"
            and isinstance(error.get("message"),str) and bool(error["message"]))
    events = [json.loads(line) for line in documents["recovery-events.jsonl"].splitlines()]
    require(all(e["agent"] == name and "first_tool" not in e for e in events))
    if len(events) == 4:
        notification = events[2]
        require(set(notification) == {"agent","at","provider_error"}
                and notification["provider_error"] == actor["provider_error"] == error["message"][:400])
    else:
        require(len(events) == 3 and "provider_error" not in actor)
    start, dispatched, end = events[0], events[1], events[-1]
    require(set(start) == {"agent","at","state","thread_id","resolved_model"}
            and set(dispatched) == {"agent","at","state","turn_id","dispatched_at"}
            and set(end) == {"agent","at","state","ended","error"}
            and [start["state"],dispatched["state"],end["state"]] == ["starting-turn","dispatched","failed"]
            and start["thread_id"] == actor["thread_id"] and start["resolved_model"] == person["model"]
            and dispatched["turn_id"] == actor["turn_id"] and dispatched["dispatched_at"] == actor["dispatched_at"]
            and end["ended"] == actor["ended"] and end["error"] == error
            and time(start["at"]) <= time(receipt["submitted"]) <= time(dispatched["dispatched_at"]) <= time(actor["ended"])
            and (time(receipt["submitted"]) - time(start["at"])).total_seconds() < 10
            and time(actor["ended"]) <= time(end["at"]) <= time(snapshot["at"])
            and all(time(a["at"]) <= time(b["at"]) for a,b in zip(events,events[1:])))
    return {"format":"noetarium.subscription-refusal/1", "originalUtf8": original.decode("utf-8"),
            "sha256": hashlib.sha256(original).hexdigest(),
            "sources": {n: hashlib.sha256(s.encode("utf-8")).hexdigest() for n,s in documents.items()},
            "sourceUtf8":documents, "empty": empty_directories,
            "terminal": {"state":"subscription refused", "refusalCode":"usageLimitExceeded", "ended":actor["ended"],
                         "session":{"model":person["model"],"thread":actor["thread_id"],"turn":actor["turn_id"]},"acts":[]}}


def reconcile_usage_limit(path, receipt, person, *, persist=True):
    """Classify a terminal quota refusal only when no participant tool, request or HTTP operation began."""
    path = Path(path)
    proof = path.parent / "subscription-refusal.json"
    try:
        current = path.read_bytes()
        require(json.loads(current) == receipt)
        original = current
        if receipt["state"] == "subscription refused":
            original = json.loads(proof.read_bytes())["originalUtf8"].encode("utf-8")
        evidence = usage_limit_evidence(path, original, person)
        updated = {**json.loads(original), **evidence["terminal"], "originalReceiptSha256":evidence["sha256"]}
        if "error" in updated:
            updated["priorTransportError"] = updated.pop("error")
        if proof.exists():
            require(json.loads(proof.read_bytes()) == evidence)
        if receipt["state"] == "subscription refused":
            return updated == receipt
        if persist:
            require(keep(proof, evidence) == evidence and path.read_bytes() == current)
            save(path, updated)
        return True
    except (OSError, TypeError, ValueError, KeyError, AttributeError):
        return False


def provider(path, receipt, person, *, states=("submitted", "needs reconciliation")):
    folder, name = path.parent, person["agent"]
    snapshot = json.loads((folder / "recovery-status.json").read_bytes())
    actor = snapshot["agents"][name]
    full = lines(folder / "recovery-events.jsonl")
    relevant = [e for e in full if e.get("state") in ("starting-turn", "dispatched", "completed")]
    require(receipt["state"] in states and actor["state"] == "completed"
            and actor.get("error") is None and actor["model"] == actor["resolved_model"] == person["model"]
            and actor["agent"] == receipt["agent"] == name and actor["port"] == person["port"]
            and actor["provider"] == receipt["provider"] == "openai" and len(snapshot["agents"]) == 1
            and all(e["agent"] == name for e in full)
            and [e["state"] for e in relevant] == ["starting-turn", "dispatched", "completed"])
    start, dispatched, end = relevant
    require(start["thread_id"] == actor["thread_id"] and dispatched["turn_id"] == actor["turn_id"]
            and start["resolved_model"] == person["model"] and end["ended"] == actor["ended"] and end.get("error") is None
            and time(receipt["submitted"]) <= time(dispatched["dispatched_at"]) <= time(end["ended"])
            and abs((time(start["at"]) - time(receipt["submitted"])).total_seconds()) < 10
            and time(end["ended"]) <= time(snapshot["at"]) and isinstance(snapshot["pid"], int))
    return actor, snapshot["pid"], full


def uncertain_request(folder, name, pid, receipt, target, post, ended):
    markers = list((folder / "request-state").rglob("*.inflight"))
    require(len(markers) == 1 and markers[0].parent.name == name)
    marker = markers[0]
    fingerprint = marker.stem
    request_id = marker.read_text(encoding="ascii").strip()
    require(HEX.fullmatch(fingerprint) and RID.fullmatch(request_id))
    result = json.loads((marker.parent / (request_id + ".json")).read_bytes())
    response = result["response"]
    payload = [json.loads(item["text"]) for item in response["contentItems"] if item.get("type") == "inputText"]
    require(result["request_id"] == request_id and result["fingerprint"] == fingerprint and result["host"] == pid
            and result["tool"] == "community_act" and result["complete"] is True and response["success"] is False
            and payload == [{"error": UNKNOWN}] and result["last"] is None
            and time(receipt["submitted"]) <= time(result["started"]) <= time(ended)
            and time(result["started"]) <= time(post["at"]))
    if post["path"] == target.base + "/present":
        kind = "present"
    else:
        require(post["path"] == target.base + "/acts" and re.fullmatch("[a-z][a-z ]{0,40}", post.get("kind", "")))
        kind = post["kind"]
    return {"kind": kind, "agent": name, "node": target.origin, "community": target.community,
            "request_id": request_id, "fingerprint": fingerprint, "started": result["started"], "observedAt": post["at"]}


def reading(path, receipt, person, stores):
    actor, pid, _ = provider(path, receipt, person)
    target = target_for(person, conference=receipt["community"] == CONFERENCE)
    name, directory = person["agent"], path.parent
    require(receipt["node"] == target.origin and receipt["community"] == target.community)
    logs = lines(directory / "io-log" / (name + ".jsonl"))
    posts = [r for r in logs if r.get("method") == "POST"]
    for r in posts:
        require(r.get("directContact") is True and r.get("authenticated") is True and r["path"].startswith(target.base + "/")
                and time(r["at"]) >= time(receipt["submitted"]))
    unknown = [r for r in posts if r.get("status") is None]
    protected = []
    if unknown:
        require(len(unknown) == 1 and unknown[0] is posts[-1] and unknown[0].get("admitted") is None)
        protected.append(uncertain_request(directory, name, pid, receipt, target, unknown[0], actor["ended"]))
    else:
        require(not list((directory / "request-state").rglob("*.inflight")))
    known = set()
    for r in posts:
        if r.get("status") is None:
            continue
        require(type(r["status"]) is int and 200 <= r["status"] < 500 and type(r.get("admitted")) is bool)
        if r["admitted"]:
            require(200 <= r["status"] < 300 and HEX.fullmatch(r.get("seal", "")))
            known.add(r["seal"])
        else:
            require(r["status"] >= 400)
    source = Path(stores) / f"{person['arm']}-{person['replication']}" / "communities" / target.community / "hosted.json"
    raw = json.loads(source.read_bytes())
    require(raw["name"] == target.community and raw["constitution"]["name"] == target.community
            and len(raw["record"]) == len(raw["seals"]) and type(receipt["before"]) is int
            and 0 <= receipt["before"] <= len(raw["record"]))
    fold = api.run(raw["constitution"], [], raw["record"], seals=raw["seals"])
    joined = api.join({"constitution": raw["constitution"], "parties": [], "acts": raw["record"]}, raw["journal"])
    require(fold["replays"] and not fold.get("refused") and joined["holds"])
    after = [{"n": i+1, "kind": a["kind"], "seal": raw["seals"][i]} for i, a in enumerate(raw["record"])
             if i+1 > receipt["before"] and a["author"] == "author/" + name]
    mine = {a["seal"] for a in after}
    require(known <= mine)
    unexpected = [a for a in after if a["seal"] not in known]
    require(not unexpected or (protected and all(a["kind"] == protected[0]["kind"] for a in unexpected)))
    for op in protected:
        op["observedHead"] = fold["head"]
    return {"state": "completed", "ended": actor["ended"],
            "session": {"thread": actor["thread_id"], "turn": actor["turn_id"], "model": actor["resolved_model"]},
            "acts": [a for a in after if a["seal"] in known], "protectedMutations": protected,
            "unattributedActs": unexpected, "sourceHead": fold["head"]}


def recover(path, receipt, person, stores, root):
    final = reading(path, receipt, person, stores)
    original = path.read_bytes()
    require(json.loads(original) == receipt)
    digest = hashlib.sha256(original).hexdigest()
    folder, name = path.parent, person["agent"]
    files = [folder / "recovery-status.json", folder / "recovery-events.jsonl", folder / "io-log" / (name + ".jsonl")]
    for op in final["protectedMutations"]:
        section = folder / "request-state" / name
        files.extend([section / (op["request_id"] + ".json"), section / (op["fingerprint"] + ".inflight")])
    sources = {f.relative_to(folder).as_posix(): hashlib.sha256(f.read_bytes()).hexdigest() for f in files}
    history = keep(folder / "terminal-reconciliation.json", {"sha256": digest, "original": receipt,
                    "originalUtf8": original.decode("utf-8"), "sources": sources, "resolution": final})
    require(history["sha256"] == digest and history["original"] == receipt)
    saved = history["resolution"]
    require(all(saved[k] == final[k] for k in ("ended", "session", "state", "acts"))
            and [{k:v for k,v in op.items() if k != "observedHead"} for op in saved["protectedMutations"]] ==
                [{k:v for k,v in op.items() if k != "observedHead"} for op in final["protectedMutations"]])
    if saved["sourceHead"] != final["sourceHead"]:
        src = Path(stores) / f"{person['arm']}-{person['replication']}" / "communities" / receipt["community"] / "hosted.json"
        record = json.loads(src.read_bytes())
        n = saved["sourceHead"]["size"]
        require(0 < n <= len(record["seals"]))
        replay = api.run(record["constitution"], [], record["record"][:n], seals=record["seals"][:n])
        require(replay["replays"] and replay["head"] == saved["sourceHead"])
    final = saved
    for op in final["protectedMutations"]:
        item = Path(root) / "protected-mutations" / person["agent"] / (op["request_id"] + ".json")
        require(keep(item, op) == op)
    corrected = {**receipt, **final, "reconciled": datetime.now(timezone.utc).isoformat(), "originalReceiptSha256": digest}
    if "error" in corrected:
        corrected["priorTransportError"] = corrected.pop("error")
    save(path, corrected)
    settle(path, corrected, person, stores, root)
    return True


def settle(path, receipt, person, stores, root):
    from energy_cutover import allowance
    prior = receipt.get("settledAtCutover", [])
    done = {s["request_id"] for s in prior}
    outstanding, new = [], []
    for op in receipt.get("protectedMutations", []):
        released = allowance(root, stores, person, op) if op["request_id"] not in done else None
        if released:
            lock = Path(root) / "protected-mutations" / person["agent"] / (op["request_id"] + ".release")
            require(keep(lock, released) == released)
            new.append(released)
        if not released or not released.get("freshApplicationId"):
            outstanding.append(op)
    if new:
        save(path, {**receipt, "protectedMutations": outstanding, "settledAtCutover": [*prior, *new]})
    return bool(new)


class GuardedCommunity(LoggedCommunity):
    def __init__(self, identity, logs, target, root):
        super().__init__(identity, logs, target)
        self.guard_dir = Path(root) / "protected-mutations" / identity

    def exchange(self, method, path, route, wire, headers, body):
        if method == "POST" and self.guard_dir.is_dir():
            for file in self.guard_dir.glob("*.json"):
                op = json.loads(file.read_bytes())
                require(op["agent"] == self.identity and file.stem == op["request_id"])
                if op["node"] != self.target.origin or op["community"] != self.target.community:
                    continue
                kind = "present" if path == self.target.base + "/present" else (body or {}).get("kind")
                application = kind == "apply" or kind == "join" or (kind == "request" and "position" in (body.get("fields") or {}))
                if op["kind"] == kind or (op["kind"] == "apply" and application):
                    released = file.with_suffix(".release")
                    if kind == op["kind"] and released.is_file():
                        permit = json.loads(released.read_bytes())
                        fields = body.get("fields", {})
                        seal = permit["cutoverSeal"]
                        from energy_cutover import witnessed
                        root = self.guard_dir.parent.parent
                        barrier = witnessed(root, self.identity, op)
                        require(barrier and barrier[0] == seal and HEX.fullmatch(seal) and permit["request_id"] == op["request_id"]
                                and permit["fingerprint"] == op["fingerprint"] and permit["admissionThroughBarrier"] is False)
                        new_id = f"enquire-{self.identity}-after-{seal[:12]}"
                        if (kind == "apply" and fields.get("id") == permit["freshApplicationId"] == new_id
                                and fields.get("position") == "enquirer" and fields.get("matter",self.target.matter) == self.target.matter):
                            continue
                        if kind == "say" and fresh_reply(self.identity, self.target, root, barrier[1], fields):
                            continue
                        if kind == "say":
                            raise ValueError("Your earlier message stays held. For a different reply to a new peer invitation, "
                                             "set 'in reply to' to the admitted seal of their post after the gateway replacement, "
                                             "with channel='book coordination' and recipient set to that peer.")
                    raise ValueError(f"Your earlier {op['kind']} here has no confirmed transport result. "
                                     "This action is held. Read your briefing and use a distinct authorised action.")
        return super().exchange(method, path, route, wire, headers, body)


def fresh_reply(name, target, root, case, fields):
    """The prior message could not have answered a later, personally addressed peer act."""
    ref = fields.get("in reply to", "")
    if (not isinstance(ref, str) or not HEX.fullmatch(ref) or fields.get("channel") != "book coordination" or fields.get("matter") != target.matter
            or not isinstance(fields.get("message"), str) or not fields["message"].strip()):
        return False
    stores = Path(root).parent / "koinonia-energy-nodes" / case["trial"] / "communities"
    home = json.loads((stores / target.community / "hosted.json").read_bytes())
    if any(a["kind"] == "say" and a["author"] == "author/"+name and a["fields"].get("in reply to") == ref for a in home["record"]):
        return False
    for community in target.public_coordination:
        raw = home if community == target.community else json.loads((stores / community / "hosted.json").read_bytes())
        if ref not in raw["seals"]:
            continue
        i = raw["seals"].index(ref)
        act = raw["record"][i]
        notice = coordination_notice(community, {**act,"seal":ref,"n":i+1}, target.matter)
        if (not notice or notice["recipient"] != name or notice["author"] == "author/"+name
                or fields.get("recipient", "").removeprefix("author/") != notice["author"].removeprefix("author/")
                or time(notice["when"]) <= time("2026-11-28T18:09:13Z")):
            return False
        sealed = api.run(raw["constitution"], [], raw["record"][:i+1], seals=raw["seals"][:i+1])
        return sealed["replays"] is True and not sealed.get("refused")
    return False
