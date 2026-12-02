"""Invite climate-book participants to deliberate in their home assemblies.

The planner reads replayed community records. Its messages request a decision and
never supply a vote, a value reading, an empirical result or a legislative text.
"""
import json
import math
from pathlib import Path

from energy_roster import COMMUNITIES, MATTER, grant_for
from koinonia.energy_phase_access import DECLARATIONS, STUDY, allocation, document
from koinonia.behaviour import digest
from science import archive, communities as api


def snapshot(stores, trial, home, cache):
    path = Path(stores) / trial / "communities" / home / "hosted.json"
    stat = path.stat()
    signature = (stat.st_mtime_ns, stat.st_size)
    key = ("deliberation", path)
    if cache.get(key, (None,))[0] == signature:
        return cache[key][1]
    raw = document(path)
    if raw["name"] != home or raw["constitution"]["name"] != home or len(raw["record"]) != len(raw["seals"]):
        raise ValueError("Community record identity or length differs.")
    if archive.first_journal_fault(raw["journal"]) is not None:
        raise ValueError("The home conduct journal contains a broken seal.")
    folded = api.run(raw["constitution"], [], raw["record"], raw["seals"])
    if not folded["replays"] or folded["head"]["size"] != len(raw["record"]):
        raise ValueError("Community record did not replay.")
    result = (raw, folded)
    cache[key] = (signature, result)
    return result


def vector(raw):
    values = json.loads(raw)
    if not isinstance(values, dict) or not values or not all(isinstance(k, str) and k.strip()
            and type(v) in (float, int) and math.isfinite(v) for k, v in values.items()):
        raise ValueError("Declare named finite numeric weights.")
    return values


def proposal_fields(phase, arm):
    if phase == 1:
        return sorted(DECLARATIONS)
    return ["assessment", "basis", "uncertainty", "prediction", "test"]


def proposals(raw, folded, phase, arm, registration, members, *, fields_required=None, eligible=None):
    expected = set(proposal_fields(phase, arm) if fields_required is None else fields_required)
    decisions = {p["id"]: p for p in folded["state"]["proposals"] if p["decision"] == "coordinate enquiry"}
    for n, act in enumerate(raw["record"], 1):
        fields = act["fields"]
        ident = fields.get("id", "")
        if (act["kind"] != "propose" or act["author"] not in members or fields.get("registration") != registration
                or fields.get("matter") != MATTER or fields.get("stage") != str(phase) or ident not in decisions
                or decisions[ident]["author"] != act["author"] or not all(isinstance(fields.get(k), str) and fields[k].strip() for k in expected)
                or (eligible is not None and not eligible(n, fields))):
            continue
        weights = None
        if arm == "fixed-weights" and phase == 1:
            try:
                weights = vector(fields.get("weights", ""))
            except (TypeError, ValueError):
                continue
            if fields.get("digest") != digest(weights):
                continue
        yield {"id": ident, "act": act, "ref": {"n": n, "seal": raw["seals"][n-1]},
               "decision": decisions[ident], "weights": weights}


def electorate(raw, folded, people):
    """The five invitations must reach members; a voluntary departure never creates a compulsory ballot."""
    assigned = {"author/" + p["agent"] for p in people}
    admitted = {p["party"] for p in folded["state"]["positions"] if p["position"] == "enquirer"} & assigned
    exited = {a["author"] for a in raw["record"] if a["kind"] == "leave"}
    return admitted if len(assigned) == 5 and assigned <= admitted | exited else None


def responses(raw, proposal):
    replied = {v["voter"] for v in proposal["decision"]["votes"]}
    for act in raw["record"][proposal["ref"]["n"]:]:
        fields = act["fields"]
        if (act["kind"] == "say" and fields.get("matter") == MATTER and fields.get("ballot") == proposal["ref"]["seal"]
                and fields.get("choice") == "abstain"):
            replied.add(act["author"])
    return replied


def work_in_home(people, raw, folded, phase, arm, registration, *, fields_required=None, remit=None, eligible=None, scope=None,
                 exhausted=(), delivered=(), proposal_prefix=None, home_sponsors=None):
    home = raw["name"]
    authors = {"author/" + p["agent"]: p for p in people}
    admitted = electorate(raw, folded, people)
    if not admitted:
        return [], None
    trial = f"{arm}-{people[0]['replication']}"
    required = proposal_fields(phase, arm) if fields_required is None else fields_required
    key = f"{trial}-{home}-p{phase}"
    if scope:
        key += "-" + scope
    grant = [p for p in people if "author/" + p["agent"] in admitted and "propose" in grant_for(p)["kinds"]]
    if proposal_prefix:
        from energy_sponsorship import book_home_sponsors
        home_sponsors = book_home_sponsors(raw, folded, people)
    if home_sponsors is not None:
        grant = [p for p in people if p["agent"] in home_sponsors and "author/" + p["agent"] in admitted]
    valid = list(proposals(raw, folded, phase, arm, registration, authors, fields_required=required, eligible=eligible))
    actions = []
    def invite(p, suffix, prompt):
        actions.append((p, {"key": key + "-" + suffix, "prompt": prompt}))

    if valid:
        proposal = valid[-1]
        decision = proposal["decision"]
        cast = responses(raw, proposal)
        vote_task = key + "-vote-" + proposal["ref"]["seal"]
        heard = {party for party in admitted if (authors[party]["agent"], vote_task) in delivered}
        awaiting = admitted - cast - heard
        if not awaiting and decision["passes"] is True:
            return [], {**proposal, "opportunity": {"electorate": sorted(admitted),
                    "responded on record": sorted(admitted & cast), "invited without a recorded response": sorted(heard - cast),
                    "task": vote_task}}
        if awaiting:
            for party in sorted(awaiting):
                ident = proposal["id"]
                invite(authors[party], "vote-" + proposal["ref"]["seal"], f"Your own home coordination assembly is deliberating the proposal {ident}. "
                       f"Read admitted act {proposal['ref']['n']} in your home /acts. Record your own appraisal; if you choose to vote use kind vote, "
                       f"fields id='{ident}' and value='yes' or 'no'. To formally abstain, use say with "
                       f"matter='{MATTER}', ballot='{proposal['ref']['seal']}', choice='abstain' and your message. "
                       "The native ballot tally determines the decision. You may explain dissent or exercise exit.")
            return actions, None
    # Give each eligible sponsor one automated proposal invitation, including a
    # chance to repair a peer's malformed admission. The assembly can still
    # deliberate on any fresh proposal its members make on their own initiative.
    prefix = proposal_prefix or f"book-phase-{phase}-"
    attempts = [(act["author"], raw["seals"][i]) for i, act in enumerate(raw["record"])
                if act["kind"] == "propose" and act["author"] in admitted and (
                    str(act["fields"].get("id", "")).startswith(prefix)
                    or (proposal_prefix is None and act["fields"].get("stage") == str(phase)
                        and act["fields"].get("registration") == registration))]
    prior = attempts[-1][1] if attempts else "opening"
    ordered = sorted(grant, key=lambda p: p["agent"])
    if proposal_prefix:
        attempted = {party for party,_ in attempts}
        remaining = [p for p in ordered if "author/"+p["agent"] not in attempted]
    else:
        remaining = ordered[len(attempts):]
    task_key = key + "-propose-" + prior
    sponsor = next((p for p in remaining if (p["agent"], task_key) not in exhausted), None)
    if sponsor is None:
        return actions, None
    occupied = {p["id"] for p in folded["state"]["proposals"]}
    suffix = next(n for n in range(1, len(occupied) + 2) if prefix + str(n) not in occupied)
    ident = prefix + str(suffix)
    if remit is None and phase == 1:
        remit = ("Consult the public reading charter and the constitution. Formulate how this home reads its values, its open terms, "
                 "procedural protections, claims and exit. Cite the existing rules and distinguish the scope of this enquiry from domestic legislation. ")
        if arm == "fixed-weights":
            remit += ("Declare the group's prospective weights over its named principles in a 'weights' field as a JSON object encoded "
                      "as text, with finite numeric values. Set digest='sha256:weights' to bind your actual vector. ")
    elif remit is None:
        remit = ("Read @phase-input using your own community tool. Consult common evidence. Formulate an appraisal on the materials authorised "
                 "for this home. Explain its status and uncertainties. Propose a precisely falsifiable prediction for later observations, its target, "
                 "test statistic and decision rule before any observation is opened. If no defensible test is possible, state why. Never reproduce "
                 "the private inputs in public messages. ")
    invite(sponsor, "propose-" + prior, remit + f"If you wish to sponsor an assembly proposal, POST kind propose with string fields "
           f"id='{ident}', decision='coordinate enquiry', matter='{MATTER}', registration='{registration}', stage='{phase}', "
           + ", ".join("'" + field + "'" for field in required) + ". Supply your own substantive text in each named field. "
           "You may decline, propose a different direction or seek a peer's view. Prior votes and dissents are retained.")
    return actions, None


def pending(people, *, stores, cache=None, advance=False):
    import energy_progression as progress
    cache = {} if cache is None else cache
    jobs = []
    for trial in sorted({f"{p['arm']}-{p['replication']}" for p in people}):
        local = [p for p in people if f"{p['arm']}-{p['replication']}" == trial]
        row, _, registration = allocation(STUDY, trial)
        phase = progress.current_phase(trial, stores, registration)
        if phase == 3:
            import energy_scoring
            jobs.extend(energy_scoring.pending(local, trial, stores, cache, advance=advance))
            continue
        if phase == 4:
            from energy_home_enquiry import pending as home_enquiries
            from energy_home_open_commitment import jobs as opening_commitments
            from energy_sponsorship import phase_four_jobs
            jobs.extend(phase_four_jobs(local, trial, stores, registration, cache))
            jobs.extend(home_enquiries(local, trial, stores, registration, cache))
            jobs.extend(opening_commitments(trial, local, stores, registration, cache))
            continue
        if phase > 3:
            continue
        decisions = {}
        for home in COMMUNITIES:
            raw, folded = snapshot(stores, trial, home, cache)
            allowed = None
            if phase == 2:
                part, authority = progress.roots(stores)
                event = document(part / trial / "phase-one-closure.json")
                boundary = json.loads(event["note"])["communities"][home]["head"]["size"]
                def allowed(n, fields):
                    author = raw["record"][n-1]["author"].removeprefix("author/")
                    consultation = authority / trial / "consultations" / (author + ".json")
                    if n <= boundary or not consultation.is_file():
                        return False
                    receipt = document(consultation)
                    return (receipt["reader"] == author and receipt["home"] == home and receipt["trial"] == trial
                            and receipt["closure"] == event["seal"] and receipt["head"]["size"] < n)
            candidates, chosen = work_in_home([p for p in local if p["community"] == home], raw, folded,
                                               phase, row["arm"], registration, eligible=allowed,
                                               exhausted=cache.get("exhausted_tasks", ()), delivered=cache.get("delivered_tasks", ()))
            jobs.extend(candidates)
            if chosen:
                decisions[home] = (folded["head"], chosen)
        if advance and set(decisions) == set(COMMUNITIES):
            progress.seal_decisions(trial, stores, phase, registration, local, decisions)
    return jobs
