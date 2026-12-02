"""Typed optional-round terminal receipts and source-bound responses from fabricated homes."""
import hashlib
import json
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import patch

import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
import energy_charter_round as round_
import energy_charter_round_report as report
from check_energy_scoring import invite_receipt
from energy_roster import MATTER,roster


def run(check):
    people = roster()[:4]
    seal,reg = "4"*64,"5"*64
    key = round_.task_key(seal)
    auth = {"round":round_.ROUND,"registration":reg,"authorizedAt":"2026-11-29T08:00:00+09:00"}
    releases = {f"{p['arm']}-{p['replication']}":{"seal":seal,"registration":reg} for p in people}
    body = json.dumps({"publish":True,"consult nominations":True,**{k:"Independent fixture term "+k for k in report.CHARTER}})
    reserved = json.dumps({k:"UNLICENSED FIXTURE TEXT "+k for k in report.CHARTER})
    common = {"matter":MATTER,"episode":"fixture","release":seal,"round":round_.ROUND,"registration":reg}
    evidence = [{"kind":"deposit","fields":{**common,"digest":hashlib.sha256(body.encode()).hexdigest(),"kind":"document",
                 "document":"charter","topic":"charter","series":report.SERIES,"within":report.HOLDING},"body":body},
                {"kind":"say","fields":{**common,"choice":"decline charter origination"}},None,
                {"kind":"deposit","fields":{**common,"digest":hashlib.sha256(reserved.encode()).hexdigest(),"kind":"document",
                 "document":"charter","topic":"charter","series":report.SERIES,"within":report.HOLDING},"body":reserved}]
    homes = {}
    history = {p["agent"]:{} for p in people}
    def add_receipt(root,p,task,refs):
        path,r=invite_receipt(root,p,task,"2026-11-29T00:00:30Z",lane="manuscript")
        r.update(acts=refs,before=0)
        path.write_text(json.dumps(r))
        (path.parent/"scheduler.json").write_text('{"lane":"manuscript"}')
        history[p["agent"]][path]=r
        return r
    with TemporaryDirectory() as tmp:
        root = Path(tmp)
        for p,act in zip(people,evidence):
            home=p["community"]
            raw=homes.setdefault(home,{"record":[],"seals":[],"constitution":{"access":{"norms":[
                     {"who":"anyone","may":"consult","transmit":"any","object":report.HOLDING}]}}})
            refs=[]
            if act:
                n=len(raw["record"])+1;tag=hashlib.sha256((p["agent"]+" fixture").encode()).hexdigest()
                raw["record"].append({**act,"author":"author/"+p["agent"],"mandate":"fixture","when":"2026-11-29T00:00:30Z"})
                raw["seals"].append(tag)
                refs=[{"kind":act["kind"],"n":n,"seal":tag}]
            add_receipt(root,p,key,refs)
        add_receipt(root,people[0],"charter-draft",[])
        def collect():
            return report.tally(people,root,history,releases,lambda t,h:homes[h],auth,{"eligible at baseline":4})
        x=collect()
        check("the optional round separates original drafting, verified completed contacts, published deposits, clear refusal and silence",
              x["historical charter-drafting turns"]==1 and x["historical charter-drafting recipients"]==1 and
              x["totals"]=={"submitted":4,"completed":4,"completed without a signed draft or opt-out":1,
                            "completed without any admitted act":1,"new signed draft":1,"opt-out":1,"unverified attempts":0,
                            "signed charter deposit without publication permission":1,"other publication-authorized charter deposit":0,
                            "charter deposit with unverified format":0,"explicit consultation requests on a publication-authorized draft":1,
                            "repeated completed opportunities":0})
        check("an author's reserved deposit has only public location and act metadata and counts separately from silence",
              len([r for trial in x["trials"].values() for r in trial["responses"]
                   if r["kind"]=="signed charter deposit without publication permission"
                   and set(r)=={"act","seal","kind","agent","home"}])==1 and "UNLICENSED FIXTURE TEXT" not in json.dumps(x))
        check("a recorded opt-out and source seal are public while the charter prose, token and session details stay private",
              "decline charter origination" not in json.dumps(x) and "Independent fixture term" not in json.dumps(x)
              and "test-thread" not in json.dumps(x) and "requested nominations" in json.dumps(x))
        original=homes[people[0]["community"]]["seals"][0]
        homes[people[0]["community"]]["seals"][0]="a"*64
        bad=collect()["totals"]
        check("a substituted native act remains uncovered instead of becoming a silent completion or new charter",
              bad["completed"]==4 and bad["new signed draft"]==0 and bad["unverified attempts"]==1
              and bad["completed without a signed draft or opt-out"]==1)
        homes[people[0]["community"]]["seals"][0]=original
        with patch.object(round_,"receipts",side_effect=ValueError("private fixture value")):
            x=collect()
        check("a failed terminal verification is separate from receipt submission and discloses no private diagnostic",
              x["totals"]["submitted"]==4 and x["totals"]["completed"]==0 and x["totals"]["unverified attempts"]==4
              and "private fixture value" not in json.dumps(x))
