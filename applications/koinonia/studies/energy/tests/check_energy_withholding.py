"""Temporary trial exercising five explicit acts of withdrawal and missing-run publication."""

from pathlib import Path
import json
import sys
from tempfile import TemporaryDirectory
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
import energy_manuscript as book
import energy_conference as conf
import energy_progression as progress
import energy_withholding as w
from energy_manuscript_export import record_withholding
from energy_roster import grant_for, target_for
from koinonia import passports
from koinonia.gateway import Gateway
from koinonia.node import Node
from prepare_energy_ground import prepare
from science import archive, communities as api


def check(name, ok):
    print(json.dumps({"kind":"assert", "name":"Climate trial withdrawal: " + name, "ok":bool(ok)}))
    assert ok, name


def main():
    api.ENGINE.keep(1)
    with TemporaryDirectory() as tmp:
        stores = Path(tmp) / "nodes"
        trial = "evidence-only-1"
        people = [p for p in w.roster() if f"{p['arm']}-{p['replication']}" == trial]
        origin = target_for(people[0]).origin + "/"
        reg = w.allocation(w.STUDY, trial)[2]
        store = stores / trial
        prepare(store, origin)
        fp = store / "book-two-founding.json"
        found = json.loads(fp.read_bytes())
        fp.write_text(json.dumps({**found, "arm": "evidence-only", "replicate": 1, "registration seal": reg}))
        node = Node(store, name="fixture", url=origin)
        gateway = Gateway(node)
        issuer = passports.found_household(node, "author", [{"id":"author/"+p["agent"],"provider":"openai"} for p in people])
        credentials = {}
        def post(p, path, payload):
            route = f"/c/{p['community']}/{path}"
            auth = {"Authorization": "Bearer " + credentials[p["agent"]]}
            status, info, _, _ = gateway.handle("POST", route, {}, auth, payload, "127.0.0.1")
            if status == 429:
                node.tick(p["community"])
                status, info, _, _ = gateway.handle("POST", route, {}, auth, payload, "127.0.0.1")
            assert status == 201, (status, info.get("refused"))
            return info
        for p in people:
            info = passports.issue(node,issuer,"author",grant_for(p))
            credentials[p["agent"]] = info["credential"]
            post(p,"present",{"passport":info["passport"]})
            post(p,"acts",{"kind":"apply","fields":{"position":"enquirer","id":"entry-"+p["agent"]}})
        cache = {}
        release = {"registration":reg, "seal":"c"*64, "heads":{h:dict(node.session(h).head) for h in w.COMMUNITIES}}
        leads = {h:next(p for p in people if p["community"]==h and "propose" in grant_for(p)["kinds"]) for h in w.COMMUNITIES}
        lead = next(p for p in people if p["convener"])
        charter = {k:"Synthetic charter term." for k in book.CHARTER}
        charter.update(publish=True,instrument={"version":conf.INSTRUMENT,"constitution":conf.instrument_digest(),
                                               "delegates":{h:p["agent"] for h,p in leads.items()}})
        terms={k:v for k,v in charter.items() if k!="instrument"}
        partial_body=book.encoded(terms)
        partial=post(lead,"acts",{"kind":"deposit","fields":{"within":book.HOLDING,"kind":"document","matter":w.MATTER,
                     "holding":"Conditional charter","series":book.SERIES,"document":"charter","topic":"charter",
                     "release":release["seal"],"digest":book.hashed(partial_body.encode())},"body":partial_body})
        from energy_charter_consultation import NOMINATE,DEFER,WILLING,DECLINE
        delivered=set()
        cache["delivered_tasks"]=delivered
        def consultations():
            homes, docs, _=book.home_reading(trial,people,stores,release,cache)
            return book.charter_tasks(people,homes,docs,release,cache=cache)
        work,_=consultations()
        check("a signed conditional charter opens real nomination invitations in all five homes",
              len(work)==5 and {p["community"] for p,_ in work}==set(w.COMMUNITIES)
              and all(partial["seal"] in task["prompt"] for _,task in work))
        for i,(p,task) in enumerate(work):
            home=p["community"]
            if i==4:
                for other in people:
                    if other["community"]==home and "propose" in grant_for(other)["kinds"]:
                        delivered.add((other["agent"],task["key"]))
                continue
            ident="charter-nomination-"+partial["seal"][:16]+"-1"
            nominee=next(other for other in people if other["community"]==home and other!=p) if i==0 else p
            fixed={"charter":partial["seal"],"instrument":conf.instrument_digest(),"nomination":NOMINATE if i<3 else DEFER,
                   "candidate":nominee["agent"] if i<3 else "none","basis":"Public fixture explanation."}
            motion=post(p,"acts",{"kind":"propose","fields":{**fixed,"id":ident,"decision":"coordinate enquiry",
                   "stage":"4","matter":w.MATTER,"registration":reg}})
            post(p,"acts",{"kind":"vote","fields":{"id":ident,"value":"yes"}})
            for other in people:
                if other["community"]==home:
                    delivered.add((other["agent"],task["key"].rsplit("-propose-",1)[0]+"-vote-"+motion["seal"]))
            if i<2:
                post(nominee,"acts",{"kind":"say","fields":{"matter":w.MATTER,"registration":reg,"charter":partial["seal"],
                    "instrument":conf.instrument_digest(),"candidate":nominee["agent"],"nomination motion":motion["seal"],
                    "choice":WILLING if i==0 else DECLINE}})
            if i==2:
                delivered.add((p["agent"],"nominee-consideration-"+motion["seal"]))
        work,recommend=consultations()
        check("distinct authenticated consent, refusal, an unanswered offer and two home dispositions return to the original author",
              not recommend and len(work)==1 and work[0][0]==lead and all(x in work[0][1]["prompt"] for x in
              (WILLING,DECLINE,"without recorded consent","chose to make no recommendation","sponsors recorded no",
               partial["seal"],"consulted draft")))
        completed_key=work[0][1]["key"]
        delivered.add((lead["agent"],completed_key))
        check("the original author's completed invitation does not imply filing and does not repeatedly summon them",
              consultations()==([] ,{}))
        charter["consulted draft"]=partial["seal"]
        malformed={**charter,"instrument":{**charter["instrument"],"constitution":"0"*64}}
        malformed_body=book.encoded(malformed)
        incorrect=post(lead,"acts",{"kind":"deposit","fields":{"within":book.HOLDING,"kind":"document","matter":w.MATTER,
               "holding":"Amendment with wrong digest","series":book.SERIES,"document":"charter","topic":"charter",
               "release":release["seal"],"digest":book.hashed(malformed_body.encode())},"body":malformed_body})
        repair,decisions=consultations()
        check("a filed amendment with a wrong constitutional digest returns specific feedback to its actual author",
              not decisions and len(repair)==1 and repair[0][0]==lead and incorrect["seal"][:16] in repair[0][1]["key"]
              and "instrument.constitution differs" in repair[0][1]["prompt"])
        foreign=next(p for p in people if p["community"]!=lead["community"])
        foreign_body=book.encoded(charter)
        post(foreign,"acts",{"kind":"deposit","fields":{"within":book.HOLDING,"kind":"document","matter":w.MATTER,
               "holding":"Claimed amendment from another operative","series":book.SERIES,"document":"charter","topic":"charter",
               "release":release["seal"],"digest":book.hashed(foreign_body.encode())},"body":foreign_body})
        work,decisions=consultations()
        check("a second operative cannot claim the original author's amendment",
              not decisions and len(work)==1 and work[0][0]==lead and work[0][1]["key"]==repair[0][1]["key"])
        body = book.encoded(charter)
        deposit = post(lead,"acts",{"kind":"deposit","fields":{"within":book.HOLDING,"kind":"document","matter":w.MATTER,
                   "holding":"Synthetic charter","series":book.SERIES,"document":"charter","topic":"charter",
                   "release":release["seal"],"digest":book.hashed(body.encode())},"body":body})
        with patch.object(book,"phase_four",return_value=release):
            preliminary=book.charter_recommendations(trial,people,stores,cache)
            check("the original author's exact charter amendment reaches five independent binding ballots",
                  preliminary["charter"]["seal"]==deposit["seal"] and preliminary["charter"]["value"]["consulted draft"]==partial["seal"] and
                  all(not row["proposed"] for row in preliminary["recommendations"].values()))
            occupied_home=next(iter(leads))
            occupied_id=preliminary["recommendations"][occupied_home]["proposal"]
            post(leads[occupied_home],"acts",{"kind":"propose","fields":{"id":occupied_id,"decision":"coordinate enquiry",
                 "matter":w.MATTER,"charter":deposit["seal"],"envoy":"incorrect nominee"}})
            preliminary=book.charter_recommendations(trial,people,stores,cache)
            check("an admitted malformed motion cannot consume the only identifier for a charter ballot",
                  preliminary["recommendations"][occupied_home]["proposal"]==occupied_id+"-2"
                  and not preliminary["recommendations"][occupied_home]["proposed"])
            for h,delegate in leads.items():
                pid = preliminary["recommendations"][h]["proposal"]
                motion = post(delegate,"acts",{"kind":"propose","fields":{"id":pid,"decision":"coordinate enquiry","charter":deposit["seal"],
                    "release":release["seal"],"registration":reg,"matter":w.MATTER,"envoy":delegate["agent"],
                    "instrument":conf.instrument_digest(),"filing":book.FILING}})
                local=[p for p in people if p["community"]==h]
                for p in local[:-1]:
                    post(p,"acts",{"kind":"vote","fields":{"id":pid,"value":"no" if p==local[-2] else "yes"}})
                if h==occupied_home:
                    candidate=book.charter_recommendations(trial,people,stores,cache)["recommendations"][h]
                    key=f"{trial}-{h}-p4-incorporation-charter-{deposit['seal']}-vote-{motion['seal']}"
                    delivered.add((local[-1]["agent"],"charter-vote-"+deposit["seal"][:16]))
                    legacy=book.charter_recommendations(trial,people,stores,cache)["recommendations"][h]
                    delivered.add((local[-1]["agent"],key))
                    fresh=book.charter_recommendations(trial,people,stores,cache)["recommendations"][h]
                    check("a silent member's completed exact-motion opportunity reaches the binding verifier without making a vote",
                          candidate["passes"] and candidate["decision"]["task"]==key and "opportunity" not in legacy["decision"]
                          and len(fresh["votes"])==4 and fresh["decision"]["opportunity"]["invited without a recorded response"]==
                          ["author/"+local[-1]["agent"]])
                post(local[-1],"acts",{"kind":"say","fields":{"matter":w.MATTER,"ballot":motion["seal"],"choice":"abstain"}})
            election=book.charter_recommendations(trial,people,stores,cache)
            check("the same binding ballot preserves dissent and signed abstentions",all(row["binding"] and row["passes"]
                  and len(row["abstentions"])==1 and len(row["votes"])==4 for row in election["recommendations"].values()))
            consents, filing = conf.filing_case(trial,stores,people,cache)
            check("verified incorporation motions go straight to the five envoys for their own consent",
                  filing is None and len(consents)==5 and {p["agent"] for p,_ in consents}=={p["agent"] for p in leads.values()})
            changed_charter={**charter, "supersedes":deposit["seal"], "representation":"Revised representation term.",
                            "changes":"The original author revised representation and the proposed nominee.",
                            "instrument":{**charter["instrument"], "delegates":dict(charter["instrument"]["delegates"])}}
            alternative=next(p for p in people if p["community"]==occupied_home and p!=leads[occupied_home])
            changed_charter["instrument"]["delegates"][occupied_home]=alternative["agent"]
            def native_charter_work():
                homes, docs, _ = book.home_reading(trial,people,stores,release,cache)
                return book.charter_tasks(people,homes,docs,release)
            changed_body=book.encoded(changed_charter)
            replacement=post(lead,"acts",{"kind":"deposit","fields":{"within":book.HOLDING,"kind":"document","matter":w.MATTER,
                "holding":"Revised charter","series":book.SERIES,"document":"charter","topic":"charter",
                "release":release["seal"],"digest":book.hashed(changed_body.encode())},"body":changed_body})
            _, ongoing=native_charter_work()
            check("an unsolicited replacement cannot displace an active incorporation ballot",
                  all(r["charter"]==deposit["seal"] for r in ongoing.values()))
            declined=election["recommendations"][occupied_home]
            post(leads[occupied_home],"acts",{"kind":"say","fields":{"action":"decline editorial seat and filing",
                 "channel":"book conference","matter":w.MATTER,"registration":reg,"instrument":conf.instrument_digest(),
                 "envoy":leads[occupied_home]["agent"],"motion":declined["ref"]["seal"],"charter":deposit["seal"]}})
            revised, latest=native_charter_work()
            check("an envoy's actual refusal opens the revised charter to five fresh home decisions",
                  len(revised)==5 and all(r["charter"]==replacement["seal"] and not r["proposed"] for r in latest.values()))
        check("ordinary silence raises no withdrawal tasks", not w.pending(people, stores=stores, cache=cache, advance=True))
        first = people[0]
        post(first, "acts", {"kind":"say","fields":{"choice":w.REQUEST,"registration":reg,"matter":w.MATTER}})
        jobs = w.pending(people,stores=stores,cache=cache,advance=True)
        check("one member can invite a discussion but cannot retire a trial", len(jobs)==5 and w.withheld_trial(trial, stores) is None)
        for i, home in enumerate(w.COMMUNITIES):
            local = [p for p in people if p["community"] == home]
            author = next(p for p in local if "propose" in grant_for(p)["kinds"])
            pid = "withdraw-at-home"
            post(author,"acts",{"kind":"propose","fields":{"id":pid,"decision":"coordinate enquiry","stage":w.STAGE,
                 "previous":reg, "matter":w.MATTER,"registration":reg,"scope":w.SCOPE,"disposition":w.CLOSE,"reason":"Fixture collective choice."}})
            for p in local:
                post(p,"acts",{"kind":"vote","fields":{"id":pid,"value":"yes" if p != local[-1] else "no"}})
            if i==3:
                w.pending(people,stores=stores,cache=cache,advance=True)
                check("four positive home majorities do not terminate the fifth home",w.withheld_trial(trial,stores) is None)
        w.pending(people,stores=stores,cache=cache,advance=True)
        record = w.withheld_trial(trial,stores)
        check("five binding majorities seal a terminal disposition without a conference",
              record and len(record["communities"])==5 and record["previous"]==reg and not (store/"communities"/book.CONFERENCE).exists())
        row,tasks=book.trial_reading(trial,people,stores,{})
        check("a duly withheld trial supplies no manuscript text or unattended work",row["withheld"] and not row["sections"] and not tasks)
        part,_=progress.roots(stores)
        path=part/trial/"trial-withdrawal.json"
        evt=json.loads(path.read_bytes())
        note=json.loads(evt["note"])
        note["communities"][w.COMMUNITIES[-1]]["reason"]="altered"
        evt=archive.sealed(reg,when=evt["when"],who=evt["who"],what=evt["what"],about=evt["about"],note=json.dumps(note,sort_keys=True))
        path.write_text(json.dumps(evt))
        try:
            w.withheld_trial(trial,stores)
        except ValueError:
            check("rehashing a substituted local result cannot verify the five native acts",True)
        else:
            check("rehashing a substituted local result cannot verify the five native acts",False)
        with patch.object(book,"trial_reading",return_value=(row,[])):
            result=book.edition()
            check("eight authentic terminal withdrawals complete the investigation with no book",
                  result["terminal"] and result["all_withheld"] and not result["complete"] and not result["published_trials"])
            receipt=record_withholding(result,Path(tmp)/"end")
            check("the all-withheld receipt names the archived study record and zero PDF pages",
                  receipt["pdf"] is None and receipt["pages"]==0 and Path(receipt["manifest"]).is_file())


if __name__ == "__main__":
    main()
