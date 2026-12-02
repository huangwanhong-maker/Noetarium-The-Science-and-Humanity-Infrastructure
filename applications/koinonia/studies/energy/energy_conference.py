"""Incorporation and editorial decisions by the five voluntary enquirer assemblies in one trial."""

from copy import deepcopy
from contextlib import ExitStack
from datetime import datetime, timezone
from functools import lru_cache
import json
from pathlib import Path
import threading

from energy_roster import COMMUNITIES, CONFERENCE, MATTER, grant_for, roster
from koinonia.energy_ground import LEAGUE, PLAN, conference_template, permit, sha
from koinonia.energy_phase_access import require
from science import archive, communities as api


INSTRUMENT = "energy-enquirer-council/1"
FILING = "filing office"
CLERK = CONFERENCE + "/registry-filing"
CONSENT = "consent to incorporation"
DECISION = "coordinate publication"
CLOSE = "close edition"
INFERENCE = "no independent confirmation or legislative adoption"
LOCK = threading.RLock()
_HOST_CACHE = {}


@lru_cache(maxsize=1)
def rules():
    c = conference_template()
    c["purpose"] = ("An organisation of the five voluntary enquirer assemblies for the climate and energy book. "
                    "Its council chooses the disposition of contributions to this edition. Each home retains its government.")
    c["scope"] = {"governs": [MATTER], "leaves": ["domestic government", "sovereign legislative adoption", "independent review"]}
    c["positions"][FILING] = {"held by": ["organisation"]}
    c["boundary"][FILING] = {"entry": {"assigned by": "principal"}, "exit": "free"}
    c["boundary"]["envoy"] = {"entry": {"assigned by": FILING}, "exit": {"by the office": FILING}}
    permit(c, "envoy", ["leave"])
    permit(c, FILING, ["report", "recognise", "mandate", "issue passports", "assign", "admit"])
    c["passports"]["status by"] = FILING
    c["custody"]["powers"]["issue passports"] = [FILING]
    c["aggregation"].pop("adopt legislation", None)
    for decision in (DECISION, CLOSE):
        c["aggregation"][decision] = {"body": "conference council", "rule": "unanimity",
                                      "count by": "operative", "tempo": "deliberative"}
    c["bodies"]["conference council"]["seats"] = 5
    c["external"]["listed in"] = [f"{LEAGUE}/registry"]
    c["preserved"].extend(["Five separately nominated enquirer representatives decide on this edition.",
                           "An envoy may leave. A verified home departure vacates its representative's seat. "
                           "A replacement requires the home assembly's recorded decision, the nominee's consent and presentation.",
                           "Attribution includes the shared provider and control origin, and all dissents and withdrawals."])
    return c


def instrument_digest():
    return sha(rules())


def encoded(value):
    return json.dumps(value, ensure_ascii=False, sort_keys=True, separators=(",", ":"))


def invite(person, key, prompt, *, council=False):
    return person, {"key": key, "prompt": prompt, "community": CONFERENCE if council else person["community"]}


def ballot_route(motion, charter, release):
    """A direct charter ballot is issued by manuscript; the older separate filing motion by conference."""
    if "release" in motion["fields"]:
        return ("manuscript", "incorporation-charter-" + charter) if motion["fields"]["release"] == release else None
    if motion["fields"].get("stage") == "4":
        return "conference", "incorporate-" + charter[:16]
    return None


def ratification(raw, folded, members, ref, ident, trial, stores, charter, release, cutoff, *, retained=None, preparing=False):
    from energy_ballot import ballot_opportunity, verify_opportunity
    if not 0 < ref["n"] <= len(raw["seals"]) or raw["seals"][ref["n"]-1] != ref["seal"]:
        return None
    motion = raw["record"][ref["n"]-1]
    native = next((p for p in folded["state"]["proposals"] if p["id"] == ident), None)
    route = ballot_route(motion, charter, release)
    if (not native or not route or native["decision"] != "coordinate enquiry" or native["passes"] is not True
            or motion["kind"] != "propose" or not motion.get("mandate") or native["author"] != motion["author"]):
        return None
    lane, scope = route
    proposal = {"decision": native, "ref": ref}
    if preparing:
        retained = ballot_opportunity(raw, folded, members, proposal, trial=trial, phase=4, scope=scope)
    source = Path(stores).resolve().parent / "koinonia-energy-dispatch"
    if not verify_opportunity(raw, folded, members, proposal, trial=trial, phase=4, source=source, cutoff=cutoff,
                              opportunity=retained, scope=scope, lane=lane, not_before=motion["when"]):
        return None
    return {"opportunity": retained, "head": {k:folded["head"][k] for k in ("size","root")},
            "last seal": raw["seals"][-1], "turn": raw["turn"]}


def filing_case(trial, stores, people, cache):
    """Check the actual five home decisions, current seats and personal consents to this exact charter."""
    import energy_deliberation as home
    import energy_manuscript as manuscript
    from energy_charter_mandates import seat_rights
    case = manuscript.charter_recommendations(trial, people, stores, cache)
    if not case:
        return [], None
    charter, recs = case["charter"], case["recommendations"]
    instrument = charter["value"].get("instrument", {})
    delegates = instrument.get("delegates", {})
    require(instrument.get("version") == INSTRUMENT and instrument.get("constitution") == instrument_digest()
            and set(delegates) == set(COMMUNITIES) and len(set(delegates.values())) == 5
            and set(recs) == set(COMMUNITIES), "The five assemblies need a common, exact constitutional instrument.")
    jobs, binding, consents, rights = [], {}, {}, {}
    registration, charter_seal = case["registration"], charter["seal"]
    if not all(r.get("proposed") and r.get("passes") is True for r in recs.values()):
        return [], None
    cutoff = datetime.now(timezone.utc).replace(microsecond=0).isoformat()
    for name in COMMUNITIES:
        members = [p for p in people if p["community"] == name]
        identified = [p for p in members if p["agent"] == delegates[name]]
        require(len(identified) == 1 and recs[name]["instrument"] == instrument_digest() and recs[name]["envoy"] == delegates[name]
                and recs[name]["charter"] == charter_seal, "The candidate and the home's charter recommendation differ.")
        envoy = identified[0]
        raw, folded = home.snapshot(stores, trial, name, cache)
        rights[name] = seat_rights(raw,folded,members).get(envoy["agent"],set())
        if "vote" not in rights[name]:
            return [], None
        fixed = {"charter": charter_seal, "envoy": envoy["agent"], "instrument": instrument_digest(),
                 "filing": "incorporate the voluntary enquirer organisation and list its verified profile"}
        local = []
        remit = ("Your earlier recommendation was advisory. Decide whether your voluntary enquirer assembly will "
                 "incorporate the editorial organisation under this exact charter, authorise its administrative "
                 "filing and seat your consenting nominee. This decision concerns only the enquirers. "
                 "Read the earlier charter and your assembly's recommendation. The operative fields for approval are "
                 + encoded(fixed) + ". You may refuse. ")
        if recs[name].get("binding") is True:
            actual = recs[name]["decision"]
            result = {"id": actual["id"], "ref": actual["act"]}
            voted_on = raw["record"][result["ref"]["n"]-1]
            require(voted_on["kind"] == "propose" and all(voted_on["fields"].get(k) == v for k, v in fixed.items())
                    and voted_on["fields"].get("registration") == registration
                    and voted_on["fields"].get("id") == result["id"], "The operative filing motion differs.")
        else:
            from energy_sponsorship import book_home_sponsors
            def matches(n, fields):
                return all(fields.get(k) == v for k, v in fixed.items())
            local, result = home.work_in_home(members, raw, folded, 4, members[0]["arm"], registration,
                                              fields_required=tuple(fixed), remit=remit, eligible=matches,
                                              home_sponsors=book_home_sponsors(raw,folded,members),
                                              scope="incorporate-" + charter_seal[:16], delivered=cache.get("delivered_tasks", ()))
            if not result:
                # The filing host has no scheduler cache. Its retained conference-lane receipts
                # can establish delivery for the actual, additional binding motion.
                candidates = list(home.proposals(raw, folded, 4, members[0]["arm"], registration,
                                                 {"author/"+p["agent"] for p in members}, fields_required=tuple(fixed), eligible=matches))
                result = candidates[-1] if candidates else None
        if not result:
            jobs.extend(local)
            continue
        verified = ratification(raw, folded, members, result["ref"], result["id"], trial, stores,
                                charter_seal, case["release"], cutoff, preparing=True)
        if not verified:
            jobs.extend(local)
            continue
        binding[name] = {"id": result["id"], **result["ref"], **verified}
        vote_cut = max(i for i, a in enumerate(raw["record"], 1) if a["kind"] == "vote"
                       and a["fields"].get("id") == result["id"])
        fields = {"channel": "book conference", "action": CONSENT, "charter": charter_seal,
                  "instrument": instrument_digest(), "registration": registration, "matter": MATTER,
                  "motion": result["ref"]["seal"], "envoy": envoy["agent"]}
        decline = "decline editorial seat and filing"
        for n in range(len(raw["record"]), result["ref"]["n"], -1):
            a = raw["record"][n-1]
            if (a["author"] == "author/" + envoy["agent"] and a["kind"] == "say" and a.get("mandate")
                    and all(a["fields"].get(k) == v for k, v in fields.items() if k != "action")):
                choice = a["fields"].get("action")
                if choice == decline:
                    return [], None
                if choice == CONSENT:
                    if n>vote_cut:
                        consents[name] = {"n": n, "seal": raw["seals"][n-1]}
                    break
        if name not in consents:
            jobs.append(invite(envoy, "envoy-consent-" + charter_seal, "Your home assembly nominated you under its "
                               "incorporation motion. You may accept the editorial seat and instruct the node to file "
                               "the common charter by posting a say act to your home with these exact fields: "
                               + encoded(fields) + ". To decline, post the same fields with action='" + decline
                               + "'. You may add a reason. You remain free to leave."))
    if len(consents) != 5:
        return jobs, None
    require(any("propose" in kinds for kinds in rights.values()),
            "The council lacks a delegate entrusted to propose.")
    return [], {"registration": registration, "release": case["release"], "charter": charter_seal,
                "constitution": instrument_digest(), "delegates": delegates, "decisions": binding, "consents": consents}


def same_founding(raw, filing):
    if not raw["record"]:
        return False
    first = raw["record"][0]
    evidence = {k: v for k, v in filing.items() if k != "found"}
    return (first["kind"] == "found" and first["author"] == CONFERENCE and first["fields"].get("founding evidence") == evidence
            and sha(raw["constitution"]) == filing["constitution"]
            and set(tuple(x) for x in first.get("holders", [])) ==
            {(CONFERENCE, FILING), *(("author/" + p, "envoy") for p in filing["delegates"].values())})


def host_service(node):
    """At the live node, file only a request authenticated and approved in each of its five assemblies."""
    from energy_progression import save
    if not node.folder or not (node.folder / "book-two-founding.json").exists():
        return
    trial, stores = node.folder.name, node.folder.parent
    people = [p for p in roster() if f"{p['arm']}-{p['replication']}" == trial]
    if len(people) != 25 or node.url.rstrip("/") != "http://127.0.0.1:" + str(people[0]["port"]):
        return
    with LOCK:
        marker = node.folder / "conference-incorporation.json"
        if marker.is_file() and (node.folder / "conference-registration.json").is_file():
            original = accepted_filing(trial, stores, _HOST_CACHE)
            _, actions = vacancies(trial, stores, people, _HOST_CACHE, original)
            for kind, fields in actions:
                administrative(node, CONFERENCE, CONFERENCE, kind, fields)
            return
        if CONFERENCE in node.communities:
            preserved = accepted_filing(trial, stores, _HOST_CACHE, recover=True)
            require(preserved, "An unrecognised organisation occupies the conference address.")
            filing = {k: v for k, v in preserved.items() if k != "found"}
        else:
            _, filing = filing_case(trial, stores, people, _HOST_CACHE)
        if not filing:
            return
        if CONFERENCE not in node.communities:
            parties = [{"id": CONFERENCE, "kind": "organisation"}, {"id": "author", "kind": "person"},
                       {"id": CLERK, "kind": "operative", "controller": CONFERENCE, "provider": "node administration"},
                       *({"id": "author/" + p, "kind": "operative", "controller": "author", "provider": "openai"}
                         for p in filing["delegates"].values())]
            # Hold only through the final comparison and native founding. Participant votes, exits
            # and consent changes made during the detached reading require a fresh filing check.
            with ExitStack() as locks:
                for name in sorted(COMMUNITIES):
                    locks.enter_context(node.hosted(name).lock)
                if any(node.hosted(h).seals[-1] != filing["decisions"][h]["last seal"]
                       or node.hosted(h).turn != filing["decisions"][h]["turn"] for h in COMMUNITIES):
                    return
                node.found(CONFERENCE, "organisation", CONFERENCE,
                           [[CONFERENCE, FILING], *(["author/" + p, "envoy"] for p in filing["delegates"].values())],
                           parties, office=FILING, constitution=deepcopy(rules()), evidence=filing)
        host = node.hosted(CONFERENCE)
        require(same_founding(host.to_json(), filing), "A different conference occupies this trial address.")
        if not any(a["kind"] == "recognise" and a["fields"].get("of") == LEAGUE for a in host.record):
            administrative(node, CONFERENCE, CONFERENCE, "recognise", {"of": LEAGUE, "level": "evidence"})
        require(save(marker, {**filing, "found": host.seals[0]}) == {**filing, "found": host.seals[0]},
                "The earlier filing had a different charter.")
        from energy_registration import list_conference
        result = list_conference(node, filing)
        if result:
            save(node.folder / "conference-registration.json", result)


def administrative(node, community, actor, kind, fields, **extra):
    from koinonia.behaviour import episode
    act = node.act(actor, kind, fields, **extra)
    act["conduct"] = episode(actor, "act", route="ratified conference filing", address="local", act=kind)
    outcome = node.step(community, [act])["outcomes"][0]
    require(outcome["admitted"] is True, "The native filing rule refused " + kind + ": " + outcome.get("reason", ""))
    return outcome


def accepted_filing(trial, stores, cache, *, recover=False):
    from energy_manuscript import read_record
    folder = Path(stores) / trial
    marker = folder / "conference-incorporation.json"
    if not recover and (not marker.is_file() or not (folder / "conference-registration.json").is_file()):
        return None
    raw, _ = read_record(folder / "communities" / CONFERENCE / "hosted.json", cache)
    if marker.is_file():
        filing = json.loads(marker.read_bytes())
    else:
        original = raw["record"][0]["fields"].get("founding evidence")
        if not isinstance(original, dict):
            return None
        filing = {**original, "found": raw["seals"][0]}
    require(same_founding(raw, filing) and raw["seals"][0] == filing["found"] and filing["constitution"] == instrument_digest(),
            "The conference record differs from the filed instrument.")
    found_when = raw["record"][0]["when"]
    people = [p for p in roster() if f"{p['arm']}-{p['replication']}" == trial]
    from energy_charter_mandates import seat_rights
    rights = {}
    require(len(set(filing["delegates"].values())) == 5 and set(filing["delegates"]) == set(COMMUNITIES),
            "The five founding seats are not distinct.")
    for home in COMMUNITIES:
        raw_home, _ = read_record(folder / "communities" / home / "hosted.json", cache)
        motion, consent = filing["decisions"][home], filing["consents"][home]
        head = motion.get("head")
        cut = head["size"] if head else consent["n"]
        require(0 < motion["n"] < consent["n"] <= cut <= len(raw_home["seals"]) and raw_home["seals"][consent["n"]-1] == consent["seal"]
                and raw_home["seals"][motion["n"]-1] == motion["seal"], "Missing founding ratification or consent.")
        members = [p for p in people if p["community"] == home]
        key = ("incorporation prefix", consent["seal"], filing["found"], raw_home["seals"][cut-1])
        turn = motion.get("turn",raw_home["record"][cut-1]["turn"])
        require(raw_home["record"][cut-1]["turn"]<=turn<=raw_home["turn"],"The institutional filing turn is inconsistent.")
        frozen = {**raw_home, "record":raw_home["record"][:cut], "seals":raw_home["seals"][:cut], "turn":turn}
        if key not in cache:
            prefix = api.run(frozen["constitution"], [], frozen["record"], seals=frozen["seals"])
            at = next((p for p in prefix["state"]["proposals"] if p["id"] == motion["id"]), {})
            proposed = frozen["record"][motion["n"]-1]
            fields = proposed["fields"]
            accept = frozen["record"][consent["n"]-1]
            require(prefix["replays"] and at.get("passes") is True and at["decision"] == "coordinate enquiry"
                    and (head is None or head == {k:prefix["head"][k] for k in ("size","root")}
                         and motion["last seal"] == frozen["seals"][-1])
                    and proposed["kind"] == "propose" and proposed.get("mandate") and at["author"] == proposed["author"]
                    and fields.get("charter") == filing["charter"] and fields.get("instrument") == filing["constitution"]
                    and fields.get("registration") == filing["registration"] and fields.get("matter") == MATTER
                    and fields.get("envoy") == filing["delegates"][home]
                    and fields.get("filing") == "incorporate the voluntary enquirer organisation and list its verified profile"
                    and accept["kind"] == "say" and accept.get("mandate") and accept["fields"].get("action") == CONSENT
                    and accept["fields"].get("registration") == filing["registration"] and accept["fields"].get("charter") == filing["charter"]
                    and accept["fields"].get("instrument") == filing["constitution"] and accept["fields"].get("motion") == motion["seal"]
                    and accept["fields"].get("matter") == MATTER and accept["fields"].get("envoy") == filing["delegates"][home]
                    and accept["fields"].get("channel") == "book conference" and fields.get("id") == motion["id"]
                    and accept["author"] == "author/" + filing["delegates"][home],
                    "A home vote or envoy consent does not certify the founding.")
            exact = {k:v for k,v in accept["fields"].items() if k in ("matter","channel","charter","registration","instrument","motion","envoy")}
            require(not any(a["kind"]=="say" and a["author"]==accept["author"] and a.get("mandate")
                            and a["fields"].get("action")=="decline editorial seat and filing"
                            and all(a["fields"].get(k)==v for k,v in exact.items()) for a in frozen["record"][consent["n"]:]),
                    "A later personal refusal stood in the filing prefix.")
            cache[key] = prefix
        rights[home] = seat_rights(frozen,cache[key],members).get(filing["delegates"][home],set())
        require("vote" in rights[home] and
                ratification(frozen, cache[key], members, motion, motion["id"], trial, stores, filing["charter"],
                             filing["release"], found_when, retained=motion.get("opportunity")) is not None,
                "The frozen home ballot lacks the nominee, a native majority, or a verified individual opportunity.")
    require(any("propose" in kinds for kinds in rights.values()), "The ratified mandates do not cover a council proposal.")
    if not recover:
        from energy_registration import verify_filing
        verify_filing(folder, filing, cache)
    return filing


def editorial_record(trial, stores, people, cache):
    import energy_manuscript as manuscript
    return manuscript.council_materials(trial, people, stores, cache)


def seats(raw, folded, filing, people):
    """Trace each seat from the ratified nominees through subsequent procedural appointments."""
    members = {"author/" + p["agent"]: p for p in people}
    expected = {home: "author/"+name for home, name in filing["delegates"].items()}
    for a in raw["record"][1:]:
        f = a["fields"]
        if a["kind"] == "admit" and f.get("position") == "envoy":
            home, whom = f.get("home"), f.get("whom")
            require(a["author"] == CONFERENCE and home in expected and expected[home] == f.get("succeeds")
                    and whom in members and members[whom]["community"] == home and f.get("charter") == filing["charter"],
                    "A council appointment differs from its own home seat.")
            expected[home] = whom
    held = {x["party"] for x in folded["state"]["positions"] if x["position"] == "envoy"}
    require(held <= set(expected.values()), "The council contains an unrecognised seat.")
    return expected, held


def vacancies(trial, stores, people, cache, filing):
    from energy_deliberation import electorate, responses, snapshot
    from energy_manuscript import read_record
    raw, folded = read_record(Path(stores)/trial/"communities"/CONFERENCE/"hosted.json", cache)
    expected, held = seats(raw, folded, filing, people)
    jobs, instructions = [], []
    presented = {a["author"] for a in raw["record"] if a["kind"] == "present"}
    for h, predecessor in expected.items():
        members = [p for p in people if p["community"] == h]
        home, state = snapshot(stores, trial, h, cache)
        elig = electorate(home, state, members)
        if elig is None or predecessor in held and predecessor in elig:
            continue
        leaves = [(n,a) for n,a in enumerate(home["record"],1) if
                  a["kind"] == "leave" and a["author"] == predecessor and a.get("mandate")]
        departures = [(n,a) for n,a in enumerate(raw["record"],1) if
                      a["kind"] == "leave" and a["author"] == predecessor and a.get("mandate")]
        if predecessor not in elig and leaves:
            anchor = home["seals"][leaves[-1][0]-1]
        elif predecessor not in held and departures:
            anchor = raw["seals"][departures[-1][0]-1]
        else:
            continue
        fixed = {"matter":MATTER, "decision":"coordinate enquiry", "registration":filing["registration"],
                 "charter":filing["charter"], "vacancy":anchor, "succeeds":predecessor, "instrument":filing["constitution"]}
        if predecessor in held:
            instructions.append(("assign", {"whom":predecessor, "position":"envoy", "home":h, "vacancy":anchor,
                                            "charter":filing["charter"]}))
            continue
        issued = {p["id"]:p for p in state["state"]["proposals"]}
        candidates = []
        for n,a in enumerate(home["record"],1):
            f = a["fields"]
            if (a["kind"]=="propose" and a["author"] in elig and a.get("mandate") and all(f.get(k)==v for k,v in fixed.items())
                    and f.get("nominee") in elig-{predecessor} and f.get("id") in issued):
                candidates.append((n,a,issued[f["id"]]))
        if candidates:
            n,a,proposal = candidates[-1]
            ref = {"n":n,"seal":home["seals"][n-1]}
            remaining = elig-responses(home, {"ref":ref,"decision":proposal})
            if remaining:
                for p in members:
                    if "author/"+p["agent"] in remaining:
                        jobs.append(invite(p,"replacement-vote-"+ref["seal"], "Your home has a proposal to fill its vacant "
                                           "council seat. Read home act "+str(n)+". You may vote using id='"+proposal["id"]+
                                           "', value='yes' or 'no', or explicitly abstain by a say with the matter, "
                                           "ballot='"+ref["seal"]+"' and choice='abstain'."))
                continue
            if proposal["passes"] is True:
                nominee = a["fields"]["nominee"]
                person = next(p for p in members if "author/"+p["agent"]==nominee)
                consent = {"matter":MATTER, "charter":filing["charter"], "action":"accept successor seat", "motion":ref["seal"]}
                answer = next((i for i,b in enumerate(home["record"],1) if i>n and b["kind"]=="say" and b["author"]==nominee
                               and b.get("mandate") and all(b["fields"].get(k)==v for k,v in consent.items())), None)
                if not answer:
                    jobs.append(invite(person,"replacement-consent-"+ref["seal"], "Your home nominated you to its vacant "
                                       "envoy seat. If you accept, post a say in your home with fields "+encoded(consent)+
                                       ". You can decline or withdraw."))
                elif nominee not in presented:
                    jobs.append(invite(person,"replacement-presentation-"+ref["seal"], "Your home nominated you and you "
                                       "accepted. Present your own scoped passport to this conference with an empty body.", council=True))
                else:
                    instructions.append(("admit",{"position":"envoy", "whom":nominee, "home":h, "succeeds":predecessor,
                                         "charter":filing["charter"], "motion":ref["seal"], "consent":home["seals"][answer-1]}))
                continue
        sponsors = [p for p in members if "author/"+p["agent"] in elig and "propose" in grant_for(p)["kinds"]]
        if len(candidates)<len(sponsors):
            ident = "envoy-"+anchor[:16]+"-"+str(len(candidates)+1)
            jobs.append(invite(sponsors[len(candidates)], ident, "Your home's editorial council seat became vacant. "
                               "If you wish to propose another active enquirer from your home, use a propose act with "
                               "string fields "+encoded({**fixed,"id":ident})+" and nominee set to one of "+
                               encoded(sorted(elig-{predecessor}))+". Choice and consent are voluntary."))
    return jobs, instructions


def unanimous_prefix(raw, n, ident, filing, people, cache):
    votes = {}
    for i, a in enumerate(raw["record"][n:], n + 1):
        if a["kind"] != "vote" or a["fields"].get("id") != ident or not a.get("mandate"):
            continue
        votes[a["author"]] = {"n":i,"seal":raw["seals"][i-1],"author":a["author"]}
        if len(votes) < 5:
            continue
        key = ("decision prefix", ident, raw["seals"][i-1])
        if key not in cache:
            prefix = api.run(raw["constitution"], [], raw["record"][:i], seals=raw["seals"][:i])
            require(prefix["replays"], "The decisive council prefix did not replay.")
            proposal = next(p for p in prefix["state"]["proposals"] if p["id"] == ident)
            _, held = seats({**raw, "record":raw["record"][:i]}, prefix, filing, people)
            passing = len(held)==5 and set(votes)==held and proposal["passes"] is True and \
                {v["voter"] for v in proposal["votes"]}==held
            cache[key] = {k:prefix["head"][k] for k in ("size","root")} if passing else None
        if cache[key]:
            return cache[key], list(votes.values())
    return None


def council(trial, stores, people, cache, kind, previous=None):
    from energy_manuscript import read_record
    filing = accepted_filing(trial, stores, cache)
    if not filing:
        return [], None
    raw, folded = read_record(Path(stores) / trial / "communities" / CONFERENCE / "hosted.json", cache)
    current, held = seats(raw, folded, filing, people)
    delegates = {"author/" + p["agent"]: p for p in people if "author/"+p["agent"] in current.values()}
    shown = {a["author"] for a in raw["record"] if a["kind"] == "present" and a["author"] in held}
    if held != shown and not any(p["decision"] == kind for p in folded["state"]["proposals"]):
        return [invite(delegates[who], "envoy-present-" + filing["charter"],
                       "Your five assemblies have filed the conference and you accepted its seat. Present your own "
                       "passport here with an empty body, inspect your briefing, and verify that it recognises your "
                       "envoy position. You can withdraw.", council=True) for who in sorted(held - shown)], None
    versions = editorial_record(trial, stores, people, cache)
    if not versions:
        return [], None
    expected = {"decision": kind, "matter": MATTER, "registration": filing["registration"], "charter": filing["charter"],
                "summary": encoded(versions["summary"]), "confirmation": "unassessable", "inference": INFERENCE}
    if previous:
        expected["phase four"] = previous["seal"]
    candidates = []
    proposals = {p["id"]: p for p in folded["state"]["proposals"] if p["decision"] == kind}
    for n, act in enumerate(raw["record"], 1):
        f = act.get("fields", {})
        if act["kind"] != "propose" or not act.get("mandate") or not all(f.get(k) == v for k,v in expected.items()):
            continue
        try:
            disposition = json.loads(f["provisions"])
        except (KeyError, ValueError, TypeError):
            continue
        if (not isinstance(disposition, dict) or set(disposition) != set(PLAN)
                or any(v is not None and v != versions["provisions"][k] for k, v in disposition.items())
                or not isinstance(f.get("limitation"), str) or not f["limitation"].strip()
                or previous and disposition != previous["provisions"]):
            continue
        proposal = proposals.get(f.get("id"))
        if proposal is None or proposal["author"] != act["author"]:
            continue
        decision = unanimous_prefix(raw, n, proposal["id"], filing, people, cache)
        if decision:
            head, votes = decision
            return [], {"registration": filing["registration"], "charter": filing["charter"], "provisions": disposition,
                        "summary": versions["summary"], "confirmation": "unassessable",
                        "confirmed": False, "limitation": act["fields"]["limitation"], "conference":head,
                        "decision":{"id":proposal["id"],"n":n,"seal":raw["seals"][n-1],"votes":votes}}
        candidates.append((n, act, proposal, disposition))
    if len(delegates) != 5 or held != set(delegates) or held != shown:
        return [], None
    if candidates:
        n, act, proposal, disposition = candidates[-1]
        ident = proposal["id"]
        voters = {v["voter"] for v in proposal["votes"]}
        if voters < held:
            return [invite(delegates[who], kind + "-" + raw["seals"][n-1], "Your fellow envoy proposed " + ident +
                           ". Read its actual conference act " + str(n) + " and the exact provision and summary on it. "
                           "Decide freely whether to vote yes or no on this edition. A vote uses kind vote, fields "
                           "id='" + ident + "', value='yes' or 'no'. Record dissent or exercise exit if appropriate.",
                           council=True) for who in sorted(held - voters)], None
    sponsors = [p for p in delegates.values() if "propose" in grant_for(p)["kinds"]]
    if len(candidates) >= len(sponsors):
        return [], None
    sponsor = sponsors[len(candidates)]
    anchor = previous["seal"] if previous else filing["charter"]
    ident = ("close-" if previous else "publish-") + anchor[:16] + "-" + str(len(candidates)+1)
    offered = previous["provisions"] if previous else versions["provisions"]
    prompt = ("As an elected envoy, consider an editorial motion concerning these reviewed versions. You can decline "
              "or omit a version by setting its value to null. Under final closure the dispositions must match the "
              "prior sealed publication decision. Record an honest limitation in your own words: independent "
              "confirmation evidence for these proposals was unavailable, the search and peer readings have a common "
              "provider and controller. No tested or legally adopted effect follows. Review the community's executive "
              "summary: " + versions["reading"] + ". The versions, their peer readings, and five home judgements are "
              + encoded({k: versions[k] for k in ("materials", "standing", "summary peer reading")}) +
              ". To sponsor a motion use kind propose with string fields " +
              encoded({**expected, "id": ident, "provisions": encoded(offered)}) + " and your own 'limitation' text.")
    return [invite(sponsor, ident, prompt, council=True)], None


def publication_decision(trial, stores):
    people = [p for p in roster() if f"{p['arm']}-{p['replication']}" == trial]
    return council(trial, stores, people, {}, DECISION)[1]


def final_receipt(trial, stores, previous, result, *, seal):
    import energy_progression as progress
    part, _ = progress.roots(stores)
    path = part / trial / "phase-five-closure.json"
    if seal:
        event = archive.sealed(previous["seal"], when=datetime.now(timezone.utc).isoformat(), who="community record verifier",
                               what="phase 5 closed", about=trial, note=encoded(result))
        progress.save(path, event)
    if not path.exists():
        return None
    event = json.loads(path.read_bytes())
    require(event["what"] == "phase 5 closed" and event["about"] == trial and json.loads(event["note"]) == result
            and event["seal"] == archive.seal(previous["seal"], event), "The final archive differs from the council resolution.")
    return {**result, "seal": event["seal"]}


def phase_five_closure(trial, stores):
    import energy_progression as progress
    previous = progress.phase_five_release(trial, stores)
    if not previous:
        return None
    people = [p for p in roster() if f"{p['arm']}-{p['replication']}" == trial]
    _, decision = council(trial, stores, people, {}, CLOSE, previous)
    return final_receipt(trial, stores, previous, decision, seal=False) if decision else None


def pending(people, *, stores, cache=None, advance=False):
    import energy_progression as progress
    cache = {} if cache is None else cache
    jobs = []
    for trial in sorted({f"{p['arm']}-{p['replication']}" for p in people}):
        members = [p for p in people if f"{p['arm']}-{p['replication']}" == trial]
        if not progress.phase_four_release(trial, stores):
            continue
        filing = accepted_filing(trial, stores, cache)
        if not filing:
            work, _ = filing_case(trial, stores, members, cache)
            jobs.extend(work)
            continue
        vacancy_jobs, actions = vacancies(trial, stores, members, cache, filing)
        jobs.extend(vacancy_jobs)
        if vacancy_jobs or actions:
            continue
        work, first = council(trial, stores, members, cache, DECISION)
        jobs.extend(work)
        if not first:
            continue
        if advance:
            progress.seal_publication(trial, stores)
        previous = progress.phase_five_release(trial, stores)
        if previous:
            work, final = council(trial, stores, members, cache, CLOSE, previous)
            jobs.extend(work)
            if final:
                final_receipt(trial, stores, previous, final, seal=advance)
    return jobs
