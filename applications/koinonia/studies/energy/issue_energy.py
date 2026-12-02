"""Issue each active Book 2 participant a scoped passport at its declared trial household."""

import argparse
from collections import defaultdict
import hashlib
import http.client
import json
from pathlib import Path
import tempfile

import studypath  # noqa: E402,F401
import book_agents
from dispatch_energy import private_preflight, read_node, trial_store, verify_node
from energy_roster import ARMS, HOUSEHOLD, grant_for, household_for, onboarding, original_roster, roster, target_for
from koinonia.dispatch_waits import dispatcher_locks


def post(target, path, body, credential=None):
    connection = http.client.HTTPConnection("127.0.0.1", target.port, timeout=180)
    headers = {"Content-Type": "application/json", "Accept": "application/json"}
    if credential:
        headers["Authorization"] = "Bearer " + credential
    try:
        connection.request("POST", path, body=json.dumps(body).encode("utf-8"), headers=headers)
        response = connection.getresponse()
        raw = response.read()
        if response.status not in (200, 201):
            raise ValueError(f"The Book 2 node refused {path} with HTTP {response.status}.")
        return json.loads(raw)
    finally:
        connection.close()


def grant_id(person):
    return "book-two-" + person["agent"]


def save_issued(person, response, under):
    target = target_for(person)
    passport = response["passport"]
    credential = response["credential"]
    grant = passport["mandate"]
    expected = grant_for(person)
    if (response.get("admitted") is not True or response.get("mandate") != grant_id(person)
            or passport["issuer"]["community"] != household_for(person) or passport["issuer"]["node"].rstrip("/") != target.origin
            or passport["holder"]["id"] != expected["operative"] or passport["holder"].get("provider") != person["provider"]
            or passport["holder"].get("controller") != "author" or passport["holder"].get("model") != person["model"]
            or grant.get("principal") != "author" or grant.get("holder") != expected["operative"]
            or grant.get("id") != grant_id(person) or grant.get("matters") != expected["matters"]
            or set(grant.get("communities") or ()) != set(expected["communities"]) or set(grant["kinds"]) != set(expected["kinds"])
            or not credential or hashlib.sha256(credential.encode()).hexdigest() != grant["credential"]):
        raise ValueError("The returned passport or credential differs from the approved Book 2 issuance.")
    folder = under / person["agent"]
    if folder.exists():
        raise ValueError("Private identity directory already exists; reconcile it before issuance.")
    # The complete pair becomes visible in one directory rename. Never overwrite a prior credential.
    with tempfile.TemporaryDirectory(dir=under) as tmp:
        pair = Path(tmp) / "pair"
        pair.mkdir()
        (pair / "passport.json").write_text(json.dumps(passport, ensure_ascii=False, indent=2), encoding="utf-8")
        prompt = onboarding(person, target).replace("[supplied locally by your community tools]", credential)
        (pair / "prompt.txt").write_text(prompt + "\n", encoding="utf-8")
        pair.rename(folder)


def issue_trial(people, under):
    """Check the full declared membership before issuing or resuming one household."""
    target = target_for(people[0])
    home = household_for(people[0])
    declared = {p["agent"]: p for p in roster() if p["port"] == target.port and household_for(p) == home}
    if len(people) != len(declared) or {p["agent"]: p for p in people} != declared:
        raise ValueError("Issuance requires the complete active roster of a single trial household.")
    verify_node(people[0], target)
    named = [dict(id="author/" + p["agent"], provider=p["provider"]) for p in people]
    hosted = {c["name"] for c in read_node(target, "/.well-known/noetarium.json")["communities"]}
    if home not in hosted:
        post(target, "/api/node/households", {"person": "author", "operatives": named, "name": home})
    # Public acts omit the grant on a mandate. Compare the operator's actual household record
    # with its live public seals before deciding whether issuance may safely be retried.
    hosted_file = trial_store(people[0]) / "communities" / home / "hosted.json"
    saved = json.loads(hosted_file.read_bytes())
    acts = saved["record"]
    live = read_node(target, f"/c/{home}/acts?after=0")["acts"]
    if [a["seal"] for a in live] != saved["seals"] or len(acts) != len(live):
        raise ValueError("The live household and the issuing record disagree.")
    admitted = {a["fields"].get("whom") for a in acts if a["kind"] == "admit" and a["fields"].get("position") == "agent"}
    expected = {p["id"] for p in named}
    historic = {"author/" + p["agent"] for p in original_roster() if p["port"] == target.port}
    if admitted != expected and not (home == HOUSEHOLD and admitted == historic):
        raise ValueError("The household membership differs from its declared trial roster.")
    grants = {a["grant"]["id"]: a["grant"] for a in acts if a["kind"] == "mandate" and a.get("grant")}
    revoked = {a["fields"].get("which") for a in acts if a["kind"] == "revoke"}
    need = []
    for p in people:
        holder = "author/" + p["agent"]
        prior = [g for g in grants.values() if g["holder"] == holder]
        supplements = [g for g in prior if g["id"].startswith("energy-p3-")]
        if supplements:
            from energy_sponsor_passport import historical_grant
            if not all(historical_grant(trial_store(p),p,g) for g in supplements):
                raise ValueError("A supplemental grant lacks a verified home petition.")
            prior = [g for g in prior if g not in supplements]
        private = under / p["agent"]
        if not prior and not private.exists() and not supplements:
            need.append(p)
        elif (len(prior) == 1 and prior[0]["id"] == grant_id(p) and prior[0]["id"] not in revoked
              and private.is_dir()):
            passport = private_preflight(p, under, target_for(p))
            if prior[0]["credential"] != passport["mandate"]["credential"]:
                raise ValueError("The household grant and the saved credential differ.")
        else:
            raise ValueError(f"An existing grant or private file for {p['agent']} needs reconciliation.")
    if need:
        credential = post(target, "/api/node/principal", {"home": home, "person": "author"})["credential"]
        for p in need:
            body = {**grant_for(p), "id": grant_id(p), "label": p["agent"]}
            answer = post(target, f"/c/{home}/passports", body, credential)
            save_issued(p, answer, under)
    return len(need)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--issue", action="store_true", help="Write real households, mandates and private credential pairs")
    parser.add_argument("--arm", choices=ARMS)
    parser.add_argument("--replication", type=int, choices=(1, 2))
    args = parser.parse_args()
    groups = defaultdict(list)
    for p in roster():
        if (not args.arm or p["arm"] == args.arm) and (not args.replication or p["replication"] == args.replication):
            groups[(p["arm"], p["replication"], household_for(p))].append(p)
    for (arm, replication, home), people in groups.items():
        under = book_agents.settings()
        if args.issue:
            under.mkdir(parents=True, exist_ok=True)
            with dispatcher_locks(under, [f"book-two-issuance-{people[0]['port']}"]):
                count = issue_trial(people, under)
        else:
            count = 0
        print(json.dumps({"arm": arm, "replication": replication, "port": people[0]["port"],
                          "household": home, "agents": len(people), "issued": count, "mode": "issue" if args.issue else "plan"}), flush=True)


if __name__ == "__main__":
    main()
