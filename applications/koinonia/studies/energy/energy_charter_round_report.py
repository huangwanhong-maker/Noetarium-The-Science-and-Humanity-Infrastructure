"""Public accounting for the single post-registration charter origination round."""

from collections import Counter
from datetime import datetime, timezone
from hashlib import sha256
import json
from pathlib import Path
import re

from energy_manuscript import CHARTER, HOLDING, SERIES, TRIALS, phase_four, read_record
from energy_reconciliation import time
from energy_roster import MATTER
from koinonia.energy_phase_access import STUDY, allocation, require


BASELINE = "status/2026-11-29-charter-origin-1-baseline.json"
ERRORS = (OSError, ValueError, TypeError, KeyError, RuntimeError, IndexError)


def baseline_reading(people, stores, run):
    from energy_charter_origin_eligibility import exclusion_proof
    from energy_charter_round import authorization, reading, receipts, unavailable
    from energy_charter_mandates import seat_rights
    from energy_deliberation import snapshot
    from energy_home_exit import opportunity
    from energy_run import receipt_index
    auth = authorization()
    require(auth,"A verified authorization is required.")
    source = (STUDY/"charter-origin-round.json").read_bytes()
    history = receipt_index(run,{p["agent"]:p for p in people})
    require(not any(r.get("task","").startswith(auth["round"]+"-") for values in history.values() for r in values.values()),
            "This round already has a dispatch attempt.")
    rows,overall = {},Counter()
    for trial in TRIALS:
        group = [p for p in people if f"{p['arm']}-{p['replication']}"==trial]
        delivered = receipts(group,history)
        cache = {"delivered_tasks":delivered,"unavailable":unavailable(group,history)}
        leaving = set()
        for p in group:
            opportunity(p,history.get(p["agent"],{}),stores,run,cache,advance=False,pending=leaving)
        info,jobs = reading(group,stores=stores,cache=cache,leaving=leaving)
        require(info["registration"]==auth["registration"],"Trial registration differs from the authorization.")
        invites = {}
        for p,task in jobs:
            msg = task["prompt"]
            require(task.get("one opportunity") is True and trial not in msg
                    and set(re.findall(r"energy-gpt-[0-9]{3}",msg))=={p["agent"]}
                    and ("post-registration" in msg.lower() or "after the study was registered" in msg)
                    and all(s in msg for s in ("without acting","own trial","publish","decline","consult nominations")),
                    "A proposed invitation differs from the disclosed voluntary scope.")
            invites[p["agent"]]={"home":p["community"],"guidance sha256":sha256(msg.encode()).hexdigest()}
        require(len(invites)==len(jobs) and set(invites)==set(info["eligible"]),"Eligibility differs from invitation list.")
        proofs,heads = {},{}
        for home in (sorted({p["community"] for p in group})):
            raw,folded = snapshot(stores,trial,home,cache)
            heads[home] = folded["head"]
            members = [p for p in group if p["community"]==home]
            rights = seat_rights(raw,folded,members)
            for p in members:
                who = p["agent"]
                if who in invites:
                    require("deposit" in rights.get(who,()),"Eligible member lacks an active book deposit grant.")
                if who not in info["exclusions"]:
                    continue
                reason = info["exclusions"][who]
                proof = exclusion_proof(p,raw,folded,info["registration"],delivered=delivered,leaving=leaving)
                proof = proof if proof and proof["reason"]==reason else {"reason":reason}
                if reason=="not a current home enquirer":
                    for i in range(len(raw["record"])-1,-1,-1):
                        a = raw["record"][i]
                        if a["author"]=="author/"+who and a["kind"]=="leave" and a["fields"].get("position") in ("enquirer","all"):
                            proof.update(n=i+1,seal=raw["seals"][i])
                            break
                if "task" in proof:
                    proof["completed receipt sha256"] = sorted(sha256(path.read_bytes()).hexdigest()
                        for path,r in history[who].items() if r.get("task")==proof["task"] and r["state"]=="completed")
                proofs[who] = {"home":home,**proof}
        counts = Counter(p["reason"] for p in proofs.values())
        if info["state"]=="phase four open":
            require(set(invites)|set(proofs)=={p["agent"] for p in group}, "Incomplete trial eligibility.")
        rows[trial] = {"state":info["state"],"release":info["release"],"roster":len(group),"home heads":heads,
                       "eligible":invites,"exclusions":proofs,"exclusion counts":dict(counts)}
        overall.update(counts)
    return {"format":"noetarium.energy-charter-origin-baseline/1","round":auth["round"],"registration":auth["registration"],
            "observed":datetime.now(timezone.utc).isoformat(),"authorization sha256":sha256(source).hexdigest(),
            "guidance source":"applications/koinonia/studies/energy/energy_charter_round.py",
            "guidance source sha256":sha256(Path(__file__).with_name("energy_charter_round.py").read_bytes()).hexdigest(),
            "eligible at baseline":sum(len(row["eligible"]) for row in rows.values()),"exclusion counts":dict(overall),
            "trials":rows,"scope":"Pre-dispatch membership and eligibility. Each participant's standing, prior contact and "
                    "choice are checked again at delivery. A guidance digest covers the round instructions before the ordinary identity briefing."}


def typed(path, run, task, agent):
    key = sha256(("\0".join(("manuscript",task,agent))).encode()).hexdigest()[:32]
    return (path.parent.name == agent and path.parent.parent.parent == run/"tasks"/key
            and re.fullmatch(r"[1-9][0-9]*",path.parent.parent.name))


def source_responses(raw, receipt, person, release, ident):
    """Only inspect public evidence named in this completed, individually bound turn."""
    results = []
    for ref in receipt["acts"]:
        n = ref["n"]
        require(type(n) is int and receipt["before"] < n <= len(raw["record"]) and
                raw["seals"][n-1] == ref["seal"], "Turn act differs from its public reference.")
        a = raw["record"][n-1]
        f = a["fields"]
        require(a["author"] == "author/"+person["agent"] and a["kind"] == ref["kind"], "Turn act has another author or kind.")
        require(time(receipt["submitted"]).replace(microsecond=0) <= time(a["when"]) <= time(receipt["ended"]),
                "Turn act is outside the verified participant turn.")
        if (not a.get("mandate") or not f.get("episode") or f.get("matter") != MATTER
                or f.get("release") != release["seal"] or f.get("registration",release["registration"])!=release["registration"]
                or f.get("round",ident)!=ident):
            continue
        item = {"act":n,"seal":ref["seal"]}
        if (a["kind"]=="say" and f.get("registration")==release["registration"] and f.get("round")==ident
                and f.get("choice")=="decline charter origination"):
            results.append({**item,"kind":"opt-out"})
        if (a["kind"]=="deposit" and f.get("within")==HOLDING and f.get("kind")=="document"
                and f.get("series")==SERIES and f.get("document")==f.get("topic")=="charter"):
            require(any(rule.get("who")=="anyone" and rule.get("may")=="consult" and rule.get("object")==HOLDING
                        and rule.get("transmit")=="any" for rule in raw["constitution"]["access"]["norms"]),
                    "Charter holding is unavailable for public consultation.")
            body = a.get("body")
            if not isinstance(body,str) or sha256(body.encode()).hexdigest()!=f.get("digest"):
                raise ValueError("Charter deposit content cannot be verified.")
            try:
                value = json.loads(body)
            except ValueError:
                results.append({**item,"kind":"charter deposit with unverified format"})
                continue
            if not isinstance(value,dict):
                results.append({**item,"kind":"charter deposit with unverified format"})
            elif value.get("publish") is not True:
                results.append({**item,"kind":"signed charter deposit without publication permission"})
            elif (all(isinstance(value.get(k),str) and value[k].strip()
                    for k in CHARTER) and value.get("supersedes") is None and value.get("consulted draft") is None):
                results.append({**item,"kind":"new signed draft","requested nominations":value.get("consult nominations") is True})
            else:
                results.append({**item,"kind":"other publication-authorized charter deposit"})
    return results


def tally(people, run, history, releases, read_home, auth, baseline, baseline_members=None):
    from energy_charter_round import receipts
    ident = auth["round"]
    rows = {trial:{"receipt states":Counter(),"submitted":[],"completed":[],"completed without any admitted act":[],
                  "completed without a signed draft or opt-out":[],"responses":[],"unverified attempts":0} for trial in TRIALS}
    old_turns, old_authors = 0,set()
    for person in people:
        who,home = person["agent"],person["community"]
        trial = f"{person['arm']}-{person['replication']}"
        row,release = rows[trial],releases.get(trial)
        for path,receipt in history.get(who,{}).items():
            task = receipt.get("task")
            if not isinstance(task,str):
                continue
            if receipt.get("community")!=home or not typed(path,run,task,who):
                row["unverified attempts"] += int(task.startswith(ident+"-"))
                continue
            if (task=="charter-draft" or task.startswith("charter-draft-")) and receipt["state"]=="completed":
                old_turns+=1
                old_authors.add(who)
            if not task.startswith(ident+"-"):
                continue
            try:
                require(release and release["registration"]==auth["registration"] and task==ident+"-"+release["seal"],
                        "Task differs from the verified trial release.")
                if receipt.get("submitted"):
                    require(time(receipt["submitted"])>=time(auth["authorizedAt"]), "Task predates the authorized round.")
                    row["submitted"].append(who)
                row["receipt states"][receipt["state"]] += 1
                if receipt["state"]!="completed":
                    continue
                require((who,task) in receipts([person],{who:{path:receipt}}), "Terminal receipt does not match participant.")
                row["completed"].append(who)
                responses = source_responses(read_home(trial,home),receipt,person,release,ident)
                row["responses"].extend({**event,"agent":who,"home":home} for event in responses)
                if not responses:
                    row["completed without a signed draft or opt-out"].append(who)
                    if not receipt["acts"]:
                        row["completed without any admitted act"].append(who)
            except ERRORS:
                row["unverified attempts"]+=1
    totals = Counter()
    for trial,row in rows.items():
        totals["repeated completed opportunities"] += len(row["completed"])-len(set(row["completed"]))
        answered = {x["agent"] for x in row["responses"]}
        row["completed without a signed draft or opt-out"] = set(row["completed without a signed draft or opt-out"])-answered
        for field in ("submitted","completed","completed without a signed draft or opt-out","completed without any admitted act"):
            row[field] = sorted(set(row[field]))
            totals[field] += len(row[field])
        if baseline_members is not None:
            row["submitted outside baseline"] = sorted(set(row["submitted"])-baseline_members)
            totals["submitted outside baseline"] += len(row["submitted outside baseline"])
        totals["unverified attempts"] += row["unverified attempts"]
        for kind in ("opt-out","new signed draft","signed charter deposit without publication permission",
                     "other publication-authorized charter deposit","charter deposit with unverified format"):
            totals[kind] += len({(x["home"],x["seal"]) for x in row["responses"] if x["kind"]==kind})
        totals["explicit consultation requests on a publication-authorized draft"] += len(
            {x["seal"] for x in row["responses"] if x.get("requested nominations") is True})
    return {"round":ident,"authorized":auth["authorizedAt"],"baseline":baseline,"historical charter-drafting turns":old_turns,
            "historical charter-drafting recipients":len(old_authors),"totals":dict(totals),"trials":rows,
            "scope":"One optional post-registration contact. Responses are verified acts from a completed round turn. "
                    "New signed drafts have eight terms and affirmative publication permission. Other charter deposits have separate "
                    "metadata counts. A completed turn without a charter deposit or opt-out supplies no affirmative or negative choice."}


def round_report(people, run, history, stores, cache, *, study=STUDY):
    from energy_charter_round import authorization
    auth = authorization(study)
    if not auth:
        return {"state":"authorization unavailable"}
    require(allocation(study,TRIALS[0])[2]==auth["registration"], "Authorization refers to a different registration.")
    digest = sha256((study/"charter-origin-round.json").read_bytes()).hexdigest()
    baseline_members = None
    try:
        raw = (study/BASELINE).read_bytes()
        baseline = json.loads(raw)
        require(baseline["round"]==auth["round"] and baseline["authorization sha256"]==digest, "Different authorization.")
        base = {"path":BASELINE,"sha256":sha256(raw).hexdigest(),"observed":baseline["observed"],
                "eligible at baseline":baseline["eligible at baseline"]}
        baseline_members = {name for row in baseline["trials"].values() for name in row["eligible"]}
        require(base["eligible at baseline"]==len(baseline_members),"Baseline participant count differs.")
    except ERRORS:
        base = {"path":BASELINE,"state":"unavailable"}
        baseline_members = None
    releases, unverified = {},[]
    for trial in TRIALS:
        try:
            releases[trial] = phase_four(trial,stores)
        except ERRORS:
            unverified.append(trial)
    def read_home(trial,home):
        return read_record(Path(stores)/trial/"communities"/home/"hosted.json",cache)[0]
    report = tally(people,run,history,releases,read_home,auth,base,baseline_members)
    return {**report,"authorization sha256":digest,"unverified releases":unverified}
