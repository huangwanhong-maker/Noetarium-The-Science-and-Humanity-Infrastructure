"""Read a fresh registered home motion through the detached passport fixture's native ballot."""

from copy import deepcopy
import sys
from unittest.mock import Mock, patch

from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
import energy_home_enquiry as enquiry
from energy_deliberation import snapshot
from energy_roster import MATTER
from science import communities as api


def run(check, store, local, person, registration, frozen, inventory, release, boundary, call, original, credentials):
    home = person["community"]
    raw, folded = snapshot(store.parent, store.name, home, {})
    def read(data=raw, fold=folded, cut=boundary, anchor=release, sealed_inventory=inventory):
        return list(enquiry.motions(data, fold, local, registration, anchor, cut, frozen=frozen, inventory=sealed_inventory))

    [motion] = read()
    ref = motion["ref"]
    check("only the independently authored home motion has its own signed release and proposal grant",
          ref == {"n": len(raw["record"]), "seal": raw["seals"][-1]} and motion["id"] == "home-phase-four"
          and not read(cut=ref["n"]) and not read(anchor="0"*64) and not read(sealed_inventory="0"*64))
    for field, value in (("episode", ""), ("registration", "0"*64), ("charter", "c"*64), ("motion", " ")):
        altered = deepcopy(raw)
        altered["record"][-1]["fields"][field] = value
        assert not read(altered), field
    altered = deepcopy(raw)
    altered["record"][-1]["mandate"] = "some-other-grant"
    check("standalone charter, blank, unsigned, differently registered and wrong-grant acts never receive this ballot",
          not read(altered))

    head = api.run(raw["constitution"], [], raw["record"][:boundary], seals=raw["seals"][:boundary])["head"]
    def planned(cache=None, sealed_head=head):
        with patch.object(enquiry, "phase_four_context", return_value=(frozen, inventory, release, {home:sealed_head})):
            return enquiry.pending(local, store.name, store.parent, registration, {} if cache is None else cache)
    try:
        planned(sealed_head={**head, "root":"0"*64})
    except ValueError:
        changed_prefix = True
    else:
        changed_prefix = False
    check("a mismatched released home prefix stops the ballot", changed_prefix)
    jobs = planned()
    names = {p["agent"] for p, _ in jobs}
    seats = {p["party"].removeprefix("author/") for p in folded["state"]["positions"] if p["position"] == "enquirer"}
    key = "home-enquiry-vote-" + ref["seal"]
    check("the exact native current electorate receives a single optional ballot under the original voting passport",
          names == seats and len(jobs) == len(seats) and person["agent"] in names
          and all(t["key"] == key and t["one opportunity"] and ref["seal"] in t["prompt"] for _, t in jobs)
          and not motion["decision"]["votes"])
    delivered = {(name, key) for name in names}
    check("a delivered or exhausted seal-specific opportunity ends the invitation and never casts a vote",
          not planned({"delivered_tasks":delivered}) and not planned({"exhausted_tasks":delivered})
          and len(planned({"delivered_tasks":{(name, "another-seal") for name in names}})) == len(seats))

    def say(choice):
        status, _ = call(home, "acts", {"kind":"say", "fields":{"matter":MATTER, "ballot":ref["seal"],
                         "choice":choice, "message":"A voluntary fixture decision."}}, original["credential"])
        assert status == 201, status

    say("abstain")
    check("a signed home abstention ends only its voter's ballot", {p["agent"] for p, _ in planned()} == names - {person["agent"]})
    peer = next(name for name in names if name != person["agent"])
    status, _ = call(home, "acts", {"kind":"vote", "fields":{"matter":MATTER, "id":motion["id"], "value":"yes"}},
                     credentials[peer]["credential"])
    assert status == 201
    work = Mock()
    work.jobs.return_value = []
    with patch.dict(sys.modules, {"energy_home_enquiry_work":work}):
        remaining = planned()
        assert {p["agent"] for p, _ in remaining} == names - {person["agent"], peer}
        if remaining:
            assert not work.jobs.called
        work.jobs.reset_mock()
        assert not planned({"delivered_tasks":delivered})
        check("a passed native ballot reaches onward reading only after all remaining electors had their opportunity",
              work.jobs.call_count == 1 and work.jobs.call_args.args[5]["ref"] == ref)
    say("withdraw home enquiry")
    check("the author's sealed withdrawal ends all dispatch for this enquiry", not planned())
