"""The one-time convener notice on a detached five-home native fixture."""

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
import energy_convener_notice as notice
import energy_manuscript as book
from energy_deliberation import snapshot
from energy_roster import COMMUNITIES, MATTER
from koinonia.gateway import Gateway
from koinonia.node import Node


def isolated(check, people, original, credentials):
    with TemporaryDirectory() as temp:
        stores = Path(temp)
        trial = original.folder.name
        node = Node(copytree(original.folder, stores / trial), url=original.url, rate=6000)
        gateway = Gateway(node)
        convener = next(p for p in people if p["convener"])
        author = next(p for p in people if p["community"] != convener["community"] and p["role"] == "writer")
        def post(person, kind, fields, text=None):
            home = person["community"]
            node.tick(home)
            body = {"kind":kind, "fields":fields}
            if text is not None:
                body["body"] = text
            code, reply, _, _ = gateway.handle("POST", f"/c/{home}/acts", {},
                {"Authorization":"Bearer " + credentials[person["agent"]]["credential"]}, body, "127.0.0.1")
            assert code == 201, (kind, reply.get("refused"))
            return {k:reply[k] for k in ("n", "seal")}
        remit = post(convener, "say", {"channel":"book coordination", "matter":MATTER, "recipient":"all",
                                      "message":"I convene our exchange. We may share our public contributions."})
        release = {"registration":"6"*64, "seal":"8"*64, "heads":{h:dict(node.session(h).head) for h in COMMUNITIES}}
        start = (datetime.now(timezone.utc) - timedelta(hours=1)).isoformat()
        auth = {"authorizedAt":start, "registration":release["registration"]}
        fields = {"matter":MATTER, "within":book.HOLDING, "series":book.SERIES, "kind":"document", "document":"charter",
                  "topic":"charter", "round":"charter-origin-1", "registration":release["registration"], "release":release["seal"]}
        def deposit(holding, publish):
            text = book.encoded({**{k:"An author's " + k + " term" for k in book.CHARTER}, "publish":publish})
            sha = book.hashed(text.encode())
            ref = post(author, "deposit", {**fields, "holding":holding, "digest":sha}, text)
            return {**ref, "home":author["community"], "holding":holding, "author":author["agent"], "digest":sha}
        opened = deposit("public charter fixture", True)
        reserved = deposit("reserved charter fixture", False)
        post(convener, "say", {"matter":MATTER, "choice":"retain charter without instrument"})
        index = {"format":notice.FORMAT, "recordedAt":datetime.now(timezone.utc).isoformat(), "recipient":convener["agent"],
                 "trial":trial, "home":convener["community"], "registration":release["registration"], "release":release["seal"],
                 "remit":remit, "sources":[opened]}
        path = stores / notice.FILE
        def save(data):
            path.write_text(json.dumps(data), encoding="utf-8")
        def jobs(cache=None):
            homes = {h:snapshot(stores, trial, h, {}) for h in COMMUNITIES}
            docs = [d for raw, fold in homes.values() for d in book.documents(raw, fold, people, release)[0]]
            return notice.jobs(trial, people, homes, docs, release, cache or {})
        with patch.object(notice, "STUDY", stores), patch.object(notice, "authorization", return_value=auth):
            check("an unpublished administrative index creates no notice", not jobs())
            save(index)
            result = jobs()
            check("only the serving signatory receives one optional informational turn", len(result) == 1
                  and result[0][0] == convener and result[0][1]["one opportunity"] and result[0][1]["spare capacity only"])
            task = result[0][1]
            check("the convener receives the participant reading route without an arm label or a request",
                  task["key"] == notice.task_key(index) and trial not in task["prompt"] and "@published-charters" in task["prompt"]
                  and "notice requests no work or response" in task["prompt"] and "end this turn without acting" in task["prompt"])
            check("completed or exhausted notices of this kind prevent repeat delivery after an index edit",
                  all(not jobs({state:{(convener["agent"], notice.PREFIX + "1"*64)}})
                      for state in ("delivered_tasks", "exhausted_tasks")))
            for label, amendment in (("old release", {"release":"7"*64}), ("other trial", {"trial":"different"}),
                    ("wrong recipient", {"recipient":author["agent"]}), ("unverified remit", {"remit":{**remit, "seal":"1"*64}}),
                    ("future notice", {"recordedAt":(datetime.now(timezone.utc)+timedelta(days=1)).isoformat()}),
                    ("reserved manuscript", {"sources":[reserved]}), ("mismatched holding", {"sources":[{**opened, "holding":"different"}]}),
                    ("duplicate sources", {"sources":[opened, deepcopy(opened)]})):
                save({**index, **amendment})
                check(label + " cannot authorize a convener notice", not jobs())
            save(index)
            post(convener, "say", {"matter":MATTER, "choice":"no further conference contact"})
            check("a subsequent explicit contact refusal closes the convener notice", not jobs())
            post(convener, "leave", {"position":"enquirer", "matter":MATTER})
            check("the notice has no substitute after the recorded convener leaves", not jobs())
