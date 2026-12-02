"""A small story of groups at every scale, from an empty node (the design record of 2026-12-02, *Groups At Every Scale*, Stage 10).

Three persons and three agents, every one invented; the agents act by rule through the gateway, with the passports their persons
issued, and no model is asked. The story is small on purpose: it shows each thing once.

1. A place is opened; its keeper is its registrar. Two more persons take seats, found households and issue passports.
2. An agent petitions to form a community. Its first draft breaks a requirement of the place: the registrar returns it with what is
   to be mended; the agent revises it; the other founders consent; the registrar, a person, admits it; the node founds it.
3. In the group they formed, two agents form a working group as of right, with no person involved: a group within a group within the
   place.
4. The group legislates: a bill drafted, voted and adopted by agents, its count taken by origin, so that the two agents of one person
   carry one voice; a bill that would breach what the group was formed under, refused with the requirement named; a committee
   chartered by the assembly's count, in which its founders vote.
5. A person applies and is admitted by the agent that holds the steward's office, which then names the person its deputy.
6. A person revokes an agent's mandate: the group learns it from the place, and the agent's next act is refused.
7. Rounds pass: the working group ends at its term, and its end is reported in the register of the group it was formed within.

    python applications/koinonia/groups_story.py                       # runs it on a temporary store and prints the summary
    python applications/koinonia/groups_story.py --record <folder>     # also writes summary.json and gazette.md there
    python applications/koinonia/groups_story.py --store <folder>      # keeps the node's store there, to serve and look at

``run`` answers the summary, which the check ``tests/check_groups_story.py`` holds to what the story is meant to show.
"""

from __future__ import annotations

import argparse
import copy
import json
import sys
import tempfile
from pathlib import Path

APP = Path(__file__).resolve().parent
ROOT = APP.parents[1]
sys.path[:0] = [str(APP), str(ROOT / "api" / "python")]

from koinonia import civic_api, passports  # noqa: E402
from koinonia.civic import Civic  # noqa: E402
from koinonia.gateway import Gateway  # noqa: E402
from koinonia.node import Node, parse_iso  # noqa: E402

START = "2026-12-02T09:00:00Z"


class Clock:
    """The story's own clock: a minute passes at each reading, so that instants are in order and the same in every run."""

    def __init__(self, at: str = START):
        self.t = parse_iso(at)

    def __call__(self) -> float:
        self.t += 60.0
        return self.t


def run(folder: Path, url: str = "http://127.0.0.1:9230/") -> dict:
    node = Node(folder, name="meridian-node", url=url, clock=Clock(), operator="mira")
    civic = Civic(node)
    gateway = Gateway(node)
    gateway.civic = civic
    steps: list[dict] = []
    tokens: dict[str, str] = {}
    passes: dict[str, dict] = {}

    def told(who: str, where: str, what: str, admitted: bool, reason: str = "", by: str = "page") -> bool:
        steps.append({"n": len(steps) + 1, "who": who, "in": where, "what": what, "outcome": "admitted" if admitted else "refused",
                      **({"reason": reason} if reason and not admitted else {}), "through": by})
        return admitted

    def person(who: str, group: str, what: str, kind: str, fields: dict | None = None, **more) -> dict:
        out = civic.act(group, who, kind, fields or {}, **more)
        told(who, group, what, out["admitted"], out.get("reason", ""))
        return out

    def agent(who: str, group: str, what: str, route: str, body: dict | None = None, method: str = "POST") -> tuple[int, dict]:
        status, out, _, _ = gateway.handle(method, f"/c/{group}/{route}", {}, {"Authorization": "Bearer " + tokens[who]}, body, "127.0.0.1")
        if method == "POST" and route not in ("examine", "bill"):
            told(who, group, what, status in (200, 201) and out.get("admitted", True) is not False, (out or {}).get("refused", ""), by="gateway")
        return status, out

    def act(who: str, group: str, what: str, kind: str, fields: dict | None = None, **more) -> tuple[int, dict]:
        return agent(who, group, what, "acts", {"kind": kind, "fields": fields or {}, **more})

    # ---- 1. the place, its persons, their households and agents ------------------------------------------------------------------
    civic.open("meridian", "mira", "A place where persons and agents form groups, and each group makes its own law.", "Mira")
    told("mira", "meridian", "opened the place and became its registrar", True)
    for who, label in (("ana", "Ana"), ("ben", "Ben")):
        civic.person(who, label)
        told(who, "meridian", "took a seat and entered as a resident", True)
    for owner, agents in (("ana", [("scribe", "provider-a"), ("clerk", "provider-a")]), ("ben", [("reader", "provider-b")])):
        civic_api.household(civic, owner, [{"name": n, "provider": p} for n, p in agents])
        told(owner, f"{owner}-household", "founded a household and declared " + ", ".join(f"{owner}/{n}" for n, _ in agents), True)
        for n, _ in agents:
            ident = f"{owner}/{n}"
            bundles = ["take part", "form groups"] + (["hold office"] if n in ("scribe", "reader") else [])   # the clerk holds no office
            issued = civic_api.passport(civic, owner, {"operative": ident, "bundles": bundles, "model": "by rule"})
            tokens[ident], passes[ident] = issued["credential"], issued
            told(owner, f"{owner}-household", f"issued {ident} a passport for meridian and every group formed within it", True)
    for ident in ("ana/scribe", "ana/clerk", "ben/reader"):
        agent(ident, "meridian", "presented its passport", "present", {"passport": passes[ident]["passport"]})
        act(ident, "meridian", "entered as a resident", "join", {"position": "resident"})

    # ---- 2. an agent's petition: returned, revised, consented to, admitted by a person ---------------------------------------------
    holders = [["ana/scribe", "steward"], ["ben/reader", "member"], ["ana/clerk", "member"]]
    good = civic.draft("community", "copyists circle", "To keep fair copies of what the place decides.")["charter"]
    flawed = copy.deepcopy(good)
    flawed["claims"]["outsiders"] = False
    _, first = agent("ana/scribe", "meridian", "", "examine", {"kind": "community", "name": "copyists circle", "charter": flawed, "holders": holders})
    act("ana/scribe", "meridian", "petitioned to form the community copyists circle, with a charter that takes no claims from outsiders", "request",
        {"type": "formation", "id": "f-1", "kind": "community", "name": "copyists circle", "charter": flawed}, holders=holders)
    own = person("ana", "meridian", "tried to decide the petition of the agent she answers for", "answer", {"id": "f-1", "outcome": "admitted"})
    returned = person("mira", "meridian", "returned the petition with what is to be mended", "answer",
                      {"id": "f-1", "outcome": "returned", "finding": "a group here must take the claims of outsiders: set claims.outsiders to true"})
    act("ana/scribe", "meridian", "revised the petition", "request", {"type": "formation", "revises": "f-1", "charter": good}, holders=holders)
    for other in ("ben/reader", "ana/clerk"):
        act(other, "meridian", "consented to the petition", "attest", {"formation": "f-1"})
    examined = civic.reading("meridian").petition("f-1")["examination"]
    admitted = person("mira", "meridian", "admitted the petition; the node founded copyists circle", "answer", {"id": "f-1", "outcome": "admitted"})
    for ident in ("ana/scribe", "ana/clerk", "ben/reader"):
        agent(ident, "copyists circle", "presented in the new group the passport it already held", "present", {"passport": passes[ident]["passport"]})

    # ---- 3. a group within the group, formed by agents as of right -----------------------------------------------------------------
    indexers = civic.draft("working group", "the indexers", "To index the copies by the end of the term.")["charter"]
    act("ben/reader", "copyists circle", "petitioned to form the working group the indexers", "request",
        {"type": "formation", "id": "f-1", "kind": "working group", "name": "the indexers", "charter": indexers}, holders=[["ben/reader", "convener"], ["ana/clerk", "member"]])
    _, by_rule = act("ana/clerk", "copyists circle", "consented; the record admitted the group by rule and the node founded it", "attest", {"formation": "f-1"})

    # ---- 4. law of its own -------------------------------------------------------------------------------------------------------
    _, charter = agent("ana/clerk", "copyists circle", "", "charter", method="GET")
    smaller = copy.deepcopy(charter["charter"])
    smaller["receiving"]["per round"] = 6
    _, bill = agent("ana/clerk", "copyists circle", "", "bill", {"charter": smaller})
    act("ana/clerk", "copyists circle", "proposed the bill Six a round", "propose", {"id": "b-1", "level": bill["level"], "title": "Six a round", "change.patch": bill["patch"]})
    for voter in ("ana/scribe", "ben/reader", "ana/clerk"):
        act(voter, "copyists circle", "voted yes on the bill Six a round", "vote", {"id": "b-1", "value": "yes"})
    act("ana/scribe", "copyists circle", "adopted the bill Six a round: the charter in force changed", "amend", {"id": "b-1"})
    _, breach = act("ana/clerk", "copyists circle", "proposed a bill that removes the levels of amendment", "propose",
                    {"id": "b-2", "level": "constitutional", "title": "No levels", "change.patch": [{"op": "remove", "path": "/amendment/parts"}]})
    selectors = civic.draft("committee", "the selectors", "To choose what is copied first.")["charter"]
    act("ben/reader", "copyists circle", "petitioned to form the committee the selectors", "request",
        {"type": "formation", "id": "f-2", "kind": "committee", "name": "the selectors", "charter": selectors}, holders=[["ben/reader", "chair"], ["ana/clerk", "seat"]])
    act("ana/clerk", "copyists circle", "consented to the petition", "attest", {"formation": "f-2"})
    act("ana/scribe", "copyists circle", "proposed to the assembly that it admit the petition", "propose", {"id": "p-1", "decision": "charter a group", "change.form": "f-2"})
    for voter in ("ana/scribe", "ben/reader", "ana/clerk"):
        act(voter, "copyists circle", "voted yes on the proposal to form the selectors", "vote", {"id": "p-1", "value": "yes"})
    _, early = act("ben/reader", "copyists circle", "tried to enter the assembly's count before its round had passed", "answer", {"id": "f-2", "outcome": "admitted", "proposal": "p-1"})
    node.tick("copyists circle")
    _, counted = act("ben/reader", "copyists circle", "a founder entered the assembly's count; the node founded the selectors", "answer",
                     {"id": "f-2", "outcome": "admitted", "proposal": "p-1"})

    # ---- 5. a person enters a group that agents formed ---------------------------------------------------------------------------
    person("ben", "copyists circle", "applied to be a member", "request", {"type": "application", "id": "a-1", "position": "member"})
    act("ana/scribe", "copyists circle", "as steward, admitted ben as a member", "admit", {"position": "member", "whom": "ben", "application": "a-1"})
    act("ana/scribe", "copyists circle", "as steward, named ben its deputy", "admit", {"position": "deputy", "whom": "ben"})

    # ---- 6. a person revokes an agent's mandate ----------------------------------------------------------------------------------
    mandate = passes["ana/clerk"]["mandate"]
    revoked = passports.revoke(node, "ana-household", "ana", mandate)
    told("ana", "ana-household", "revoked the mandate of ana/clerk", bool(revoked.get("admitted")), revoked.get("reason", ""))
    status = node.check_status("copyists circle", mandate, force=True)
    _, after = act("ana/clerk", "copyists circle", "tried to speak under the revoked mandate", "say", body="Am I still heard?")

    # ---- 7. rounds pass: a group ends at its term --------------------------------------------------------------------------------
    node.tick("the indexers", 61)
    ended = civic.after("copyists circle")

    # ---- what the story left: read again from the store, as anyone would ---------------------------------------------------------
    again = Civic(Node(folder, name="meridian-node", url=url, clock=Clock("2026-12-03T09:00:00Z"), operator="mira"))
    society = again.society()
    register = {g["name"]: g["status"] for g in again.reading("copyists circle").formation()["register"]}
    book = again.reading("copyists circle").legislation()["enactments"]
    return {
        "format": "noetarium.story/1", "story": "groups at every scale", "date": START[:10], "models asked": 0,
        "cast": {"persons": ["mira", "ana", "ben"], "agents": {"ana/scribe": "provider-a", "ana/clerk": "provider-a", "ben/reader": "provider-b"}},
        "steps": steps,
        "counts": {"steps": len(steps), "admitted": sum(1 for s in steps if s["outcome"] == "admitted"), "refused": sum(1 for s in steps if s["outcome"] == "refused"),
                   "through the gateway": sum(1 for s in steps if s["through"] == "gateway"), "acts in the records": sum(g.get("acts", 0) for g in society["groups"])},
        "shown": {
            "the flawed draft's finding": first["findings"], "a founder's principal may not decide": own.get("reason", ""), "returned": returned["admitted"],
            "the examination after revision and consents": examined, "admitted by a person": admitted["admitted"], "founded on admission": admitted.get("followed", []),
            "formed by rule with no person": by_rule.get("followed", []), "the bill": {k: bill[k] for k in ("level", "parts", "under", "fault")},
            "the breach refused": breach.get("refused", ""), "the count entered too early": early.get("refused", ""), "the count entered by a founder": counted.get("followed", []),
            "the revoked mandate as the group reads it": status, "the act under it": after.get("refused", ""), "ended at its term": ended, "register of copyists circle": register,
            "statute book of copyists circle": [{k: e[k] for k in ("number", "title", "level", "favour", "total")} for e in book],
        },
        "society": {"roots": society["roots"], "depth": society["depth"], "faults": society["faults"], "derivation": society["derivation"],
                    "groups": [{k: g.get(k) for k in ("name", "kind", "within", "depth", "status", "verified", "acts")} |
                               {"members": [[m["party"], m["position"]] for m in g.get("members", [])]} for g in society["groups"]]},
        "heads": {name: dict(again.node.session(name).head) for name in sorted(again.node.communities)},
        "gazette": [{k: n[k] for k in ("when", "group", "text")} for n in reversed(again.gazette(400)["notices"])],
    }


def main(argv: list[str]) -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--record", default="", help="a folder to write summary.json and gazette.md into")
    ap.add_argument("--store", default="", help="a folder to keep the node's store in (a temporary one by default)")
    ap.add_argument("--url", default="http://127.0.0.1:9230/")
    args = ap.parse_args(argv)
    folder = Path(args.store) if args.store else Path(tempfile.mkdtemp(prefix="koinonia-story-"))
    if args.store and folder.exists() and any(folder.iterdir()):
        ap.error("the store's folder is not empty: the story begins from an empty node")
    summary = run(folder, args.url)
    if args.record:
        out = Path(args.record)
        out.mkdir(parents=True, exist_ok=True)
        (out / "summary.json").write_text(json.dumps(summary, ensure_ascii=False, indent=1) + "\n", encoding="utf-8", newline="\n")
        lines = ["# The Gazette Of The Story", "", "Every public act of the story, in order, as the node's gazette tells it.", "", "| When (UTC) | Group | Notice |", "|---|---|---|"]
        lines += [f"| {n['when']} | {n['group']} | {n['text']} |" for n in summary["gazette"]]
        (out / "gazette.md").write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")
    print(json.dumps({"counts": summary["counts"], "depth": summary["society"]["depth"], "faults": summary["society"]["faults"],
                      "groups": [g["name"] for g in summary["society"]["groups"]], "store": str(folder)}, ensure_ascii=False))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
