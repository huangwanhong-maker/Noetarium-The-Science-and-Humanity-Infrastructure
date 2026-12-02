"""Check the scoped scoring briefing and its single follow-up on an isolated native home record."""

from copy import deepcopy
import json
from types import SimpleNamespace
from unittest.mock import patch

import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
import energy_scoring_brief as guide
from energy_deliberation import snapshot
from energy_roster import MATTER, target_for
from energy_sponsor_passport import client_request


def run(check, node, gateway, call, person, members, original, token, request, freeze, peer):
    home, agent, trial = person["community"], person["agent"], node.folder.name
    registration, frozen, inventory = (request[k] for k in ("registration","frozen","inventory"))
    get = lambda: gateway.handle("GET",f"/c/{home}/briefing",{},{"Authorization":"Bearer "+original["credential"]},{},"127.0.0.1")
    post = lambda kind, fields: call(home,"acts",{"kind":kind,"fields":fields},original["credential"])
    spec = {home:{"decision":freeze,"head":{"size":freeze["n"]},"proposal":"fixture-frozen"}}
    def jobs(cache):
        r, f = snapshot(node.folder.parent,trial,home,{})
        return guide.invitation(r,f,members,{agent},registration,frozen,inventory,freeze["n"],cache)
    with (patch.object(guide,"allocation",return_value=(None,None,registration)),
          patch("energy_scoring.frozen_record",return_value=(frozen,spec,"fixture cutoff")),
          patch("energy_scoring.inventory",return_value=inventory),patch("dispatch_energy.trial_store",return_value=node.folder)):
        status, brief = get()[:2]
        grants = brief["you"]["home proposal mandates"]
        check("a briefing using the original bearer reports a genuinely presented home-only supplement",
              status==200 and "propose" not in brief["you"]["mandate"]["kinds"] and len(grants)==1 and
              grants[0]["scope"]==request["scope"] and grants[0]["petition"]==request["source"] and
              grants[0]["presentation"]["n"] > request["source"]["n"])
        reading = brief["phase three"]
        check("the scoring reading cites the correct local freeze, public inventory and native assembly rule",
              reading["home decision"]==freeze and reading["proposal fields"]["inventory"]==inventory and
              reading["assembly rule"]["count by"]=="operative" and len(reading["continuation choices"])==2 and
              token not in json.dumps(brief) and original["credential"] not in json.dumps(brief))
        legacy = deepcopy(brief)
        del legacy["phase three"], legacy["you"]["home proposal mandates"]
        guide.participant_reading(legacy,person,target_for(person))
        check("a fresh participant transport can read the same scoring evidence with an older serving gateway",
              legacy["phase three"]==reading and legacy["you"]["home proposal mandates"]==grants)
        check("a presented grant alone cannot trigger a second proposal invitation", not jobs({}))
        q = {"id":"phase-three-proposal-route-"+agent,"about":"rule","subject":"Fixture scoring procedure","matter":MATTER}
        status, asked = post("question",q)
        assert status == 201
        status, addressed = post("say",{"channel":"book coordination","matter":MATTER,"recipient":peer["agent"],
                                          "wake":"yes","message":"Please consider my question."})
        assert status == 201
        proposals = jobs({})
        assert len(proposals)==1
        author, task = proposals[0]
        check("only the actual questioner receives the procedure once, under the seal of its question and deposited text",
              author==person and asked["seal"] in task["key"] and reading["procedure sha256"] in task["key"] and
              not jobs({"delivered_tasks":{(agent,task["key"])}}) and not jobs({"exhausted_tasks":{(agent,task["key"])}}))
        check("a directly addressed departed peer acquires no implied proposal authority or new invitation",
              peer["agent"] in task["prompt"] and str(addressed["n"]) in task["prompt"] and "departure" in task["prompt"])
        fake = SimpleNamespace(sponsorship_task=task["key"],target=target_for(person),sponsor_person=person,
                               bearer=original["credential"],passport=original["passport"])
        check("the question-specific invitation selects the genuine narrow credential for proposal submissions",
              client_request(fake,"POST",f"/c/{home}/acts",f"/c/{home}/acts",{"kind":"propose"},lambda c,*x:c.bearer)==token)
        r,f = snapshot(node.folder.parent,trial,home,{})
        after = {**r,"record":[*r["record"],{"kind":"answer","author":"fixture peer","fields":{"id":q["id"]}}]}
        check("an already answered question receives no procedural follow-up",
              not guide.invitation(after,f,members,{agent},registration,frozen,inventory,freeze["n"],{}))
        with patch("energy_progression.current_phase",return_value=4):
            check("the active scoring reading expires when the trial advances", "phase three" not in get()[1])
