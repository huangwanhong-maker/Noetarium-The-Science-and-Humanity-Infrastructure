"""An admitted enquiry contribution followed by a real, natively refused departure."""
import asyncio
from datetime import datetime, timedelta, timezone
from hashlib import sha256
import json
from types import SimpleNamespace
from unittest.mock import patch

import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
from energy_deliberation import snapshot
from energy_roster import MATTER, target_for
import energy_home_exit as departures


def run(check, node, gateway, person, ident, source, registration, release, credential):
    home, name = person["community"], person["agent"]
    trial, stores = node.folder.name, node.folder.parent
    target = target_for(person)
    root = stores / "departure-test"
    label = "home-enquiry-"+source+"-personal"
    folder = root / "tasks" / sha256(("deliberation\0"+label+"\0"+name).encode()).hexdigest()[:32] / "1" / name
    (folder / "io-log").mkdir(parents=True)
    path, log = folder/"turn.json", folder/"io-log"/(name+".jsonl")
    def put(file, obj):
        file.write_text(json.dumps(obj),encoding="utf-8")
    def records(file, rows):
        file.write_text("".join(json.dumps(row)+"\n" for row in rows),encoding="utf-8")
    def now():
        return datetime.now(timezone.utc).isoformat()
    def post(kind, fields, body=None):
        data={"kind":kind,"fields":fields}
        if body is not None:
            data["body"]=body
        return gateway.handle("POST",target.base+"/acts",{},{"Authorization":"Bearer "+credential},data,"127.0.0.1")[:2]

    node.tick(home)
    h=node.hosted(home)
    # Set the disposable node one admission short of its actual receiving budget.
    h.received[h.turn]=h.constitution["receiving"]["per round"]-1
    start=(datetime.now(timezone.utc)-timedelta(seconds=1)).isoformat()
    before=len(h.record)
    original_round=h.turn
    body="My source-limited account for the enrolled home enquiry."
    fields={"matter":MATTER,"registration":registration,"release":release,"proposal":ident,"source":source,
            "within":"coordination reports","kind":"document","holding":"departure-fixture-report",
            "document":"personal home enquiry evidence","digest":sha256(body.encode()).hexdigest()}
    a, deposited=post("deposit",fields,body)
    at=now()
    b, refused=post("leave",{"position":"enquirer","matter":MATTER})
    exit_at,end=now(),now()
    check("a disposable home admits the registered evidence and journals the following departure's receiving refusal",
          a==201 and deposited.get("admitted") and b==429 and refused.get("admitted") is False)
    receipt={"agent":name,"node":target.origin,"provider":"openai","community":home,"state":"completed","before":before,
             "hostPid":701,"task":label,"submitted":start,"ended":end,"acts":[{"n":deposited["n"],"seal":deposited["seal"],"kind":"deposit"}],
             "session":{"model":person["model"],"thread":"fixture-thread","turn":"fixture-turn"}}
    put(path,receipt)
    put(folder/"scheduler.json",{"lane":"deliberation","homeRound":original_round})
    put(folder/"recovery-status.json",{"pid":701,"at":end,"agents":{name:{**person,"state":"completed","ended":end,
        "resolved_model":person["model"],"thread_id":"fixture-thread","turn_id":"fixture-turn"}}})
    records(folder/"recovery-events.jsonl",[{"agent":name,"at":start,"state":"starting-turn","thread_id":"fixture-thread","resolved_model":person["model"]},
        {"agent":name,"at":start,"state":"dispatched","turn_id":"fixture-turn","dispatched_at":start},
        {"agent":name,"at":end,"state":"completed","ended":end}])
    common={"method":"POST","authenticated":True,"directContact":True,"path":target.base+"/acts"}
    first={**common,"at":at,"kind":"deposit","status":201,"admitted":True,"seal":deposited["seal"]}
    last={**common,"at":exit_at,"kind":"leave","status":429,"admitted":False}
    records(log,[first,last])
    raw,folded=snapshot(stores,trial,home,{})
    release_read={"registration":registration,"seal":release,"heads":{home:{"size":0}}}
    def evidence(r=receipt, rel=release_read):
        return departures.evidence(path,r,person,raw,folded,root,rel)
    seal=evidence()
    check("the actor's transport and the verified native conduct/act pair identify one refused departure",
          seal and len(seal)==64)
    check("a substituted registration release, task-thread identity or later presented position cannot prove a refusal",
          not evidence(rel={**release_read,"seal":"f"*64}) and
          not evidence({**receipt,"session":{**receipt["session"],"thread":"another-thread"}})
          and not departures.evidence(path,receipt,person,raw,{"state":{"positions":[]}},root,release_read))
    alternate={**raw,"record":[*raw["record"][:-1],{**raw["record"][-1],"fields":{**fields,"proposal":"another-ballot"}}]}
    check("an admitted deposit on a different home motion cannot stand in for the registered research contribution",
          not departures.evidence(path,receipt,person,alternate,folded,root,release_read))
    for wrong in ({**last,"kind":"vote"},{**last,"authenticated":False},{**last,"status":503}):
        records(log,[first,wrong])
        assert not evidence()
    records(log,[first,last,last])
    check("competing writes, unauthenticated reports and other refusal causes do not create an exit opportunity",not evidence())
    records(log,[first,last])
    paths={path:receipt}
    def offered(advance=False, history=paths):
        return departures.opportunity(person,history,stores,root,{},advance=advance)
    with patch("energy_progression.phase_four_release",return_value=release_read):
        check("observing only publishes no marker and the original receiving round cannot generate an exit offer",
              not offered() and not (root/"exit-refusals").exists() and not offered(True) and
              (root/"exit-refusals"/(seal+".json")).is_file() and not offered())
        node.tick(home)
        task=offered()
        check("a strictly later home round opens one independent seal-bound voluntary option",
              task and task["key"]=="home-exit-"+seal and task["one opportunity"] and "do nothing" in task["prompt"])
        check("a completed exit-only invitation with no act closes that particular recovery",
              not offered(history={**paths,folder/"other":{**receipt,"task":task["key"],"acts":[]}}))
        async def test_scope():
            seen=[]
            async def normal(*args):
                seen.append(args)
                return True
            call=departures.scoped_tools(SimpleNamespace(call=normal),person,target)
            leave={"path":target.base+"/acts","body":{"kind":"leave","fields":{"position":"enquirer","matter":MATTER}}}
            bad=[(name,"community_act",{**leave,"path":"/c/platform-league/acts"}),(name,"community_act",{**leave,"body":{"kind":"deposit","fields":{}}}),
                 (name,"community_act",{**leave,"body":{"kind":"leave","fields":{"position":"all","matter":MATTER}}}),
                 (name,"community_read",{"path":"@phase-input"}),("other","community_act",leave)]
            for args in bad:
                try:
                    await call(*args)
                except ValueError:
                    continue
                return False
            if seen:
                return False
            await call(name,"community_read",{"path":target.base+"/record/mine"})
            await call(name,"community_act",leave)
            try:
                await call(name,"community_act",leave)
            except ValueError:
                return [e[1] for e in seen]==["community_read","community_act"]
            return False
        check("the fresh transport exposes only own reads and at most one explicit home enquirer departure",
              asyncio.run(test_scope()))
        assert post("say",{"matter":MATTER,"text":"A subsequent independent decision."})[0]==201
        check("a later signed participant decision closes the prior departure offer",not offered())
