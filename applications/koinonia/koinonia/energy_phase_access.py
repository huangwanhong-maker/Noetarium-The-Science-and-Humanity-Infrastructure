"""Private, trial-bound access to Book 2 phase-two inputs.

The custodian allocates discovery_packet() outputs to isolated trial/home files. The
broker reads only the compartment for an authenticated reader. The scorer's stores
are outside both interfaces. This module never issues a credential or closes a phase.

The operator supplies three separate roots: public trial nodes, private compartments,
and the independent verifier's private directory. Only the verifier writes active.json
in the last root. Its closure seal is the verifier's published finding about the
competence and substance of the five recorded declarations. An Archeion seal by
itself proves fixity; the independently held pin and replay both have to agree.

All directory names below are relative to an operator-selected trial. Under
authority, active.json binds {trial, registration, phase, closure}; reader-grants.json
maps SHA-256 digests of fresh phase-two bearer credentials to {actor, home, trial,
registration, phase, closure}. A verifier removes a grant on withdrawal and changes
the active phase on transition. Treat these files as trusted, private configuration.

Under compartments, phase-one-closure.json is an Archeion event following the
registration seal. Its note binds {registration, communities}. Each community
entry records its head {size, root} and its declarations as {n, seal} references.
History arms also bind the canonical digest of discovery/<home>.json, constructed
with discovery_packet(). Fixed-weight arms bind values and the admitted act
committing their canonical digest. An independent reader must verify that each
referenced act actually constitutes its named declaration under the home
constitution before the private release pin can be installed. Name, seal and
record validity alone cannot decide the political substance of that review.
"""

import argparse
from datetime import date, datetime, time, timezone
import hashlib
import json
import math
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "api/python"))
sys.path.insert(0, str(ROOT / "applications/koinonia"))
import koinonia.studies  # noqa: E402,F401  (the energy study's modules by their names)
from science import archive, communities as api
from energy_roster import ARMS, COMMUNITIES, MATTER, roster
from koinonia.behaviour import digest

STUDY = ROOT / "research/experiments/2026-11-28-urban-energy-climate"
DECLARATIONS = {"mechanism", "open terms", "procedural protections", "claims", "exit"}
HISTORY_ARMS = {"humanist", "permuted-history"}
DENIED = "Phase-two evidence unavailable for this reader."


class PhaseUnavailable(ValueError):
    """An operator-visible prerequisite, containing no private evidence."""


def require(condition, message):
    if not condition:
        raise PhaseUnavailable(message)


def document(path):
    try:
        return json.loads(path.read_bytes())
    except (OSError, ValueError):
        raise PhaseUnavailable("Required record missing or unreadable.") from None


def allocation(study, trial):
    raw = (study / "protocol.json").read_bytes()
    plan = json.loads(raw)
    registration = document(study / "registration.json")
    assignments = json.loads(registration["note"])
    require(registration["what"] == "protocol registered" and registration["about"] == plan["id"]
            and archive.seal(archive.GENESIS, registration) == registration["seal"]
            and assignments["plan sha256"] == hashlib.sha256(raw).hexdigest(),
            "Protocol registration does not verify.")
    communities = plan["design"]["communities"]
    require(tuple(communities) == tuple(COMMUNITIES), "Protocol community roster differs.")
    trials = [row for row in assignments["trials"] if f"{row['arm']}-{row['replicate']}" == trial]
    require(len(trials) == 1 and trials[0]["arm"] in ARMS, "Unregistered trial.")
    row = trials[0]
    if row["arm"] == "permuted-history":
        mapping = row["source histories"]
        require(set(mapping) == set(communities) == set(mapping.values())
                and all(home != source for home, source in mapping.items()), "Invalid registered derangement.")
    return row, plan["design"]["t0"], registration["seal"]


def checked_records(records, cutoff):
    cutoff = datetime.fromisoformat(cutoff)
    require(cutoff.tzinfo is not None and isinstance(records, list) and records, "Invalid discovery prefix.")
    identifiers = set()
    for row in records:
        require(isinstance(row, dict) and set(row) == {"id", "date", "source", "grade", "text"}
                and all(isinstance(v, str) and v.strip() for v in row.values()) and row["grade"] == "B"
                and row["id"] not in identifiers, "Unexpected discovery record.")
        # A date-only record is in the released prefix only if its entire stated day is in it.
        day = date.fromisoformat(row["date"])
        require(datetime.combine(day, time(23, 59, 59), timezone.utc) <= cutoff,
                "Discovery prefix extends beyond the registered cutoff.")
        identifiers.add(row["id"])
    return records


def discovery_packet(study, trial, home):
    """Custodian preparation only. Reads the designated discovery prefix, never a scorer file."""
    row, cutoff, registration = allocation(study, trial)
    require(home in COMMUNITIES and row["arm"] in HISTORY_ARMS, "No discovery allocation.")
    source = row.get("source histories", {}).get(home, home)
    shelf = document(study / "discovery-histories.json")
    require(shelf["cutoff"] == cutoff and set(shelf["histories"]) == set(COMMUNITIES), "Discovery shelf differs.")
    return {"trial": trial, "home": home, "source": source, "registration": registration,
            "cutoff": cutoff, "records": checked_records(shelf["histories"][source], cutoff)}


def recorded(ref, record, seals):
    number = ref["n"]
    require(type(number) is int and 1 <= number <= len(record) and ref["seal"] == seals[number - 1],
            "A phase-one declaration is missing its admitted act.")
    return record[number - 1]


class PhaseTwoBroker:
    def __init__(self, trial, *, study, nodes, compartments, authority):
        self.trial = trial
        self.row, self.cutoff, self.registration = allocation(study, trial)
        self.members = {p["agent"]: p for p in roster() if p["arm"] == self.row["arm"]
                        and p["replication"] == self.row["replicate"]}
        self.node = nodes / trial
        self.compartment = compartments / trial
        self.authority = authority / trial

    def closure(self):
        # These verification and decision files have separate custody. Model tools can supply neither.
        active = document(self.authority / "active.json")
        require(active["trial"] == self.trial and active["registration"] == self.registration
                and type(active["phase"]) is int and active["phase"] == 2, "No independent phase-two release.")
        event = document(self.compartment / "phase-one-closure.json")
        require(event["about"] == self.trial and event["what"] == "phase 1 closed"
                and event["seal"] == active["closure"] == archive.seal(self.registration, event),
                "Phase-one closure is missing its independent verification.")
        scope = json.loads(event["note"])
        require(scope["registration"] == self.registration and set(scope["communities"]) == set(COMMUNITIES),
                "Closure does not cover the registered communities.")
        founding = document(self.node / "book-two-founding.json")
        port = next(iter(self.members.values()))["port"]
        require(founding["kind"] == "Book 2 public founding" and founding["scope"] == MATTER
                and founding["url"] == f"http://127.0.0.1:{port}/" and founding["arm"] == self.row["arm"]
                and founding["replicate"] == self.row["replicate"] and founding["registration seal"] == self.registration,
                "Trial node has different founding authority.")
        for home, community in scope["communities"].items():
            self.verify_head(home, community, cutoff=event["when"])
        return active["closure"], scope["communities"]

    def verify_head(self, home, community, *, cutoff=None):
        expected = {"head", "declarations"}
        if "ballot opportunity" in community:
            expected.add("ballot opportunity")
            require(cutoff is not None, "The ballot opportunity has no recorded release time.")
        if self.row["arm"] == "fixed-weights":
            expected.add("fixed weights")
        elif self.row["arm"] in HISTORY_ARMS:
            expected.add("discovery digest")
        require(set(community) == expected, "Phase-one record includes inputs outside this arm.")
        hosted = document(self.node / "communities" / home / "hosted.json")
        n = community["head"]["size"]
        require(hosted["name"] == home and hosted["constitution"]["name"] == home and type(n) is int and 0 < n <= len(hosted["record"])
                and n <= len(hosted["seals"]), "Incomplete phase-one chronicle.")
        record, seals = hosted["record"][:n], hosted["seals"][:n]
        replay = api.run(hosted["constitution"], [], record, seals=seals)
        require(replay.get("replays") is True and replay["head"]["size"] == n
                and replay["head"]["root"] == community["head"]["root"],
                "Phase-one community head does not replay.")
        choices = community["declarations"]
        require(set(choices) == DECLARATIONS, "Required declarations have not been verified.")
        for ref in choices.values():
            recorded(ref, record, seals)
        if "ballot opportunity" in community:
            from energy_ballot import verify_opportunity
            from energy_deliberation import proposals
            frozen = {**hosted, "record": record, "seals": seals}
            members = [person for person in self.members.values() if person["community"] == home]
            names = {"author/" + person["agent"] for person in members}
            matches = [p for p in proposals(frozen, replay, 1, self.row["arm"], self.registration, names)
                       if all(ref == p["ref"] for ref in choices.values())]
            require(len(matches) == 1 and matches[0]["decision"]["passes"] is True and
                    verify_opportunity(frozen, replay, members, matches[0], trial=self.trial, phase=1,
                                       source=self.node.parent.parent / "koinonia-energy-dispatch", cutoff=cutoff,
                                       opportunity=community["ballot opportunity"]), "The recorded ballot opportunity cannot be verified.")
        if self.row["arm"] == "fixed-weights":
            declaration = community.get("fixed weights", {})
            weights = declaration.get("values", {})
            require(isinstance(weights, dict) and weights and all(isinstance(k, str) and k.strip()
                    and type(v) in (float, int) and math.isfinite(v) for k, v in weights.items()),
                    "Fixed weights lack a recorded declaration.")
            act = recorded(declaration["act"], record, seals)
            require(act["fields"].get("digest") == digest(weights), "Fixed weights differ from their recorded commitment.")
        if self.row["arm"] in HISTORY_ARMS:
            require(re.fullmatch(r"[0-9a-f]{64}", community.get("discovery digest", "")),
                    "Approved discovery commitment is missing.")

    def read(self, actor, credential):
        """Participant entry. The host binds actor to the authenticated caller and owns the broker roots."""
        try:
            require(isinstance(credential, str) and re.fullmatch(r"energy-p2\.[A-Za-z0-9_-]{43}", credential), DENIED)
            key = hashlib.sha256(credential.encode()).hexdigest()
            grants = document(self.authority / "reader-grants.json")
            grant = grants.get(key, {})
            home = grant.get("home")
            require(grant.get("actor") == actor and grant.get("trial") == self.trial and grant.get("phase") == 2
                    and grant.get("registration") == self.registration and home in COMMUNITIES
                    and self.members.get(actor, {}).get("community") == home, DENIED)
            seal, communities = self.closure()
            require(grant["closure"] == seal, DENIED)
            output = {"phase": 2, "community": home, "public holding": "common evidence"}
            arm = self.row["arm"]
            if arm == "fixed-weights":
                output["fixed weights"] = communities[home]["fixed weights"]["values"]
            elif arm in HISTORY_ARMS:
                # The participant broker opens exactly one pre-staged private compartment.
                packet = document(self.compartment / "discovery" / (home + ".json"))
                source = self.row.get("source histories", {}).get(home, home)
                require(digest(packet) == communities[home]["discovery digest"]
                        and packet["source"] == source and packet["home"] == home and packet["trial"] == self.trial
                        and packet["registration"] == self.registration and packet["cutoff"] == self.cutoff, DENIED)
                output["discovery records"] = checked_records(packet["records"], self.cutoff)
            # A withdrawal or phase change can arrive while the evidence is being replayed.
            current = document(self.authority / "active.json")
            require(current.get("phase") == 2 and current.get("trial") == self.trial
                    and current.get("closure") == seal and current.get("registration") == self.registration
                    and document(self.authority / "reader-grants.json").get(key) == grant, DENIED)
            return output
        except (OSError, ValueError, TypeError, KeyError, RuntimeError, OverflowError):
            raise PhaseUnavailable(DENIED) from None


def main():
    parser = argparse.ArgumentParser(description="Check a trial's independent phase-two release. Prints only readiness.")
    parser.add_argument("--trial", required=True)
    parser.add_argument("--authority", type=Path, required=True, help="Private directory controlled by the independent verifier")
    parser.add_argument("--compartments", type=Path, required=True, help="Private per-trial evidence directory")
    parser.add_argument("--nodes", type=Path, default=ROOT / "data/cache/koinonia-energy-nodes")
    args = parser.parse_args()
    try:
        broker = PhaseTwoBroker(args.trial, study=STUDY, nodes=args.nodes, authority=args.authority,
                                compartments=args.compartments)
        broker.closure()
    except (OSError, KeyError, ValueError, TypeError, RuntimeError, OverflowError):
        print("Phase two is closed or the trial evidence cannot be verified.")
        return 1
    print("Phase-two closure and community heads verified.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
