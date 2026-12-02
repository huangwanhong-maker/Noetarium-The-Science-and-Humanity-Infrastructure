"""Read outstanding book-home passport petitions without issuing or presenting a grant."""

from energy_deliberation import snapshot
from energy_progression import roots
from energy_roster import COMMUNITIES, household_for
from energy_sponsor_passport import issued, mandate_id, matching_grant, matches_passport, private_folder, public_path
from energy_sponsor_witness import deferred_office
from energy_sponsorship import has_presentation, petitions
from koinonia.energy_phase_access import document, require


STATES = ("awaitingIssuance","awaitingHandoff","awaitingPresentation","receivingOfficeBlocked","presented","unverified")
ERRORS = (OSError, ValueError, KeyError, TypeError, RuntimeError, IndexError, AttributeError)


def handoff_verified(person, petition):
    directory = private_folder(person, petition)
    # Path.is_file can turn an access error into False. Check the enrolled holder's directory
    # explicitly before treating a missing supplemental handoff as a genuine absence.
    directory.parents[1].stat()
    try:
        (directory/"handoff.json").stat()
    except FileNotFoundError:
        return False
    require(issued(person,petition), "A previously visible handoff is unavailable.")
    return True


def classify(person, petition, stores, cache):
    trial, home = petition["trial"], person["community"]
    row = {"agent":person["agent"],"home":home,"act":petition["source"]["n"],
           "issued":None,"state":"unverified","handoff":"unchecked"}
    try:
        raw, folded = snapshot(stores,trial,home,cache)
        issuer = household_for(person)
        household, state = snapshot(stores,trial,issuer,cache)
        ident = mandate_id(person,petition)
        native = [a["grant"] for a in household["record"] if a["kind"]=="mandate" and a.get("grant",{}).get("id")==ident]
        require(len(native) <= 1 and all(matching_grant(g,person,petition) for g in native),
                "Conflicting native household mandate.")
        row["issued"] = bool(native)
        if native:
            require(any(m["id"]==ident and m["holder"]=="author/"+person["agent"] and m["revoked"] is False
                        for m in state["state"]["mandates"]), "Household mandate no longer in force.")
        if has_presentation(raw,folded,person,petition):
            require(native,"Home presentation has no matching household mandate.")
            return {**row,"state":"presented"}
        receipt = public_path(stores/trial,ident)
        try:
            receipt.stat()
        except FileNotFoundError:
            exists = False
        else:
            exists = True
            doc = document(receipt)
            require(native and doc["petition"] == petition and doc["mandate"] == ident and doc["issuer"] == issuer
                    and matches_passport(doc["passport"],person,petition,native[0]["credential"]),
                    "The public grant receipt differs from its mandate.")
        if native:
            try:
                row["handoff"] = "verified" if handoff_verified(person,petition) else "missing"
            except ERRORS:
                row["handoff"] = "unverified"
        if exists or not native:
            office = deferred_office(stores,trial,home,receipt,cache)
            if office:
                return {**row,"state":"receivingOfficeBlocked","office":office}
        if not native:
            return {**row,"state":"awaitingIssuance"}
        if row["handoff"] == "unverified":
            return row
        if row["handoff"] == "missing":
            return {**row,"state":"awaitingHandoff"}
        require(exists,"The private handoff lacks a public issuance receipt.")
        return {**row,"state":"awaitingPresentation"}
    except ERRORS:
        return row


def trial_groups(people):
    groups = {}
    for person in people:
        trial = f"{person['arm']}-{person['replication']}"
        groups.setdefault(trial,[]).append(person)
    return groups


def public_summary(trials, groups):
    """Return only countable states, registered public actors and original home act numbers."""
    result = {"trials":{}, "verifiedOutstanding":0, "states":dict.fromkeys(STATES,0),
              "issued":0,"unissued":0,"unknownIssuance":0,"unverifiedHandoffs":0,"unverifiedTrials":0}
    for trial, members in sorted(groups.items()):
        safe = []
        try:
            reading = trials[trial]
            coverage = reading["coverage"]
            require(coverage in ("verified","partial","unavailable") and isinstance(reading["petitions"],list), "Unknown trial reading.")
            allowed = {(p["agent"],p["community"]) for p in members}
            for r in reading["petitions"]:
                require((r["agent"],r["home"]) in allowed and type(r["act"]) is int and r["act"] > 0 and r["state"] in STATES
                        and (r["issued"] is None or type(r["issued"]) is bool)
                        and r["handoff"] in ("unchecked","verified","missing","unverified"), "Unknown petition reading.")
                allowed.remove((r["agent"],r["home"]))
                safe.append({k:r[k] for k in ("agent","home","act","state","issued","handoff")})
            if coverage=="verified" and any(r["state"]=="unverified" or r["handoff"]=="unverified" for r in safe):
                coverage = "partial"
        except ERRORS:
            safe, coverage = [],"unavailable"
        if coverage != "verified":
            result["unverifiedTrials"] += 1
        result["trials"][trial] = {"coverage":coverage,"petitions":safe}
        for row in safe:
            result["states"][row["state"]] += 1
            result["verifiedOutstanding"] += int(row["state"] not in ("presented","unverified"))
            result["unverifiedHandoffs"] += int(row["handoff"] == "unverified")
            field = "unknownIssuance" if row["issued"] is None else ("issued" if row["issued"] else "unissued")
            result[field] += 1
    result["outstanding"] = result["verifiedOutstanding"] if not result["unverifiedTrials"] else None
    return result


def overview(people, stores, cache):
    groups = trial_groups(people)
    trials = {}
    for trial, members in sorted(groups.items()):
        try:
            compartments, _ = roots(stores)
            require(len({p["agent"] for p in members})==len(members)==25
                    and all(sum(p["community"]==home for p in members)==5 for home in COMMUNITIES)
                    and (stores/trial/"book-two-founding.json").is_file(), "Missing trial founding or roster.")
            if (compartments/trial/"trial-withdrawal.json").is_file():
                from energy_withholding import withheld_trial
                require(withheld_trial(trial,stores,cache), "Unverified trial withdrawal.")
                selection = {}
            else:
                selection = petitions(members, stores=stores, cache=cache)
            by_id = {p["agent"]:p for p in members}
            rows = [classify(by_id[agent],p,stores,cache) for agent,p in sorted(selection.items())]
            trials[trial] = {"coverage":"verified","petitions":rows}
        except ERRORS:
            trials[trial] = {"coverage":"unavailable","petitions":[]}
    return public_summary(trials, groups)
