"""Exercise a voluntary proposal grant through a detached native gateway and isolated holder custody."""
import hashlib
import json
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
from types import SimpleNamespace
from unittest.mock import patch

APP = Path(__file__).resolve().parents[3]  # applications/koinonia
sys.path[:0] = [str(APP),str(APP.parents[1]/"api/python")]
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
import energy_sponsor_passport as grant
import energy_sponsorship as route
import issue_energy
from energy_charter_mandates import seat_rights
from energy_deliberation import snapshot
from energy_roster import MATTER, grant_for, household_for, roster, target_for
from koinonia import energy_ground, passports
from koinonia.gateway import Gateway
from koinonia.node import Node
from science import communities as api


def check(name,value):
    print(json.dumps({"kind":"assert","name":"climate home proposal mandate: "+name,"ok":bool(value)}),flush=True)
    assert value,name


def main():
    api.ENGINE.keep(1)
    people = [p for p in roster() if grant.trial_of(p)=="humanist-1"]
    local = [p for p in people if p["community"]=="energy-delta-polity"]
    person = next(p for p in local if "propose" not in grant_for(p)["kinds"])
    home, issuer, agent = person["community"], household_for(person), person["agent"]
    who, registration, frozen, inventory = "author/"+agent, "a"*64, "b"*64, "c"*64
    with TemporaryDirectory() as temp:
        settings = Path(temp)/"private"
        settings.mkdir()
        store = Path(temp)/"nodes"/"humanist-1"
        node = Node(store,url=target_for(person).origin+"/",rate=6000)
        energy_ground.found_trial(node)
        gateway = Gateway(node)
        credentials = {}
        for household in sorted({household_for(p) for p in local}):
            group=[p for p in local if household_for(p)==household]
            passports.found_household(node,"author",[{"id":"author/"+p["agent"],"provider":"openai"} for p in group],household)
            for p in group:
                credentials[p["agent"]]=passports.issue(node,household,"author",
                    {**grant_for(p),"id":issue_energy.grant_id(p)})
        def call(name, path, body, token=None, remote=False):
            node.tick(name)
            return gateway.handle("POST","/c/"+name+"/"+path,{},
                                  {"Authorization":"Bearer "+token} if token else {},body,"192.0.2.1" if remote else "127.0.0.1")[:2]
        for p in local:
            pair=credentials[p["agent"]]
            assert call(home,"present",{"passport":pair["passport"]},pair["credential"])[0]==201
            assert call(home,"acts",{"kind":"apply","fields":{"id":"enquire-"+p["agent"],"position":"enquirer","matter":MATTER}},pair["credential"])[0]==201
        original=credentials[agent]
        issue_energy.save_issued(person,{"admitted":True,**original},settings)
        peer = next(p for p in local if "propose" in grant_for(p)["kinds"])
        status, ref = call(home,"acts",{"kind":"propose","fields":{"id":"fixture-frozen","registration":registration,
            "decision":"coordinate enquiry","matter":MATTER,"stage":"2"}},credentials[peer["agent"]]["credential"])
        assert status==201
        frozen_ref = {k:ref[k] for k in ("n","seal")}
        for p in local:
            if "propose" in grant_for(p)["kinds"]:
                assert call(home,"acts",{"kind":"leave","fields":{"matter":MATTER,"position":"enquirer"}},credentials[p["agent"]]["credential"])[0]==201
        def optin(scope,release=None):
            body={"kind":"petition","fields":route.petition_fields(person,registration,frozen,inventory,scope,release)}
            status,out=call(home,"acts",body,original["credential"])
            assert status==201,out.get("refused")
            raw,_=snapshot(store.parent,store.name,home,{})
            return route.petition_from_act(raw,person,out["n"],out["seal"],registration,frozen,inventory)
        request=optin(route.NARROW)
        check("personal petition uses the authenticated original passport",request and request["phase"]==3)
        principal=passports.principal_credential(node,issuer,"author")
        chosen={agent:request}
        tokens=[]
        def http(target, path, data, credential=None):
            assert target.origin==target_for(person).origin
            if path=="/api/node/principal":
                return {"credential":principal}
            tokens.append(data["holder_digest"])
            status,out=call(issuer,path.split("/")[-1],data,credential)
            assert status==201,out
            return out
        def begin(req):
            grant.handoff(person,req,settings=settings,post=http)
            return grant.pair(person,req,settings)
        with patch.object(route,"petitions",return_value=chosen),patch("book_agents.settings",return_value=settings):
            sample={"agent":agent,"petition":request["source"]["seal"],"holder_digest":"d"*64}
            check("household issuance requires its local principal",
                  call(issuer,"energy-home-proposal-passports",sample)[0]==403 and
                  call(issuer,"energy-home-proposal-passports",sample,principal,True)[0]==403)
            with patch.object(route,"petitions",return_value={}):
                check("an unrequested supplemental grant is refused",call(issuer,"energy-home-proposal-passports",sample,principal)[0]==409)
            # Interrupt after genuine grant admission and witnessed assembly, before its public receipt is retained.
            save=grant.save
            def interruption(path,value,**kwargs):
                if path == grant.public_path(store,grant.mandate_id(person,request)):
                    raise OSError("fixture interruption")
                return save(path,value,**kwargs)
            with patch.object(grant,"save",side_effect=interruption):
                try:
                    begin(request)
                except AssertionError:
                    pass
                else:
                    raise AssertionError("did not interrupt")
            only=lambda p:[a["grant"] for a in node.hosted(issuer).record if a["kind"]=="mandate" and a["grant"]["id"]==grant.mandate_id(person,p)]
            check("the native grant survives an interrupted response with a distinct escrowed bearer",len(only(request))==1 and not grant.issued(person,request))
            with patch.object(route,"petitions",return_value={}):
                token, passport=begin(request)
            repeated=begin(request)
            check("re-entry recovers the same distinct credential and single household mandate",
                  repeated==(token,passport) and len(set(tokens))==1 and len(only(request))==1 and token!=original["credential"])
            check("original documents and ordinary identity are retained",
                  json.loads((settings/agent/"passport.json").read_bytes())==original["passport"] and
                  original["credential"] in (settings/agent/"prompt.txt").read_text(encoding="utf-8"))
            check("sponsorship binds one home, one matter, zero spend and its authenticated petition",
                  grant.matching_grant(passport["mandate"],person,request) and grant.historical_grant(store,person,only(request)[0]))
            raw,fold=snapshot(store.parent,store.name,home,{})
            from energy_household_status import classify
            reading = classify(person,request,store.parent,{})
            check("the observer verifies the native household grant and handoff before presentation",
                  reading["issued"] is True and reading["handoff"]=="verified" and reading["state"]=="awaitingPresentation")
            with patch.object(grant,"pair",side_effect=PermissionError("unpublished fixture detail")):
                denied = classify(person,request,store.parent,{})
                _, withheld = route.route(raw,fold,local,registration,frozen,inventory,request["source"]["n"]-1,{})
                check("an inaccessible holder pair leaves its own invitation pending and the observed handoff unknown",
                      not withheld and denied["issued"] is True and denied["state"]=="unverified"
                      and denied["handoff"]=="unverified" and "unpublished" not in json.dumps(denied))
            _,offers=route.route(raw,fold,local,registration,frozen,inventory,request["source"]["n"]-1,{})
            check("a phase-three presentation offers only the requested scoring scope",
                  len(offers)==1 and "sponsor the decision" in offers[0][1]["prompt"]
                  and "@conference-instrument" not in offers[0][1]["prompt"])
            def send(method,path,body):
                info=SimpleNamespace(sponsorship_task="energy-p3-present-"+request["source"]["seal"], target=target_for(person),
                                     sponsor_person=person,bearer=original["credential"],passport=original["passport"])
                return grant.client_request(info,method,path,path,body,lambda c,*x: (c.bearer,c.passport))
            check("only the exact presentation task selects the new passport; reads and other acts keep the old",
                  send("POST","/c/"+home+"/present",{})==(token,passport) and
                  all(send(m,p,b)[0]==original["credential"] for m,p,b in [
                      ("GET","/c/"+home+"/record/mine",{}),("POST","/c/"+home+"/acts",{"kind":"vote"})]))
            with patch("energy_progression.current_phase",return_value=3),patch("energy_scoring.frozen_record",return_value=(frozen,{},None)):
                check("native supplemental presentation requires its own bearer",
                      call(home,"present",{"passport":passport},original["credential"])[0]==401 and
                      call(home,"present",{"passport":passport},token)[0]==201)
                check("the observer closes the same petition following its native presentation",
                      classify(person,request,store.parent,{})["state"]=="presented")
                from check_energy_scoring_brief import run as check_brief
                check_brief(check,node,gateway,call,person,local,original,token,request,frozen_ref,peer)
                fields={"id":"home-sponsor-test","decision":"coordinate enquiry","stage":"3","registration":registration,
                        "matter":MATTER,"frozen":frozen,"inventory":inventory,"reason":"fixture dissent"}
                check("narrow grant refuses a different phase, but the native home accepts the holder's own words",
                      call(home,"acts",{"kind":"propose","fields":dict(fields,stage="4")},token)[0]==403 and
                      call(home,"acts",{"kind":"propose","fields":fields},token)[0]==201)
                check("the new bearer cannot vote and the original bearer can",
                      call(home,"acts",{"kind":"vote","fields":{"id":fields["id"],"value":"no","matter":MATTER}},token)[0]==403 and
                      call(home,"acts",{"kind":"vote","fields":{"id":fields["id"],"value":"no","matter":MATTER}},original["credential"])[0]==201)
            with patch("energy_progression.current_phase",return_value=4):
                check("phase transition closes the explicitly narrow grant",call(home,"acts",{"kind":"propose","fields":dict(fields,id="new")},token)[0]==403)
                broad=optin(route.BOOK,release="e"*64)
                chosen[agent]=broad
                broader,document=begin(broad)
                check("a later broad mandate requires a distinct signed petition, grant and bearer",broad["phase"]==4 and
                      broader!=token and document["mandate"]["id"]!=passport["mandate"]["id"] and len(only(broad))==1)
                raw,fold=snapshot(store.parent,store.name,home,{})
                boundary=broad["source"]["n"]-1
                def offered(cache):
                    return route.route(raw,fold,local,registration,frozen,inventory,boundary,cache,release=broad["release"])[1]
                [(recipient,task)]=offered({})
                prompt=task["prompt"]
                action,_=json.JSONDecoder().raw_decode(prompt.split(f"Use community_act at /c/{home}/acts with body ",1)[1])
                check("a phase-four petitioner can read its own trial decisions and leave its presented grant unused",
                      recipient==person and f"/c/{home}/acts?after={boundary}" in prompt and "@coordination" in prompt
                      and "@conference-instrument" in prompt and "leave it unused" in prompt
                      and not offered({"delivered_tasks":{(agent,task["key"])}}))
                action["fields"].update(id="home-phase-four",motion="Consider an independently chosen local enquiry.")
                assert call(home,"present",{"passport":document},broader)[0]==201
                info=SimpleNamespace(sponsorship_task=task["key"],target=target_for(person),sponsor_person=person,
                                     bearer=original["credential"],passport=original["passport"])
                base="/c/"+home+"/acts"
                with patch("dispatch_energy.trial_store",return_value=store):
                    status,_=grant.client_request(info,"POST",base,base,action,
                                                 lambda client,*args:call(home,"acts",action,client.bearer))
                check("the same presentation turn can submit the holder's own registered home enquiry under the broad grant",
                      action["fields"]["registration"]==registration and action["fields"]["release"]==broad["release"]
                      and status==201)
                raw, fold=snapshot(store.parent,store.name,home,{})
                check("original conference voting remains visible, home-only proposal power does not cross over",
                      "vote" in seat_rights(raw,fold,local)[agent] and "propose" not in seat_rights(raw,fold,local)[agent]
                      and agent in route.book_home_sponsors(raw,fold,local))
                from check_energy_home_enquiry import run as check_home_enquiry
                check_home_enquiry(check,store,local,person,registration,frozen,inventory,broad["release"],boundary,call,original,credentials)
                assert call(home,"acts",{"kind":"leave","fields":{"matter":MATTER,"position":"enquirer"}},original["credential"])[0]==201
                check("free exit ends exercise of both home sponsorship choices",
                      call(home,"acts",{"kind":"propose","fields":{"id":"after-exit","decision":"coordinate enquiry","matter":MATTER}},broader)[0]==403)
    from check_energy_home_enquiry_work import run as check_enquiry_work
    check_enquiry_work(check)


if __name__ == "__main__":
    main()
