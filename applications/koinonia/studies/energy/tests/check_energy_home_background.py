"""An optional pre-conference offer on an isolated native home work board."""

import hashlib
import json
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import patch

import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
import energy_home_background as background
from energy_deliberation import snapshot
from energy_roster import MATTER, grant_for, household_for, roster, target_for
from issue_energy import grant_id
from koinonia import energy_ground, passports
from koinonia.gateway import Gateway
from koinonia.node import Node


def run(check):
    trial, home = "evidence-only-2", "energy-residents-forum"
    people = [p for p in roster() if f"{p['arm']}-{p['replication']}" == trial and p["community"] == home]
    author = next(p for p in people if p["agent"]=="energy-gpt-175")
    peer = next(p for p in people if p["agent"]=="energy-gpt-173")
    with TemporaryDirectory() as temp, patch.object(background,"STUDY",Path(temp)):
        root = Path(temp)
        node = Node(root/"nodes"/trial,url=target_for(author).origin+"/",rate=6000)
        energy_ground.found_trial(node)
        gateway = Gateway(node)
        grants = {}
        def post(person, kind, fields, text=None):
            node.tick(home)
            body = {"kind":kind,"fields":fields} if kind != "present" else {"passport":grants[person["agent"]]["passport"]}
            if text is not None:
                body["body"] = text
            route = f"/c/{home}/" + ("present" if kind=="present" else "acts")
            headers = {"Authorization":"Bearer "+grants[person["agent"]]["credential"]}
            code, out, _, _ = gateway.handle("POST",route,{},headers,body,"127.0.0.1")
            assert code==201, (code,out.get("refused"))
            return {k:out[k] for k in ("n","seal")} if "n" in out else {}
        for household in {household_for(p) for p in people}:
            local = [p for p in people if household_for(p)==household]
            passports.found_household(node,"author",[{"id":"author/"+p["agent"],"provider":"openai"} for p in local],household)
            for p in local:
                grants[p["agent"]] = passports.issue(node,household,"author",{**grant_for(p),"id":grant_id(p)})
                post(p,"present",{})
                post(p,"apply",{"id":"seat-"+p["agent"],"position":"enquirer","matter":MATTER})
        qid = "fixture-household-source-offer"
        q = post(author,"question",{"id":qid,"about":"work","subject":"Opening agenda, fixture","matter":MATTER},"Fixture question")
        offer = post(author,"say",{"channel":"book coordination","matter":MATTER,"recipient":peer["agent"],"wake":"yes",
                                 "message":"I offer a fixture source note only if my home commissions one."})
        reg = "a"*64
        entry = {"trial":trial,"home":home,"author":author["agent"],"question":q,"offer":offer}
        index = {"format":"noetarium.energy-home-background-offers/1","registration":reg,"offers":[entry]}
        path = root/"background-offers.json"
        def appointments(cache=None):
            local = snapshot(node.folder.parent,trial,home,{})
            return background.jobs(trial,people,{home:local},{"registration":reg},cache or {})
        check("a missing optional offer appendix has no effect on the home planner",not appointments())
        path.write_text(json.dumps(index))
        first = appointments()
        owner, task = first[0]
        check("two genuine signed sources and an open native item invite only the original volunteering enquirer",
              len(first)==1 and owner==author and q["seal"] in task["key"] and offer["seal"] in task["key"]
              and task["one opportunity"] and task["spare capacity only"] and "outside the registered candidate generations" in task["prompt"])
        before = snapshot(node.folder.parent,trial,home,{})
        check("a completed opportunity, another trial, or a closed native question suppresses the invitation",
              not appointments({"delivered_tasks":{(author["agent"],task["key"])}}) and
              not background.jobs("humanist-1",people,{home:before},{"registration":reg},{}) and
              not background.jobs(trial,people,{home:(before[0],{**before[1],"state":{**before[1]["state"],
                "items":[{**i,"status":"closed"} if i["id"]==qid else i for i in before[1]["state"]["items"]]}})},{"registration":reg},{}))
        wrong = []
        for altered in ({**entry,"author":peer["agent"]},{**entry,"offer":{**offer,"seal":"b"*64}}):
            path.write_text(json.dumps({**index,"offers":[altered]}))
            wrong.extend(appointments())
        check("a substituted source or the originally addressed peer cannot acquire the author's invitation",not wrong)
        path.write_text(json.dumps(index))
        work = "background-"+offer["seal"][:16]
        post(author,"request",{"id":work,"work":"coordination","matter":MATTER,"offer":offer["seal"]})
        check("a participant's newly commissioned native work item ends the administrative follow-up",not appointments())
        post(peer,"commit",{"id":"fixture-commit","item":work,"matter":MATTER})
        body = "Fixture record of a separate voluntary action."
        digest = hashlib.sha256(body.encode()).hexdigest()
        post(peer,"deposit",{"holding":"fixture-report","within":"coordination reports","item":work,
                            "matter":MATTER,"kind":"document","digest":digest},body)
        post(peer,"deliver",{"id":"fixture-commit","item":work,"matter":MATTER,"holding":"fixture-report","artefact":digest})
        raw, _ = snapshot(node.folder.parent,trial,home,{})
        actions = [(a["author"],a["kind"]) for a in raw["record"] if a["fields"].get("item")==work or a["fields"].get("id")==work]
        check("commission, commitment, deposit and delivery each retain their own native author and act",
              actions==[("author/"+author["agent"],"request"),("author/"+peer["agent"],"commit"),
                        ("author/"+peer["agent"],"deposit"),("author/"+peer["agent"],"deliver")])
        post(author,"leave",{"position":"all","matter":MATTER})
        with patch.object(background,"recorded",side_effect=AssertionError("the departed holder remained eligible")):
            check("a departed original volunteer cannot be invited under their earlier position",not appointments())
