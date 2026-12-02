"""Public counts and section dispositions for Book 2, read without a model or a gateway mutation."""

import argparse
from collections import Counter, defaultdict
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path

import studypath  # noqa: E402,F401
from energy_manuscript import PLAN, STORES, TRIALS, api, edition, encoded, read_record
from energy_roster import COMMUNITIES, CONFERENCE, roster

FORMAT = "noetarium.climate-run-report/1"
FAULT_TYPES = {"TimeoutError", "ValueError", "OSError", "HTTPException", "RuntimeError", "ConnectionError",
               "PermissionError", "FileNotFoundError", "ConnectionResetError", "JSONDecodeError", "CancelledError"}


def source_digest(rows):
    return hashlib.sha256(encoded(sorted(rows)).encode()).hexdigest()


def identity_ref(doc):
    return {"author": doc["author"], "home": doc["home"], "act": doc["n"], "seal": doc["seal"]}


def section_view(row):
    sections = {}
    for topic in PLAN:
        item = row.get("sections", {}).get(topic)
        if row.get("withheld"):
            state = "trial withheld"
        elif item is None:
            state = row.get("status", "unverified trial")
        else:
            state = item["status"]
            if row.get("complete"):
                state = "selected for publication" if row["closure"]["provisions"][topic] else "omitted by council"
        result = {"state": state}
        if item:
            for k in ("draft", "review"):
                if item.get(k):
                    result[k] = identity_ref(item[k])
            result["editorial findings"] = len(item.get("issues", []))
        sections[topic] = result
    return sections


def native_counts(hosted, relevant):
    outcomes, refused = Counter(), Counter()
    actors = {"author/" + p["agent"] for p in relevant}
    for event in hosted["journal"]:
        if event["what"] != "outcome":
            continue
        group = "roster" if event["who"] in actors else "other or unattributed"
        outcomes[group] += 1
        # The public manifest carries no participant text or refusal reason from a sealed input.
        if event["about"].partition("\x1e")[2].startswith("refused:"):
            refused[group] += 1
    acts = Counter(a["author"][7:] for a in hosted["record"] if a["author"] in actors)
    return outcomes, refused, acts


def turn_reading(people, run, *, stores=None, cache=None):
    from energy_run import receipt_index
    from energy_home_background import administrative_index, task_key
    members = {p["agent"]: p for p in people}
    index, index_digest = administrative_index()
    background = {(e["author"],task_key(e)): {**e,"receipt states":Counter()} for e in index.get("offers",[])
                  if e["author"] in members and members[e["author"]]["community"] == e["home"]
                  and e["trial"] == f"{members[e['author']]['arm']}-{members[e['author']]['replication']}"}
    bad = {}
    history = receipt_index(run, members, quarantine=bad)
    stats = {provider: {"roster": sum(p["provider"] == provider for p in people), "turn_receipts": 0, "submitted": 0,
                       "terminal_model_turns": 0, "terminal_agents": set(), "receipt_states": Counter(), "fault_types": Counter(),
                       "token_receipts": Counter(), "tokens": Counter(), "incremental_charge_usd": None}
             for provider in sorted({p["provider"] for p in people})}
    http, refused, unresolved, shared = Counter(), Counter(), Counter(), Counter()
    receipt_rows, log_rows = [], []
    issues = Counter({"identities with invalid turn receipts": len(bad)})
    for name, attempts in history.items():
        provider = members[name]["provider"]
        counts = stats[provider]
        for path, rec in attempts.items():
            entry = background.get((name,rec.get("task","")))
            if entry and rec["community"] == entry["home"]:
                key = hashlib.sha256(("\0".join(("manuscript",rec["task"],name))).encode()).hexdigest()[:32]
                if path.parent.parent.parent == run/"tasks"/key and path.parent.parent.name.isdecimal():
                    entry["receipt states"][rec["state"]] += 1
            relative = path.relative_to(run).as_posix()
            receipt_rows.append((relative, hashlib.sha256(encoded(rec).encode()).hexdigest()))
            counts["turn_receipts"] += 1
            counts["receipt_states"][rec["state"]] += 1
            counts["submitted"] += int(bool(rec.get("submitted")))
            if rec.get("error"):
                counts["fault_types"][rec["error"] if rec["error"] in FAULT_TYPES else "other"] += 1
            ended = rec["state"] == "completed"
            if not ended and rec.get("submitted"):
                path_ = path.parent / "recovery-status.json"
                if path_.is_file():
                    try:
                        own = json.loads(path_.read_bytes())["agents"][name]
                        ended = (own.get("state") == "completed" and bool(own.get("thread_id")) and
                                 bool(own.get("ended")) and bool(own.get("resolved_model")))
                    except (ValueError, KeyError, TypeError, OSError):
                        issues["unreadable model recovery receipts"] += 1
            if ended:
                counts["terminal_model_turns"] += 1
                counts["terminal_agents"].add(name)
            usage = (rec.get("session") or {}).get("usage") or {}
            for k in ("input_tokens", "output_tokens", "total_tokens"):
                count = usage.get(k) if isinstance(usage, dict) else None
                if type(count) is int and count >= 0:
                    counts["token_receipts"][k] += 1
                    counts["tokens"][k] += count
            if rec["state"] != "subscription refused" and not (path.parent / "io-log" / (name + ".jsonl")).exists():
                issues["turn receipts without request logs"] += 1
    # A crashed preflight may leave a request log without a turn receipt. Count known participants' logs independently.
    count_files = 0
    for path in run.glob("**/io-log/*.jsonl"):
        if path.stem not in members or path.parent.parent.name != path.stem:
            continue
        try:
            data = path.read_bytes()
        except OSError:
            issues["unreadable request logs"] += 1
            continue
        count_files += 1
        log_rows.append((path.relative_to(run).as_posix(), hashlib.sha256(data).hexdigest()))
        for line in data.splitlines():
            try:
                entry = json.loads(line)
                if isinstance(entry, dict) and entry.get("event") == "shared-public-response":
                    source, status = entry.get("source"), entry.get("publicStatus")
                    if (source not in ("cached-public", "coalesced-public") or entry.get("directContact") is not False
                            or entry.get("authenticated") is not False or type(status) is not int or not 100 <= status < 600
                            or "method" in entry or "status" in entry or not isinstance(entry.get("canonicalPath"), str)
                            or not isinstance(entry.get("retrievedAt"), str)):
                        raise ValueError("Invalid shared public read")
                    shared[source] += 1
                    continue
                method, status = entry["method"], entry.get("status")
                if method not in ("GET","POST") or status is not None and (type(status) is not int or not 100 <= status < 600):
                    raise ValueError("unrecognised row")
            except (TypeError, KeyError, ValueError):
                issues["malformed request log rows"] += 1
                continue
            code = str(status) if status is not None else "no response"
            http[f"{method} {code}"] += 1
            if method == "POST" and entry.get("admitted") is False:
                refused[code] += 1
            if method == "POST" and status is None:
                unresolved["without HTTP response"] += 1
    for counts in stats.values():
        counts["terminal_agents"] = len(counts["terminal_agents"])
        counts["tokens"] = {k: counts["tokens"][k] if counts["token_receipts"][k] else None
                            for k in ("input_tokens","output_tokens","total_tokens")}
    result = {"providers": stats, "billing basis": "First-party subscription. Per-turn incremental charges are unavailable in these receipts.",
            "post-registration background offers":{"index sha256":index_digest,"offers":list(background.values()),
                "scope":"Selectively identified voluntary contacts outside the registered generations. A completed turn measures delivery only."},
            "token basis":"Only explicitly metered receipts contribute. Each fresh thread carries one participant turn. Latest cumulative notification wins.",
            "source": {"dispatch folder exists":run.is_dir(), "turn receipts": len(receipt_rows), "receipt index sha256": source_digest(receipt_rows),
                       "request logs": count_files, "log index sha256": source_digest(log_rows)},
            "transport": {"rows": sum(http.values()), "method and status": http, "shared public reads": dict(shared),
                          "explicitly refused POST by status": refused, "POST without response": sum(unresolved.values())},
            "coverage issues": dict(issues)}
    if stores is not None:
        from energy_charter_round_report import round_report, ERRORS
        try:
            result["post-registration charter origination"] = round_report(people,run,history,stores,cache if cache is not None else {})
        except ERRORS:
            result["post-registration charter origination"] = {"state":"unverified source or authorization"}
    return result


def build_report(people=None, *, stores=STORES, run=None, cache=None, snapshot=None):
    people = roster() if people is None else people
    stores,cache = Path(stores), {} if cache is None else cache
    run = Path(run) if run else stores.parent / "koinonia-energy-dispatch"
    snapshot = edition(people,stores=stores,cache=cache) if snapshot is None else snapshot
    trials, native, native_refused, authors = {}, Counter(), Counter(), Counter()
    anchor_rows, failures = 0, []
    for trial in TRIALS:
        local = [p for p in people if f"{p['arm']}-{p['replication']}" == trial]
        result = snapshot["trials"].get(trial,{})
        trial_row = {"status":result.get("status","unverified trial"), "sections":section_view(result), "anchors":{}}
        trials[trial] = trial_row
        names = list(COMMUNITIES)
        if (stores/trial/"communities"/CONFERENCE/"hosted.json").is_file():
            names.append(CONFERENCE)
        for home in names:
            try:
                file = stores/trial/"communities"/home/"hosted.json"
                hosted, folded = read_record(file,cache)
                matched = local if home == CONFERENCE else [p for p in local if p["community"] == home]
                outcomes, refusals, acts = native_counts(hosted,matched)
                entries = hosted["journal"]
                trial_row["anchors"][home] = {"acts":folded["head"]["size"],"root":folded["head"]["root"],
                                               "journal entries":len(entries),"last journal seal":entries[-1]["seal"] if entries else None,
                                               "outcomes":dict(outcomes),"refusals":dict(refusals),"roster acts":sum(acts.values())}
                native.update(outcomes);native_refused.update(refusals);authors.update(acts);anchor_rows += 1
            except (OSError,ValueError,TypeError,KeyError,RuntimeError) as exc:
                diagnostic = "journal seal" if "journal given does not seal" in str(exc) else "unverified record"
                failures.append({"trial":trial,"community":home,"type":type(exc).__name__,"source":diagnostic})
    trial_faults = sorted({f["trial"] for f in snapshot["faults"]})
    return {"format":FORMAT,"observed":datetime.now(timezone.utc).isoformat(), "book_complete":snapshot["complete"],
            "terminal":snapshot.get("terminal",False), "all_withheld":snapshot.get("all_withheld",False),
            "scopes":{"planned trials":len(TRIALS),"planned trial sections":len(TRIALS)*len(PLAN),"roster":len(people)},
            "trials":trials,"native":{"verified communities":anchor_rows,"roster authors":len(authors),
             "coverage":"partial" if failures else "verified", "roster acts":sum(authors.values()),
             "journal outcomes":dict(native),"refused outcomes":dict(native_refused)},
            "execution":turn_reading(people,run,stores=stores,cache=cache), "verification":{"unverified communities":failures,"unverified editorial trials":trial_faults},
            "interpretation":"Native refusals count sealed journal outcomes. Transport refusals count logged requests. The two counts can overlap. A missing HTTP response records no verdict."}


def summary(report):
    lines = []
    for trial, row in report["trials"].items():
        statuses = defaultdict(list)
        for topic,r in row["sections"].items(): statuses[r["state"]].append(topic)
        groups = [f"{state} ({', '.join(topics)})" for state, topics in statuses.items()]
        if len(groups)==1: groups = [f"all {len(row['sections'])} {next(iter(statuses))}"]
        lines.append(trial + "  " + " | ".join(groups))
    n, e = report["native"], report["execution"]
    lines.extend([f"Verified communities {n['verified communities']} ({n['coverage']}), participants in verified sources {n['roster authors']}, roster acts {n['roster acts']}.",
                  "Journal outcomes " + encoded(n["journal outcomes"]) + ", explicit refusals " + encoded(n["refused outcomes"]) + "."])
    for name, p in e["providers"].items():
        lines.append(f"{name}  {p['terminal_model_turns']} terminal model turns, {p['submitted']} submitted, {p['turn_receipts']} receipts. "
                     + encoded(p["receipt_states"]) + ". Incremental charge unknown. Tokens " + encoded(p["tokens"]) +
                     ", metered receipt counts " + encoded(p["token_receipts"]) + ". Recorded errors " + encoded(p["fault_types"]) + ".")
    origin = e.get("post-registration charter origination",{})
    if "totals" in origin:
        counts = origin["totals"]
        lines.append(f"Optional charter round  {counts['submitted']} participants submitted, {counts['completed']} completed, "
                     f"{counts['opt-out']} signed opt-outs, {counts['new signed draft']} publication-authorized drafts, "
                     f"{counts['signed charter deposit without publication permission']} deposits without publication permission, "
                     f"{counts['explicit consultation requests on a publication-authorized draft']} explicit consultation requests, "
                     f"{counts['completed without a signed draft or opt-out']} completed without a charter deposit or opt-out.")
    lines += ["Transport  " + encoded(e["transport"]), "Verification  " + encoded(report["verification"])]
    return "\n".join(lines)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--json",action="store_true",help="Include every trial section, source anchor and denominator.")
    opts = parser.parse_args()
    api.ENGINE.keep(1)
    report = build_report()
    print(json.dumps(report,ensure_ascii=False,indent=2) if opts.json else summary(report))
