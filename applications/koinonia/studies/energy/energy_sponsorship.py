"""Voluntary home petitions for the narrowly scoped phase-three proposal authority."""

import json
from pathlib import Path
import re

import energy_deliberation as assemblies
from energy_charter_mandates import seat_rights
from energy_roster import COMMUNITIES, MATTER


REQUEST = "request phase-three home sponsorship"
RETRACT = "withdraw phase-three home sponsorship request"
PURPOSE = "decide the phase-three scoring disposition"
BOOK_PURPOSE = "sponsor home enquiries for this book"
NARROW = "phase-three home enquiry"
BOOK = "book home enquiries"
ABOUT = "limited home proposal authority"


def petition_fields(person, registration, frozen, inventory, scope=NARROW, release=None):
    when = "phase-four-sponsor-" if release else "phase-three-sponsor-"
    return {"id": when + person["agent"] + "-" + (release or frozen)[:12], "kind": "rule", "about": ABOUT,
            "matter": MATTER, "to": "author", "choice": REQUEST if not release else "request home book sponsorship",
            "scope": scope, "purpose": PURPOSE if scope == NARROW else BOOK_PURPOSE, "requested": "propose",
            "registration": registration, "frozen": frozen, "inventory": inventory, "home": person["community"],
            **({"stage": "4", "release": release} if release else {})}


def petition_from_act(raw, person, n, seal, registration, frozen, inventory):
    if (type(n) is not int or not 1 <= n <= len(raw["record"]) == len(raw["seals"])
            or raw["name"] != person["community"] or raw["seals"][n-1] != seal):
        return None
    act = raw["record"][n-1]
    fields = act["fields"]
    scope = fields.get("scope", NARROW)
    release = fields.get("release")
    if scope not in (NARROW, BOOK) or (release is not None and (scope != BOOK or not re.fullmatch("[0-9a-f]{64}", release))):
        return None
    expected = petition_fields(person, registration, frozen, inventory, scope, release)
    if scope == NARROW and "scope" not in fields:
        expected.pop("scope")
    if (act["kind"] != "petition" or act["author"] != "author/" + person["agent"] or not act.get("mandate")
            or not fields.get("episode") or not all(fields.get(k) == v for k,v in expected.items())):
        return None
    return {"agent": person["agent"], "trial": f"{person['arm']}-{person['replication']}", "home": raw["name"],
            "registration": registration, "phase": 4 if release else 3, "frozen": frozen, "inventory": inventory,
            "scope": scope, "turn": act["turn"], **({"release": release} if release else {}),
            "source": {"n": n, "seal": seal}, "kind": "propose"}


def ended_request(act, petition):
    fields = act["fields"]
    return (act["author"] == "author/" + petition["agent"] and (act["kind"] == "leave" or
            (act["kind"] == "say" and act.get("mandate") and fields.get("choice") == RETRACT
             and fields.get("petition") == petition["source"]["seal"] and fields.get("matter") == MATTER)))


def request_in_home(raw, folded, members, registration, frozen, inventory, boundary, *, release=None):
    rights = seat_rights(raw, folded, members)
    if any("propose" in kinds for kinds in rights.values()):
        return None
    local = {"author/" + p["agent"]: p for p in members if "petition" in rights.get(p["agent"], ())}
    live = {}
    for i in range(boundary, len(raw["record"])):
        act = raw["record"][i]
        party = act["author"]
        if party not in local:
            continue
        if act["kind"] == "petition":
            row = petition_from_act(raw, local[party], i+1, raw["seals"][i], registration, frozen, inventory)
            if row and row.get("release") == release:
                live[party] = row
        elif party in live and ended_request(act, live[party]):
            del live[party]
    return min(live.values(), key=lambda r: r["source"]["n"], default=None)


def has_presentation(raw, folded, person, petition):
    who = "author/" + person["agent"]
    after = raw["record"][petition["source"]["n"]:]
    if any(ended_request(a, petition) for a in after):
        return False
    for act in after:
        if act["kind"] != "present" or act["author"] != who:
            continue
        from energy_sponsor_passport import matches_passport
        passport = act["fields"].get("passport", {})
        grant = passport.get("mandate", {})
        if (passport.get("holder", {}).get("id") != who or passport["holder"].get("provider") != "openai"
                or not matches_passport(passport, person, petition, grant.get("credential", ""))):
            continue
        bounds = grant["turns"]
        if (bounds["from"] <= raw["turn"] <= bounds["to"] and
                any(m["id"] == grant["id"] and m["holder"] == who and m["revoked"] is False for m in folded["state"]["mandates"])):
            return True
    return False


def book_home_sponsors(raw, folded, members):
    """Home-only proposal rights cannot establish power in the conference."""
    rights = seat_rights(raw, folded, members)
    sponsors = {name for name,kinds in rights.items() if "propose" in kinds}
    local = {"author/" + p["agent"]: p for p in members if p["agent"] in rights}
    for i, act in enumerate(raw["record"]):
        fields = act["fields"]
        if act["kind"] != "petition" or act["author"] not in local or fields.get("scope") != BOOK:
            continue
        if not all(isinstance(fields.get(k),str) and re.fullmatch("[0-9a-f]{64}",fields[k]) for k in ("registration","frozen","inventory")):
            continue
        person = local[act["author"]]
        row = petition_from_act(raw, person, i+1, raw["seals"][i], fields["registration"],fields["frozen"],fields["inventory"])
        if row and has_presentation(raw, folded, person, row):
            sponsors.add(person["agent"])
    return sponsors


def route(raw, folded, members, registration, frozen, inventory, boundary, cache, *, release=None):
    """Return genuine extra sponsors plus any neutral invitations for a currently unrepresented home."""
    rights = seat_rights(raw, folded, members)
    if book_home_sponsors(raw, folded, members):
        return set(), []
    eligible = [p for p in members if "petition" in rights.get(p["agent"], ())]
    petition = request_in_home(raw, folded, members, registration, frozen, inventory, boundary, release=release)
    delivered = cache.get("delivered_tasks", ())
    if petition:
        person = next(p for p in eligible if p["agent"] == petition["agent"])
        if has_presentation(raw, folded, person, petition):
            return {person["agent"]}, []
        from energy_sponsor_passport import private_folder, pair
        from energy_sponsor_witness import invitation_key
        try:
            if not (private_folder(person,petition)/"handoff.json").is_file():
                return set(), []
            passport = pair(person,petition)[1]
        except OSError:
            # The independent household observation reports an unreadable handoff.
            # Only this participant's presentation requires access to that pair.
            return set(), []
        key = invitation_key(raw,folded,person,petition,passport,cache)
        if key and (person["agent"],key) not in delivered and (person["agent"],key) not in cache.get("exhausted_tasks", ()):
            home_path = "/c/" + raw["name"]
            prompt = f"The author household issued the '{petition['scope']}' passport you requested in home act {petition['source']['n']}. "
            if petition["phase"] == 4 and petition["scope"] == BOOK:
                motion = {"kind": "propose", "fields": {"id": "<your unused home motion ID>",
                          "decision": "coordinate enquiry", "matter": MATTER, "stage": "4",
                          "registration": petition["registration"], "release": petition["release"],
                          "motion": "<your new enquiry and reasons>"}}
                prompt += (f"If you wish to present this grant, use community_act at {home_path}/present with body {{}}. "
                           f"Read {home_path}/acts?after={boundary} for your home's decisions since phase four opened, "
                           "@coordination for messages shared with you and @conference-instrument for the proposed constitution. "
                           "A charter its author retained stays on the record with that choice. After an admitted presentation "
                           "you may, in this same turn, put a new enquiry of your own choosing about this registered book "
                           f"before your home assembly. Use community_act at {home_path}/acts with body {json.dumps(motion)}. "
                           "Replace both placeholders with your own words. Your home decides the motion. You may also "
                           "present the grant and leave it unused, decline presentation, or withdraw your request.")
            else:
                prompt += (f"If you still wish to sponsor the decision, present it with an empty body at {home_path}/present. "
                           "It permits proposing in this home. You can decline or withdraw your request. Your other passport remains available.")
            return set(), [(person, {"key": key, "prompt": prompt})]
        return set(), []
    jobs = []
    for person in eligible:
        fields = petition_fields(person, registration, frozen, inventory, BOOK, release)
        key = ("energy-p4-invite-petition-" + release) if release else "energy-p3-invite-petition-" + frozen
        if (person["agent"], key) in delivered or any(a["kind"] == "petition" and a["author"] == "author/" + person["agent"]
                and a["fields"].get("id") == fields["id"] for a in raw["record"][boundary:]):
            continue
        entries = ", ".join(f"{k}='{v}'" for k,v in fields.items() if k not in ("scope", "purpose"))
        options = (f"Choose scope='{BOOK}', purpose='{BOOK_PURPOSE}' for this book's home enquiries and home charter motions. "
                   + (f"For just the present scoring enquiry choose scope='{NARROW}', purpose='{PURPOSE}' instead. " if not release else ""))
        jobs.append((person, {"key": key, "prompt": (
            "Your home currently has no active enquirer whose passport permits sponsoring the next home motion. "
            "If you want to retain this choice for the assembly, you may personally petition the author household for "
            "a supplemental home proposal passport. You remain free to sponsor any substantive position or abstain. "
            f"You may decline. {options}If you wish, send a home act kind='petition' with your choice of scope and purpose "
            f"and the following string fields: {entries}. "
            "This requests a personal mandate and does not amend your constitution. To retract before issuance, use a signed "
            f"home say with matter='{MATTER}', choice='{RETRACT}' and petition=the seal of your petition.")}))
    return set(), jobs


def petitions(people, *, stores, cache=None):
    """The earliest currently eligible voluntary request for each home that lacks a sponsor and a valid motion."""
    import energy_scoring as scoring
    import energy_progression as progress
    from koinonia.energy_phase_access import STUDY, allocation
    result, cache = {}, {} if cache is None else cache
    for trial in sorted({f"{p['arm']}-{p['replication']}" for p in people}):
        local = [p for p in people if f"{p['arm']}-{p['replication']}" == trial]
        _, _, registration = allocation(STUDY, trial)
        phase = progress.current_phase(trial, stores, registration)
        if phase not in (3,4):
            continue
        if phase == 4:
            if (Path(stores) / trial / "conference-incorporation.json").is_file():
                continue
            frozen, inventory, anchor, homes = phase_four_context(trial, stores, registration)
        else:
            frozen, homes, cutoff = scoring.frozen_record(stores, trial, registration)
            inventory = scoring.inventory(STUDY, stores, trial, registration)
            anchor = None
        for home in COMMUNITIES:
            members = [p for p in local if p["community"] == home]
            if len(members) != 5:
                continue
            raw, folded = assemblies.snapshot(stores, trial, home, cache)
            boundary = homes[home]["size"] if phase == 4 else homes[home]["head"]["size"]
            row = request_in_home(raw, folded, members, registration, frozen, inventory, boundary, release=anchor)
            if row:
                if phase == 3:
                    actors = {"author/" + p["agent"] for p in members}
                    if any(assemblies.proposals(raw, folded, 3, members[0]["arm"], registration, actors,
                            fields_required=scoring.FIELDS, eligible=scoring.qualification(boundary, frozen, inventory))):
                        continue
                    scoring.verify_frozen_home(raw, homes[home], members, registration, members[0]["arm"], cache, trial=trial,
                        source=Path(stores).resolve().parent / "koinonia-energy-dispatch", cutoff=cutoff)
                result[row["agent"]] = row
    return result


def phase_four_context(trial, stores, registration):
    import json
    import energy_progression as progress
    from koinonia.energy_phase_access import document, require
    release = progress.phase_four_release(trial, stores)
    parts, _ = progress.roots(stores)
    event = document(parts / trial / "phase-three-closure.json")
    note = json.loads(event["note"])
    require(release and release["registration"] == registration and event["seal"] == release["seal"], "Invalid home sponsorship release.")
    return note["frozen"], note["inventory"], release["seal"], release["heads"]


def phase_four_jobs(members, trial, stores, registration, cache):
    if (Path(stores) / trial / "conference-incorporation.json").is_file():
        return []
    jobs, context = [], None
    for home in COMMUNITIES:
        local = [p for p in members if p["community"] == home]
        raw, folded = assemblies.snapshot(stores, trial, home, cache)
        if book_home_sponsors(raw, folded, local):
            continue
        if context is None:
            context = phase_four_context(trial, stores, registration)
        frozen, inventory, anchor, heads = context
        _, invitations = route(raw, folded, local, registration, frozen, inventory, heads[home]["size"], cache, release=anchor)
        jobs.extend(invitations)
    return jobs
