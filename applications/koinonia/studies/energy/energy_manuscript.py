"""Read the climate book from authenticated community acts. Never write a participant's act.

Each trial's tasks carry only that trial's public releases. An invitation, a successful
model turn and a receipt on disk have no weight in this reader. Political adoption
and permission to print an author's version are different facts.
"""

import hashlib
import json
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[4]
sys.path.insert(0, str(ROOT / "api/python"))
from science import communities as api
from energy_charter_origin_eligibility import ROUND as ORIGIN_ROUND
from energy_deliberation import electorate, responses
from energy_roster import ARMS, COMMUNITIES, CONFERENCE, MATTER, TITLE, grant_for, roster
from koinonia.energy_ground import PLAN

STORES = ROOT / "data/cache/koinonia-energy-nodes"
SERIES = "energy-book-editorial-v1"
HOLDING = "coordination reports"
DISCLOSURE = "The contributors and peer readers are distinct OpenAI subscription operatives under the same author's control."
TOPICS = {"thermal-service": COMMUNITIES[0], "grid-resilience": COMMUNITIES[2], "just-transition": COMMUNITIES[1],
          "island-energy": COMMUNITIES[3], "resident-access": COMMUNITIES[4], "climate-cooperation": COMMUNITIES[0]}
TRIALS = [f"{arm}-{replica}" for arm in ARMS for replica in (1, 2)]
CHARTER = ("membership", "representation", "decision", "publication", "review", "claims", "dissent", "exit")
FILING = "incorporate the voluntary enquirer organisation and list its verified profile"
PROVISION = ("title", "statement", "commentary", "evidence", "fit", "standing", "dissent", "claims and exit", "lineage")
SHA = re.compile(r"^[0-9a-f]{64}$")


def hashed(value):
    return hashlib.sha256(value).hexdigest()


def text(value):
    return isinstance(value, str) and bool(value.strip())


def encoded(value):
    return json.dumps(value, ensure_ascii=False, sort_keys=True, separators=(",", ":"))


def phase_four(trial, stores):
    from energy_progression import phase_four_release
    return phase_four_release(trial, stores)


def read_record(path, cache):
    # Cache by digest of actual bytes; an mtime is insufficient for a release check.
    raw = path.read_bytes()
    stamp = hashed(raw)
    cached = cache.get(path)
    if cached and cached[0] == stamp:
        return cached[1]
    hosted = json.loads(raw)
    if hosted["name"] != path.parent.name or hosted["constitution"]["name"] != hosted["name"]:
        raise ValueError("Community identity mismatch")
    acts, seals = hosted["record"], hosted["seals"]
    if not acts or len(acts) != len(seals):
        raise ValueError("Incomplete community seals")
    session = api.Session(hosted["constitution"], [], acts, seals=seals, journal=hosted["journal"])
    try:
        if session.opened.get("replays") is not True or session.head["size"] != len(acts) or session.opened["refused"]:
            raise ValueError("Community chronicle failed replay")
        if not api.join(session).get("holds"):
            raise ValueError("The community journal does not match the acts")
        replay = {"head": dict(session.head), "state": session.state()}
    finally:
        session.close()
    result = hosted, replay
    cache[path] = stamp, result
    return result


def documents(hosted, replay, people, release):
    name = hosted["name"]
    cutoff = release["heads"][name]["size"]
    norm = hosted["constitution"]["access"]["norms"]
    if not any(rule.get("who") == "anyone" and rule.get("may") == "consult" and rule.get("object") == HOLDING
               and rule.get("transmit") == "any" for rule in norm):
        raise ValueError("The local holding is unavailable for public peer reading")
    allowed = {p["agent"]: p for p in people if p["community"] == name and p["provider"] == "openai"}
    identities = {p["id"] for p in replay["state"]["declared"] if p["kind"] == "operative"
                  and p.get("provider") == "openai" and p.get("controller") == "author"}
    admitted, errors = [], []
    for n, (act, seal) in enumerate(zip(hosted["record"], hosted["seals"]), 1):
        fields = act.get("fields", {})
        if (n <= cutoff or act["kind"] != "deposit" or fields.get("within") != HOLDING or fields.get("kind") != "document"
                or fields.get("series") != SERIES or fields.get("release") != release["seal"]
                or fields.get("matter") != MATTER or act["author"] not in identities):
            continue
        author = act["author"].removeprefix("author/")
        if author not in allowed or not act.get("mandate") or not fields.get("episode"):
            continue
        body = act.get("body", "")
        try:
            if not text(body) or hashed(body.encode("utf-8")) != fields["digest"]:
                raise ValueError("body digest differs")
            payload = json.loads(body)
            if not isinstance(payload, dict) or payload.get("publish") is not True:
                raise ValueError("explicit publication permission missing")
            admitted.append({"author": author, "role": allowed[author]["role"], "home": name, "n": n, "seal": seal,
                             "when": act["when"],
                             "digest": fields["digest"], "kind": fields.get("document"), "topic": fields.get("topic"),
                             **({"origin round":ORIGIN_ROUND} if fields.get("round")==ORIGIN_ROUND else {}),
                             "value": payload})
        except (ValueError, KeyError, TypeError) as exc:
            errors.append({"home": name, "n": n, "issue": str(exc)})
    return admitted, errors


def grammatical(statement, cache):
    if not text(statement) or " after " not in statement or " or else " not in statement or len(statement) > 1500:
        return False
    key = ("statement", statement)
    if key not in cache:
        if "grammar constitution" not in cache:
            cache["grammar constitution"] = api.preset("commons")
        checked = api.statements(cache["grammar constitution"], texts=[statement])
        cache[key] = len(checked["statements"]) == 1 and not checked["refused"]
    return cache[key]


def shape(doc, cache):
    v = doc["value"]
    surface = (*PROVISION[:5], *PROVISION[6:])
    return (all(text(v.get(k)) for k in surface)
            and isinstance(v.get("standing"), dict) and set(v["standing"]) == set(COMMUNITIES)
            and all(text(x) for x in v["standing"].values()) and grammatical(v["statement"], cache))


def provision_documents(docs, topic):
    """Merge public readings without comparing ordinal numbers from different home journals."""
    candidates = [d for d in docs if d["topic"] == topic]
    home = TOPICS[topic]
    local = sorted((d for d in candidates if d["home"] == home), key=lambda d: d["n"])
    anchors = {d["seal"]: i for i,d in enumerate(local) if d["kind"] in ("draft", "variation")}
    foreign = [d for d in candidates if d["home"] != home and d["kind"] == "review"
               and d["value"].get("target") in anchors]
    insertions = {}
    for reading in sorted(foreign, key=lambda d: (d.get("when",""), d["home"], d["n"])):
        start = anchors[reading["value"]["target"]] + 1
        # A cited review follows its exact draft and precedes a local revision which quotes it,
        # even when the node timestamps multiple writes in the same second.
        slot = next((i for i in range(start,len(local)) if local[i]["value"].get("review") == reading["seal"]
                     or local[i].get("when","") > reading.get("when","")), len(local))
        insertions.setdefault(slot, []).append(reading)
    ordered = []
    for i, doc in enumerate(local):
        ordered.extend(insertions.get(i, ()))
        ordered.append(doc)
    return ordered + insertions.get(len(local), [])


def section_reading(docs, topic, cache, leaves=None, *, cycle=None):
    docs = provision_documents(docs, topic)
    draft, review = None, None
    history, issues = [], []
    for d in docs:
        v = d["value"]
        reason = ""
        if d["kind"] == "draft":
            if not shape(d, cache):
                reason = "The provision, commentary, five standing entries or grammar is incomplete"
            elif draft and (not review or review["value"]["verdict"] != "revise"
                            or d["author"] != draft["author"] and not (draft["n"] < (leaves or {}).get(draft["author"], 0) < d["n"]
                                                                      and v.get("supersedes author") == draft["author"])
                            or v.get("parent") != draft["seal"] or v.get("review") != review["seal"]
                            or not text(v.get("changes"))
                            or all(v[k] == draft["value"][k] for k in PROVISION if k != "lineage")):
                reason = "A revision needs the original author, changed contents and the exact returned version and review"
            elif not draft and (v.get("parent") or v.get("review")):
                reason = "The original version names an unknown parent"
            else:
                draft, review = d, None
        elif d["kind"] == "variation" and cycle:
            original = cycle["originals"][topic]
            other = v.get("informed by")
            allowed = (original["author"] == d["author"] or
                       original["n"] < (leaves or {}).get(original["author"], 0) < d["n"]
                       and v.get("supersedes author") == original["author"])
            if (not draft or draft["seal"] != original["seal"] or not allowed or not shape(d, cache) or
                    v.get("parent") != original["seal"] or not text(v.get("reason")) or
                    v.get("readings") != cycle["readings"] or v.get("decision") not in ("retain", "vary") or
                    not isinstance(other, list) or not other or any(not isinstance(s, str) or s not in cycle["sources"].values() for s in other) or
                    ((v["decision"] == "retain") != all(v[k] == original["value"][k] for k in PROVISION))):
                reason = "The second generation must name its recorded sources, standing readings and actual changes"
            else:
                draft, review = d, None
        elif d["kind"] == "review":
            if (not draft or review or d["author"] == draft["author"] or
                    (cycle and draft["seal"] == cycle["originals"][topic]["seal"])
                    or v.get("target") != draft["seal"] or v.get("verdict") not in ("publish", "revise", "decline")
                    or not all(text(v.get(k)) for k in ("evidence check", "standing check", "reasons"))):
                reason = "The review needs a distinct reader, its exact current draft and a reasoned verdict"
            else:
                review = d
        else:
            continue
        if reason:
            issues.append({"home": d["home"], "n": d["n"], "issue": reason})
        else:
            history.append(d)
    status = review["value"]["verdict"] if review else "needs review" if draft else "open"
    return {"topic": topic, "home": TOPICS[topic], "status": status, "draft": draft, "review": review,
            "history": history, "issues": issues}


def invitation(person, key, body):
    return person, {"key": key, "prompt": body}


def deposit_prompt(person, release, kind, topic, brief):
    fields = {"matter": MATTER, "series": SERIES, "release": release["seal"], "within": HOLDING, "kind": "document",
              "document": kind, "topic": topic, "digest": "sha256:body"}
    return (f"Phase four is open in your own trial. {brief}\nYou may participate, dissent or decline. "
            "Use only the supplied public material of your own trial and the accessible common evidence. "
            "Indicate dissent explicitly. If you choose to deposit for publication, use community_act on "
            f"/c/{person['community']}/acts with kind 'deposit', fields {encoded(fields)} plus a unique short 'holding' "
            "name of your choosing, and a body string "
            "containing your JSON document. Include the literal JSON property \"publish\":true to grant "
            "public peer reading, unedited quotation and publication under CC BY 3.0 IGO. "
            "A report or recommendation expresses its signer's judgement. Do not describe it as enactment. "
            f"To request a trial-wide discussion of withdrawal, you may send 'say' in your home with matter='{MATTER}', "
            f"registration='{release.get('registration', '')}', choice='request collective withholding' and your reason.")


def active_members(people, homes):
    eligible = set()
    for home, (raw, folded) in homes.items():
        members = [p for p in people if p["community"] == home]
        eligible.update(electorate(raw, folded, members) or ())
    return [p for p in people if "author/" + p["agent"] in eligible]


def leader(people):
    return next((p for p in people if p["convener"]), next(iter(people), None))


def rotate_unclaimed(tasks, active, docs, cache):
    """A completed turn alone cannot fill a remit. Offer unclaimed remits to another eligible person."""
    exhausted = cache.get("exhausted_tasks", set())
    if not exhausted:
        return tasks
    next_tasks = []
    for person, task in tasks:
        key = task["key"]
        if (person["agent"], key) not in exhausted:
            next_tasks.append((person, task))
            continue
        if "-vote-" in key or "-revision-" in key or "-selection-" in key or key.startswith(
                ("nominee-consideration-", "charter-consultation-return-", "charter-alternative-", "charter-draft-")):
            continue  # A person's ballot or amendment is their own.
        peers = [p for p in active if p["community"] == person["community"] and (p["agent"], key) not in exhausted]
        if key.startswith("charter-motion-"):
            peers = [p for p in peers if "propose" in grant_for(p)["kinds"]]
        if "-review-" in key:
            target = key.rsplit("-", 1)[-1]
            authors = {d["author"] for d in docs if d["seal"].startswith(target)}
            peers = [p for p in peers if p["agent"] not in authors]
        if "-review-" in key or key.startswith(("summary-", "charter-draft")):
            local_names = {p["agent"] for p in peers}
            others = [p for p in active if p["agent"] not in local_names and p["community"] != person["community"]
                      and (p["agent"], key) not in exhausted]
            if "-review-" in key:
                others = [p for p in others if p["agent"] not in authors]
            peers += others
        fallback = next((p for p in peers if p["role"] == person["role"]), next(iter(peers), None))
        if fallback:
            prompt = task["prompt"].replace("/c/" + person["community"] + "/acts", "/c/" + fallback["community"] + "/acts")
            next_tasks.append(invitation(fallback, key, prompt))
    return next_tasks


def charter_tasks(people, homes, documents_, release, *, revision=None, cache=None):
    from energy_conference import instrument_digest
    current = active_members(people, homes)
    convener = leader(current)
    instrument = instrument_digest()
    trial = f"{people[0]['arm']}-{people[0]['replication']}"
    delivered = (cache or {}).get("delivered_tasks", set())
    roster_by_id = {p["agent"]: p for p in people}
    from energy_charter_mandates import seat_rights
    rights = {}
    for home,(raw,folded) in homes.items():
        rights.update(seat_rights(raw,folded,[p for p in people if p["community"]==home]))

    def instrument_issues(d):
        choice = d["value"].get("instrument")
        if not isinstance(choice, dict):
            return ["the proposed charter contains no instrument object"]
        issues = []
        if choice.get("version") != "energy-enquirer-council/1":
            issues.append("instrument.version differs from energy-enquirer-council/1")
        if choice.get("constitution") != instrument:
            issues.append("instrument.constitution differs from the published digest")
        delegates = choice.get("delegates")
        if not isinstance(delegates, dict) or set(delegates) != set(COMMUNITIES):
            return issues + ["instrument.delegates must map the five exact home IDs to operative IDs"]
        if not all(isinstance(who,str) and roster_by_id.get(who,{}).get("community")==home for home,who in delegates.items()):
            return issues + ["one or more proposed operative IDs are outside the stated trial home"]
        if all(who in rights for who in delegates.values()) and not any("propose" in rights[who] for who in delegates.values()):
            issues.append("none of the five proposed envoys holds a proposal mandate")
        return issues

    def invite_draft(previous=None, reasons=()):
        recipient = next((p for p in current if p["agent"]==previous["author"]), None) if previous else convener
        if not recipient:
            return [], {}
        candidates = {home: {p["agent"]: ("propose and vote" if "propose" in rights.get(p["agent"],()) else "vote")
                             for p in current if p["community"] == home and "vote" in rights.get(p["agent"],())}
                      for home in COMMUNITIES}
        msg = ("Your role is to invite a conference. Consult the trial's participants and deposit your proposed charter, "
               f"with JSON string fields {', '.join(CHARTER)}. Discuss candidacy, office eligibility, authorship, "
               "separate provision confirmation, distinct-operative same-provider peer reading and its limits, "
               "council ratification and constitutional recusal. A charter recommendation cannot change a home constitution. "
               "Read the full proposed constitution with community_read @conference-instrument before choosing. "
               "One instrument is available: an editorial council of five locally recommended active enquirers, one per "
               "home, unanimous by individual operative. Its resolutions select community proposals for this book. "
               "The home constitutions retain governing authority. Distinct individuals share a model provider and principal. "
               "If the instrument fits the charter you wish to offer, add an 'instrument' object with 'version' "
               f"'energy-enquirer-council/1', 'constitution' '{instrument}', and 'delegates' mapping each home to one "
               "of its active operative IDs. At least one envoy needs propose. Eligible names and mandate permissions: "
               f"{encoded(candidates)}. A provisional slate grants no office or consent. To consult homes first, you "
               "can publish the eight terms without a slate. Each enquirer group can then recommend a candidate or "
               "defer. You may also set 'consult nominations':false to leave the instrument open on your own terms.")
        key = "charter-draft"
        if previous:
            key += "-" + previous["seal"][:16]
            msg += (" The preceding proposal cannot currently incorporate: " + "; ".join(reasons)
                    + ". The earlier votes and refusals are preserved. You may leave the matter open. "
                      "If you submit a genuinely revised charter or team, explain the change and include "
                    + f"'supersedes':'{previous['seal']}'. Earlier proposal: " + encoded(previous["value"]))
        return [invitation(recipient, key, deposit_prompt(recipient, release, "charter", "charter", msg))], {}

    submissions = sorted((d for d in documents_ if d["kind"]=="charter" and d["topic"]=="charter"),
                         key=lambda d:(d.get("when",""),d["home"],d["n"]))
    drafts = [d for d in submissions if all(text(d["value"].get(k)) for k in CHARTER)]
    def permits_consultation(draft):
        from energy_charter_consultation import nomination_request
        return draft.get("origin round") != ORIGIN_ROUND or nomination_request(homes, release, draft) is not None
    by_seal = {d["seal"]:d for d in drafts}
    from energy_charter_consultation import alternative_invitations, disposition, materially_new, prior_choices
    closed = [(d,decision) for d in drafts if (decision := disposition(homes,release,d))
              and (decision["choice"] != "author declined nomination consultation" or instrument_issues(d))]
    history = [(d,decision,prior_choices(people,homes,release,d,instrument,delivered)) for d,decision in closed]
    ended = {d["seal"] for d,_ in closed}
    def own_amendment(d):
        supersedes = d["value"].get("supersedes")
        if supersedes is not None:
            prior = by_seal.get(supersedes) if isinstance(supersedes,str) else None
            if not prior or (prior["author"],prior["home"])!=(d["author"],d["home"]) or prior["n"]>=d["n"]:
                return False
        anchor = d["value"].get("consulted draft")
        if anchor is None:
            return True
        original = by_seal.get(anchor) if isinstance(anchor,str) else None
        return bool(original and original["author"] == d["author"] and original["home"] == d["home"]
                    and original["n"] < d["n"] and (all(original["value"][k]==d["value"][k] for k in CHARTER)
                                                     or text(d["value"].get("changes"))))
    charters = [d for d in drafts if d["seal"] not in ended and permits_consultation(d) and not instrument_issues(d) and own_amendment(d)
                and materially_new(d,history,homes,release["registration"])]
    charter = (next((d for d in charters if d["seal"] == revision), None) if revision
               else next((d for d in charters if not d["value"].get("supersedes")), None))
    if not charter:
        if drafts:
            from energy_charter_consultation import consultation, requested_consultations
            first = next((d for d in drafts if not d["value"].get("supersedes") and not d["value"].get("consulted draft")), None)
            after_retention = bool(first and first["seal"] in ended)
            tasks = []
            if after_retention:
                requests = requested_consultations(drafts,history,homes,current,CHARTER,release=release)
                authors = {d["author"] for d in requests}
                other = [d for d in drafts if d["author"] not in authors and d.get("origin round") != ORIGIN_ROUND]
                tasks = alternative_invitations(people,homes,other,release,instrument,history,delivered)
            else:
                requests = [d for d in drafts if permits_consultation(d) and not d["value"].get("supersedes") and not d["value"].get("consulted draft")
                            and d["seal"] not in ended and instrument_issues(d)][:1]
            for draft in requests:
                attempted=next((d for d in reversed(submissions) if d["author"]==draft["author"] and d["home"]==draft["home"]
                                and d["n"]>draft["n"] and d["value"].get("consulted draft")==draft["seal"]),None)
                returned=None
                if attempted:
                    issues=instrument_issues(attempted)
                    issues.extend("missing charter term "+k for k in CHARTER if not text(attempted["value"].get(k)))
                    if not own_amendment(attempted):
                        issues.append("an amendment changing the original terms needs a nonempty changes field")
                    if issues:
                        returned={**attempted,"issues":issues}
                tasks.extend(consultation(people,homes,release,draft,instrument,cache or {},returned=returned,
                                          history=history if after_retention else ()))
            return tasks, {}
        return invite_draft()
    base_id = "climate-charter-" + charter["seal"][:16]
    tasks, decisions, impediments, personal_refusals = [], {}, [], {}
    for home in COMMUNITIES:
        members = [p for p in current if p["community"] == home]
        envoy = charter["value"]["instrument"]["delegates"][home]
        hosted, replay = homes[home]
        motions = {a["fields"].get("id"):(i,a) for i,a in enumerate(hosted["record"],1) if a["kind"] == "propose"}
        proposal, suffix = base_id, 1
        while proposal in motions:
            ref, original = motions[proposal]
            sponsor = original["author"].removeprefix("author/")
            fields = original["fields"]
            if (roster_by_id.get(sponsor, {}).get("community") == home and original.get("mandate")
                    and fields.get("episode") and fields.get("charter") == charter["seal"]
                    and fields.get("decision") == "coordinate enquiry" and fields.get("envoy") == envoy
                    and fields.get("instrument") == instrument and fields.get("release") == release["seal"]):
                break
            suffix += 1
            proposal = f"{base_id}-{suffix}"
        ref, original = motions.get(proposal, (None, None))
        proposed = original is not None
        body = next((p for p in replay["state"].get("proposals", []) if p["id"] == proposal), None)
        votes = body.get("votes", []) if proposed and body else []
        bound = bool(proposed and original["fields"].get("filing") == FILING and
                     original["fields"].get("registration") == release["registration"] and
                     original["fields"].get("matter") == MATTER and ref > release["heads"][home]["size"])
        reference = {"n": ref, "seal": hosted["seals"][ref-1]} if proposed else None
        cast = {v["voter"] for v in votes}
        replied = responses(hosted, {"decision": body, "ref": reference}) if proposed and body else set()
        active = ["author/" + p["agent"] for p in members]
        abstentions = sorted((replied - cast) & set(active))
        record = {"id": proposal, "act": reference, "votes": votes, "head": replay["head"],
                  "active electorate": active, "abstentions": abstentions}
        awaiting = set(active) - replied
        if proposed:
            vote_key = f"{trial}-{home}-p4-incorporation-charter-{charter['seal']}-vote-{reference['seal']}"
            heard = {party for party in active if (party.removeprefix("author/"),vote_key) in delivered}
            awaiting -= heard
            record["task"] = vote_key
            if not awaiting:
                record["opportunity"] = {"electorate":sorted(active),"responded on record":sorted(set(active)&replied),
                                         "invited without a recorded response":sorted(heard-replied),"task":vote_key}
        decisions[home] = {"proposal": proposal, "charter": charter["seal"], "proposed": proposed,
                           "passes": body.get("passes", False) if proposed and body else False, "votes": votes,
                           "binding": bound, "ref": reference, "decision": record, "abstentions": abstentions,
                           "instrument": instrument, "envoy": envoy, "electorate": active}
        if any(a["author"] == "author/"+envoy and a["kind"] == "leave" for a in hosted["record"]) and "author/"+envoy not in active:
            impediments.append(f"{envoy} left {home}")
        elif "vote" not in rights.get(envoy, ()):
            impediments.append(f"{home} currently has no verified book voting mandate for {envoy}")
        elif proposed and body and active and not awaiting and body.get("passes") is False:
            impediments.append(f"{home} completed its ballot without the required majority")
        elif bound:
            from energy_conference import CONSENT
            exact = {"channel":"book conference", "matter":MATTER, "registration":release["registration"],
                     "instrument":instrument, "envoy":envoy, "motion":reference["seal"], "charter":charter["seal"]}
            choice = next(((i,a["fields"]["action"]) for i,a in reversed(list(enumerate(hosted["record"][ref:],ref+1)))
                           if a["kind"] == "say" and a["author"] == "author/"+envoy and a.get("mandate")
                           and a["fields"].get("action") in (CONSENT, "decline editorial seat and filing")
                           and all(a["fields"].get(k)==v for k,v in exact.items())), None)
            if choice and choice[1] == "decline editorial seat and filing":
                impediments.append(f"{envoy} expressly declined the proposed appointment from {home}")
                personal_refusals[home] = (envoy,choice[0])
        if not original or bound:
            remit = ("This ballot would ratify voluntary incorporation of the enquirers' editorial organisation, "
                     f"nominate {envoy} as its delegate and instruct the registrar to file the exact instrument and "
                     "list its verified profile. Your vote speaks for your own enquirer group. The five chartering "
                     "groups retain their claims and exit rights. The home communities retain their domestic authority. "
                     "Inspect the actual constitution using community_read @conference-instrument, including its succession, "
                     "decision and exit provisions, and compare its digest with the proposal. ")
        else:
            remit = "This older native proposal requests a nonbinding recommendation about the proposed charter. "
        context = remit + encoded(charter["value"])
        if not original:
            from energy_sponsorship import book_home_sponsors
            home_sponsors=book_home_sponsors(hosted,replay,[p for p in people if p["community"]==home])
            person = next((p for p in members if p["agent"] in home_sponsors), None)
            if person:
                fields = {"id": proposal, "decision": "coordinate enquiry", "charter": charter["seal"],
                          "release": release["seal"], "registration": release["registration"], "matter": MATTER,
                          "envoy": envoy, "instrument": instrument, "filing": FILING}
                tasks.append(invitation(person, "charter-motion-" + proposal.removeprefix("climate-charter-"),
                                        context + " If you want to put this motion on the agenda, submit "
                                        f"'propose' at your home /acts with fields {encoded(fields)}. You may dissent."))
        elif proposed and body and body["status"] == "open":
            for p in members:
                if "author/" + p["agent"] in awaiting:
                    tasks.append(invitation(p, vote_key,
                                            context + f" Use 'vote' at your home /acts with id '{proposal}' and value yes or no "
                                            "if you wish to vote. If you abstain, record a 'say' with fields "
                                            f"matter='{MATTER}', ballot='{reference['seal']}', choice='abstain'. "
                                            "You may add reasons in your own words."))
    if impediments:
        from energy_charter_consultation import renewed_willingness
        successor = next((d for d in charters if d["value"].get("supersedes") == charter["seal"]
                          and d["value"]["instrument"]["delegates"] != charter["value"]["instrument"]["delegates"]
                          and all(d["value"]["instrument"]["delegates"][h] != who or
                                  renewed_willingness(homes[h][0],who,d,release["registration"],ref)
                                  for h,(who,ref) in personal_refusals.items())), None)
        if successor:
            return charter_tasks(people, homes, documents_, release, revision=successor["seal"],cache=cache)
        replacements, _ = invite_draft(charter, impediments)
        return replacements, decisions
    return tasks, decisions


def manuscript_tasks(people, release, sections):
    tasks = []
    for topic, section in sections.items():
        role = "reviewer" if section["status"] == "needs review" else "writer"
        candidates = sorted((p for p in people if p["community"] == section["home"]), key=lambda p: p["role"] != role)
        # The two delta topics can advance concurrently under different writing hands.
        if topic == "climate-cooperation":
            preferred = [p for p in candidates if p["role"] == role]
            candidates = list(reversed(preferred)) + [p for p in candidates if p["role"] != role]
        if role == "reviewer":
            candidates += sorted((p for p in people if p["community"] != section["home"]),
                                 key=lambda p: p["role"] != role)
        if not candidates or section["status"] in ("publish", "decline"):
            continue
        latest = section["draft"]
        if role == "reviewer":
            person = next((p for p in candidates if p["agent"] != latest["author"]), None)
            if not person:
                continue
            brief = (f"An operative asks for a fresh peer reading of the proposal for {topic}. Read the exact version below. "
                     f"Return JSON with target '{latest['seal']}', verdict publish, revise or decline, and substantive text "
                     "fields 'evidence check', 'standing check', 'reasons'. Compare factual claims against the common shelf. "
                     "Flag assumptions, missing evidence, invented endorsements and unaddressed dissents. "
                     + encoded(latest["value"]))
            tasks.append(invitation(person, f"{topic}-review-{latest['seal'][:16]}",
                                    deposit_prompt(person, release, "review", topic, brief)))
            continue
        person = next((p for p in candidates if p["agent"] == latest["author"]), candidates[0]) if latest else candidates[0]
        if not person:
            continue
        brief = (f"The public remit is {PLAN[topic]} You choose the precise proposal. Your document has string fields "
                 f"{', '.join(k for k in PROVISION if k != 'standing')}; 'standing' maps all five exact home ids "
                 f"({', '.join(COMMUNITIES)}) to reasoned, attributed positions or explicit unknowns. Cite specific "
                 "shelf records and grades, distinguish effects from justification, specify a practical procedure, "
                 "limits, claims, dissent and political exit. 'statement' is a single thesmos sentence. Its form is "
                 "'<lower-case-role> must <ground act> <one-word-object> after a <claim, request, proposal or delivery> "
                 "within <number> rounds or else <consequence>.' Examples of act aims include answer, report, "
                 "request and deliver. Supply the substantive details and political scope in your commentary. "
                 "Distinguish constructed communities from real constituencies.")
        suffix = "draft"
        if latest:
            review = section["review"]
            suffix = "revision-" + review["seal"][:16]
            brief += (f" The returned version is {encoded(latest['value'])}. The reader wrote {encoded(review['value'])}. "
                      f"Include parent '{latest['seal']}', review '{review['seal']}', and 'changes' describing your "
                      "substantive correction. You may keep a substantive disagreement on the record.")
            if person["agent"] != latest["author"]:
                brief += (f" The original author has left. If you issue your own successor, credit the original and include "
                          f"'supersedes author':'{latest['author']}'. The new version will carry your authorship.")
        tasks.append(invitation(person, f"{topic}-{suffix}", deposit_prompt(person, release, "draft", topic, brief)))
    return tasks


def summary_reading(people, release, sections, docs, standing=None):
    lead = leader(people)
    if any(row["status"] not in ("publish", "decline") for row in sections.values()):
        return [], None
    sources = {key: {k: row[k]["seal"] for k in ("draft", "review")} for key, row in sections.items()}
    standing = {} if standing is None else standing
    notes = {h: [d["seal"] for d in ds] for h, ds in standing.items()}
    briefs = {h: [d["value"]["positions"] for d in ds] for h, ds in standing.items()}
    version = hashed(encoded([sources, notes]).encode())
    summaries = [d for d in docs if d["kind"] == "summary"
                 and d["topic"] == "summary" and d["value"].get("sources") == sources and d["value"].get("readings", {}) == notes
                 and text(d["value"].get("summary"))]
    returned = []
    for summary in reversed(summaries):
        audits = [d for d in docs if d["kind"] == "summary-review" and d["topic"] == "summary"
                  and d["author"] != summary["author"]
                  and d["value"].get("target") == summary["seal"] and text(d["value"].get("reasons"))
                  and d["value"].get("verdict") in ("publish", "revise", "decline")]
        if not audits:
            available = [p for p in people if p["agent"] != summary["author"]]
            person = next((p for p in available if p["role"] == "auditor"), next(iter(available), None))
            if not person:
                return [], None
            brief = (f"Check the following proposed executive summary against the exact versions and reviews below. "
                     f"Deposit JSON containing target '{summary['seal']}', verdict publish, revise or decline, and "
                     f"'reasons'. Summary: {summary['value']['summary']} Source records: " +
                     encoded({k: [r["draft"]["value"], r["review"]["value"]] for k, r in sections.items()}))
            brief += ". Final local standing entries: " + encoded(briefs)
            return [invitation(person, "summary-review-" + summary["seal"][:16],
                               deposit_prompt(person, release, "summary-review", "summary", brief))], None
        audit = audits[0]
        if audit["value"]["verdict"] == "publish":
            return [], {"draft": summary, "review": audit}
        if audit["value"]["verdict"] == "decline":
            return [], None
        returned = [summary, audit]
        break
    if not lead:
        return [], None
    brief = ("Write your trial's executive summary based on these actual versions, keeping negative judgments and missing "
             "evidence visible. State that all participants share one provider and control origin. Distinguish adoption "
             "from proposed legislative text. Return a JSON string field 'summary' and an exact 'sources' object "
             f"{encoded(sources)}. The proposals and their verdicts are " +
             encoded({k: [r["draft"]["value"], r["review"]["value"]] for k, r in sections.items()}))
    brief += f". Include an exact 'readings' object {encoded(notes)}. Final local standing entries: " + encoded(briefs)
    if returned:
        version = returned[1]["seal"]
        brief += " Revise your previous summary in response to its peer reader: " + encoded([d["value"] for d in returned])
    return [invitation(lead, "summary-" + version[:16], deposit_prompt(lead, release, "summary", "summary", brief))], None


def phase_five(trial, stores):
    from energy_conference import phase_five_closure
    return phase_five_closure(trial, stores)


def home_reading(trial, people, stores, release, cache):
    folder = stores / trial
    founding = json.loads((folder / "book-two-founding.json").read_bytes())
    if (founding["registration seal"] != release["registration"] or not SHA.fullmatch(release["seal"])
            or f"{founding['arm']}-{founding['replicate']}" != trial or founding["scope"] != MATTER
            or set(release["heads"]) != set(COMMUNITIES)):
        raise ValueError("Different registration or trial at phase release")
    docs, homes, issues = [], {}, []
    for home in COMMUNITIES:
        hosted, replay = read_record(folder / "communities" / home / "hosted.json", cache)
        mark = release["heads"][home]
        if type(mark["size"]) is not int or not 0 < mark["size"] <= len(hosted["seals"]):
            raise ValueError("The local record falls short of phase release")
        # A root is the head of its prefix, not the seal of its last individual act.
        prefix_key = (home, hosted["seals"][mark["size"]-1], mark["root"], release["seal"])
        if prefix_key not in cache:
            prefix = api.run(hosted["constitution"], [], hosted["record"][:mark["size"]], seals=hosted["seals"][:mark["size"]])
            if prefix.get("replays") is not True or prefix["head"]["root"] != mark["root"]:
                raise ValueError("Phase release head does not replay")
            cache[prefix_key] = True
        admitted, errors = documents(hosted, replay, people, release)
        docs.extend(admitted)
        issues.extend(errors)
        homes[home] = hosted, replay
    return homes, docs, issues


def charter_recommendations(trial, people, stores, cache=None):
    people = [p for p in people if f"{p['arm']}-{p['replication']}" == trial]
    cache = {} if cache is None else cache
    release = phase_four(trial, stores)
    if not release:
        return None
    homes, docs, _ = home_reading(trial, people, Path(stores), release, cache)
    _, recommendations = charter_tasks(people, homes, docs, release, cache=cache)
    if not recommendations:
        return None
    charter = next(d for d in docs if d["seal"] == next(iter(recommendations.values()))["charter"])
    return {"registration": release["registration"], "release": release["seal"], "charter": charter,
            "recommendations": recommendations}


def trial_reading(trial, people, stores, cache, *, closure=True):
    blank = {"id": trial, "conference": False, "charter recommendations": {}, "sections": {}, "summary": None,
             "manuscript_complete": False, "complete": False, "withheld": False, "issues": [], "status": "awaiting phase four"}
    from energy_withholding import withheld_trial
    withdrawn = withheld_trial(trial, stores, cache)
    if withdrawn:
        blank.update(status="closed without publication", withheld=True, withdrawal=withdrawn,
                     registration=withdrawn["registration"])
        return blank, []
    release = phase_four(trial, stores)
    if not release:
        return blank, []
    homes, docs, issues = home_reading(trial, people, stores, release, cache)
    tasks, recommendations = charter_tasks(people, homes, docs, release, cache=cache)
    blank.update(status="conference charter deliberation", release=release["seal"], registration=release["registration"],
                 issues=issues, **{"charter recommendations": recommendations})
    conf = stores / trial / "communities" / CONFERENCE / "hosted.json"
    current = active_members(people, homes)
    if not conf.is_file():
        from energy_home_background import jobs as background_offers
        from energy_convener_notice import jobs as convener_notice
        from energy_source_consultation import jobs as source_consultation
        from energy_progression import current_phase
        notice = (convener_notice(trial, people, homes, docs, release, cache)
                  + source_consultation(trial, people, homes, docs, release, cache))
        if notice and current_phase(trial, stores, release["registration"]) != 4:
            notice = []
        return blank, (rotate_unclaimed(tasks, current, docs, cache) + background_offers(trial, people, homes, release, cache)
                       + notice)
    from energy_conference import accepted_filing
    if not accepted_filing(trial, stores, cache):
        blank["status"] = "awaiting verified conference filing"
        return blank, rotate_unclaimed(tasks, current, docs, cache)
    hosted, replay = read_record(conf, cache)
    if hosted["record"][0]["kind"] != "found" or MATTER not in hosted["constitution"].get("scope", {}).get("governs", []):
        raise ValueError("The hosted organisation is outside this book")
    blank.update(conference=True, status="community manuscript work", **{"conference head": replay["head"]})
    tasks = []  # The existing filing pins its charter, including when a delegate subsequently leaves.
    leaves = {home: {a["author"].removeprefix("author/"): n for n, a in enumerate(hosted["record"], 1)
                     if a["kind"] == "leave"} for home, (hosted, _) in homes.items()}
    from energy_manuscript_search import work
    sections, standing, writing = work(current, release, docs, leaves, cache)
    blank.update(sections=sections, standing=standing)
    tasks.extend(writing)
    extra, summary = ([], None) if writing or "final" not in standing else summary_reading(current, release, sections, docs, standing["final"])
    tasks.extend(extra)
    tasks = rotate_unclaimed(tasks, current, docs, cache)
    blank["summary"] = summary
    blank["manuscript_complete"] = bool(summary)
    if not summary:
        return blank, tasks
    blank["status"] = "manuscript peer reading complete, awaiting council closure"
    if not closure:
        return blank, tasks
    close = phase_five(trial, stores)
    if not close:
        return blank, tasks
    if close.get("registration") != release["registration"] or not SHA.fullmatch(close["seal"]):
        raise ValueError("Closure did not certify this registration")
    head = close["conference"]
    cut = head["size"]
    if type(cut) is not int or not 0 < cut <= len(hosted["seals"]):
        raise ValueError("Conference closure is outside the hosted record")
    prefix = api.run(hosted["constitution"], [], hosted["record"][:cut], seals=hosted["seals"][:cut])
    ref = close["decision"]
    if (prefix.get("replays") is not True or prefix["head"]["root"] != head["root"] or
            type(ref["n"]) is not int or not 0 < ref["n"] <= cut or hosted["seals"][ref["n"]-1] != ref["seal"]):
        raise ValueError("Council closure and conference record differ")
    accepted = close["provisions"]
    if (set(accepted) != set(PLAN) or any(seal is not None and (sections[k]["status"] != "publish"
            or sections[k]["draft"]["seal"] != seal) for k, seal in accepted.items())):
        raise ValueError("Council disposition is missing or names a different manuscript version")
    blank.update(status="closed", complete=True, closure=close)
    return blank, []


def council_materials(trial, people, stores, cache):
    members = [p for p in people if f"{p['arm']}-{p['replication']}" == trial]
    row, _ = trial_reading(trial, members, Path(stores), cache, closure=False)
    if not row["manuscript_complete"]:
        return None
    return {"provisions": {k: s["draft"]["seal"] if s["status"] == "publish" else None for k, s in row["sections"].items()},
            "summary": {k: d["seal"] for k, d in row["summary"].items()},
            "reading": row["summary"]["draft"]["value"]["summary"],
            "materials": {k: {"draft": s["draft"]["value"], "peer reading": s["review"]["value"]}
                          for k, s in row["sections"].items()},
            "standing": {home: [{"author": d["author"], "seal": d["seal"], "positions": d["value"]["positions"]}
                                for d in ds] for home, ds in row["standing"]["final"].items()},
            "summary peer reading": row["summary"]["review"]["value"]}


def reading(people=None, *, stores=None, cache=None):
    people = roster() if people is None else people
    stores, cache = Path(stores or STORES), {} if cache is None else cache
    trials, tasks, faults = {}, [], []
    for trial in TRIALS:
        members = [p for p in people if f"{p['arm']}-{p['replication']}" == trial]
        if not members:
            continue
        try:
            row, invites = trial_reading(trial, members, stores, cache)
            trials[trial] = row
            tasks.extend(invites)
        except (ValueError, OSError, KeyError, TypeError, ImportError, RuntimeError) as exc:
            faults.append({"trial": trial, "issue": str(exc)})
    whole = set(trials) == set(TRIALS) and not faults
    published = [k for k,v in trials.items() if v["complete"]]
    withheld = [k for k,v in trials.items() if v["withheld"]]
    terminal = whole and len(published) + len(withheld) == len(TRIALS)
    result = {"title": TITLE, "provenance": DISCLOSURE, "trials": trials, "faults": faults,
              "sections": {t: {k: row["status"] for k, row in r["sections"].items()} for t, r in trials.items()},
              "published_trials": published, "withheld_trials": withheld, "terminal": terminal,
              "manuscript_complete": whole and len(withheld) < len(TRIALS) and all(t["manuscript_complete"] or t["withheld"] for t in trials.values()),
              "all_withheld": terminal and not published, "complete": terminal and bool(published)}
    return result, tasks


def pending(people=None, *, stores=None, cache=None):
    """A participant may accept, reject or leave any of these invitations."""
    return reading(people, stores=stores, cache=cache)[1]


def edition(people=None, *, stores=None, cache=None):
    return reading(people, stores=stores, cache=cache)[0]


def export(people, destination, *, stores=None, cache=None):
    from energy_manuscript_export import publish, record_withholding
    snapshot = edition(people, stores=stores, cache=cache)
    if snapshot["all_withheld"]:
        return record_withholding(snapshot, Path(destination))
    if not snapshot["complete"]:
        raise ValueError("The reviewed manuscripts and trial closures are incomplete")
    return publish(snapshot, Path(destination))
