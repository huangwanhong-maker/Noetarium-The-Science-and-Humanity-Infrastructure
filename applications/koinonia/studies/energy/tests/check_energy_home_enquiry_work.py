"""Voluntary evidence and a real native home commission on a disposable climate node."""
from hashlib import sha256
from pathlib import Path
from tempfile import TemporaryDirectory

import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
import energy_home_enquiry_work as follow
from energy_deliberation import proposals, snapshot
from energy_roster import MATTER, grant_for, household_for, roster, target_for
from issue_energy import grant_id
from koinonia import energy_ground, passports
from koinonia.gateway import Gateway
from koinonia.node import Node
from science import communities as api


def run(check):
    trial, home = "humanist-2", "energy-delta-polity"
    people = [p for p in roster() if p["arm"]=="humanist" and p["replication"]==2 and p["community"]==home]
    author = next(p for p in people if p["agent"]=="energy-gpt-015")
    poster = next(p for p in people if "request" in grant_for(p)["kinds"] and p!=author)
    release, reg = "a"*64, "c"*64
    with TemporaryDirectory() as temp:
        node = Node(Path(temp)/trial,url=target_for(author).origin+"/",rate=6000)
        energy_ground.found_trial(node)
        gateway, credentials = Gateway(node), {}
        def act(p, kind, fields, body=None, expected=201):
            node.tick(home)
            name=p["agent"]
            path=f"/c/{home}/"+("present" if kind=="present" else "acts")
            data={"passport":credentials[name]["passport"]} if kind=="present" else {"kind":kind,"fields":fields}
            if body is not None:
                data["body"]=body
            status,out,_,_=gateway.handle("POST",path,{},{"Authorization":"Bearer "+credentials[name]["credential"]},data,"127.0.0.1")
            assert status==expected,(status,out.get("refused"))
            return out
        for household in {household_for(p) for p in people}:
            group=[p for p in people if household_for(p)==household]
            passports.found_household(node,"author",[{"id":"author/"+p["agent"],"provider":"openai"} for p in group],household)
            for p in group:
                grant=grant_for(p)
                if p==author:
                    grant={**grant,"kinds":sorted(set(grant["kinds"])|{"propose"})}
                credentials[p["agent"]]=passports.issue(node,household,"author",{**grant,"id":grant_id(p)})
                act(p,"present",{})
                act(p,"apply",{"id":"member-"+p["agent"],"position":"enquirer","matter":MATTER})

        def motion(ident):
            return act(author,"propose",{"id":ident,"decision":"coordinate enquiry","matter":MATTER,"stage":"4",
                         "release":release,"registration":reg,"motion":"What can the shared public evidence establish here?"})
        def result(ident,cache=None,substitute_release=None):
            raw,folded=snapshot(node.folder.parent,trial,home,{})
            authentic=next(m for m in proposals(raw,folded,4,"humanist",reg,{"author/"+p["agent"] for p in people},
                           fields_required=["motion"]) if m["id"]==ident)
            return follow.reading(trial,people,raw,folded,substitute_release or release,authentic,cache or {})
        def bound(ident,source):
            return {"matter":MATTER,"registration":reg,"release":release,"proposal":ident,"source":source}
        def deposit(p, args, text):
            return act(p,"deposit",{**args,"kind":"document","within":follow.HOLDING,"digest":sha256(text.encode()).hexdigest()},text)

        ident="fixture-commission"
        source=motion(ident)["seal"]
        f=bound(ident,source)
        early=deposit(author,{**f,"holding":"early-note","document":follow.PERSONAL},"A personal note before any vote.")
        check("an open enquiry vote never becomes a home evidence invitation",not result(ident)["jobs"])
        for p in people:
            act(p,"vote",{"id":ident,"value":"yes"})
        plan=result(ident)
        check("a genuine passed motion permits posting by an authorised enquirer and filters pre-vote documents",
              any(t["key"].endswith("-post") for _,t in plan["jobs"]) and not plan["reports"] and early["admitted"])
        item="enquiry-"+source[:20]
        act(poster,"request",{**f,"work":"coordination","id":item})
        plan=result(ident)
        check("a genuine motion-bound native request opens only a voluntary taking",plan["work"]["id"]==item and
              len(plan["jobs"])==1 and plan["jobs"][0][1]["key"].endswith("-take-"+item))
        act(author,"commit",{"id":"fixture-taking","item":item,"matter":MATTER})
        plan=result(ident)
        check("the actual taker can return a sourced report of missing material",len(plan["jobs"])==1 and
              plan["jobs"][0][0]==author and "unavailable" in plan["jobs"][0][1]["prompt"])
        body="The public fixture reading charter declares its remit; it has no ledger for the events in this motion."
        args={**f,"item":item,"document":follow.COMMISSIONED,"holding":"native-report","finding":"unavailable"}
        ref=deposit(author,args,body)
        plan=result(ident)
        check("a signed deposit has its own seal and the volunteer alone can deliver the exact digest",
              plan["reports"][0]["seal"]==ref["seal"] and len(plan["jobs"])==1 and plan["jobs"][0][0]==author and
              sha256(body.encode()).hexdigest() in plan["jobs"][0][1]["prompt"])
        act(author,"deliver",{"id":"fixture-taking","item":item,"holding":"native-report","matter":MATTER,
                              "artefact":sha256(body.encode()).hexdigest()})
        plan=result(ident)
        check("the work reader separates actual delivery from the office's acceptance",
              plan["state"]=="source-linked report delivered" and not plan["jobs"] and plan["work"]["state"]!="accepted")

        ident="fixture-delivery-before-evidence"
        seal=motion(ident)["seal"]
        for p in people:
            act(p,"vote",{"id":ident,"value":"yes"})
        f=bound(ident,seal)
        item="fixture-unverified-item"
        act(poster,"request",{**f,"work":"coordination","id":item})
        act(author,"commit",{"id":"earlier-taking","item":item,"matter":MATTER})
        act(author,"deliver",{"id":"earlier-taking","item":item,"holding":"later-document","matter":MATTER,
                             "artefact":sha256(body.encode()).hexdigest()})
        deposit(author,{**f,"item":item,"document":follow.COMMISSIONED,"holding":"later-document"},body)
        check("a deposited document cannot retrospectively authenticate an earlier native delivery",
              result(ident)["state"]=="native delivery recorded without a verified report")

        for p in people:
            if p!=author:
                act(p,"leave",{"position":"all","matter":MATTER})
        ident="fixture-personal"
        source=motion(ident)["seal"]
        act(author,"vote",{"id":ident,"value":"yes"})
        f=bound(ident,source)
        refusal=act(author,"request",{**f,"work":"coordination","id":"unmandated"},expected=403)
        plan=result(ident)
        who,inv=plan["jobs"][0]
        check("a sole enquirer lacking request has one optional, own-author personal deposit invitation",
              not refusal["admitted"] and len(plan["jobs"])==1 and who==author and inv["one opportunity"] and
              "personal" in inv["key"] and "no current enquirer" in plan["state"] and plan["work"] is None)
        check("a completed offer or a substituted phase release produces no repeated contact",
              not result(ident,{"delivered_tasks":{(author["agent"],inv["key"])}})["jobs"] and
              not result(ident,substitute_release="b"*64)["jobs"])
        unrelated=deposit(author,{**f,"source":"b"*64,"holding":"other-source","document":follow.PERSONAL},body)
        check("a native deposit citing a different source does not answer this enquiry",
              unrelated["admitted"] and not result(ident)["reports"])
        ref=deposit(author,{**f,"holding":"personal-source-note","document":follow.PERSONAL,"finding":"unavailable"},body)
        plan=result(ident)
        check("native personal deposit requires no posting power or commitment and records actual missing evidence",
              plan["state"]=="personal evidence recorded" and plan["work"] is None and not plan["jobs"] and
              plan["reports"]==[{"n":ref["n"],"seal":ref["seal"],"author":"author/"+author["agent"],"holding":"personal-source-note",
                                 "document":follow.PERSONAL,"digest":sha256(body.encode()).hexdigest(),"item":None,"finding":"unavailable"}])
        from check_energy_home_exit import run as check_departure
        check_departure(check,node,gateway,author,ident,source,reg,release,credentials[author["agent"]]["credential"])


if __name__=="__main__":
    import json
    api.ENGINE.keep(1)
    def check(name,ok):
        print(json.dumps({"kind":"assert","name":name,"ok":bool(ok)}),flush=True)
        assert ok,name
    run(check)
