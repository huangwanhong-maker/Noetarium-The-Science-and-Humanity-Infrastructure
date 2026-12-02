"""Native conference and registry checks on an isolated trial with no model calls."""

import copy
import json
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
from unittest.mock import patch

APP = Path(__file__).resolve().parents[3]  # applications/koinonia
sys.path[:0] = [str(APP), str(APP.parents[1] / "api/python")]
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
import energy_conference as conf
import energy_registration as filing
import energy_manuscript
from check_energy_scoring import invite_receipt
from energy_roster import COMMUNITIES, CONFERENCE, MATTER, grant_for, roster
from koinonia import energy_ground as ground, passports
from koinonia.gateway import Gateway
from koinonia.node import Node
from science import communities as api


def check(name, value):
    print(json.dumps({"kind": "assert", "name": "Book 2 council: " + name, "ok": bool(value)}), flush=True)
    assert value, name


def alternate_charters(people, stores, node, post):
    import energy_charter_consultation as consult
    book = energy_manuscript
    reg = "8"*64
    release = {"registration":reg, "seal":"9"*64, "heads":{h:dict(node.session(h).head) for h in COMMUNITIES}}
    authors = [next(p for p in people if p["community"]==h) for h in sorted(COMMUNITIES)]
    def submit(p, index, extra=None):
        payload = book.encoded({"publish":True, **{k:f"Independent terms {index}: {k}" for k in book.CHARTER}, **(extra or {})})
        fields = {"holding":f"alternative fixture {index}", "within":book.HOLDING,"kind":"document","matter":MATTER,
                  "series":book.SERIES,"release":release["seal"],"topic":"charter","document":"charter","digest":book.hashed(payload.encode())}
        return post(p,p["community"],"acts",{"kind":"deposit","fields":fields,"body":payload})["seal"]
    def signal(p, seal, choice):
        return post(p,p["community"],"acts",{"kind":"say","fields":{"matter":MATTER,"registration":reg,"charter":seal,
                    "choice":choice,"message":"Synthetic personal disposition."}})
    def reading(cache=None):
        homes,docs = {}, []
        for home in COMMUNITIES:
            raw,fold = book.read_record(stores/"humanist-1"/"communities"/home/"hosted.json",{})
            homes[home] = raw,fold
            deposits, errors = book.documents(raw,fold,people,release)
            assert not errors
            docs.extend(deposits)
        return book.charter_tasks(people,homes,docs,release,cache=cache or {})[0], homes, docs
    first, second, third, optout = [submit(a,i,{"consult nominations":False} if i==3 else None) for i,a in enumerate(authors[:4])]
    signal(authors[1],first,consult.KEEP)
    actions,_,_ = reading()
    check("a peer cannot withhold the source author's proposal and a later draft's opt-out does not displace it",
          actions and all("charter-nomination-" + first[:16] in task["key"] for _,task in actions))
    signal(authors[0],first,consult.KEEP)
    actions,homes,docs = reading()
    check("an original retention offers distinct deposited drafts to their own active authors without repeating five ballots",
          [(p["agent"],t["key"].split("-")[-1]) for p,t in actions]==[(authors[1]["agent"],second),(authors[2]["agent"],third)]
          and all("no qualifying recorded nomination" in t["prompt"] and first in t["prompt"] for _,t in actions))
    completed = {(p["agent"],t["key"]) for p,t in actions}
    check("each personal alternative is offered once and cannot be rotated onto another participant",
          not reading({"delivered_tasks":completed})[0]
          and not book.rotate_unclaimed(actions,people,docs,{"exhausted_tasks":completed}))
    signal(authors[1],second,consult.WITHHOLD)
    check("an independent author can withhold only their own contribution", [p for p,_ in reading()[0]]==[authors[2]])
    slate = {p["community"]:p["agent"] for p in authors}
    src = next(d for d in docs if d["seal"]==first)
    candidate = {"seal":"2"*64,"value":{"instrument":{"delegates":slate},"consulted draft":third}}
    old = {h:{"choice":consult.NOMINATE,"candidate":w,"motion":{"n":1},"passed":False} for h,w in slate.items()}
    history = [(src,{},old)]
    check("another contributor's document hash cannot reopen the identical failed slate", not consult.materially_new(candidate,history,homes,reg))
    home = authors[0]["community"]
    old[home].update(response=consult.DECLINE,response_ref={"n":1})
    candidate["value"]["instrument"]["delegates"] = {**slate,authors[1]["community"]:"different-member"}
    check("a changed slate cannot carry forward a nominee who declined or never consented",
          not consult.materially_new(candidate,history,homes,reg))
    def willingness(p, choice):
        return post(p,home,"acts",{"kind":"say","fields":{"matter":MATTER,"registration":reg,"charter":third,
                    "candidate":p["agent"],"choice":choice,"message":"Synthetic independent reply."}})
    willingness(authors[0],consult.WILLING)
    _,homes,_ = reading()
    check("the named nominee can personally reopen consideration for the changed charter", consult.materially_new(candidate,history,homes,reg))
    willingness(authors[0],consult.DECLINE)
    _,homes,_ = reading()
    check("a later personal decline takes precedence over previous willingness", not consult.materially_new(candidate,history,homes,reg))
    different = {h:next(p["agent"] for p in people if p["community"]==h and "propose" in grant_for(p)["kinds"]) for h in COMMUNITIES}
    revised = {"consulted draft":third,"changes":"The candidate list and the remit are new.",
               "instrument":{"version":conf.INSTRUMENT,"constitution":conf.instrument_digest(),"delegates":different}}
    submit(authors[4],4,revised)
    check("a deposit by someone else cannot amend an alternate author's source",
          all(t["key"].startswith("charter-alternative-") for _,t in reading()[0]))
    own = submit(authors[2],5,revised)
    actions,_,_ = reading()
    check("an independently signed materially different amendment opens fresh home decisions on its actual seal",
          len(actions)==5 and all(t["key"].startswith("charter-motion-") and own in t["prompt"] for _,t in actions))


def incorporation(people, delegates):
    """Twenty-five authenticated fixture operatives act through the real gateway at five distinct homes."""
    with TemporaryDirectory() as temp:
        trial = "humanist-1"
        stores = Path(temp)/"nodes"
        folder = stores/trial
        node = Node(folder, url="http://127.0.0.1:9431/", rate=6000)
        ground.found_trial(node)
        (folder/"book-two-founding.json").write_text('{"fixture":true}')
        holder = passports.found_household(node,"author",[{"id":"author/"+p["agent"],"provider":"openai"} for p in people],"author-fixture")
        passes = {p["agent"]:passports.issue(node,holder,"author",grant_for(p)) for p in people}
        gateway = Gateway(node)
        def post(p, destination, route, body):
            node.tick(destination)
            code, reply, _, _ = gateway.handle("POST","/c/"+destination+"/"+route,{},
                {"Authorization":"Bearer "+passes[p["agent"]]["credential"]},body,"127.0.0.1")
            assert code == 201, (destination, route, reply.get("refused"))
            return reply
        for p in people:
            post(p,p["community"],"present",{"passport":passes[p["agent"]]["passport"]})
            post(p,p["community"],"acts",{"kind":"apply","fields":{"id":"enquire-"+p["agent"],"position":"enquirer","matter":MATTER}})
        from check_energy_convener_notice import isolated as convener_notice
        convener_notice(check,people,node,passes)
        from check_energy_charter_round import isolated as optional_charter_round
        optional_charter_round(check,people,node,passes)
        alternate_charters(people, stores, node, post)
        from check_energy_requested_consultation import isolated as requested_consultation
        requested_consultation(check,people,node,passes)
        from check_energy_source_consultation import isolated as source_consultation
        source_consultation(check,people,node,passes)
        digest, registration, release, charter = conf.instrument_digest(), "f"*64,"e"*64,"c"*64
        document = {"registration":registration,"release":release,"charter":{"seal":charter,"value":{"instrument":{
                    "version":conf.INSTRUMENT,"constitution":digest,"delegates":{h:p["agent"] for h,p in delegates.items()}}}},
                    "recommendations":{}}
        consents = []
        silent_home = COMMUNITIES[1]
        silent = next(m for m in people if m["community"]==silent_home and m!=delegates[silent_home])
        disagree = next(m for m in people if m["community"]==silent_home and m not in (silent,delegates[silent_home]))
        for h,p in delegates.items():
            members = [m for m in people if m["community"]==h]
            fields = {"id":"incorporation", "charter":charter,"instrument":digest,"envoy":p["agent"],"release":release,
                      "registration":registration,"matter":MATTER,"decision":"coordinate enquiry",
                      "filing":"incorporate the voluntary enquirer organisation and list its verified profile"}
            put = post(p,h,"acts",{"kind":"propose","fields":fields})
            for m in members:
                if m != silent:
                    post(m,h,"acts",{"kind":"vote","fields":{"id":fields["id"],"value":"no" if m==disagree else "yes","matter":MATTER}})
            decision = next(d for d in node.state(h)["proposals"] if d["id"]==fields["id"])
            document["recommendations"][h] = {"proposal":fields["id"],"charter":charter,"proposed":True,
              "binding":True, "passes":decision["passes"],"votes":decision["votes"],"instrument":digest,"envoy":p["agent"],
              "electorate":["author/"+m["agent"] for m in members], "decision":{"id":fields["id"],"act":{"n":put["n"],"seal":put["seal"]}}}
            consents.append((p,h,{"kind":"say","fields":{"channel":"book conference","action":conf.CONSENT,"charter":charter,
                "instrument":digest,"registration":registration,"matter":MATTER,"motion":put["seal"],"envoy":p["agent"]}}))
        home = next(reversed(delegates))
        departed = next(m for m in people if m["community"] == home and m != delegates[home])
        post(departed,home,"acts",{"kind":"leave","fields":{"position":"enquirer","matter":MATTER}})
        recommendation = document["recommendations"][home]
        recommendation["electorate"].remove("author/" + departed["agent"])
        check("a native home motion retains the vote of a member who subsequently left",
              any(v["voter"] == "author/" + departed["agent"] for v in recommendation["votes"]))
        with patch.object(energy_manuscript,"charter_recommendations",return_value=document):
            for p,h,body in consents[:-1]:
                post(p,h,"acts",body)
            jobs, no = conf.filing_case(trial,stores,people,{})
            conf.host_service(node)
            check("five native home ratifications still require each envoy's authentic consent",
                  len(jobs)==1 and no is None and CONFERENCE not in node.communities)
            p,h,body = consents[-1]
            post(p,h,"acts",{**body,"fields":{**body["fields"],"action":"decline editorial seat and filing"}})
            check("an envoy's exact refusal closes their invitation without filing",
                  conf.filing_case(trial, stores, people, {}) == ([], None) and CONFERENCE not in node.communities)
            post(p,h,"acts",body)
            dispatch_root=stores.parent/"koinonia-energy-dispatch"
            c=document["recommendations"][silent_home]
            task=f"{trial}-{silent_home}-p4-incorporation-charter-{charter}-vote-{c['decision']['act']['seal']}"
            at=node.now()
            invite_receipt(dispatch_root,silent,task,at,lane="conference")
            from energy_ballot import delivered_before
            unrelated=stores.parent/"chronologically-ineligible"
            invite_receipt(unrelated,silent,task,"2000-01-01T00:00:00Z",lane="manuscript")
            check("a genuine typed turn predating the sealed motion cannot be its opportunity",
                  not delivered_before(unrelated,silent,task,"manuscript",at,not_before=at))
            conf.host_service(node)
            check("a cached completion or genuine receipt from the wrong task lane cannot file a silent member's ballot",
                  conf.filing_case(trial,stores,people,{"delivered_tasks":{(silent["agent"],task)}})[1] is None
                  and CONFERENCE not in node.communities)
            signed, evidence=invite_receipt(dispatch_root,silent,task,at,lane="manuscript")
            conf.host_service(node)
        certificate = conf.accepted_filing(trial,stores,{})
        check("the actual host files only the ratified constitution and independently provable register entry",
              certificate["charter"]==charter and len(certificate["consents"])==5 and len(certificate["decisions"])==5)
        from energy_archive_ballots import trial_materials,capture_invitation,check_private,digest as evidence_digest
        _,cases,found=trial_materials(stores,trial,people,"2100-01-01T00:00:00+00:00",{})
        custody={"format":"noetarium.energy-ballot-custody/1","foundings":{trial:found},"ballots":cases,
                 "nomination acts":{},"consultation turns":[],"receipts":{}}
        for case in cases:
            case["receipts"]={}
            for who in case["opportunity"]["invited without a recorded response"]:
                operative=next(p for p in people if "author/"+p["agent"]==who)
                k=case["opportunity"]["task"]
                key=evidence_digest([operative["agent"],k,case["lane"],case["cutoff"],case["not before"]])
                custody["receipts"][key]={"cutoff":case["cutoff"],"not before":case["not before"],
                    "attempt":capture_invitation(dispatch_root,operative,k,case["lane"],case["cutoff"],case["not before"])}
                case["receipts"][who]=key
        check_private(custody,people)
        check("the retained founding reproduces its native seal and all five ballot certificates with offline receipt evidence",
              len(cases)==5 and len(custody["receipts"])==1 and found["seal"]==certificate["found"])
        witness=certificate["decisions"][silent_home]["opportunity"]
        check("native majority, dissent and a receipt-backed nonvote remain distinct in the frozen founding",
              witness["invited without a recorded response"]==["author/"+silent["agent"]]
              and "author/"+disagree["agent"] in witness["responded on record"] and len(witness["responded on record"])==4
              and any(v["voter"]=="author/"+disagree["agent"] and v["yes"] is False for v in c["votes"]))
        cache={}
        conf.accepted_filing(trial,stores,cache)
        signed.write_text(json.dumps({**evidence,"task":"another charter ballot"}))
        try:
            conf.accepted_filing(trial,stores,cache)
        except ValueError as error:
            check("even a warm independent reader refuses substituted delivery evidence", "verified individual opportunity" in str(error))
        else:
            raise AssertionError("an altered silent-voter receipt authorised this founding")
        signed.write_text(json.dumps(evidence))
        h, predecessor = next(iter(delegates.items()))
        post(predecessor,h,"acts",{"kind":"leave","fields":{"position":"enquirer","matter":MATTER}})
        conf.host_service(node)
        seats = node.state(CONFERENCE)["positions"]
        check("a verified departure vacates one home seat without appointing a substitute",
              sum(s["position"]=="envoy" for s in seats)==4 and not any(s["party"]=="author/"+predecessor["agent"] for s in seats))
        jobs, no = conf.vacancies(trial,stores,people,{},certificate)
        sponsor = jobs[0][0]
        candidate = next(m for m in people if m["community"]==h and m!=predecessor)
        prev = "author/"+predecessor["agent"]
        subject = {"matter":MATTER,"decision":"coordinate enquiry","registration":registration,"charter":charter,
                   "vacancy":node.hosted(h).seals[-1],"succeeds":prev,"instrument":digest,"nominee":"author/"+candidate["agent"],
                   "id":"choose-successor"}
        motion = post(sponsor,h,"acts",{"kind":"propose","fields":subject})
        for m in people:
            if m["community"]==h and m!=predecessor:
                post(m,h,"acts",{"kind":"vote","fields":{"id":subject["id"],"value":"yes","matter":MATTER}})
        jobs, none = conf.vacancies(trial,stores,people,{},certificate)
        check("a ratified successor receives a personal choice before acquiring any office", jobs[0][0]==candidate and not none)
        post(candidate,h,"acts",{"kind":"say","fields":{"matter":MATTER,"charter":charter,
                                    "action":"accept successor seat","motion":motion["seal"]}})
        post(candidate,CONFERENCE,"present",{"passport":passes[candidate["agent"]]["passport"]})
        conf.host_service(node)
        seats = node.state(CONFERENCE)["positions"]
        check("an eligible consenting successor from the same home fills exactly that seat",
              sum(s["position"]=="envoy" for s in seats)==5 and any(s["party"]=="author/"+candidate["agent"] and
              s["position"]=="envoy" for s in seats))


def main():
    if "--one-shot" not in sys.argv:
        api.ENGINE.keep(1)
    rule = conf.rules()
    admitted = api.admit(rule)
    check("the native foundation admits the disclosed five-seat council constitution", admitted["admitted"])
    check("five operative seats and no sovereign legislation decision",
          rule["order"] == "organisation" and rule["aggregation"][conf.DECISION]["count by"] == "operative"
          and rule["aggregation"][conf.CLOSE]["rule"] == "unanimity" and "adopt legislation" not in rule["aggregation"])
    people = [p for p in roster() if p["arm"] == "humanist" and p["replication"] == 1]
    delegates = {h: next(p for p in people if p["community"] == h and "propose" in grant_for(p)["kinds"]) for h in COMMUNITIES}
    doc = {"registration": "f" * 64, "release": "e"*64, "charter": "c"*64, "constitution": conf.instrument_digest(),
           "delegates": {k: p["agent"] for k,p in delegates.items()}, "decisions": {}, "consents": {}}
    incomplete = {"registration": doc["registration"], "release": doc["release"],
                  "charter": {"seal": doc["charter"], "value": {"instrument": {"version": conf.INSTRUMENT,
                             "constitution": conf.instrument_digest(), "delegates": doc["delegates"]}}},
                  "recommendations": {home: {"proposed": True, "passes": False} for home in COMMUNITIES}}
    with patch.object(energy_manuscript, "charter_recommendations", return_value=incomplete):
        check("advisory or incomplete home votes cannot authorise administrative founding",
              conf.filing_case("humanist-1", Path("."), people, {}) == ([], None))
    with TemporaryDirectory() as temp:
        stores = Path(temp)/"nodes"
        trial = "humanist-1"
        store = stores / trial
        node = Node(store, url="http://127.0.0.1:9431/")
        node.found(ground.LEAGUE, "platform-league", "author", [["author","registrar"]], [{"id":"author","kind":"person"}])
        node.notary = ground.LEAGUE
        parties = [{"id": CONFERENCE, "kind":"organisation"}, {"id":"author","kind":"person"},
                   {"id":conf.CLERK,"kind":"operative","controller":CONFERENCE,"provider":"node administration"},
                   *({"id":"author/"+p["agent"],"kind":"operative","controller":"author","provider":"openai"} for p in delegates.values())]
        node.found(CONFERENCE, "organisation", CONFERENCE, [[CONFERENCE, conf.FILING],
                   *(["author/"+p["agent"], "envoy"] for p in delegates.values())], parties,
                   office=conf.FILING, constitution=copy.deepcopy(rule), evidence=doc)
        check("the founding binds the exact instrument and its five operative appointments",
              conf.same_founding(node.hosted(CONFERENCE).to_json(), doc) and
              not conf.same_founding(node.hosted(CONFERENCE).to_json(), {**doc,"charter":"a"*64}))
        conf.administrative(node, CONFERENCE, CONFERENCE, "recognise", {"of":ground.LEAGUE,"level":"evidence"})
        certificates = passports.found_household(node, "author", [
            {"id":"author/"+p["agent"], "provider":"openai"} for p in delegates.values()], "author-fixture")
        gateway, tokens = Gateway(node), {}
        def post(p, route, body):
            code, result, _, _ = gateway.handle("POST", f"/c/{CONFERENCE}/{route}", {},
                {"Authorization":"Bearer "+tokens[p["agent"]]}, body, "127.0.0.1")
            assert code == 201, (code, result.get("refused"), result.get("error"))
            return result
        for person in delegates.values():
            issued = passports.issue(node, certificates, "author", grant_for(person))
            tokens[person["agent"]] = issued["credential"]
            post(person, "present", {"passport":issued["passport"]})
        versions = {"provisions": dict.fromkeys(ground.PLAN,"b"*64),"summary":{"draft":"d"*64,"review":"e"*64},
                    "reading":"Fixture summary","materials":{},"standing":{},"summary peer reading":{}}
        def council():
            return conf.council(trial, stores, people, {}, conf.DECISION)
        with patch.object(conf,"accepted_filing", return_value=doc), patch.object(conf,"editorial_record",return_value=versions):
            work, none = council()
            check("the real native council invites a sponsor before a decision exists", len(work)==1 and none is None)
            mover = work[0][0]
            fields = {"id":"fixture-motion","decision":conf.DECISION,"matter":MATTER,"registration":doc["registration"],
                      "charter":doc["charter"],"summary":conf.encoded(versions["summary"]),"confirmation":"unassessable",
                      "inference":conf.INFERENCE,"provisions":conf.encoded(versions["provisions"]),
                      "limitation":"No independent confirmation observations are held for this exercise."}
            post(mover, "acts", {"kind":"propose","fields":fields})
            for person in list(delegates.values())[:-1]:
                post(person, "acts", {"kind":"vote","fields":{"id":fields["id"],"value":"yes","matter":MATTER}})
            jobs, no = council()
            check("four affirmative seats cannot close the edition or speak for an absent fifth",
                  no is None and len(jobs)==1 and jobs[0][0]==list(delegates.values())[-1])
            post(list(delegates.values())[-1], "acts", {"kind":"vote","fields":{"id":fields["id"],"value":"yes","matter":MATTER}})
            _, decision = council()
            check("the fifth real vote creates a seal-bound editorial disposition with five distinct authors",
                  decision and len({v["author"] for v in decision["decision"]["votes"]})==5
                  and decision["provisions"]==versions["provisions"] and decision["confirmed"] is False)
            post(mover,"acts",{"kind":"say","fields":{"matter":MATTER,"message":"A later act."}})
            check("later discussion cannot move the decisive record prefix", council()[1]==decision)
            previous = {**decision, "seal": "a"*64}
            jobs, waiting = conf.council(trial,stores,people,{},conf.CLOSE,previous)
            check("the publication vote authorises no closing act in the absence of a second native ballot",
                  waiting is None and len(jobs) == 1)
            final_fields = {**fields,"id":"fixture-close","decision":conf.CLOSE,"phase four":previous["seal"]}
            post(jobs[0][0],"acts",{"kind":"propose","fields":final_fields})
            for member in delegates.values():
                post(member,"acts",{"kind":"vote","fields":{"id":"fixture-close","value":"yes","matter":MATTER}})
            _, closure = conf.council(trial,stores,people,{},conf.CLOSE,previous)
            check("a later council ballot binds the exact previous phase and preserves the limitation",
                  closure and closure["decision"]["seal"] != decision["decision"]["seal"] and closure["confirmed"] is False)
            check("the read-only closure reader creates no archive event",
                  conf.final_receipt(trial,stores,previous,closure,seal=False) is None)
            written = conf.final_receipt(trial,stores,previous,closure,seal=True)
            check("the phase-five event replays from its predecessor and exact second council decision",
                  conf.final_receipt(trial,stores,previous,closure,seal=False)==written)
            post(mover,"acts",{"kind":"leave","fields":{"position":"envoy","matter":MATTER}})
            check("historical resolutions remain checkable after an elected representative's later departure",
                  council()[1]==decision and conf.council(trial,stores,people,{},conf.CLOSE,previous)[1]==closure)
        result = filing.list_conference(node, doc)
        cert = store / "conference-registration.json"
        cert.write_text(json.dumps(result), encoding="utf-8")
        check("a real self-listing acquires distinct-origin review and a current witnessed profile",
              result["entry"]["status"]=="listed" and result["entry"]["depositor"]==CONFERENCE
              and result["verification"]["status"]=="current" and result["verification"]["claimed"])
        check("a separate reader reproduces the league witness, profile and deposited listing", filing.verify_filing(store, doc, {}))
        count = sum(a["kind"]=="deposit" for a in node.hosted(ground.LEAGUE).record)
        filing.list_conference(node, doc)
        check("a repeated registration adds no duplicate deposit or procedural grant",
              sum(a["kind"]=="deposit" for a in node.hosted(ground.LEAGUE).record)==count and
              sum(a["kind"]=="mandate" for a in node.hosted(CONFERENCE).record)==1)
    incorporation(people, delegates)


if __name__ == "__main__":
    main()
