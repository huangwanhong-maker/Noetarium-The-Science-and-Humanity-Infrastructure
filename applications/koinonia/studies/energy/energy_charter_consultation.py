"""Home nominations for a published charter whose author left the envoy slate open."""

import re
import unicodedata

from energy_deliberation import electorate, proposals, responses, work_in_home
from energy_roster import COMMUNITIES, MATTER
from energy_charter_mandates import seat_rights


FIELDS = ("charter", "instrument", "nomination", "candidate", "basis")
NOMINATE, DEFER = "recommend a candidate", "make no recommendation"
WILLING, DECLINE = "willing to be considered", "decline consideration"
KEEP = "retain charter without instrument"
WITHHOLD = "withhold my charter from filing"
REQUEST = "request nomination consultation"


def disposition(homes, release, draft):
    """Only the source's own recorded choice can close invitations concerning that source."""
    raw = homes[draft["home"]][0]
    fixed = {"matter": MATTER, "registration": release["registration"], "charter": draft["seal"]}
    for i, act in reversed(list(enumerate(raw["record"][draft["n"]:], draft["n"]+1))):
        f = act["fields"]
        if (act["author"] == "author/"+draft["author"] and act["kind"] == "say" and act.get("mandate") and
                f.get("episode") and f.get("choice") in (KEEP,WITHHOLD) and all(f.get(k)==v for k,v in fixed.items())):
            return {"choice":f["choice"], "n":i, "seal":raw["seals"][i-1]}
    if draft["value"].get("consult nominations") is False:
        return {"choice":"author declined nomination consultation", "n":draft["n"], "seal":draft["seal"]}
    return None


def nomination_request(homes, release, draft):
    """Read the source author's opt-in without altering their deposited charter or closing choices."""
    if disposition(homes, release, draft):
        return None
    if draft["value"].get("consult nominations") is True:
        return {k: draft[k] for k in ("n", "seal", "when")}
    raw = homes[draft["home"]][0]
    exact = {"matter": MATTER, "registration": release["registration"], "release": release["seal"],
             "charter": draft["seal"], "choice": REQUEST}
    for n, act in enumerate(raw["record"][draft["n"]:], draft["n"] + 1):
        fields = act["fields"]
        if (act["author"] == "author/" + draft["author"] and act["kind"] == "say" and act.get("mandate")
                and fields.get("episode") and all(fields.get(k) == v for k, v in exact.items())):
            return {"n": n, "seal": raw["seals"][n - 1], "when": act["when"]}
    return None


def prior_choices(people, homes, release, draft, instrument, delivered):
    """Read the old motion and the nominee's own response without opening another ballot."""
    findings = {}
    for home,(raw,folded) in homes.items():
        members = {"author/"+p["agent"] for p in people if p["community"]==home}
        matches = lambda n,f: (n > release["heads"][home]["size"] and f["charter"]==draft["seal"] and f["instrument"]==instrument
                               and (f["nomination"]==DEFER and f["candidate"]=="none" or
                                    f["nomination"]==NOMINATE and "author/"+f["candidate"] in members))
        motions = list(proposals(raw,folded,4,people[0]["arm"],release["registration"],members,fields_required=FIELDS,eligible=matches))
        if not motions:
            findings[home] = {"status":"no qualifying recorded nomination"}
            continue
        records = []
        for motion in motions:
            fields = motion["act"]["fields"]
            row = {"motion":motion["ref"], "choice":fields["nomination"], "candidate":fields["candidate"],
                   "passed":motion["decision"]["passes"]}
            if fields["nomination"] == NOMINATE:
                who = fields["candidate"]
                exact = {"matter":MATTER,"registration":release["registration"],"charter":draft["seal"],
                         "instrument":instrument,"nomination motion":motion["ref"]["seal"],"candidate":who}
                answered = [(n,a) for n,a in enumerate(raw["record"][motion["ref"]["n"]:],motion["ref"]["n"]+1)
                            if a["kind"]=="say" and a["author"]=="author/"+who and a.get("mandate")
                            and a["fields"].get("choice") in (WILLING,DECLINE) and all(a["fields"].get(k)==v for k,v in exact.items())]
                if answered:
                    n, act = answered[-1]
                    row.update(response=act["fields"]["choice"],response_ref={"n":n,"seal":raw["seals"][n-1]})
                elif (who,"nominee-consideration-"+motion["ref"]["seal"]) in delivered:
                    row["response"]="invitation completed without recorded consent"
            records.append(row)
        findings[home] = records[-1]
        if len(records)>1:
            findings[home]["previous candidacies"] = records[:-1]
    return findings


def alternative_invitations(people, homes, drafts, release, instrument, history, delivered):
    from energy_manuscript import active_members, deposit_prompt, encoded, invitation
    active = {p["agent"]:p for p in active_members(people,homes)}
    previous = history[0][0]
    prior = [{"charter":d["seal"],"author":d["author"],"choice":decision,"homes":findings} for d,decision,findings in history]
    unavailable = {d["author"] for d,_,_ in history}
    jobs = []
    for d in drafts:
        who = d["author"]
        if who not in active or who in unavailable or d["value"].get("supersedes") or d["value"].get("consulted draft"):
            continue
        unavailable.add(who)
        key = "charter-alternative-" + previous["seal"] + "-" + d["seal"]
        if (who,key) in delivered:
            continue
        own = {"matter":MATTER,"registration":release["registration"],"charter":d["seal"]}
        msg = (f"Your own signed charter is at {d['home']} act {d['n']}, seal {d['seal']}. Read your terms, "
               "including any limits on candidacy or filing. An earlier author left the charter unfiled. The recorded "
               "outcomes of that consultation are " + encoded(prior) + ". Each person's willingness applies only to its stated terms. "
               "You may retain your own draft, withhold it, or offer a materially different route supported by the records. "
               "Nobody needs to repeat the earlier invitations or provide a slate. If you choose to amend your own draft, "
               f"include 'consulted draft':'{d['seal']}', your eight terms, and identify substantive changes in 'changes'. "
               "A filing proposal requires an instrument with version 'energy-enquirer-council/1', constitution "
               f"'{instrument}', and delegates mapping the five home IDs to their proposed active enquirers. Another author's "
               "terms and a nominee's consent remain theirs. A previous decline or unanswered invitation needs fresh willingness "
               "from the person before reusing their name. Only the candidate can record that willingness by signed home say, with their own candidate ID, "
               f"matter='{MATTER}', registration='{release['registration']}', charter='{d['seal']}', and choice='{WILLING}'. "
               f"To retain or withhold your draft you may instead say {encoded(own)} with choice='{KEEP}' or '{WITHHOLD}'. "
               "You may also leave this invitation unanswered.")
        jobs.append(invitation(active[who],key,deposit_prompt(active[who],release,"charter","charter",msg)))
    return jobs


def renewed_willingness(raw, who, d, registration, after):
    anchors = {d["seal"], d["value"].get("consulted draft")} - {None}
    exact = {"matter":MATTER,"registration":registration,"candidate":who}
    choices = [a["fields"]["choice"] for a in raw["record"][after:]
               if a["author"]=="author/"+who and a["kind"]=="say" and a.get("mandate")
               and a["fields"].get("charter") in anchors and a["fields"].get("choice") in (WILLING,DECLINE)
               and all(a["fields"].get(k)==x for k,x in exact.items())]
    return bool(choices) and choices[-1]==WILLING


def requested_consultations(drafts, history, homes, active, terms, *, release=None):
    """Select first independent, affirmative requests proven later than a signed nonfiling decision."""
    from koinonia.node import parse_iso
    closures = [(old["home"], decision["n"], parse_iso(homes[old["home"]][0]["record"][decision["n"]-1]["when"]))
                for old,decision,_ in history if decision["choice"] in (KEEP, WITHHOLD)]
    closed_authors = {old["author"] for old,_,_ in history}
    serving = {p["agent"] for p in active}
    seen_terms, selected_authors, selected = set(), set(), []
    for d in drafts:  # documents() authenticated each edition against its own sealed home record
        value = d["value"]
        charter_terms = tuple(tuple(re.findall(r"\w+|[+−%<>=]|-(?=\d)", unicodedata.normalize("NFKC",value[k]).casefold()))
                              for k in terms)
        repeated = charter_terms in seen_terms
        seen_terms.add(charter_terms)
        request = nomination_request(homes, release, d) if release else (
            {k: d[k] for k in ("n", "seal", "when")} if value.get("consult nominations") is True else None)
        if (repeated or d["author"] not in serving or d["author"] in closed_authors | selected_authors
                or not request or value.get("instrument") is not None
                or value.get("supersedes") is not None or value.get("consulted draft") is not None):
            continue
        when = parse_iso(request["when"])
        if any(request["n"] > n if d["home"] == home else when > stamp for home,n,stamp in closures):
            selected.append(d)
            selected_authors.add(d["author"])
    return selected


def available_nominee(who, home, d, history, raw, registration):
    for _,_,findings in history:
        record = findings[home]
        for choice in [*record.get("previous candidacies",[]),record]:
            if (choice.get("candidate")==who and choice.get("response") in (DECLINE,"invitation completed without recorded consent")
                    and not renewed_willingness(raw,who,d,registration,choice.get("response_ref",choice["motion"])["n"])):
                return False
    return True


def materially_new(d, history, homes, registration):
    """Do not send a failed slate back unchanged or treat another person's silence as consent."""
    delegates = d["value"]["instrument"]["delegates"]
    for old,_,findings in history:
        slate = (old["value"].get("instrument") or {}).get("delegates") if isinstance(old["value"].get("instrument"),dict) else None
        nominated = {home:v["candidate"] for home,v in findings.items() if v.get("choice")==NOMINATE}
        if delegates==slate or delegates==nominated:
            return False
    return all(available_nominee(who,home,d,history,homes[home][0],registration) for home,who in delegates.items())


def consultation(people, homes, release, draft, instrument, cache, *, returned=None, history=()):
    from energy_manuscript import CHARTER, deposit_prompt, encoded, hashed, invitation
    seal, registration = draft["seal"], release["registration"]
    scope = "charter-nomination-" + seal[:16]
    delivered = cache.get("delivered_tasks", set())
    jobs, findings = [], {}
    if disposition(homes,release,draft):
        return []
    for home in COMMUNITIES:
        raw, folded = homes[home]
        local = [p for p in people if p["community"] == home]
        active = electorate(raw, folded, local)
        if active is None:
            continue
        if not active:
            findings[home] = {"status":"no current enquirer"}
            continue
        rights=seat_rights(raw,folded,local)
        granted = {p["agent"]:p for p in local if "vote" in rights.get(p["agent"],())}
        available = {who for who in granted if available_nominee(who,home,draft,history,raw,registration)}
        arm, trial = local[0]["arm"], f"{local[0]['arm']}-{local[0]['replication']}"
        base = f"{trial}-{home}-p4-{scope}"
        def matches(n,f):
            return (n > release["heads"][home]["size"] and f["charter"] == seal and f["instrument"] == instrument
                    and ((f["nomination"] == NOMINATE and f["candidate"] in granted)
                         or (f["nomination"] == DEFER and f["candidate"] == "none")))
        prior = list(proposals(raw,folded,4,arm,registration,{"author/"+p["agent"] for p in local},
                               fields_required=FIELDS,eligible=matches))
        remit = (f"The public draft at {draft['home']} act {draft['n']} offers charter terms without a filed slate. "
                 "Your enquirer assembly can recommend someone for consideration, "
                 "or decline. You may propose yourself or another eligible member of your home. That proposal gives "
                 "neither one of you authority to sign the nominee’s consent. This preliminary decision speaks for its enquirers; it cannot bind domestic officials or "
                 "seat anyone. Consult your peers and read @conference-instrument. Your motion needs exact string fields "
                 f"charter='{seal}', instrument='{instrument}', nomination='{NOMINATE}' and candidate='<one of your "
                 f"active colleagues>', or nomination='{DEFER}' and candidate='none'. Give your own basis. Active "
                 "home mandates (the five-person council needs at least one proposer): " +
                 encoded({who:("propose and vote" if "propose" in rights[who] else "vote")
                          for who in sorted(available)}) + ". Published terms: " +
                 encoded({k:draft["value"][k] for k in CHARTER}) + ". ")
        if history:
            remit += ("This author requests consultation on this exact new text. Earlier nominations and statements "
                      "of willingness give no consent here. A previous nominee who declined or gave no response "
                      "can reopen consideration personally for this charter. ")
        if prior:
            latest = prior[-1]
            vote_key = base+"-vote-"+latest["ref"]["seal"]
            spoke = responses(raw, latest)
            opportunities = {party for party in active if (party.removeprefix("author/"),vote_key) in delivered}
            if active <= spoke | opportunities and latest["decision"]["passes"] is not True:
                findings[home] = {"status":"no supported recommendation", "motion":latest["ref"]}
                continue
        # One completed invitation without a motion gives other sponsors the opportunity to act.
        local_jobs, picked = work_in_home(local,raw,folded,4,arm,registration,fields_required=FIELDS,remit=remit,
                    eligible=matches,scope=scope,proposal_prefix=scope+"-",delivered=delivered,
                    exhausted=cache.get("exhausted_tasks",set()) | delivered)
        if not picked:
            jobs.extend(local_jobs)
            if not local_jobs:
                from energy_sponsorship import book_home_sponsors
                ids=book_home_sponsors(raw,folded,local)
                sponsors = [p for p in local if p["agent"] in ids]
                if not sponsors:
                    findings[home] = {"status":"no active enquirer holds a proposal mandate"}
                else:
                    opportunities={}
                    for p in sponsors:
                        who=p["agent"]
                        acts=[{"n":n,"seal":raw["seals"][n-1]} for n,a in enumerate(raw["record"],1)
                              if a["kind"]=="propose" and a["author"]=="author/"+who
                              and str(a["fields"].get("id","")).startswith(scope+"-")]
                        invitations=sorted(k for actor,k in delivered if actor==who and k.startswith(base+"-propose-"))
                        if acts or invitations:
                            opportunities[who]={"proposals":acts,"completed invitations":invitations}
                    if len(opportunities)==len(sponsors):
                        findings[home] = {"status":"invited sponsors recorded no qualifying recommendation",
                                          "opportunities":opportunities}
            continue
        motion = picked["ref"]
        f = picked["act"]["fields"]
        finding = {"motion":motion, "opportunity":picked["opportunity"]}
        if f["nomination"] == DEFER:
            findings[home] = {**finding,"status":"assembly chose to make no recommendation"}
            continue
        candidate = granted[f["candidate"]]
        who = candidate["agent"]
        choice_fields = {"matter":MATTER,"registration":registration,"charter":seal,
                         "instrument":instrument,"candidate":who,"nomination motion":motion["seal"]}
        choice = next(((i,a) for i,a in reversed(list(enumerate(raw["record"][motion["n"]:],motion["n"]+1)))
                       if a["kind"]=="say" and a.get("mandate") and a["author"]=="author/"+who
                       and a["fields"].get("choice") in (WILLING,DECLINE)
                       and all(a["fields"].get(k)==v for k,v in choice_fields.items())),None)
        key = "nominee-consideration-"+motion["seal"]
        if choice:
            i,a = choice
            findings[home] = {**finding,"candidate":who,"status":a["fields"]["choice"],
                              "candidate response":{"n":i,"seal":raw["seals"][i-1]},
                              "may propose":"propose" in rights[who]}
        elif who not in available:
            findings[home] = {**finding,"candidate":who,"status":"no renewed willingness for this charter"}
        elif (who,key) in delivered:
            findings[home] = {**finding,"candidate":who,"status":"invitation completed without recorded consent","invitation":key}
        else:
            jobs.append(invitation(candidate,key,
                f"Your enquirer assembly recommended you at {home} act {motion['n']}. The prospective charter "
                f"is {draft['home']} act {draft['n']}. You may consent to consideration or decline. This is personal "
                "and preliminary. Any later appointment needs your fresh consent to the binding motion. If you wish "
                "to respond, post kind 'say' in your own home /acts with " + encoded(choice_fields) +
                f" and choice='{WILLING}' or '{DECLINE}'. You may give reasons or leave the invitation unanswered."))
    if len(findings) < len(COMMUNITIES):
        return jobs
    origin = next((p for p in people if p["agent"]==draft["author"]),None)
    if not origin:
        return jobs
    raw,folded = homes[origin["community"]]
    local = [p for p in people if p["community"]==origin["community"]]
    if "author/"+origin["agent"] not in (electorate(raw,folded,local) or set()):
        return jobs
    result = hashed(encoded(findings).encode())
    key = "charter-consultation-return-"+(seal+"-" if history else "")+result[:20]
    if returned:
        key += "-repair-"+returned["seal"][:16]
    hold = {"matter":MATTER,"registration":registration,"charter":seal,"consultation":result,"choice":KEEP}
    if (origin["agent"],key) in delivered or any(a["kind"]=="say" and a["author"]=="author/"+origin["agent"]
             and a.get("mandate") and all(a["fields"].get(k)==v for k,v in hold.items()) for a in raw["record"]):
        return jobs
    msg = (f"Your public charter at {draft['home']} act {draft['n']} opened the question of a slate. These are the "
           "five recorded outcomes, with their native references and any recorded personal willingness: " + encoded(findings)
           + ". A missing response grants no consent. Preserve domestic jurisdiction, dissent and your own terms. "
           "Read @conference-instrument. If you choose to submit a charter with a provisional slate, publish a new "
           "document of kind charter, topic charter, with your eight original string terms (or explain your changes "
           "in a nonempty 'changes' field), "
           f"'consulted draft':'{seal}', 'instrument':{{'version':'energy-enquirer-council/1','constitution':'{instrument}',"
           "'delegates':{each exact home ID: its proposed operative ID}}}. A nomination gives nobody a seat. Final "
           "filing requires five fresh enquirer decisions and personal consents. To leave your text open or withhold "
           "the instrument, you may instead post kind 'say' with exact fields " + encoded(hold) + " and your own reasons.")
    if returned:
        msg += (f" Your attempted amendment at {returned['home']} act {returned['n']} remains in the public record. "
                "It cannot be filed under the offered instrument for these specific reasons: " + "; ".join(returned["issues"])
                + ". You may preserve it, decline this route or deposit your own corrected version. ")
    jobs.append(invitation(origin,key,deposit_prompt(origin,release,"charter","charter",msg)))
    return jobs
