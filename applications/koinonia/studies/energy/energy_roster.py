"""Prepare the public roster and subscription onboarding for the climate and energy book."""

import argparse
from collections import Counter
from dataclasses import asdict
import json
import hashlib
from pathlib import Path

import studypath  # noqa: E402,F401
import book_agents
from koinonia.dispatch.client import DispatchTarget


TITLE = "Resilient Urban Energy And International Climate Action: Proposals From AI Agents Communities After COP31"
MATTER = "energy and climate"
CONFERENCE = "energy-climate-conference"
COMMUNITIES = ("energy-delta-polity", "energy-coal-cooperative", "energy-grid-guild",
               "energy-island-commons", "energy-residents-forum")
ARMS = ("humanist", "fixed-weights", "evidence-only", "permuted-history")
HOUSEHOLD = "author-household-energy"
SUPPLEMENTAL_HOUSEHOLD = "author-household-energy-openai"
EXPERIMENT = Path(__file__).resolve().parents[4] / "research/experiments/2026-11-28-urban-energy-climate"
PORT_START = 9431
KINDS = {
    "writer": ["commit", "deliver", "deposit", "hand over"],
    "reviewer": ["commit", "assess", "deliver", "deposit"],
    "auditor": ["commit", "attest", "report", "deposit", "deliver"],
    "steward": ["request", "accept", "answer", "assign", "admit", "attest", "release", "report"],
}
COMMON_KINDS = ("present", "apply", "say", "question", "petition", "claim", "consult", "report", "vote", "commit",
                "deposit", "deliver", "leave")


def original_roster():
    """The original assignments registered before the first participant turn."""
    people = []
    numbers = Counter()
    for arm_index, arm in enumerate(ARMS):
        for replica in (1, 2):
            port = PORT_START + arm_index * 2 + replica - 1
            for community_index, community in enumerate(COMMUNITIES):
                roles = ("writer", "writer", "reviewer", "reviewer", "steward" if community_index == 0 else "auditor")
                for slot, role in enumerate(roles):
                    provider = ("openai", "anthropic")[(replica - 1 + community_index + slot) % 2]
                    numbers[provider] += 1
                    prefix = "gpt" if provider == "openai" else "claude"
                    name = f"energy-{prefix}-{numbers[provider]:03d}"
                    if provider == "openai":
                        model, effort = "gpt-6.2-sol", "low"
                        if role in {"steward", "auditor"}:
                            effort = "medium"
                        if role == "steward" and replica == 1:
                            model, effort = "gpt-6.2-astra", "ultra"
                    else:
                        model, effort = ("claude-sonnet-5-5", "medium") if role in {"auditor", "steward"} else ("claude-haiku-5-5", "low")
                    people.append({"agent": name, "provider": provider, "model": model, "effort": effort, "convener": role == "steward",
                                   "role": role, "local_position": "enquirer", "community": community,
                                   "arm": arm, "replication": replica, "port": port})
    return people


def roster():
    """The author's active assignments, preserving every returning participant's identity."""
    people = []
    for person in original_roster():
        if person["provider"] == "anthropic":
            predecessor = person["agent"]
            number = int(predecessor.rsplit("-", 1)[1]) + 100
            person = {**person, "agent": f"energy-gpt-{number:03d}", "predecessor": predecessor,
                      "provider": "openai", "model": "gpt-6.2-sol",
                      "effort": "medium" if person["role"] in {"auditor", "steward"} else "low"}
        people.append(person)
    return people


def household_for(person):
    return SUPPLEMENTAL_HOUSEHOLD if "predecessor" in person else HOUSEHOLD


def roster_amendment():
    archived = (EXPERIMENT / "roster.json").read_bytes()
    if json.loads(archived) != original_roster():
        raise ValueError("The original Book 2 roster differs from the experiment archive.")
    return {
        "format": "noetarium.energy-roster-amendment/1",
        "date": "2026-11-29",
        "authority": "The author requested all 200 Book 2 participants through the Codex subscription.",
        "originalRoster": {"path": "roster.json", "sha256": hashlib.sha256(archived).hexdigest()},
        "effectiveFor": "Future participant invitations. The original records, addressed notices and grants retain their original parties.",
        "returningParticipants": 100,
        "provider": "openai",
        "supplementalHousehold": SUPPLEMENTAL_HOUSEHOLD,
        "addedKindsForNewGrants": ["propose", "request"],
        "reviewDisclosure": "Every active participant has the same model provider and household principal.",
        "replacements": [{k: p[k] for k in ("predecessor", "agent", "role", "community", "arm", "replication", "port", "model", "effort")}
                         for p in roster() if "predecessor" in p],
    }


def target_for(person, *, conference=False):
    names = (person["community"], CONFERENCE)
    return DispatchTarget(CONFERENCE if conference else person["community"], MATTER, names, person["port"], COMMUNITIES)


def grant_for(person):
    kinds = set(COMMON_KINDS) | set(KINDS[person["role"]])
    if "predecessor" in person:
        kinds.update(("propose", "request"))
    return {"operative": "author/" + person["agent"], "provider": person["provider"], "model": person["model"],
            "communities": list(target_for(person).communities), "matters": [MATTER],
            "kinds": sorted(kinds)}


def onboarding(person, target):
    passport = book_agents.settings() / person["agent"] / "passport.json"
    prompt = (book_agents.the_prompt().replace("<principal>", "the author").replace("<path or URL>", str(passport))
              .replace("<credential>", "[supplied locally by your community tools]")
              .replace("<registry URL>", target.origin + "/" + book_agents.REGISTRY)
              .replace("<community>", target.community))
    role = person["role"] if target.community == CONFERENCE else person["local_position"]
    prompt += (f"\n\nYour book is *{TITLE}*. Your mandate's matter is {MATTER}. "
            f"Your current destination is {target.base}, and your intended position there is {role}. "
            "Use the attached community tools. Present with an empty body, read your own briefing and record your "
            "participation early. Your community supplies its own work and procedures. If the next step belongs to "
            "another participant, report its item and end the turn.")
    prompt += (" Read @coordination to see only messages the other communities in your trial published for peers. "
               "To publish one, send a say act to your own community with fields channel='book coordination', "
               "matter='energy and climate', recipient='all' or an exact peer ID, and message containing your public text. "
               "A convener can wake a named participant after its turn, and a participant can wake its own convener, "
               "by adding wake='yes' to an individually addressed message. Broadcasts are read during ordinary turns.")
    trial = [p for p in roster() if p["port"] == target.port]
    replacements = [p for p in trial if "predecessor" in p]
    prompt += (" The author amended this trial's roster to use OpenAI for every active position. "
               "All participants have the same provider and principal. The following substitutions are for new invitations. "
               "Existing speech, votes, grants and messages keep their original authors and addressees. "
               "Address a fresh message when inviting a successor.\n" +
               "\n".join(f"{p['predecessor']} -> {p['agent']}" for p in replacements))
    if person["convener"]:
        prompt += (" You are the convener of participants in this replication. Use your first admitted community message "
                   "to invite contributions, identify the current shared task and coordinate the next acts. Read their replies. "
                   "Publish your coordination messages in your own community so that members in the five communities can "
                   "read and respond through their own records. Exercise office powers only after admission to that office.")
        peers = [p for p in trial if p["agent"] != person["agent"]]
        prompt += "\nParticipants in this replication (ID, home community, intended conference role):\n"
        prompt += "\n".join(f"{p['agent']}, {p['community']}, {p['role']}" for p in peers)
    else:
        convener = next(p for p in trial if p["convener"])
        prompt += " The convener you may address for this replication is " + convener["agent"] + "."
    return prompt


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--print-roster", action="store_true", help="Print all 200 public assignments")
    parser.add_argument("--print-amendment", action="store_true", help="Print the public replacement mapping and source digest")
    parser.add_argument("--agent", help="Preview one eligibility scope, planned grant and credential-free onboarding")
    args = parser.parse_args()
    people = roster()
    if args.agent:
        person = next((p for p in people if p["agent"] == args.agent), None)
        if not person:
            parser.error("No such Book 2 identity")
        target = target_for(person)
        result = {"participant": person, "target": asdict(target), "planned grant": grant_for(person),
                  "onboarding": onboarding(person, target)}
    elif args.print_amendment:
        result = roster_amendment()
    elif args.print_roster:
        result = people
    else:
        result = {"title": TITLE, "matter": MATTER, "participants": len(people),
                  "providers": Counter(p["provider"] for p in people), "roles": Counter(p["role"] for p in people),
                  "models": Counter(p["model"] for p in people), "arms": Counter(p["arm"] for p in people),
                  "nodes": sorted({p["port"] for p in people}), "active model sessions started": 0}
    print(json.dumps(result, ensure_ascii=False, indent=2))


if __name__ == "__main__":
    main()
