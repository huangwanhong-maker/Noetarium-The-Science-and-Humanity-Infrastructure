"""Separate Codex terminal evidence from a real native admission and an unanswered HTTP write."""
import json
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
import energy_reconciliation as r
import energy_cutover as cut
from energy_roster import grant_for, roster, target_for
from prepare_energy_ground import prepare
from koinonia import passports
from koinonia.gateway import Gateway
from koinonia.node import Node


def check(name, ok):
    print(json.dumps({"kind": "assert", "name": "energy reconciliation: "+name, "ok": bool(ok)}))
    assert ok, name


def denied(fn):
    try:
        fn()
    except ValueError:
        return True
    return False


def put(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(data))


def subscription_refusals():
    p = roster()[0]
    name, target = p["agent"], target_for(p)
    at, end = "2026-11-29T01:00:00Z", "2026-11-29T01:00:02Z"
    task, lane = "synthetic-home-ballot", "deliberation"
    key = r.hashlib.sha256((lane + "\0" + task + "\0" + name).encode()).hexdigest()[:32]
    with TemporaryDirectory() as tmp:
        folder = Path(tmp) / "tasks" / key / "1" / name
        path, proof = folder / "turn.json", folder / "subscription-refusal.json"
        receipt = {"agent": name, "provider": "openai", "node": target.origin, "community": target.community,
                   "before": 55, "state":"needs reconciliation", "error":"ValueError", "submitted":at,
                   "task":task, "prompt_sha256":"a"*64, "hostPid":83, "sessionPid":84}
        failure = {"codexErrorInfo":"usageLimitExceeded", "message":"Synthetic provider limit", "additionalDetails":None}
        actor = {**p,"state":"failed","thread_id":"subscription-thread","resolved_model":p["model"], "turn_id":"attempt",
                 "completed_turn":"attempt","ended":end,"dispatched_at":at,"provider_error":failure["message"],"error":failure}
        status = {"at":end,"pid":83,"counts":{"failed":1},"agents":{name:actor}}
        events = [{"state":"starting-turn","at":at,"agent":name,"thread_id":actor["thread_id"],"resolved_model":p["model"]},
                  {"state":"dispatched","at":at,"agent":name,"turn_id":"attempt","dispatched_at":at},
                  {"at":end,"agent":name,"provider_error":failure["message"]},
                  {"state":"failed","at":end,"agent":name,"ended":end,"error":failure}]
        put(path, receipt)
        put(folder / "roster.json", [p])
        put(folder / "scheduler.json", {"lane":lane,"at":at,"homeRound":0})
        put(folder / "recovery-status.json", status)
        log = folder / "recovery-events.jsonl"
        def event_log(items):
            log.write_text("".join(json.dumps(i) + "\n" for i in items), encoding="utf-8")
        event_log(events)
        for directory in ("io-log","request-state","wait-state","workdir"):
            (folder / directory).mkdir()
        dry = lambda: r.reconcile_usage_limit(path,receipt,p,persist=False)
        check("a genuine terminal quota refusal with no work verifies without changing any receipt", dry() and not proof.exists())
        for label, fields in (("first tool",{"first_tool":"community_read"}),("thread",{"thread_id":"other"}),
                              ("turn",{"completed_turn":"other"}),("model",{"resolved_model":"other"}),
                              ("provider text without a native refusal code",{"error":{**failure,"codexErrorInfo":"serverOverloaded"}})):
            put(folder / "recovery-status.json", {**status,"agents":{name:{**actor,**fields}}})
            check("a conflicting "+label+" defeats a no-work classification", not dry())
        put(folder / "recovery-status.json", status)
        event_log(events[:2] + [{"at":at,"agent":name,"state":"working","first_tool":"community_act"}] + events[2:])
        check("even an unacknowledged tool attempt blocks subscription reconciliation", not dry())
        event_log(events)
        for section, leaf in (("io-log",name+".jsonl"),("request-state","unknown.inflight"),("wait-state","held.json"),("workdir","result")):
            marker = folder / section / leaf
            marker.write_bytes(b"evidence")
            check("the retained "+section+" evidence prevents a no-work claim", not dry())
            marker.unlink()
        put(folder / "scheduler.json",{"lane":"conference","at":at})
        check("a receipt bound to a different scheduler lane or motion is ineligible", not dry())
        put(folder / "scheduler.json",{"lane":lane,"at":at,"homeRound":0})
        original = path.read_bytes()
        native = {q:q.read_bytes() for q in (log,folder / "recovery-status.json")}
        check("reconciliation preserves the exact original and both native evidence sources",
              r.reconcile_usage_limit(path,receipt,p) and cut.read(proof)["originalUtf8"].encode() == original
              and all(q.read_bytes()==raw and cut.read(proof)["sourceUtf8"][q.name].encode()==raw for q,raw in native.items()))
        final = cut.read(path)
        check("a refused provider turn is distinct from a delivery and rechecks idempotently",
              final["state"]=="subscription refused" and final["acts"]==[] and final["refusalCode"]=="usageLimitExceeded"
              and r.reconcile_usage_limit(path,final,p))
        event_log([*events[:-1],{**events[-1],"ended":at}])
        check("a changed terminal event defeats even an existing refusal sidecar", not r.reconcile_usage_limit(path,final,p))


def main():
    subscription_refusals()
    r.api.ENGINE.keep(1)
    p = next(x for x in roster() if x["agent"] == "energy-gpt-171")
    name, target = p["agent"], target_for(p)
    trial, home = f"{p['arm']}-{p['replication']}", p["community"]
    with TemporaryDirectory() as temp:
        base = Path(temp)
        root, stores = base / "run", base / "koinonia-energy-nodes"
        store = stores / trial
        prepare(store, target.origin + "/")
        n = Node(store, name="test", url=target.origin + "/")
        gate = Gateway(n)
        issuer = passports.found_household(n, "author", [{"id":"author/"+name,"provider":"openai"}])
        issued = passports.issue(n, issuer, "author", grant_for(p))
        before = n.session(home).head["size"]
        status, result, _, _ = gate.handle("POST", target.base+"/present", {}, {"Authorization":"Bearer "+issued["credential"]},
                                           {"passport":issued["passport"]},"127.0.0.1")
        assert status == 201
        folder = root / "community-1" / name
        path = folder / "turn.json"
        at = "2026-11-28T17:51:00Z"
        ended = "2026-11-28T17:54:00Z"
        receipt = {"agent":name,"provider":"openai","node":target.origin,"community":home,"before":before,
                   "state":"needs reconciliation","submitted":at,"error":"TimeoutError"}
        put(path,receipt)
        actor={**p,"state":"completed","error":None,"ended":ended,"thread_id":"thread","turn_id":"turn","resolved_model":p["model"]}
        put(folder/"recovery-status.json", {"agents":{name:actor},"pid":25800,"at":ended})
        events=[{"state":"starting-turn","at":at,"thread_id":"thread","resolved_model":p["model"]},
                {"state":"dispatched","at":at,"dispatched_at":at,"turn_id":"turn"},
                {"state":"completed","at":ended,"ended":ended,"error":None}]
        (folder/"recovery-events.jsonl").write_text("".join(json.dumps({**e,"agent":name})+"\n" for e in events))
        reqdir=folder/"request-state"/name
        rid,key="d"*32,"e"*64
        marker=reqdir/(key+".inflight")
        request={"request_id":rid,"fingerprint":key,"host":25800,"started":"2026-11-28T17:52:00Z","tool":"community_act",
                 "complete":True,"last":None,"response":{"success":False,"contentItems":[{"type":"inputText",
                            "text":json.dumps({"error":r.UNKNOWN})}]}}
        put(reqdir/(rid+".json"), request)
        marker.write_text(rid)
        logfile=folder/"io-log"/(name+".jsonl")
        logfile.parent.mkdir()
        posts=[{"path":target.base+"/present","status":201,"admitted":True,"seal":result["seal"],"at":at},
               {"path":target.base+"/acts","kind":"apply","status":None,"at":"2026-11-28T18:02:00Z"}]
        logfile.write_text("".join(json.dumps({**row,"method":"POST","authenticated":True,"directContact":True})+"\n" for row in posts))
        parsed = r.reading(path, receipt, p, stores)
        check("a native completed turn and one uncertain application are different outcomes",
              parsed["session"]["turn"]=="turn" and [a["kind"] for a in parsed["acts"]]==["present"]
              and [op["kind"] for op in parsed["protectedMutations"]]==["apply"] and r.reading(path,receipt,p,stores)==parsed)
        marker.write_text("c"*32)
        put(reqdir/("c"*32+".json"),request)
        check("the exact durable request fingerprint and returning host must agree",denied(lambda:r.reading(path,receipt,p,stores)))
        marker.write_text(rid)
        actor["state"]="working"
        put(folder/"recovery-status.json",{"agents":{name:actor},"pid":25800,"at":ended})
        check("a snapshot without terminal provider evidence permits no repair",denied(lambda:r.reading(path,receipt,p,stores)))
        actor["state"]="completed"
        put(folder/"recovery-status.json",{"agents":{name:actor},"pid":25800,"at":ended})
        original=path.read_bytes()
        r.recover(path,receipt,p,stores,root)
        fixed=cut.read(path)
        proof=cut.read(folder/"terminal-reconciliation.json")
        check("the original bytes and evidence digests survive a terminal correction",
              proof["originalUtf8"].encode()==original and proof["sha256"]==fixed["originalReceiptSha256"]
              and fixed["state"]=="completed" and "error" not in fixed and marker.exists())
        guard=object.__new__(r.GuardedCommunity)
        guard.identity=name; guard.target=target; guard.guard_dir=root/"protected-mutations"/name
        def send(kind, ident="old"):
            body={"kind":kind,"fields":{"id":ident,"position":"enquirer","matter":target.matter}}
            return guard.exchange("POST",target.base+"/acts",target.base+"/acts",b"",{},body)
        with patch.object(r.LoggedCommunity,"exchange",return_value="sent") as contact:
            check("the held type cannot reach the gateway on a fresh turn while distinct actions still can",
                  denied(lambda:send("apply")) and denied(lambda:send("join")) and send("question")=="sent" and contact.call_count==1)
        cutdir=cut.receipt_path(root).parent/trial
        cutdir.mkdir(parents=True)
        source=store/"communities"/home/"hosted.json"
        (cutdir/(home+".json")).write_bytes(source.read_bytes())
        founding=cut.read(store/"book-two-founding.json")
        founding.update(arm=p["arm"],replicate=p["replication"],**{"registration seal":"a"*64})
        put(store/"book-two-founding.json",founding)
        (cutdir/"book-two-founding.json").write_bytes((store/"book-two-founding.json").read_bytes())
        op=fixed["protectedMutations"][0]
        case=cut.expected_case(root,stores,p,op)
        port,old,new,_=cut.CASES[name]
        note={"registration":"a"*64,"executedScriptSha256":cut.SCRIPT,"priorDispatcherPid":cut.DISPATCHER,
              "cases":{**dict.fromkeys(cut.CASES,{}),name:case},
              "processWitnesses":{name:{"pid":new,"port":port,"oldExited":True,"dispatcherExited":True,"bound":True,"trial":True,
                                         "started":"2026-11-28T18:09:11.7965742Z"}}}
        barrier=cut.archive.sealed("a"*64,when="2026-11-28T18:10:00Z",what="terminal transport custody barrier",
                                   who="local trial gateway custodian",about=cut.STAMP,note=json.dumps(note,sort_keys=True))
        put(cut.receipt_path(root),barrier)
        assert r.settle(path,fixed,p,stores,root)
        fresh=cut.read(path)
        allow=fresh["settledAtCutover"][0]
        check("a proven gateway replacement closes institutional uncertainty without claiming an HTTP refusal",
              not fresh["protectedMutations"] and allow["httpOutcome"]=="unknown" and allow["admissionThroughBarrier"] is False
              and not r.settle(path,fresh,p,stores,root))
        with patch.object(r.LoggedCommunity,"exchange",return_value="sent") as contact:
            check("only the independently named fresh enquirer application can reach the new gateway",
                  denied(lambda:send("apply","old")) and denied(lambda:send("join",allow["freshApplicationId"]))
                  and send("apply",allow["freshApplicationId"])=="sent" and contact.call_count==1)
        note["cases"][name]["priorPid"]=new
        put(cut.receipt_path(root),{**barrier,"note":json.dumps(note)})
        check("a changed cutover evidence or old gateway identity defeats the release",denied(lambda:cut.allowance(root,stores,p,op)))
        peer=next(q for q in roster() if q["port"]==target.port and q["community"]==home and q["agent"]!=name)
        second=passports.found_household(n,"author",[{"id":"author/"+peer["agent"],"provider":"openai"}],"test-peer-home")
        sender=passports.issue(n,second,"author",grant_for(peer))
        def peer_post(route,data):
            status,response,_,_=gate.handle("POST",target.base+route,{},{"Authorization":"Bearer "+sender["credential"]},data,"127.0.0.1")
            assert status==201, status
            return response
        peer_post("/present",{"passport":sender["passport"]})
        peer_post("/acts",{"kind":"apply","fields":{"position":"enquirer","id":"test-peer-seat"}})
        incoming=peer_post("/acts",{"kind":"say","fields":{"matter":target.matter,"channel":"book coordination",
                            "recipient":name,"message":"synthetic invitation"}})
        reply={"matter":target.matter,"channel":"book coordination","recipient":peer["agent"],"message":"a different reply",
               "in reply to":incoming["seal"]}
        check("a genuinely new signed peer invitation permits its own addressed reply and preserves the old say",
              r.fresh_reply(name,target,root,case,reply) and not r.fresh_reply(name,target,root,case,{**reply,"recipient":"all"})
              and not r.fresh_reply(name,target,root,case,{**reply,"in reply to":result["seal"]}))


if __name__ == "__main__":
    main()
