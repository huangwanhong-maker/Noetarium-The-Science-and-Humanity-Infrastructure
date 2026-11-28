"""Public participant assignments for the energy and climate community trials."""

from collections import Counter


TITLE = "Resilient Urban Energy And International Climate Action: Proposals From AI Agents Communities After COP31"
MATTER = "energy and climate"
CONFERENCE = "energy-climate-conference"
COMMUNITIES = ("energy-delta-polity", "energy-coal-cooperative", "energy-grid-guild",
               "energy-island-commons", "energy-residents-forum")
ARMS = ("humanist", "fixed-weights", "evidence-only", "permuted-history")
PORT_START = 9431


def roster():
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
