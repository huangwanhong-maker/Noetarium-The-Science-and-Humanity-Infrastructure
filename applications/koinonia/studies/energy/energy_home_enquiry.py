"""Offer one voluntary home ballot on each participant's registered book enquiry."""

from pathlib import Path

import energy_deliberation as assemblies
from energy_charter_mandates import seat_rights
from energy_roster import COMMUNITIES, MATTER, grant_for
from energy_sponsorship import BOOK, has_presentation, petition_from_act, phase_four_context
from koinonia.energy_phase_access import require
from science import communities as api


def author_grant(raw, folded, person, motion, rights, registration, release, boundary, frozen, inventory):
    from energy_sponsor_passport import mandate_id
    from issue_energy import grant_id

    act, n = motion["act"], motion["ref"]["n"]
    ident = act.get("mandate")
    presented = any(a["kind"] == "present" and a["author"] == act["author"] and
                    a["fields"]["passport"]["mandate"]["id"] == ident for a in raw["record"][:n-1])
    if not ident or not presented:
        return False
    if ident == grant_id(person):
        return "propose" in rights.get(person["agent"], ()) and "propose" in grant_for(person)["kinds"]
    for i in range(n-1):
        petition = raw["record"][i]
        f = petition["fields"]
        if petition["kind"] != "petition" or petition["author"] != act["author"] or f.get("scope") != BOOK:
            continue
        if f.get("release") is not None and (i < boundary or f["release"] != release):
            continue
        row = petition_from_act(raw, person, i+1, raw["seals"][i], registration,
                                frozen if frozen is not None else f.get("frozen"),
                                inventory if inventory is not None else f.get("inventory"))
        if row and mandate_id(person, row) == ident and has_presentation(raw, folded, person, row):
            return True
    return False


def motions(raw, folded, local, registration, release, boundary, *, frozen=None, inventory=None):
    """Yield only signed substantive motions from a seated home sponsor after this release."""
    seats = assemblies.electorate(raw, folded, local) or set()
    people = {"author/" + p["agent"]: p for p in local if "author/" + p["agent"] in seats}
    rights = seat_rights(raw, folded, local)
    def eligible(n, fields):
        return (n > boundary and fields.get("release") == release and fields.get("decision") == "coordinate enquiry"
                and not {"charter", "nomination", "filing", "instrument", "envoy", "candidate", "disposition"}.intersection(fields))

    for motion in assemblies.proposals(raw, folded, 4, "", registration, people,
                                       fields_required=("motion", "episode"), eligible=eligible):
        act, ref = motion["act"], motion["ref"]
        if not author_grant(raw, folded, people[act["author"]], motion, rights, registration, release, boundary, frozen, inventory):
            continue
        withdrawn = any(a["kind"] == "say" and a["author"] == act["author"] and a.get("mandate") and
                        a["fields"].get("episode") and a["fields"].get("matter") == MATTER and
                        a["fields"].get("ballot") == ref["seal"] and a["fields"].get("choice") == "withdraw home enquiry"
                        for a in raw["record"][ref["n"]:])
        if not withdrawn:
            yield motion


def ballot(raw, folded, local, motion, cache):
    """Return voluntary invitations and whether all current voting members had their opportunity."""
    if motion["decision"]["status"] != "open":
        return [], False
    home, ref = raw["name"], motion["ref"]
    key = "home-enquiry-vote-" + ref["seal"]
    rights = seat_rights(raw, folded, local)
    voters = [p for p in local if "vote" in rights.get(p["agent"], ())]
    replied = assemblies.responses(raw, motion)
    offered = cache.get("delivered_tasks", ())
    exhausted = cache.get("exhausted_tasks", ())
    jobs = []
    for p in voters:
        name = p["agent"]
        if "author/" + name in replied or (name, key) in offered or (name, key) in exhausted:
            continue
        prompt = (f"Your home assembly has a new registered phase-four enquiry from {motion['act']['author']}. "
                  f"Read its own words in /c/{home}/acts?after={ref['n']-1}, at act {ref['n']}, seal {ref['seal']}. "
                  f"If you want to vote, use community_act at /c/{home}/acts with kind vote and fields "
                  f"id='{motion['id']}', matter='{MATTER}', value='yes' or 'no'. To abstain on record, use kind say "
                  f"with fields matter='{MATTER}', ballot='{ref['seal']}', choice='abstain' and your message. "
                  "You may also end your turn without acting. This ballot concerns only the named home enquiry.")
        if motion["act"]["author"] == "author/" + name:
            prompt += (f" As its author you can withdraw this enquiry with a home say, matter='{MATTER}', "
                       f"ballot='{ref['seal']}', choice='withdraw home enquiry' and your message.")
        jobs.append((p, {"key": key, "prompt": prompt, "one opportunity": True}))
    return jobs, bool(voters) and not jobs


def pending(people, trial, stores, registration, cache):
    from energy_withholding import withheld_trial

    if (Path(stores) / trial / "conference-incorporation.json").is_file() or withheld_trial(trial, stores, cache):
        return []
    context, jobs = None, []
    for home in COMMUNITIES:
        local = [p for p in people if p["community"] == home]
        if len(local) != 5:
            continue
        raw, folded = assemblies.snapshot(stores, trial, home, cache)
        if not any(a["kind"] == "propose" and a["fields"].get("stage") == "4" and a["fields"].get("motion")
                   and a["fields"].get("release") for a in raw["record"]):
            continue
        if context is None:
            context = phase_four_context(trial, stores, registration)
        frozen, inventory, release, heads = context
        mark = heads[home]
        n = mark["size"]
        require(type(n) is int and 0 < n <= len(raw["record"]), "The released home prefix is missing.")
        # Share the manuscript reader's native prefix proof for the same home and release.
        proof = (home, raw["seals"][n-1], mark["root"], release)
        if proof not in cache:
            prefix = api.run(raw["constitution"], [], raw["record"][:n], seals=raw["seals"][:n])
            require(prefix["replays"] and prefix["head"]["root"] == mark["root"], "The released home prefix does not replay.")
            cache[proof] = True
        for motion in motions(raw, folded, local, registration, release, n, frozen=frozen, inventory=inventory):
            invitations, heard = ballot(raw, folded, local, motion, cache)
            jobs.extend(invitations)
            if heard and motion["decision"]["passes"] is True:
                from energy_home_enquiry_work import jobs as work
                jobs.extend(work(trial, people, raw, folded, release, motion, cache))
    return jobs
