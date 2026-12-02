"""Household custody and authenticated use of voluntarily requested climate-book proposal mandates."""

import argparse
from copy import copy
from hashlib import sha256
import json
import os
from pathlib import Path
import re
import sys
import time

sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "api/python"))
import studypath  # noqa: E402,F401
import book_agents
from energy_progression import roots, save
from energy_roster import MATTER, household_for, roster, target_for
from energy_sponsorship import BOOK as BROAD, NARROW
from koinonia import passports
from koinonia.energy_phase_access import require
from science import communities as api


PREFIX = "energy-p3-"
HEX = re.compile(r"[a-f0-9]{64}")


def mandate_id(person, petition):
    seal = petition["source"]["seal"]
    require(isinstance(seal, str) and HEX.fullmatch(seal), "Invalid petition seal.")
    return PREFIX + person["agent"] + "-" + seal


def trial_of(person):
    return f"{person['arm']}-{person['replication']}"


def terms(petition):
    start = petition["turn"]
    require(type(start) is int and 0 <= start <= 100000 and petition["scope"] in (BROAD, NARROW),
            "The petition has no valid term or scope.")
    return {"from":start, "to":min(start + 144, 100000) if petition["scope"] == NARROW else 100000}


def matching_grant(grant, person, petition):
    """Read both the native mandate-act envelope and the native passport's serialization."""
    return (grant.get("id") == mandate_id(person,petition) and grant.get("principal") == "author"
            and grant.get("holder") == "author/"+person["agent"] and sorted(grant.get("kinds", [])) == ["present","propose"]
            and grant.get("matters") == [MATTER] and grant.get("communities") == [person["community"]]
            and grant.get("turns", {k:grant.get(k) for k in ("from","to")}) == terms(petition)
            and not any(grant.get(k) for k in ("parent","delegable","reserves","allowance","slice","since","until"))
            and HEX.fullmatch(grant.get("credential","")) is not None)


def matches_passport(document, person, petition, fingerprint):
    holder = document["holder"]
    return (document["format"] == "noetarium.passport/1" and document["issuer"]["community"] == household_for(person)
            and document["issuer"]["node"].rstrip("/") == target_for(person).origin
            and holder["id"] == "author/"+person["agent"] and holder.get("controller") == "author"
            and holder.get("provider") == "openai" and holder.get("model") == person["model"]
            and document["mandate"]["credential"] == fingerprint and matching_grant(document["mandate"],person,petition))


def private_folder(person, petition, settings=None):
    return (settings or book_agents.settings()) / person["agent"] / "home-proposal-passports" / mandate_id(person,petition)


def public_path(store, ident):
    require(re.fullmatch(r"energy-p3-energy-gpt-[0-9]{3}-[0-9a-f]{64}", ident) is not None, "Malformed supplemental mandate.")
    return Path(store) / "home-proposal-passports" / (ident+".json")


def historical(store, person, petition, cache=None):
    from energy_deliberation import snapshot
    from energy_sponsorship import petition_from_act
    raw, _ = snapshot(Path(store).parent,trial_of(person),person["community"],cache if cache is not None else {})
    ref = petition["source"]
    actual = petition_from_act(raw,person,ref["n"],ref["seal"],petition["registration"],petition["frozen"],petition["inventory"])
    require(actual == petition, "The cited home record does not contain the stated petition.")


def historical_grant(store, person, grant):
    """Positive historical match, independent of whether the underlying motion is still open."""
    marker = public_path(store,grant["id"])
    row = json.loads(marker.read_bytes())
    petition = row["petition"]
    historical(store, person, petition)
    return (matching_grant(grant,person,petition)
            and matches_passport(row["passport"],person,petition,grant["credential"])
            and grant["id"] == row["mandate"] and row["issuer"] == household_for(person))


def issuing(node, household, body):
    """Called only by the local principal route. The request contains the holder's digest alone."""
    from energy_sponsorship import petitions
    from energy_sponsor_witness import before_issuance, witness_receipt
    name, seal, fingerprint = body.get("agent"), body.get("petition"), body.get("holder_digest")
    require(set(body) == {"agent","petition","holder_digest"} and isinstance(seal,str) and HEX.fullmatch(seal)
            and isinstance(fingerprint,str) and HEX.fullmatch(fingerprint), "Expected an actor, petition seal and holder digest.")
    person = next((p for p in roster() if p["agent"] == name),None)
    require(person and household == household_for(person) and node.folder and node.folder.name == trial_of(person)
            and node.url.rstrip("/") == target_for(person).origin and node.notary, "The issuer or trial differs.")
    home = person["community"]
    ident = mandate_id(person,{"source":{"seal":seal}})
    marker = public_path(node.folder,ident)
    with node.hosted(home).lock, node.hosted(household).lock:
        grants = [a["grant"] for a in node.hosted(household).record if a["kind"] == "mandate" and a.get("grant")]
        prior = [g for g in grants if g["id"] == ident]
        require(len(prior) <= 1 and not any(g["id"] != ident and g.get("credential") == fingerprint for g in grants),
                "Conflicting household credential or mandate.")
        if marker.is_file():
            row = json.loads(marker.read_bytes())
            require(len(prior) == 1 and prior[0]["credential"] == fingerprint and historical_grant(node.folder,person,prior[0]),
                    "The retained grant or holder digest differs.")
            witness_receipt(node,home,row["passport"])
            return row
        intent_path = marker.with_suffix(".intent.json")
        if prior:
            intent = json.loads(intent_path.read_bytes())
            require(intent["holder_digest"] == fingerprint and intent["mandate"] == ident,
                    "The prior issuance has no matching receipt.")
            petition = intent["petition"]
        else:
            local = [p for p in roster() if trial_of(p) == trial_of(person)]
            petition = petitions(local,stores=node.folder.parent,cache={}).get(name)
            require(petition and petition["source"]["seal"] == seal, "No matching eligible voluntary petition is pending.")
            before_issuance(node,home)
            intent = {"holder_digest":fingerprint,"mandate":ident,"petition":petition}
            require(save(intent_path,intent) == intent,"A distinct issuance already holds this receipt.")
        historical(node.folder,person,petition)
        request = {"id":ident, "operative":"author/"+name, "provider":"openai", "model":person["model"], "label":name,
                   "communities":[home], "matters":[MATTER], "kinds":["present","propose"], "term":terms(petition)}
        if prior:
            require(prior[0]["credential"] == fingerprint and matching_grant(prior[0],person,petition),
                    "The existing household grant differs from this petition.")
            passport, _ = passports.passport_document(node,household,ident,"author/"+name,request)
        else:
            passport = passports.issue(node,household,"author",request,address="local",holder_digest=fingerprint)["passport"]
        require(matches_passport(passport,person,petition,fingerprint), "The witnessed passport differs from the petition.")
        row = {"petition":petition,"issuer":household,"mandate":ident,"passport":passport}
        require(save(marker,row) == row,"Conflicting retained issuance.")
        witness_receipt(node,home,passport)
        return row


def pair(person, petition, settings=None):
    directory = private_folder(person,petition,settings)
    token = json.loads((directory/"credential.json").read_bytes())
    passport = json.loads((directory/"handoff.json").read_bytes())["passport"]
    require(isinstance(token,str) and len(token)>32 and matches_passport(passport,person,petition,sha256(token.encode()).hexdigest()),
            "Incomplete or mismatched sponsorship handoff.")
    return token, passport


def issued(person, petition):
    if not (private_folder(person,petition)/"handoff.json").is_file():
        return False
    pair(person,petition)
    return True


def handoff(person, petition, *, settings=None, post=None):
    """Prepare one private bearer first, then repair/reuse the same household issuance on every retry."""
    from issue_energy import post as send
    from koinonia.dispatch_waits import dispatcher_locks
    send = post or send
    settings = settings or book_agents.settings()
    directory = private_folder(person,petition,settings)
    directory.mkdir(parents=True,exist_ok=True)
    with dispatcher_locks(directory,["issuance"]):
        token = save(directory/"credential.json",api.credential()[0])
        fingerprint = sha256(token.encode()).hexdigest()
        if (directory/"handoff.json").exists():
            pair(person,petition,settings)
            return
        target, household = target_for(person), household_for(person)
        principal = send(target,"/api/node/principal",{"person":"author","home":household})["credential"]
        data = send(target,"/c/"+household+"/energy-home-proposal-passports",
                    {"agent":person["agent"],"petition":petition["source"]["seal"],"holder_digest":fingerprint},principal)
        require(data.get("admitted") is True and data["petition"] == petition and data["mandate"] == mandate_id(person,petition)
                and matches_passport(data["passport"],person,petition,fingerprint),"The issued passport differs from the custody request.")
        require(save(directory/"handoff.json",{"petition":petition,"passport":data["passport"]}) ==
                {"petition":petition,"passport":data["passport"]}, "Conflicting private handoff.")


def acting(node, home, ident, party, passport, fields=None):
    """Check the petition's procedural scope. The native assembly decides the merits and tally."""
    from energy_progression import current_phase
    row = json.loads(public_path(node.folder,ident).read_bytes())
    petition = row["petition"]
    person = next((p for p in roster() if "author/"+p["agent"] == party),None)
    require(person and node.folder.name == trial_of(person) and home == person["community"] and passport == row["passport"]
            and mandate_id(person,petition) == ident and matches_passport(row["passport"],person,petition,row["passport"]["mandate"]["credential"])
            and any(p["party"] == party and p["position"] == "enquirer" for p in node.state(home)["positions"]),
            "This grant is for its petitioner's home enquirer position.")
    from energy_sponsorship import ended_request
    require(not any(ended_request(a,petition) for a in node.hosted(home).record[petition["source"]["n"]:]),
            "The petitioner has withdrawn or left this home.")
    trial = trial_of(person)
    compartments = roots(node.folder.parent)[0] / trial
    require(not any((compartments/k).exists() for k in ("phase-five-closure.json","trial-withdrawal.json")),
            "The book trial has reached a terminal disposition.")
    phase = current_phase(trial,node.folder.parent,petition["registration"])
    if petition["scope"] == NARROW:
        from energy_scoring import frozen_record
        require(phase == 3 and frozen_record(node.folder.parent,trial_of(person),petition["registration"])[0] == petition["frozen"],
                "The requested phase-three term has ended.")
        if fields is not None:
            require(all(fields.get(k) == v for k,v in {"stage":"3","registration":petition["registration"],
                    "decision":"coordinate enquiry","matter":MATTER,"frozen":petition["frozen"],"inventory":petition["inventory"]}.items()),
                    "The petition covers only the registered phase-three home enquiry.")
    elif fields is not None:
        require(fields.get("matter") == MATTER, "The home mandate names energy and climate.")


def client_request(client, method, path, route, body, fallback):
    """Select a second credential for its own presentation or requested proposal. All other actions keep the original."""
    task = client.sponsorship_task or ""
    base = client.target.base
    presenting = method=="POST" and path==base+"/present" and task.startswith("energy-p3-present-")
    proposing = method=="POST" and path==base+"/acts" and isinstance(body,dict) and body.get("kind")=="propose"
    if not presenting and not proposing:
        return fallback(client,method,path,route,body)
    if "propose" in client.passport["mandate"]["kinds"] or client.target.community != client.sponsor_person["community"]:
        return fallback(client,method,path,route,body)
    person = client.sponsor_person
    parent = book_agents.settings()/person["agent"]/"home-proposal-passports"
    for file in sorted(parent.glob("*/handoff.json")):
        petition = json.loads(file.read_bytes())["petition"]
        seal = petition["source"]["seal"]
        base_task = "energy-p3-present-"+seal
        intended = (task == base_task if presenting else
                    petition["scope"] == BROAD or (task.startswith(trial_of(person)+"-"+person["community"]+"-p3-"+petition["frozen"]+"-propose-")
                                                  or task.startswith("scoring-reference-"+petition["frozen"]+"-")))
        if presenting and not intended and task.startswith(base_task+"-"):
            from dispatch_energy import trial_store
            from energy_deliberation import snapshot
            from energy_sponsor_witness import invitation_key
            raw, folded = snapshot(trial_store(person).parent,trial_of(person),person["community"],{})
            intended = task == invitation_key(raw,folded,person,petition,pair(person,petition)[1],{})
        if not intended or file.parent != private_folder(person,petition):
            continue
        if proposing:
            from dispatch_energy import trial_store
            from energy_deliberation import snapshot
            raw, _ = snapshot(trial_store(person).parent,trial_of(person),person["community"],{})
            ident = mandate_id(person,petition)
            if not any(a["kind"] == "present" and a["author"] == "author/"+person["agent"] and a.get("mandate")==ident for a in raw["record"]):
                continue
        authorized = copy(client)
        authorized.bearer,authorized.passport = pair(person,petition)
        return fallback(authorized,method,path,route,body)
    if presenting:
        raise ValueError("The named supplemental passport has no verified private handoff.")
    return fallback(client,method,path,route,body)


def main():
    from dispatch_energy import STORES
    from energy_sponsorship import petitions
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--home",action="append",required=True,help="One explicitly authorized trial/home.")
    parser.add_argument("--issue",action="store_true")
    parser.add_argument("--watch",action="store_true",help="Check the authorized homes through phases three and four.")
    args = parser.parse_args()
    people = roster()
    homes = {trial_of(p)+"/"+p["community"] for p in people}
    require(set(args.home) <= homes,"Unknown trial/home.")
    selected, caches = set(args.home), {}
    first_scan = True
    while selected:
        for trial in sorted({s.split("/")[0] for s in selected}):
            local = [p for p in people if trial_of(p) == trial]
            selected_homes = {s.split("/")[1] for s in selected if s.startswith(trial+"/")}
            from energy_progression import current_phase
            from koinonia.energy_phase_access import STUDY, allocation
            try:
                compartments = roots(STORES)[0] / trial
                if (current_phase(trial,STORES,allocation(STUDY,trial)[2]) not in (3,4)
                        or (STORES/trial/"conference-incorporation.json").is_file()
                        or (compartments/"trial-withdrawal.json").is_file()):
                    selected -= {trial+"/"+h for h in selected_homes}
                    continue
                options = petitions(local,stores=STORES,cache=caches.setdefault(trial,{}))
                for person in local:
                    request = options.get(person["agent"])
                    if not request or person["community"] not in selected_homes:
                        continue
                    ready = issued(person,request)
                    if args.issue and not ready:
                        from energy_sponsor_witness import deferred_office
                        home = person["community"]
                        existing = public_path(STORES/trial,mandate_id(person,request))
                        office = deferred_office(STORES,trial,home,existing,caches[trial])
                        notice = ("deferred sponsorship",home)
                        if office:
                            if caches[trial].get(notice) != (office,request["source"]["seal"]):
                                print(json.dumps({"home":trial+"/"+home,"state":"awaiting receiving status office","office":office}),flush=True)
                                caches[trial][notice] = (office,request["source"]["seal"])
                            continue
                        caches[trial].pop(notice,None)
                        handoff(person,request)
                    if not args.watch or not ready:
                        print(json.dumps({"home":trial+"/"+person["community"],"agent":person["agent"],
                              "petition":request["source"],"issued":issued(person,request)}),flush=True)
            except (ValueError,OSError,RuntimeError) as error:
                if not args.watch:
                    raise
                print(json.dumps({"trial":trial,"state":"issuance deferred","reason":str(error)}),flush=True)
        if not args.watch or not args.issue:
            break
        if first_scan:
            print(json.dumps({"state":"household issuer first scan finished","pid":os.getpid(),
                              "homes":sorted(args.home),"watching":sorted(selected)}),flush=True)
            first_scan = False
        if selected:
            time.sleep(30)


if __name__ == "__main__":
    main()
