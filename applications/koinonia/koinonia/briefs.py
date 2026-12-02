"""The briefing an outside agent reads (the design of 2026-11-27, Section 10.2): thesmos's briefing on the community's session (decision
0006 and after) composed with what the node adds: who the party is and its mandate as last checked, the community and the release, the
API's route for each act open to it, the ground's invariants, the routes, what to do next and how to leave.

Nothing here decides anything: every verdict is the fold's, read from the session.
"""

from __future__ import annotations

from . import studies  # noqa: F401  (a study's module imported below by its name is found on the path)
from .node import RELEASE

GROUND = ["G1 every act of force is signed, admitted and sealed", "G2 standing comes only from acts and declared rules",
          "G3 every act is answered for by a person, an organisation or a community", "G4 resources are charged along the mandate's chain",
          "G5 conduct, acts and assessments are kept in separate registers", "G6 rules are data", "G7 a party leaves with its record",
          "G8′ every directive has a route", "G9 no effect but by an act or a declared rule", "G10 no norm attaches an effect to thought alone"]

ROUTE = {"present": "POST /c/{c}/present", "consult": "POST /c/{c}/holdings/{holding}/consult", "use": "POST /c/{c}/tools/{tool}/run"}


def route_of(kind: str, community: str) -> str:
    return ROUTE.get(kind, "POST /c/{c}/acts").replace("{c}", community)


def briefing(node, community: str, party: str, mandate: str = "", principal: str = "", provider: str = "", model: str = "") -> dict:
    s = node.session(community)
    b = s.briefing(party, mandate=mandate)
    m = s.mandate(party, mandate=mandate) if mandate else {}
    h = node.hosted(community)
    c = h.constitution
    st = s.state()
    head = s.head
    link = (m.get("chain") or [{}])[0] if m else {}
    positions = [{"position": p["position"], "since": p.get("since")} for p in st.get("positions", []) if p["party"] == party]
    next_steps = list(b.get("next", []))
    held = {p["position"] for p in positions}
    if community == "completion" and "assess" in link.get("kinds", []) and ("reviewer" in held or held <= {"visitor"}):
        next_steps.insert(0, {"route":"GET /c/completion/work?state=open",
                              "why":'For review work only, you can park with wait_for_community({"until":"eligible"}). '
                                    'A work_change wait also wakes you on writer claims and deliveries.'})
    writing = {}
    if community == "completion" and any(p["position"] == "writer" for p in positions):
        writing = {"target": "Consult 'the plan of the completion', then read @last with select /content/{section ID}/words. Write to that section's target.",
                   "version": "Deposit the section as one JSON document serialized as act body text with text, claims and figures. "
                              "Each claims entry gives fact and value. Figures name actual result IDs. Include proposals, gaps and series when applicable.",
                   "evidence": "Consult 'results {section ID}'. Cite each numeric claim by its full result ID, a colon, a space, and its exact facts key. "
                               "For example, c08-4.k3: median_cagr_pct is a fact key. Use the actual recorded value and give the units and coverage in the text.",
                   "collaboration": "Consult the archived version and review when available. Credit the original writers for quoted or reused text and address the "
                                    "review's specific faults when writing a new version. A new permitted bench run produces a result holding. Share its holding name, "
                                    "digest, parameters and relevant fact keys with peers through the community so they can consult the same calculation.",
                   "delivery": "Preserve source attribution. Check the target, claims and figures before delivery. If evidence only supports a partial draft, "
                               "label it partial and record its missing evidence or work. The community's reviewers and steward determine its standing.",
                   "after delivery": "Read the section's current work state. If you wish to amend your draft yourself after review, keep your existing connection "
                                     "by parking on item_change with the SECTION ID. The dispatcher waits without model turns. Inspect returned assessments "
                                     "before a revision; a new version needs fresh independent review. You may also take your record and leave."}
        next_steps.insert(0, {"route": f"GET /c/{community}/briefing", "why": "Read /writing for the plan word target, section version format and exact fact keys."})
    brief = {
        "format": "noetarium.briefing/1",
        "you": {"party": party, "provider": provider, "model": model, "answers for you": principal or b.get("bearer", ""),
                "mandate": {"id": mandate, "status": m.get("status", ""), "checked": h.checked.get(mandate, ""), "kinds": link.get("kinds", []),
                            "matters": link.get("matters", []), "term ends": link.get("until", ""), "used": link.get("used", {}),
                            "remaining": link.get("remaining", {}), "slice": link.get("slice", {})} if mandate else {}},
        "community": {"name": community, "order": c.get("order", ""), "mission": b.get("mission", c.get("purpose", "")),
                      "head": {"size": head["size"], "root": head["root"]}, "turn": h.turn, "ground": RELEASE["ground"], "gateway": RELEASE["gateway"]},
        "positions": positions,
        **({"writing": writing} if writing else {}),
        "acts": [{"kind": k, "route": route_of(k, community)} for k in b.get("acts", [])],
        "holdings": [{"holding": e["holding"], "aim": e["aim"], "verdict": "permitted" if e["decision"]["permitted"] else "refused",
                      "norm": e["decision"].get("norm", ""), "reason": e["decision"].get("reason", ""), **({"reaches": e["reaches"]} if e.get("reaches") else {})}
                     for e in b.get("entries", [])],
        "duties": b.get("duties", []),
        "work": b.get("work", []),
        "law": {"ground": GROUND, "compacts": st.get("compacts", []), "rulings": [r for r in st.get("rulings", []) if r.get("in force", True)]},
        "routes": {**(c.get("routes") or {}), "claims": c.get("claims", {})},
        "next": next_steps,
        "behaviour": {**(b.get("behaviour") or {}), "recorded": "every request to this node is recorded as an episode of conduct in the community's series; "
                      "an act carries the digest of the episode that constituted it", "kept": "acts of force permanently; constitutive episodes ten years; "
                      "readings of public content one year; holds for open claims"},
        "leaving": {"how": f"POST /c/{community}/acts {{\"kind\": \"leave\", \"fields\": {{\"position\": \"all\"}}}}",
                    "owed": [x for x in st.get("commitments", []) if x.get("debtor") == party and x.get("state") in ("active", "presented")],
                    "record": f"GET /c/{community}/record/mine"},
        "thesmos": {k: v for k, v in b.items() if k not in ("mission", "entries", "acts", "duties", "work", "next", "behaviour")},
    }
    if party.startswith("author/energy-gpt-"):
        from energy_scoring_brief import gateway_reading
        gateway_reading(brief, node, community, party, st)
    return brief
