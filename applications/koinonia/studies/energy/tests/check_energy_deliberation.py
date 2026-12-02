"""Exercise real home ballots, private phase releases, and withdrawals on temporary trial nodes."""
import json
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
import energy_deliberation as assembly
import energy_progression as progress
from energy_roster import COMMUNITIES, MATTER, grant_for, roster, target_for
from koinonia import passports
from koinonia.gateway import Gateway
from koinonia.node import Node
from prepare_energy_ground import prepare
from science import communities as api


def check(label, holds):
    print(json.dumps({"kind": "assert", "name": "Climate assembly: " + label, "ok": bool(holds)}))
    assert holds, label


def main():
    api.ENGINE.keep(1)
    with TemporaryDirectory() as temporary:
        stores = Path(temporary) / "nodes"
        people = [p for p in roster() if p["arm"] == "evidence-only" and p["replication"] == 1]
        trial = "evidence-only-1"
        origin = target_for(people[0]).origin + "/"
        registration = assembly.allocation(assembly.STUDY, trial)[2]
        prepare(stores/trial, origin)
        record = stores/trial/"book-two-founding.json"
        found = json.loads(record.read_bytes())
        record.write_text(json.dumps({**found, "arm": "evidence-only", "replicate": 1, "registration seal": registration}))
        node = Node(stores/trial, name="fixture", url=origin)
        gateway = Gateway(node)
        home = passports.found_household(node, "author", [{"id":"author/"+p["agent"],"provider":"openai"} for p in people])
        tokens = {}
        def post(p, path, body):
            route = f"/c/{p['community']}/{path}"
            headers = {"Authorization":"Bearer "+tokens[p["agent"]]}
            result = gateway.handle("POST", route, {}, headers, body, "127.0.0.1")
            if result[0] == 429:
                node.tick(p["community"])
                result = gateway.handle("POST", route, {}, headers, body, "127.0.0.1")
            assert result[0] == 201, result[1].get("refused")
        for p in people:
            issued = passports.issue(node,home,"author",grant_for(p))
            tokens[p["agent"]] = issued["credential"]
            post(p,"present",{"passport":issued["passport"]})
            post(p,"acts",{"kind":"apply","fields":{"position":"enquirer","id":"join-"+p["agent"]}})
        def jobs(advance=False):
            return assembly.pending(people,stores=stores,advance=advance)
        initial = jobs()
        check("each of five home assemblies has one authorised proposer", len(initial) == 5 and
              all("propose" in grant_for(p)["kinds"] for p,_ in initial))
        departed = next(p for p in people if p["agent"] not in {x["agent"] for x,_ in initial})
        post(departed,"acts",{"kind":"leave","fields":{"matter":MATTER,"position":"enquirer"}})
        for sponsor,_ in initial:
            post(sponsor,"acts",{"kind":"propose","fields":{"id":"declaration","decision":"coordinate enquiry","stage":"1",
                 "matter":MATTER,"registration":registration,**{k:"synthetic declaration of "+k for k in assembly.DECLARATIONS}}})
        votes = jobs()
        check("a withdrawn operative is free of the ballot", len(votes)==24 and all(p!=departed for p,_ in votes))
        first, first_task = votes[0]
        own = [p for p in people if p["community"] == first["community"]]
        voters = [p for p,t in votes if t["key"] == first_task["key"]]
        post(first,"acts",{"kind":"vote","fields":{"id":"declaration","matter":MATTER,"value":"yes"}})
        raw, folded = assembly.snapshot(stores,trial,first["community"],{})
        def ballot(delivered):
            return assembly.work_in_home(own, raw, folded, 1, "evidence-only", registration, delivered=delivered)
        waiting, choice = ballot({(p["agent"],"another ballot") for p in voters})
        check("a passed motion stays open while a current member has yet to receive this exact ballot",
              choice is None and {p["agent"] for p,_ in waiting} == {p["agent"] for p in voters if p!=first})
        waiting, choice = ballot({(p["agent"],first_task["key"]) for p in voters})
        check("a native majority survives voluntary nonvoting after everyone receives the precise invitation",
              not waiting and len(choice["decision"]["votes"])==1 and len(choice["opportunity"]["invited without a recorded response"])==len(voters)-1)
        for p,_ in votes:
            if p == first:
                continue
            post(p,"acts",{"kind":"vote","fields":{"id":"declaration","matter":MATTER,"value":"yes"}})
        part, authority = progress.roots(stores)
        check("a status read cannot close an assembly", not jobs() and not (authority/trial/"active.json").exists())
        jobs(advance=True)
        check("a verified recorded decision releases phase two", progress.current_phase(trial,stores,registration)==2)
        with patch("dispatch_energy.STORES", stores):
            sponsors = [p for p,_ in jobs()]
            for p in sponsors:
                inp = progress.participant_input(p["agent"],target_for(p))
                assert set(inp)=={"community","phase","public holding"}
            check("the evidence-only arm receives the common release", len(sponsors)==5)
            try:
                progress.participant_input(departed["agent"],target_for(departed))
                refused = False
            except ValueError:
                refused = True
            check("live reader access ends after withdrawal", refused)
        for p in sponsors:
            post(p,"acts",{"kind":"propose","fields":{"id":"prediction","decision":"coordinate enquiry","stage":"2",
                 "matter":MATTER,"registration":registration,**{k:"synthetic "+k for k in assembly.proposal_fields(2,"evidence-only")}}})
        for p,_ in jobs():
            post(p,"acts",{"kind":"vote","fields":{"id":"prediction","matter":MATTER,"value":"yes"}})
        jobs(advance=True)
        check("the second phase freezes predictions before the scoring decision", progress.current_phase(trial,stores,registration)==3
              and progress.phase_four_release(trial,stores) is None)
        next_steps = jobs()
        check("the five assemblies receive the scoring decision from their actual frozen records",
              len(next_steps)==5 and all("hold for evidence" in t["prompt"] for _, t in next_steps))


if __name__=="__main__":
    main()
