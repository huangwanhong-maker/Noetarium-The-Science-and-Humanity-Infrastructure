"""Read a receiving office's term and authenticated witness in a detached native Forum."""
import json
from pathlib import Path
import sys

APP = Path(__file__).resolve().parents[3]  # applications/koinonia
sys.path[:0] = [str(APP), str(APP.parents[1]/"api/python")]
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
import energy_sponsor_witness as witness
from energy_roster import MATTER,grant_for,roster
from koinonia import energy_ground as ground,passports
from koinonia.gateway import Gateway
from koinonia.node import Node
from science import communities as api


def check(name,value):
    print(json.dumps({"kind":"assert","name":"Book 2 receiving office: "+name,"ok":bool(value)}),flush=True)
    assert value,name


def main():
    api.ENGINE.keep(1)
    node=Node(rate=6000)
    forum="energy-residents-forum"
    league=ground.LEAGUE
    person=next(p for p in roster() if p["agent"]=="energy-gpt-036")
    who="author/"+person["agent"]
    author={"id":"author","kind":"person"}
    # The fixture has a real owner from founding so that an authorised later recovery can be exercised.
    node.found(league,"platform-league","author",[["author","registrar"]],[author])
    node.notary=league
    node.found(forum,"organisation","author",[["author","board"],["owners-fixture","legal person"]],
               [author,{"id":"owners-fixture","kind":"organisation"}],constitution=ground.local_constitution(forum),office="board")
    ground.act(node,forum,"author","recognise",{"of":league,"level":"evidence"})
    issuer=passports.found_household(node,"author",[{"id":who,"provider":"openai"}],"issuer")
    old=passports.issue(node,issuer,"author",grant_for(person))
    gateway=Gateway(node)
    def post(credential,path,body):
        return gateway.handle("POST","/c/"+forum+"/"+path,{},{"Authorization":"Bearer "+credential},body,"127.0.0.1")[:2]
    assert post(old["credential"],"present",{"passport":old["passport"]})[0]==201
    assert post(old["credential"],"acts",{"kind":"apply","fields":{"id":"enquire","position":"enquirer","matter":MATTER}})[0]==201
    assert post(old["credential"],"acts",{"kind":"petition","fields":{"id":"please","kind":"rule","about":"home sponsorship","matter":MATTER}})[0]==201
    h=node.hosted(forum)
    petition={"agent":person["agent"],"source":{"n":len(h.record),"seal":h.seals[-1]}}
    new=passports.issue(node,issuer,"author",{**grant_for(person),"id":"fixture-second","kinds":["present","propose"]})
    passport=new["passport"]
    head=passport["issuer"]["witnesses"][0]["head"]
    def key():
        return witness.invitation_key(h.to_json(),{"state":node.state(forum)},person,petition,passport,{})
    check("the fresh household proof verifies independently against its genuine league witness",
          api.verify_passport(passport,notaries=[{"community":league,**head}],host=forum)["holds"])
    check("a current founding board can report the fresh head",key()=="energy-p3-present-"+petition["source"]["seal"])
    node.tick(forum,41)
    unchanged=len(h.record),len(h.journal)
    try:
        witness.before_issuance(node,forum)
        blocked=False
    except ValueError as exc:
        blocked="board" in str(exc)
    check("turn expiry prevents a new issuance or paid invitation even before the next admitted act",
          blocked and key() is None and unchanged==(len(h.record),len(h.journal)))
    status,out=post(new["credential"],"present",{"passport":passport})
    check("the receipt gives both the certificate refusal and the actual office's rejected report",
          status==403 and "no notary" in out["refused"] and out["notary report"]["status office"]=="board"
          and out["notary report"]["head"]==head and "position" in out["notary report"]["reason"])
    status,_=post(old["credential"],"acts",{"kind":"report","fields":{"head of":league,**head,"matter":MATTER}})
    check("an admitted resident report cannot substitute for the status office",status==201 and key() is None
          and not witness.known_head(node.state(forum),league,head))
    # The Forum constitution delegates this election to any one of its founding owners.
    ground.act(node,forum,"owners-fixture","admit",{"whom":"author","position":"board"})
    restored=key()
    check("a real native appointment opens one distinct presentation opportunity",restored.endswith("-office-"+h.seals[-1]))
    witness.witness_receipt(node,forum,passport)
    recorded=len(h.record)
    witness.witness_receipt(node,forum,passport)
    check("registering the exact witnessed head is idempotent and keeps the restored invitation stable",
          witness.known_head(node.state(forum),league,head) and len(h.record)==recorded and key()==restored)
    node.tick(forum,41)
    assert post(old["credential"],"acts",{"kind":"say","fields":{"matter":MATTER,"message":"A later round."}})[0]==201
    check("a previously authoritative head remains usable after a later expiry without creating a second invitation",
          key()==restored and not any(p["position"]=="board" for p in node.state(forum)["positions"]))
    check("only the holder's own authenticated presentation completes the handoff",
          all(a.get("mandate")!="fixture-second" for a in h.record) and post(new["credential"],"present",{"passport":passport})[0]==201)


if __name__=="__main__":
    main()
