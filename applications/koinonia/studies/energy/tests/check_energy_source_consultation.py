"""The bounded recovery notice against native, detached charter and membership records."""

from copy import deepcopy
from datetime import datetime, timedelta, timezone
import json
from pathlib import Path
from shutil import copytree
from tempfile import TemporaryDirectory
from unittest.mock import patch

import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
import energy_charter_consultation as consult
import energy_manuscript as book
import energy_source_consultation as recovery
import energy_followup as followup
from energy_roster import COMMUNITIES, MATTER
from koinonia.gateway import Gateway
from koinonia.node import Node


def isolated(check, people, original, passes):
    with TemporaryDirectory() as tmp:
        stores = Path(tmp)/"nodes"
        folder = stores/original.folder.name
        copytree(original.folder,folder)
        node = Node(folder,url=original.url,rate=6000)
        gateway = Gateway(node)
        release = {"registration":"4"*64,"seal":"5"*64,
                   "heads":{h:dict(node.session(h).head) for h in COMMUNITIES}}
        author = people[0]
        other = next(p for p in people if p["community"]==author["community"] and p!=author)

        def post(person, kind, fields, body=None):
            node.tick(person["community"])
            code,result,_,_ = gateway.handle("POST","/c/"+person["community"]+"/acts",{},
                {"Authorization":"Bearer "+passes[person["agent"]]["credential"]},
                {"kind":kind,"fields":fields,**({"body":body} if body is not None else {})},"127.0.0.1")
            assert code==201,(code,result.get("refused"))
            return result

        body = book.encoded({"publish":True,**{k:"Synthetic independent "+k+" terms." for k in book.CHARTER}})
        source = post(author,"deposit",{"matter":MATTER,"registration":release["registration"],
            "series":book.SERIES,"release":release["seal"],"round":book.ORIGIN_ROUND,
            "holding":"source consultation fixture","within":book.HOLDING,"kind":"document",
            "document":"charter","topic":"charter","digest":book.hashed(body.encode())},body)
        auth = {"registration":release["registration"],"authorizedAt":"2026-01-01T00:00:00+00:00"}
        cache = {}

        def reading():
            homes,docs = {},[]
            for home in COMMUNITIES:
                raw,folded = book.read_record(folder/"communities"/home/"hosted.json",{})
                homes[home] = raw,folded
                admitted,errors = book.documents(raw,folded,people,release)
                assert not errors
                docs.extend(admitted)
            return homes,docs

        def jobs():
            homes,docs = reading()
            return recovery.jobs("humanist-1",people,homes,docs,release,cache)

        with patch.object(recovery,"authorization",return_value=auth):
            homes,docs = reading()
            refs = recovery.eligible_sources(people,homes,docs,release)
            index = {"format":recovery.FORMAT,"enabled":True,"authorization":"If such, solve this problem.",
                     "recordedAt":datetime.now(timezone.utc).isoformat(),"registration":release["registration"],
                     "trials":{"humanist-1":{"release":release["seal"],"sources":refs}}}
            path = Path(tmp)/"recovery.json"
            path.write_text(json.dumps(index),encoding="utf-8")
            check("the prospective recovery manifest records exact public source references",
                  len(refs)==1 and recovery.administrative_index(path)==index)
            for changes in ({"enabled":False},{"authorization":""},
                            {"recordedAt":(datetime.now(timezone.utc)+timedelta(days=1)).isoformat()}):
                path.write_text(json.dumps({**index,**changes}),encoding="utf-8")
                assert recovery.administrative_index(path) is None
            check("disabled, unauthorised and future-dated recovery manifests offer no invitation",True)
            with patch.object(recovery,"administrative_index",return_value=None):
                assert not jobs()
            with patch.object(recovery,"administrative_index",return_value=index):
                offers = jobs()
                check("only the current source author receives one optional notice on their original text",
                      len(offers)==1 and offers[0][0]==author and source["seal"] in offers[0][1]["prompt"]
                      and offers[0][1]["one opportunity"] and offers[0][1]["spare capacity only"])
                key = offers[0][1]["key"]
                from contextlib import ExitStack
                with ExitStack() as boundary:
                    boundary.enter_context(patch.object(followup,"roster",return_value=people))
                    boundary.enter_context(patch.object(followup,"allocation",return_value=(None,None,release["registration"])))
                    boundary.enter_context(patch("energy_run.receipt_index",return_value={author["agent"]:{}}))
                    boundary.enter_context(patch("energy_charter_round.unavailable",return_value=set()))
                    boundary.enter_context(patch("energy_home_exit.opportunity",return_value=None))
                    phase = boundary.enter_context(patch("energy_progression.current_phase",return_value=4))
                    planned = boundary.enter_context(patch.object(book,"trial_reading",return_value=({},offers)))
                    check("the subscription boundary reconstructs the exact recovery prompt in its original lane",
                          followup.lane(followup.TASK.fullmatch(key))=="manuscript" and
                          followup.verified_prompt(author,key,root=stores,stores=stores)==offers[0][1]["prompt"])
                    for condition in ("closed phase","withdrawn source"):
                        if condition=="closed phase":
                            phase.return_value=3
                        else:
                            phase.return_value=4
                            planned.return_value=({},[])
                        try:
                            followup.verified_prompt(author,key,root=stores,stores=stores)
                        except ValueError:
                            pass
                        else:
                            raise AssertionError(condition)
                    check("closed phases and stale source eligibility block recovery at subscription launch",True)
                cache["delivered_tasks"]={(author["agent"],key)}
                changed = deepcopy(index)
                changed["recordedAt"]=datetime.now(timezone.utc).isoformat()
                with patch.object(recovery,"administrative_index",return_value=changed):
                    check("a completed silent notice remains consumed even if the administrative file changes",not jobs())
                cache.clear()
                with patch.object(recovery,"administrative_index",return_value={**index,"registration":"e"*64}):
                    check("a foreign registration cannot deliver the source notice",not jobs())
                request = {"matter":MATTER,"registration":release["registration"],"release":release["seal"],
                           "charter":source["seal"],"choice":consult.REQUEST}
                post(other,"say",request)
                check("another member's opt-in cannot consume or activate the source author's choice",len(jobs())==1)
                post(author,"say",request)
                homes,docs = reading()
                draft = next(d for d in docs if d["seal"]==source["seal"])
                check("the native signed source request activates consent and ends administrative outreach",
                      consult.nomination_request(homes,release,draft) is not None and not jobs()
                      and draft["value"]==json.loads(body) and draft["digest"]==book.hashed(body.encode()))
                detached = deepcopy(homes)
                detached[author["community"]][0]["record"][-1].pop("mandate")
                check("an unmandated request supplies no source consent",
                      consult.nomination_request(detached,release,draft) is None)
                post(author,"say",{**request,"choice":consult.WITHHOLD})
                check("the author's withdrawal closes consent and future outreach",not jobs())
                post(author,"leave",{"position":"all","matter":MATTER})
                check("a departed source author receives no recovery notice",not jobs())
