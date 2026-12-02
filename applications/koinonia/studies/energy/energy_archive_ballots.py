"""Private, independently replayable invitation evidence for the climate run archive."""

from datetime import datetime
import hashlib
import json
from pathlib import Path
import re
from tempfile import TemporaryDirectory

from energy_ballot import delivered_before
from energy_roster import COMMUNITIES, CONFERENCE
from energy_manuscript import encoded

HEX = re.compile(r"[0-9a-f]{64}")
ID = re.compile(r"energy-gpt-\d{3}")


def need(value, issue):
    if not value:
        raise ValueError(issue)


def sha(raw):
    return hashlib.sha256(raw).hexdigest()


def digest(value):
    return sha(encoded(value).encode())


def selected(d, keys):
    return {k:d[k] for k in keys if k in d}


def put_attempt(root, row):
    relative = hashlib.sha256(("\0".join((row["lane"],row["task"],row["agent"]))).encode()).hexdigest()[:32]
    need(ID.fullmatch(row["agent"]) and type(row["attempt"]) is int and row["attempt"] > 0, "Invalid archived invitation identity.")
    folder = root / "tasks" / relative / str(row["attempt"]) / row["agent"]
    folder.mkdir(parents=True,exist_ok=True)
    (folder/"turn.json").write_text(encoded(row["receipt"]),encoding="utf-8")
    (folder/"recovery-status.json").write_text(encoded(row["host"]),encoding="utf-8")
    (folder/"recovery-events.jsonl").write_text("".join(encoded(e)+"\n" for e in row["events"]),encoding="utf-8")
    (folder/"io-log").mkdir(exist_ok=True)
    (folder/"io-log"/(row["agent"]+".jsonl")).write_text("".join(encoded(e)+"\n" for e in row["requests"]),encoding="utf-8")


def compact_attempt(path, person, task, lane):
    """Project only fields used by the original verifier. Keep source hashes outside its reconstructed files."""
    name = person["agent"]
    folder = path.parent
    if any((folder/"request-state").rglob("*.inflight")):
        return None
    inputs = {"receipt":path,"host":folder/"recovery-status.json","events":folder/"recovery-events.jsonl"}
    io = folder/"io-log"/(name+".jsonl")
    if io.is_file():
        inputs["requests"]=io
    raw = {k:p.read_bytes() for k,p in inputs.items()}
    receipt = json.loads(raw["receipt"])
    from energy_reconciliation import provider
    actor, _, events = provider(path,receipt,person,states=("completed",))
    snapshot = json.loads(raw["host"])
    # Only the three provider events establishing the actual turn enter the restricted copy.
    event_keys = {"starting-turn":("at","thread_id","resolved_model"), "dispatched":("turn_id","dispatched_at"),
                  "completed":("ended",)}
    subset = [{**selected(e,("agent","state")) ,**selected(e,event_keys[e["state"]])} for e in events if e.get("state") in event_keys]
    posts = [selected(e,("method","status","admitted")) for line in raw.get("requests",b"").splitlines()
             if (e:=json.loads(line)).get("method")=="POST"]
    need(all((p.get("status") is None or type(p["status"]) is int) and p.get("admitted") in (True,False,None) for p in posts),
         "Unexpected transport field in the custody projection.")
    out = selected(receipt,("agent","state","provider","community","node","hostPid","task","prompt_sha256","submitted","ended"))
    out["session"] = selected(receipt["session"],("thread","turn","model"))
    projection = selected(actor,("agent","state","model","resolved_model","port","provider","thread_id","turn_id","ended"))
    need(all(isinstance(projection[k],str) and re.fullmatch(r"[A-Za-z0-9_.:-]{1,128}",projection[k]) for k in ("thread_id","turn_id")),
         "Invalid provider identifier.")
    need(out["task"]==task and out["session"].get("model")==person["model"]
         and all(inputs[k].read_bytes()==value for k,value in raw.items())
         and not any((folder/"request-state").rglob("*.inflight")), "The original invitation changed during capture.")
    return {"agent":name,"task":task,"lane":lane,"attempt":int(folder.parent.name),"receipt":out,
            "host":{**selected(snapshot,("at","pid")),"agents":{name:projection}},"events":subset,"requests":posts,
            "source hashes":{k:sha(v) for k,v in raw.items()}}


def capture_invitation(root, person, task, lane, cutoff, earliest=None):
    name=person["agent"]
    need(delivered_before(root,person,task,lane,cutoff,not_before=earliest),"The original silent-ballot invitation does not verify.")
    address=hashlib.sha256(("\0".join((lane,task,name))).encode()).hexdigest()[:32]
    for path in sorted((root/"tasks"/address).glob("*/"+name+"/turn.json")):
        if not re.fullmatch("[1-9][0-9]*",path.parent.parent.name):
            continue
        try:
            row=compact_attempt(path,person,task,lane)
            if not row:
                continue
            with TemporaryDirectory() as temporary:
                sandbox=Path(temporary)
                put_attempt(sandbox,row)
                if delivered_before(sandbox,person,task,lane,cutoff,not_before=earliest):
                    return row
        except (OSError, KeyError, ValueError, TypeError):
            continue
    raise ValueError("No privacy-safe copy independently verifies the original invitation.")


def case_from_witness(witness, trial, home, motion, head, cut, lane, anchor):
    need(HEX.fullmatch(motion["seal"]) and HEX.fullmatch(head["root"]) and HEX.fullmatch(anchor)
         and 0<motion["n"]<=head["size"], "Malformed frozen ballot reference.")
    silent=witness["invited without a recorded response"]
    cast=witness["responded on record"]
    need(set(silent).isdisjoint(cast) and sorted(set(silent+cast))==witness["electorate"]
         and all(s.startswith("author/") and ID.fullmatch(s[7:]) for s in silent+cast)
         and witness["task"].endswith("-vote-"+motion["seal"]), "Invalid frozen ballot opportunity.")
    return {"trial":trial,"home":home,"motion":selected(motion,("n","seal")),"head":selected(head,("size","root")),
            "anchor":anchor,"cutoff":cut,"lane":lane,"opportunity":witness}


def phase_cases(private, phase_series):
    cases=[]
    for trial in sorted(phase_series):
        series=phase_series[trial]
        for index,event in enumerate(series["events"][:3],1):
            if event["what"]!=f"phase {index} closed":
                break
            name=("one","two","three")[index-1]
            raw=(private/"phases"/trial/f"phase-{name}-closure.json").read_bytes()
            need(sha(raw)==event["source_sha256"],"The retained phase differs from the archive journal.")
            source=json.loads(raw)
            note=json.loads(source["note"])
            rows=note["decisions" if index==3 else "communities"]
            for home,row in rows.items():
                w=row.get("ballot opportunity")
                if w is None:
                    continue  # Older full-turnout certificates have no silent opportunity to establish.
                ref=next(iter(row["declarations"].values())) if index==1 else row["decision" if index==2 else "act"]
                head=note["heads"][home] if index==3 else row["head"]
                case=case_from_witness(w,trial,home,ref,head,source["when"],"deliberation",source["seal"])
                scope="-"+note["frozen"] if index==3 else ""
                need(w["task"]==f"{trial}-{home}-p{index}{scope}-vote-{ref['seal']}","Wrong registered phase ballot.")
                case.update(phase=index,scope=note["frozen"] if index==3 else None)
                cases.append(case)
    return cases


def trial_materials(stores,trial,people,cutoff,cache):
    """Select public, actually admitted charter acts; keep only typed links, dispositions and identities."""
    from energy_conference import accepted_filing, ballot_route
    from energy_manuscript import read_record, SERIES, HOLDING
    from energy_roster import MATTER
    actors={p["agent"] for p in people}
    sources={}
    folder=stores/trial/"communities"
    for home in COMMUNITIES:
        path=folder/home/"hosted.json"
        if path.exists():
            sources[home]=read_record(path,cache)[0]
    drafts=set()
    acts=[]
    def add(home,raw,n,a,**fields):
        acts.append({"home":home,"agent":a["author"][7:],"n":n,"seal":raw["seals"][n-1],
                     "kind":a["kind"],"when":a["when"],**fields})
    for home,raw in sources.items():
        for n,a in enumerate(raw["record"],1):
            f=a["fields"]
            if (a["kind"]!="deposit" or a["author"].removeprefix("author/") not in actors or not a.get("mandate")
                    or f.get("matter")!=MATTER or f.get("within")!=HOLDING or f.get("series")!=SERIES
                    or f.get("topic")!="charter" or f.get("document")!="charter" or not a.get("body")
                    or sha(a["body"].encode())!=f.get("digest") or datetime.fromisoformat(a["when"])>datetime.fromisoformat(cutoff)):
                continue
            try:
                v=json.loads(a["body"])
            except ValueError:
                continue
            if not isinstance(v,dict) or v.get("publish") is not True:
                continue
            drafts.add(raw["seals"][n-1])
            links={k:v[k] for k in ("consulted draft","supersedes") if isinstance(v.get(k),str) and HEX.fullmatch(v[k])}
            add(home,raw,n,a,**links)
    motions={}
    for home,raw in sources.items():
        named={}
        for n,a in enumerate(raw["record"],1):
            f=a["fields"]
            if a["author"].removeprefix("author/") not in actors or not a.get("mandate") or datetime.fromisoformat(a["when"])>datetime.fromisoformat(cutoff):
                continue
            if a["kind"]=="propose" and f.get("charter") in drafts and f.get("matter")==MATTER and f.get("nomination") in (
                    "recommend a candidate","make no recommendation") and f.get("candidate") in actors|{"none"}:
                add(home,raw,n,a,charter=f["charter"],candidate=f["candidate"],nomination=f["nomination"])
                named[f["id"]]=raw["seals"][n-1]
                motions[raw["seals"][n-1]]=(home,f["charter"],f["candidate"])
            elif a["kind"]=="vote" and f.get("id") in named and f.get("value") in ("yes","no"):
                add(home,raw,n,a,motion=named[f["id"]],vote=f["value"])
            elif a["kind"]=="say":
                m=f.get("nomination motion",f.get("ballot"))
                if m in motions and motions[m][0]==home and f.get("choice")=="abstain":
                    add(home,raw,n,a,motion=m,choice=f["choice"])
                elif (m in motions and motions[m]==(home,f.get("charter"),a["author"][7:]) and f.get("candidate")==a["author"][7:]
                      and f.get("choice") in ("willing to be considered","decline consideration")):
                    add(home,raw,n,a,motion=m,charter=f["charter"],candidate=f["candidate"],choice=f["choice"])
                elif f.get("charter") in drafts and f.get("choice")=="retain charter without instrument":
                    add(home,raw,n,a,charter=f["charter"],choice=f["choice"])
    cases=[]
    founding_copy=None
    marker=stores/trial/"conference-incorporation.json"
    if marker.exists():
        filing=accepted_filing(trial,stores,cache)
        need(filing is not None,"Unverified charter filing in run archive.")
        conference=read_record(folder/CONFERENCE/"hosted.json",cache)[0]
        founding=conference["record"][0]
        need(not founding.get("body") and set(founding["fields"])=={"community","parties","founding evidence","episode"}
             and set(founding["fields"]["founding evidence"])=={"registration","release","charter","constitution",
                                                               "delegates","decisions","consents"},
             "Unexpected material in the native founding act.")
        for p in founding["fields"]["parties"]:
            need(set(p)<={"kind","id","provider","controller","label"},"Unexpected party data in the founding certificate.")
        # Nested native fields must retain their original insertion order for a byte-faithful replay.
        founding_copy={"act":json.dumps(founding,ensure_ascii=False,separators=(",",":")),"seal":filing["found"]}
        for home,r in filing["decisions"].items():
            w=r.get("opportunity")
            if w is None:
                continue
            motion=sources[home]["record"][r["n"]-1]
            lane,scope=ballot_route(motion,filing["charter"],filing["release"])
            case=case_from_witness(w,trial,home,r,r["head"],founding["when"],lane,filing["found"])
            need(w["task"]==f"{trial}-{home}-p4-{scope}-vote-{r['seal']}","Wrong founding ballot.")
            case["not before"]=motion["when"]
            case["charter"]=filing["charter"]
            case.update(phase=4,scope=scope)
            cases.append(case)
    return acts,cases,founding_copy


def archive_evidence(private,stores,people,series):
    from energy_archive import write_once
    from energy_run import receipt_index
    private,stores=Path(private),Path(stores)
    footprint=private/"ballot-evidence.json"
    if footprint.is_file():
        return json.loads(footprint.read_bytes())
    source=stores.resolve().parent/"koinonia-energy-dispatch"
    registered={p["agent"]:p for p in people}
    cases=phase_cases(private,series)
    history=receipt_index(source,registered)
    cutoff_by_trial={}
    nominations,foundings={},{}
    for trial,events in series.items():
        stamp=events["events"][-1]
        filename="trial-withdrawal.json" if stamp["what"]=="trial closed without publication" else "phase-five-closure.json"
        cutoff_by_trial[trial]=json.loads((private/"phases"/trial/filename).read_bytes())["when"]
        local=[p for p in people if f"{p['arm']}-{p['replication']}"==trial]
        acts,filing,founding=trial_materials(stores,trial,local,cutoff_by_trial[trial],{})
        cases.extend(filing)
        if founding:
            foundings[trial]=founding
        if acts:
            nominations[trial]=acts
    receipts={}
    def retain(agent,task,lane,cutoff,earliest=None):
        key=digest([agent,task,lane,cutoff,earliest])
        if key not in receipts:
            receipts[key]={"cutoff":cutoff,"not before":earliest,
                           "attempt":capture_invitation(source,registered[agent],task,lane,cutoff,earliest)}
        return key
    for case in cases:
        from energy_ballot import verify_opportunity
        from science import communities as api
        home,trial=case["home"],case["trial"]
        raw=json.loads((stores/trial/"communities"/home/"hosted.json").read_bytes())
        n=case["head"]["size"]
        frozen={**raw,"record":raw["record"][:n],"seals":raw["seals"][:n]}
        folded=api.run(raw["constitution"],[],frozen["record"],seals=frozen["seals"])
        ref=case["motion"]
        motion=frozen["record"][ref["n"]-1]
        decision=next((p for p in folded["state"]["proposals"] if p["id"]==motion["fields"].get("id")),None)
        members=[p for p in people if f"{p['arm']}-{p['replication']}"==trial and p["community"]==home]
        need(folded["replays"] and folded["head"]["root"]==case["head"]["root"] and frozen["seals"][ref["n"]-1]==ref["seal"]
             and motion["kind"]=="propose" and decision and decision["author"]==motion["author"]
             and verify_opportunity(frozen,folded,members,{"decision":decision,"ref":ref},trial=trial,phase=case["phase"],
                     source=source,cutoff=case["cutoff"],opportunity=case["opportunity"],scope=case["scope"],
                     lane=case["lane"],not_before=case.get("not before")),"The native frozen ballot does not verify.")
        w=case["opportunity"]
        linked=[]
        for i,a in enumerate(frozen["record"][ref["n"]-1:],ref["n"]):
            f=a["fields"]
            if (i==ref["n"] or a["kind"]=="vote" and f.get("id")==decision["id"]
                    or a["kind"]=="say" and f.get("ballot")==ref["seal"] and f.get("choice")=="abstain"):
                if a["author"].startswith("author/") and a["author"][7:] in registered:
                    linked.append({"agent":a["author"][7:],"home":home,"n":i,"seal":frozen["seals"][i-1],
                                   "kind":a["kind"],"when":a["when"]})
        case["source acts"]=linked
        case["receipts"]={party:retain(party[7:],w["task"],case["lane"],case["cutoff"],case.get("not before"))
                          for party in w["invited without a recorded response"]}
    consultation_turns=[]
    for name,files in history.items():
        p=registered[name]
        trial=f"{p['arm']}-{p['replication']}"
        act_rows=nominations.get(trial,[])
        if not act_rows:
            continue
        draft_prefixes={r["seal"][:16] for r in act_rows if r["kind"]=="deposit"}
        motions={r["seal"] for r in act_rows if r["kind"]=="propose"}
        before=cutoff_by_trial[trial]
        for path,r in files.items():
            task=r.get("task") or ""
            m=re.fullmatch(re.escape(f"{trial}-{p['community']}-p4-charter-nomination-")+
                           r"([0-9a-f]{16})-(?:vote-[0-9a-f]{64}|propose-(?:opening|[0-9a-f]{64}))",task)
            exact=(m and m[1] in draft_prefixes or task.startswith("nominee-consideration-") and task.removeprefix("nominee-consideration-") in motions
                   or re.fullmatch(r"charter-consultation-return-[0-9a-f]{20}(?:-repair-[0-9a-f]{16})?",task))
            if (not exact or r.get("state")!="completed" or not delivered_before(source,p,task,"manuscript",before)):
                continue
            consult=retain(name,task,"manuscript",before)
            if consult not in consultation_turns:
                consultation_turns.append(consult)
    bundle={"format":"noetarium.energy-ballot-custody/1","ballots":cases,"nomination acts":nominations,"foundings":foundings,
            "consultation turns":sorted(consultation_turns),"receipts":receipts}
    check_private(bundle,people)
    write_once(footprint,encoded(bundle).encode())
    return bundle


def check_private(bundle,people,*,public_records=None):
    registered={p["agent"]:p for p in people}
    need(bundle["format"]=="noetarium.energy-ballot-custody/1","Unknown ballot custody format.")
    used=set(bundle["consultation turns"])
    from energy_conference import rules,same_founding
    from science import communities as api
    certified={}
    for trial,ref in bundle["foundings"].items():
        a=json.loads(ref["act"])
        filing={**a["fields"]["founding evidence"],"found":ref["seal"]}
        c=rules()
        native=api.run(c,[],[a],seals=[ref["seal"]])
        need(native["replays"] and native["head"]["size"]==1 and same_founding({"constitution":c,"record":[a]},filing),
             "The archived founding act cannot reproduce its native seal.")
        for home,motion in filing["decisions"].items():
            if motion.get("opportunity") is not None:
                certified[(trial,home)] = (ref["seal"],a["when"],motion)
    cases_seen=set()
    for case in bundle["ballots"]:
        w=case["opportunity"]
        case_from_witness(w,case["trial"],case["home"],case["motion"],case["head"],case["cutoff"],case["lane"],case["anchor"])
        if case["lane"]!="deliberation":
            key=(case["trial"],case["home"])
            certified_seal,at,motion=certified[key]
            need(key not in cases_seen and (case["anchor"],case["cutoff"])==(certified_seal,at)
                 and case["motion"]==selected(motion,("n","seal")) and w==motion["opportunity"] and case["head"]==motion["head"],
                 "The archived charter ballot differs from its native founding act.")
            cases_seen.add(key)
        need(set(case["receipts"])==set(w["invited without a recorded response"]),"The frozen ballot omits a silent participant.")
        for party,key in case["receipts"].items():
            need(key in bundle["receipts"],"A decisive invitation is missing.")
            value=bundle["receipts"][key]
            row=value["attempt"]; person=registered[party[7:]]
            need(row["agent"]==person["agent"] and row["task"]==w["task"] and row["lane"]==case["lane"]
                 and person["community"]==case["home"] and f"{person['arm']}-{person['replication']}"==case["trial"]
                 and value["cutoff"]==case["cutoff"] and value["not before"]==case.get("not before"),
                 "Receipt substituted across ballots or frozen cutoffs.")
            used.add(key)
    need(used==set(bundle["receipts"]),"Unaccounted or missing ballot-custody evidence.")
    need(cases_seen==set(certified),"An incorporated home lost its retained ballot certificate.")
    for key in used:
        value=bundle["receipts"][key]; row=value["attempt"]
        need(key==digest([row["agent"],row["task"],row["lane"],value["cutoff"],value["not before"]])
             and all(HEX.fullmatch(v) for v in row["source hashes"].values()),"Invitation digest differs.")
        with TemporaryDirectory() as temporary:
            sandbox=Path(temporary)
            put_attempt(sandbox,row)
            need(delivered_before(sandbox,registered[row["agent"]],row["task"],row["lane"],value["cutoff"],not_before=value["not before"]),
                 "The archived invitation cannot independently establish delivery.")
    if public_records is not None:
        cache={}
        sets=list(bundle["nomination acts"].items())+[(c["trial"],c["source acts"]) for c in bundle["ballots"]]
        for trial,rows in sets:
            for row in rows:
                actor=registered[row["agent"]]
                need(trial==f"{actor['arm']}-{actor['replication']}" and row["home"]==actor["community"],
                     "Nomination evidence belongs to another trial or home.")
                key=(trial,row["home"],row["agent"])
                if key not in cache:
                    path=Path(public_records)/trial/row["home"]/(row["agent"]+".json")
                    cache[key]={a["place"]:a["seal"] for a in json.loads(path.read_bytes())["acts"]}
                need(cache[key].get(row["n"])==row["seal"],"An archived nomination act lacks its authenticated exit proof.")


def public_provenance(bundle):
    private_hash=digest(bundle)
    sources={"noetarium:"+digest(c):{"prov:type":"noetarium:VerifiedBallotOpportunity"} for c in bundle["ballots"]}
    for acts in bundle["nomination acts"].values():
        sources.update({"noetarium:"+a["seal"]:{"prov:type":"noetarium:CharterRecord"} for a in acts})
    verification="noetarium:ballot-archive-verification-"+private_hash
    return {"format":"noetarium.energy-ballot-provenance/1","private_sha256":private_hash,
            "ballots":len(bundle["ballots"]), "silent_opportunities":sum(len(c["receipts"]) for c in bundle["ballots"]),
            "nomination_acts":sum(map(len,bundle["nomination acts"].values())), "consultation_turns":len(bundle["consultation turns"]),
            "prov":{"prefix":{"prov":"http://www.w3.org/ns/prov#","noetarium":"https://noetarium.org/record/"},
                    "entity":{**sources,"noetarium:"+private_hash:{"prov:type":"noetarium:RestrictedBallotEvidence"}},
                    "activity":{verification:{"prov:type":"noetarium:ArchiveVerification"}},
                    "used":{("_:"+k.removeprefix("noetarium:")):{"prov:activity":verification,"prov:entity":k} for k in sources},
                    "wasGeneratedBy":{"_:custody":{"prov:activity":verification,"prov:entity":"noetarium:"+private_hash}}}}
