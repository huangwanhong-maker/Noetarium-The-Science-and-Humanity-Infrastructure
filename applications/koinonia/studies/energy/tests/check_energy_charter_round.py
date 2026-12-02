"""The prospective voluntary round on a detached, actually enrolled five-home trial."""
from datetime import datetime, timedelta, timezone
import asyncio
import json
from pathlib import Path
from shutil import copytree
from tempfile import TemporaryDirectory
from types import SimpleNamespace
from unittest.mock import patch

import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
import energy_charter_round as plan
from energy_roster import COMMUNITIES, MATTER, grant_for
from koinonia.gateway import Gateway
from koinonia.node import Node


def isolated(check, people, original, credentials):
    from check_energy_charter_origin_eligibility import run as check_exclusions
    check_exclusions(check)
    with TemporaryDirectory() as temp:
        base = Path(temp)
        stores, study = base/"nodes",base/"study"
        folder = stores/original.folder.name
        copytree(original.folder,folder)
        study.mkdir()
        node = Node(folder,url=original.url,rate=6000)
        gateway = Gateway(node)
        _,_,registered = plan.allocation(plan.STUDY,folder.name)
        declaration = {"format":"noetarium.energy-charter-origin-round/1","authorized":"Authorize one optional round",
                       "round":plan.ROUND,"enabled":True,"registration":registered,"authorizedAt":datetime.now(timezone.utc).isoformat()}
        source = study/"charter-origin-round.json"

        def write(record):
            source.write_text(json.dumps(record),encoding="utf-8")
        def fails(call):
            try:
                call()
            except ValueError:
                return True
            return False
        check("an unrecorded or disabled optional charter round cannot offer political work",
              plan.authorization(study) is None)
        write({**declaration,"enabled":False})
        assert plan.authorization(study) is None
        for mutation in ({"authorized":"some charter"}, {"authorizedAt":datetime.now().isoformat()},
                         {"authorizedAt":(datetime.now(timezone.utc)+timedelta(days=1)).isoformat()}):
            write({**declaration,**mutation})
            assert fails(lambda:plan.authorization(study))
        write(declaration)
        check("only dated, in-force prospective authorization of this specific round is recognized",
              plan.authorization(study)==declaration)
        release = {"seal":"7"*64,"registration":registered,"heads":{h:dict(node.session(h).head) for h in COMMUNITIES}}
        def post(p,kind,fields,body=None):
            home = p["community"]
            node.tick(home)
            data = {"kind":kind,"fields":fields}
            if body is not None:
                data.update(body=body)
            status, raw, _, _=gateway.handle("POST","/c/"+home+"/acts",{},
                {"Authorization":"Bearer "+credentials[p["agent"]]["credential"]},data,"127.0.0.1")
            assert status==201,raw
            return raw
        with patch.object(plan,"authorization",return_value=declaration), patch.object(plan,"phase_four_release",return_value=release), \
                patch.object(plan,"current_phase",return_value=4) as phase:
            def read(cache=None,leaving=()):
                return plan.reading(people,stores=stores,cache=cache,leaving=leaving)
            phase.return_value=3
            check("an enrolled trial before or after phase four cannot receive a charter round",not read()[1])
            phase.return_value=5
            assert not read()[1]
            phase.return_value=4
            info, jobs=read()
            n=info["candidates"]
            check("the real native position and deposit grants yield exactly the qualified bodies and one optional spare-capacity job each",
                  n==sum("deposit" in grant_for(p)["kinds"] for p in people) and len(jobs)==n and
                  all(t["key"]==plan.task_key(release["seal"]) and t["one opportunity"] and t["spare capacity only"] for _,t in jobs))
            actor,offer=jobs[0]
            other=jobs[1][0]
            previous=jobs[2][0]
            check("only earlier delivered charter opportunities and actual pending departures suppress an otherwise eligible holder",
                  read({"delivered_tasks":{(other["agent"],"charter-draft-"+("b"*16))}},leaving={previous["agent"]})[0]["candidates"]==n-2)
            text=offer["prompt"]
            fields,_=json.JSONDecoder().raw_decode(text.split("with kind 'deposit', fields ",1)[1])
            decline,_=json.JSONDecoder().raw_decode(text.split("with fields ",1)[1])
            check("the neutral option names the eight terms, the right to silence and an explicit source-local request for consultation",
                  all(word in text for word in plan.CHARTER) and '"consult nominations":true' in text and "without acting" in text
                  and "supersedes" not in text and fields["release"]==release["seal"] and decline["round"]==plan.ROUND)
            import energy_manuscript as book
            open_text=json.dumps({"publish":True,**{k:"My unfiled "+k+" term." for k in plan.CHARTER}})
            open_author=jobs[7][0]
            post(open_author,"deposit",{**fields,"holding":"my independently open text","digest":plan.sha256(open_text.encode()).hexdigest()},open_text)
            def sources():
                homes={h:plan.snapshot(stores,folder.name,h,{}) for h in COMMUNITIES}
                docs=[doc for raw,fold in homes.values() for doc in book.documents(raw,fold,people,release)[0]]
                return homes,docs
            homes,docs=sources()
            check("a first round-tagged charter with no affirmative consultation opens no nominations or substitute draft assignments",
                  len(docs)==1 and not book.charter_tasks(people,homes,docs,release,cache={})[0])
            payload=json.dumps({"publish":True,"consult nominations":True,**{k:"A community-chosen "+k+" term." for k in plan.CHARTER}})
            fields.update(holding="my voluntary distinct charter",digest=plan.sha256(payload.encode()).hexdigest())
            signed=post(actor,"deposit",fields,payload)
            refusal=post(other,"say",{**decline,"message":"My decision on charter origination."})
            post(previous,"leave",{"matter":MATTER,"position":"enquirer"})
            offered=read({"delivered_tasks":{(jobs[3][0]["agent"],offer["key"])}})
            check("a new independent signature, personal refusal, departure and prior silent invitation each remove only their own holder",
                  signed["admitted"] and refusal["admitted"] and offered[0]["candidates"]==n-5)
            import energy_run as run
            import dispatch_energy as dispatch
            from check_energy_scoring import invite_receipt
            history = {}
            for member in (actor,jobs[3][0]):
                who=member["agent"]
                path,terminal=invite_receipt(base/"dispatch",member,offer["key"],datetime.now(timezone.utc).isoformat(),lane="manuscript")
                (path.parent/"scheduler.json").write_text('{"lane":"manuscript"}',encoding="utf-8")
                terminal["acts"] = [dict(n=signed["n"],kind="deposit",seal=signed["seal"])] if member==actor else []
                if not terminal["acts"]:
                    logs=path.parent/"io-log"
                    logs.mkdir()
                    (logs/(who+".jsonl")).write_text(json.dumps({"method":"POST","status":429,"admitted":False})+"\n")
                path.write_text(json.dumps(terminal),encoding="utf-8")
                history[who]={path:terminal}
            heard=plan.receipts(people,history)
            originators={who for who,key in heard if plan.ORIGIN.fullmatch(key)}
            homes,docs=sources()
            consultation=book.charter_tasks(people,homes,docs,release,cache={})[0]
            def generic(member,key):
                return run.repeat_charter_offer(run.Job("manuscript",member,base,key=key),originators)
            check("an author's explicit exact-source consultation remains open in five homes after their optional round",
                  {p["community"] for p,t in consultation if signed["seal"] in t["prompt"] and not generic(p,t["key"])}==set(COMMUNITIES))
            check("silence and a received but unsuccessful 429 consume the single invitation without another generic draft or slate",
                  jobs[3][0]["agent"] not in read({"delivered_tasks":heard})[0]["eligible"]
                  and all(generic(p,k) for p in (actor,jobs[3][0]) for k in ("charter-draft","charter-draft-"+signed["seal"][:16],
                          "charter-alternative-"+signed["seal"]+"-"+signed["seal"]))
                  and not generic(actor,"charter-consultation-return-"+signed["seal"][:20]))
            refused_history={actor["agent"]:{path:{**terminal,"state":"subscription refused"}}}
            check("no-work provider refusals do not consume a charter-origination turn",not plan.receipts([actor],refused_history))
            fresh,neutral=jobs[4]
            root=base/"dispatch"
            task=neutral["key"]
            location=run.role_job(root,"manuscript",fresh,neutral,{},0)[0]
            location.receipt.parent.mkdir(parents=True)
            (location.receipt.parent/"scheduler.json").write_text('{"lane":"manuscript"}',encoding="utf-8")
            prompts=[]
            class DetachedHost:
                def __init__(self,*args,**kwargs):
                    self.proc=SimpleNamespace(pid=5678)
                async def run(self,prompt,submit):
                    prompts.append(prompt)
                    submit()
                    return {"model":fresh["model"],"thread":"detached","turn":"detached"}
            def read_node(target,path,**kwargs):
                return {"head":{"size":12}} if path.endswith("/head") else {"acts":[]}
            with patch.object(dispatch,"ROOT",root),patch.object(dispatch,"STORES",stores), \
                    patch.object(dispatch,"private_preflight"),patch.object(dispatch,"EnergyHost",DetachedHost), \
                    patch.object(dispatch,"read_node",side_effect=read_node),patch.object(dispatch,"onboarding",side_effect=AssertionError):
                asyncio.run(dispatch.run_one(fresh,location.run,False,guidance="substituted suggestion",task=task))
            check("at launch the original home is rechecked and the exact neutral prompt replaces onboarding and supplied guidance",
                  prompts==[neutral["prompt"]] and run.read(location.receipt)["prompt_sha256"]==plan.sha256(prompts[0].encode()).hexdigest())
            check("the subscription boundary refuses a stale proposed recipient after departure",
                  fails(lambda:plan.verified_invitation(previous,task,root=root,stores=stores)))
            with patch.object(plan,"withheld_trial",return_value={"seal":"d"*64}):
                assert not read()[1]
            (folder/"conference-incorporation.json").write_text("{}",encoding="utf-8")
            check("incorporated and genuinely withdrawn trials have no further origination invitations",not read()[1])
