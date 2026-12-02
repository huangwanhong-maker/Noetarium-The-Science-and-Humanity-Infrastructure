"""Offline ballot and charter custody proofs using synthetic native acts and a fabricated provider."""

from copy import deepcopy
from pathlib import Path
from tempfile import TemporaryDirectory
import json
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
import energy_archive as archive
import energy_archive_ballots as evidence
import energy_manuscript as book
from energy_roster import grant_for, household_for, roster, target_for
from koinonia import passports
from koinonia.gateway import Gateway
from koinonia.node import Node
from prepare_energy_ground import prepare
from check_energy_scoring import invite_receipt


def run(check, denied):
    people=roster()
    first=people[0]; home=first["community"]; trial=f"{first['arm']}-{first['replication']}"
    local=[p for p in people if f"{p['arm']}-{p['replication']}"==trial and p["community"]==home]
    sponsor=next(p for p in local if "propose" in grant_for(p)["kinds"])
    silent=next(p for p in local if p!=sponsor)
    sentinel="synthetic-private-prompt-bearer-and-held-back-payload"
    with TemporaryDirectory() as tmp:
        base=Path(tmp); stores=base/"nodes"; private=base/"private"; dispatch=base/"koinonia-energy-dispatch"
        folder=stores/trial; target=target_for(sponsor)
        prepare(folder,target.origin+"/")
        n=Node(folder,url=target.origin+"/"); g=Gateway(n)
        issuer=passports.found_household(n,"author",[{"id":"author/"+p["agent"],"provider":"openai"} for p in local],household_for(sponsor))
        grants={}
        def post(p,route,body):
            status,result,_,_=g.handle("POST",f"/c/{home}/{route}",{},{"Authorization":"Bearer "+grants[p["agent"]]},body,"127.0.0.1")
            assert status==201,(status,result.get("refused"));return result
        for p in local:
            grant=passports.issue(n,issuer,"author",grant_for(p));grants[p["agent"]]=grant["credential"]
            post(p,"present",{"passport":grant["passport"]});post(p,"acts",{"kind":"apply","fields":{"id":"entry-"+p["agent"],"position":"enquirer"}})
        reg="a"*64
        body=book.encoded({"publish":True,"membership":"A fabricated charter with the slate open."})
        draft=post(sponsor,"acts",{"kind":"deposit","fields":{"holding":"public charter fixture","within":book.HOLDING,
                   "matter":book.MATTER,"series":book.SERIES,"topic":"charter","kind":"document","document":"charter",
                   "release":"b"*64,"digest":book.hashed(body.encode())},"body":body})
        motion=post(sponsor,"acts",{"kind":"propose","fields":{"id":"nomination","decision":"coordinate enquiry",
                    "charter":draft["seal"],"candidate":sponsor["agent"],"matter":book.MATTER,"nomination":"recommend a candidate"}})
        vote=post(sponsor,"acts",{"kind":"vote","fields":{"id":"nomination","value":"yes"}})
        consent=post(sponsor,"acts",{"kind":"say","fields":{"charter":draft["seal"],"candidate":sponsor["agent"],
                    "nomination motion":motion["seal"],"choice":"willing to be considered"}})
        wrong=post(silent,"acts",{"kind":"say","fields":{"charter":draft["seal"],"candidate":sponsor["agent"],
                    "nomination motion":motion["seal"],"choice":"willing to be considered"}})
        now="2100-01-01T12:00:00+00:00"; before="2099-01-01T12:00:00+00:00"
        acts,_,_=evidence.trial_materials(stores,trial,local,now,{})
        check("nomination, vote and personal willingness retain their own signed act references",
              {r["seal"] for r in acts}=={draft["seal"],motion["seal"],vote["seal"],consent["seal"]}
              and wrong["seal"] not in {r["seal"] for r in acts})
        mref={"n":motion["n"],"seal":motion["seal"]}
        task=f"{trial}-{home}-p1-vote-"+motion["seal"]
        path,rec=invite_receipt(dispatch,silent,task,before)
        path.write_text(json.dumps({**rec,"prompt":sentinel,"Authorization":sentinel}))
        (path.parent/"io-log").mkdir()
        (path.parent/"io-log"/(silent["agent"]+".jsonl")).write_text(json.dumps({"method":"GET","status":200,"url":sentinel,"body":sentinel})+"\n")
        nomination=f"{trial}-{home}-p4-charter-nomination-{draft['seal'][:16]}-vote-{motion['seal']}"
        invite_receipt(dispatch,silent,nomination,before,lane="manuscript")
        who="author/"+silent["agent"]
        for p in local:
            if p not in (sponsor,silent):
                post(p,"acts",{"kind":"say","fields":{"matter":book.MATTER,"ballot":motion["seal"],"choice":"abstain"}})
        w={"task":task,"electorate":sorted("author/"+p["agent"] for p in local),
           "responded on record":sorted("author/"+p["agent"] for p in local if p!=silent),
           "invited without a recorded response":[who]}
        head=n.session(home).head
        note={"registration":reg,"communities":{home:{"head":head,"declarations":{"test":mref},"ballot opportunity":w}}}
        e=archive.archive.sealed(reg,who="fixture",when=now,what="phase 1 closed",about=trial,note=json.dumps(note))
        wend=archive.archive.sealed(e["seal"],who="fixture",when=now,what="trial closed without publication",about=trial,note="private fixture")
        events=[]
        for filename,event in (("phase-one-closure.json",e),("trial-withdrawal.json",wend)):
            b=json.dumps(event).encode();archive.write_once(private/"phases"/trial/filename,b)
            events.append({"what":event["what"],"source_sha256":evidence.sha(b),"seal":event["seal"]})
        bundle=evidence.archive_evidence(private,stores,people,{trial:{"events":events}})
        need=bundle["ballots"][0]["receipts"][who]
        check("both the decisive silent ballot and a separate preliminary charter invitation are retained",
              len(bundle["receipts"])==2 and len(bundle["consultation turns"])==1 and need not in bundle["consultation turns"])
        public=evidence.public_provenance(bundle)
        check("restricted projections and public PROV omit prompt, credentials, response bodies and held-back fixture text",
              sentinel not in book.encoded(bundle) and all(v not in book.encoded(bundle) for v in grants.values())
              and task not in book.encoded(public) and public["nomination_acts"]==7)
        dispatch.rename(base/"detached-original")
        evidence.check_private(bundle,people)
        check("the original provider lifecycle and cutoff verification work with the dispatcher directory absent",not dispatch.exists())
        bag=base/"public-bag";data=bag/"data"
        for person in local:
            who="author/"+person["agent"]
            native=n.session(home)
            package=native.exit(who)
            raw=json.dumps({"package":package,"verified":{"holds":True},"heads":native.heads()}).encode()
            public_record,_=archive.verify_capture(raw,folder/"communities"/home/"hosted.json",person,home)
            archive.write_once(data/"records"/trial/home/(person["agent"]+".json"),book.encoded(public_record).encode())
        archive.write_once(data/"index.json",book.encoded({"ballot_provenance_sha256":evidence.digest(public)}).encode())
        archive.write_once(data/"ballot-provenance.json",book.encoded(public).encode())
        archive.write_once(data/"experiment-journal.json",book.encoded({trial:{"events":events}}).encode())
        checked=archive.verify_private_ballots(bag,private,people)
        check("offline custody verification links the frozen certificate, both retained turns and each native act inclusion",
              checked["ballots"]==1 and checked["verified_invitations"]==2)
        original=private/"ballot-evidence.json";orig=original.read_bytes()
        wrong=deepcopy(bundle);wrong["nomination acts"][trial][0]["seal"]="f"*64
        original.write_text(book.encoded(wrong))
        check("an altered private charter source cannot be substituted under the public commitment",
              denied(lambda:archive.verify_private_ballots(bag,private,people)))
        original.write_bytes(orig)
        cutoff=deepcopy(bundle);cutoff["receipts"][need]["cutoff"]="2000-01-01T00:00:00+00:00"
        actor=deepcopy(bundle);actor["receipts"][need]["attempt"]["events"][1]["turn_id"]="substitution"
        check("a changed cutoff, substituted turn and missing invitation are independently rejected",
              denied(lambda:evidence.check_private(cutoff,people)) and denied(lambda:evidence.check_private(actor,people))
              and denied(lambda:evidence.check_private({**bundle,"receipts":{}},people)))
