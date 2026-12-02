"""Independent post-retention charter requests on a detached five-home gateway."""

from copy import deepcopy
from pathlib import Path
from shutil import copytree
from tempfile import TemporaryDirectory

import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
import energy_charter_consultation as consult
import energy_conference as conference
import energy_manuscript as book
from energy_roster import COMMUNITIES, MATTER
from koinonia.gateway import Gateway
from koinonia.node import Node


def isolated(check, people, source, passes):
    # Copy the fabricated enrolled households. The synthetic chronology and
    # home decisions in this test must not change the other filing fixture.
    with TemporaryDirectory() as tmp:
        stores = Path(tmp)/"nodes"
        folder = stores/source.folder.name
        copytree(source.folder,folder)
        node = Node(folder,url=source.url,rate=6000)
        gateway = Gateway(node)
        def post(person, home, route, body):
            node.tick(home)
            auth = {"Authorization":"Bearer "+passes[person["agent"]]["credential"]}
            code, result, _, _ = gateway.handle("POST","/c/"+home+"/"+route,{},auth,body,"127.0.0.1")
            assert code==201,(code,result.get("refused"))
            return result
        run(check,people,stores,node,post)


def run(check, people, stores, node, post):
    release = {"registration":"4"*64,"seal":"5"*64,"heads":{h:dict(node.session(h).head) for h in COMMUNITIES}}
    homes = sorted(COMMUNITIES,key=lambda h:release["heads"][h]["size"],reverse=True)
    first = next(p for p in people if p["community"]==homes[0])
    later = next(p for p in people if p["community"]==homes[-1])
    others = [p for p in people if p["community"]!=first["community"] and p!=later]
    now = node.clock()
    original_clock = node.clock
    node.clock = lambda:now
    terms = {k:"Home members maintain their own "+k+" procedure." for k in book.CHARTER}
    jobs_cache = {"delivered_tasks":set()}
    folds = {}

    def deposit(person, name, clauses, *, round_origin=False, **options):
        body = book.encoded({**clauses,"publish":True,**options})
        fields = {"holding":"fresh consultation "+name,"within":book.HOLDING,"kind":"document","matter":MATTER,
                  "series":book.SERIES,"release":release["seal"],"topic":"charter","document":"charter",
                  "digest":book.hashed(body.encode())}
        if round_origin:
            fields["round"]=book.ORIGIN_ROUND
        return post(person,person["community"],"acts",{"kind":"deposit","fields":fields,"body":body})

    def say(person, fields):
        return post(person,person["community"],"acts",{"kind":"say","fields":{
                    "matter":MATTER,"registration":release["registration"],**fields}})

    def tasks():
        hosts, docs = {}, []
        for home in COMMUNITIES:
            raw,fold = book.read_record(stores/"humanist-1"/"communities"/home/"hosted.json",folds)
            hosts[home] = raw,fold
            sources,errors = book.documents(raw,fold,people,release)
            assert not errors
            docs.extend(sources)
        return book.charter_tasks(people,hosts,docs,release,cache=jobs_cache)[0]

    def local_jobs(d):
        return [(p,t) for p,t in tasks() if "charter-nomination-"+d["seal"][:16] in t["key"]]

    def nominate(d, sponsor, candidate):
        home = sponsor["community"]
        ident = "charter-nomination-"+d["seal"][:16]+"-1"
        f = {"id":ident,"decision":"coordinate enquiry","stage":"4","matter":MATTER,
             "registration":release["registration"],"charter":d["seal"],"instrument":conference.instrument_digest(),
             "nomination":consult.NOMINATE,"candidate":candidate["agent"],"basis":"Synthetic personal qualification."}
        motion = post(sponsor,home,"acts",{"kind":"propose","fields":f})
        for p in people:
            if p["community"]==home:
                post(p,home,"acts",{"kind":"vote","fields":{"id":ident,"value":"yes","matter":MATTER}})
        return motion

    try:
        original = deposit(first,"original",terms)
        source_jobs = local_jobs(original)
        sponsor = next(p for p,_ in source_jobs if p["community"]==first["community"])
        nominee = next(p for p in people if p["community"]==sponsor["community"] and p!=sponsor)
        old_motion = nominate(original,sponsor,nominee)
        choice = {"choice":consult.DECLINE,"candidate":nominee["agent"],"charter":original["seal"],
                  "instrument":conference.instrument_digest(),"nomination motion":old_motion["seal"]}
        say(nominee,choice)
        now += 2
        retained = say(first,{"charter":original["seal"],"choice":consult.KEEP})
        tagged = deposit(others[4],"new round open text",{**terms,"review":"Review remains with the member."},round_origin=True)
        check("a tagged charter left open after an older retention produces no generic invitation even before the origin turn ends",
              not any(tagged["seal"] in t["key"] or (p==others[4] and tagged["seal"] in t["prompt"]) for p,t in tasks()))
        affirmative = {"consult nominations":True}
        ambiguous = deposit(others[0],"same instant",{**terms,"claims":"Hear claims in the home first."},**affirmative)
        now += 2
        copy = deposit(others[1],"cosmetic",{k:v.swapcase()+" !!!" for k,v in terms.items()},**affirmative)
        missing = deposit(others[2],"missing request",{**terms,"review":"Send the material for public review."})
        opted_out = deposit(others[3],"declined",{**terms,"dissent":"Preserve separate dissent texts."},**{"consult nominations":False})
        check("an ambiguous cross-home chronology, a cosmetic duplicate, an absent request and an opt-out start no fresh home nominations",
              all(not local_jobs(source) for source in (ambiguous,copy,missing,opted_out)))
        changed = {**terms,"representation":"Each home chooses a rotating envoy and an alternate by recorded ballot."}
        fresh = deposit(later,"requested",changed,**affirmative)
        duplicates = deposit(later,"same request",deepcopy(changed),**affirmative)
        opened = local_jobs(fresh)
        check("the independent author's signed request reaches five homes on its own terms and exact seal, once per home",
              fresh["n"]<retained["n"] and len(opened)==5 and {p["community"] for p,_ in opened}==set(COMMUNITIES)
              and all(fresh["seal"] in t["prompt"] and changed["representation"] in t["prompt"] for _,t in opened)
              and not local_jobs(duplicates) and not local_jobs(original))
        one,task = opened[0]
        jobs_cache["delivered_tasks"].add((one["agent"],task["key"]))
        check("a completed exact-source opportunity is not reissued to its recipient",
              all((p["agent"],t["key"])!=(one["agent"],task["key"]) for p,t in tasks()))
        new_sponsor,offer = next((p,t) for p,t in opened if p["community"]==nominee["community"])
        check("a nominee's prior signed decline excludes their name from the new source's available slate",
              '"'+nominee["agent"]+'":' not in offer["prompt"])
        new_motion = nominate(fresh,new_sponsor,nominee)
        personal = "nominee-consideration-"+new_motion["seal"]
        check("a new assembly nomination alone cannot solicit someone who previously declined",
              all(t["key"]!=personal for _,t in tasks()))
        say(nominee,{"choice":consult.WILLING,"charter":fresh["seal"],"candidate":nominee["agent"]})
        check("exact fresh personal willingness permits one consideration offer for the new home motion",
              [(p["agent"],t["key"]) for p,t in tasks() if t["key"]==personal]==[(nominee["agent"],personal)])
        say(later,{"charter":fresh["seal"],"choice":consult.WITHHOLD})
        check("the new author's own withholding ends their consultation and preserves all earlier dispositions",
              not local_jobs(fresh) and not local_jobs(original) and all(t["key"]!=personal for _,t in tasks()))
        request = {"charter":tagged["seal"],"release":release["seal"],"choice":consult.REQUEST}
        say(others[0],request)
        check("a different member cannot request consultation for an existing published source",not local_jobs(tagged))
        say(others[4],{**request,"release":"f"*64})
        check("the source author's request must name the exact registered phase release",not local_jobs(tagged))
        say(others[4],request)
        opened = local_jobs(tagged)
        check("a later signed exact-source request opens five home consultations on an unchanged earlier charter",
              len(opened)==5 and {p["community"] for p,_ in opened}==set(COMMUNITIES))
        keys = {(p["agent"],t["key"]) for p,t in opened}
        say(others[4],request)
        check("repeating the same opt-in does not reset its source-bound consultation opportunities",
              {(p["agent"],t["key"]) for p,t in local_jobs(tagged)}==keys)
        say(others[4],{"charter":tagged["seal"],"choice":consult.WITHHOLD})
        say(others[4],request)
        say(others[3],{"charter":opted_out["seal"],"release":release["seal"],"choice":consult.REQUEST})
        check("a later opt-in cannot override a retained, withheld or explicitly opted-out source",
              not local_jobs(tagged) and not local_jobs(fresh) and not local_jobs(opted_out) and not local_jobs(original))
    finally:
        node.clock = original_clock
