"""Prove private provider refusals can be checked after an invented dispatcher is gone."""

import json
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import patch

import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
import energy_archive as archive
import energy_archive_refusals as custody
from energy_reconciliation import reconcile_usage_limit
from energy_roster import roster, target_for


def fabricated(dispatch, person, typed):
    name = person["agent"]
    task = "fabricated vote"
    turn = "typed turn" if typed else "untyped turn"
    at = "2026-11-29T01:02:03Z"
    target = target_for(person)
    receipt = {"agent":name,"provider":"openai","node":target.origin,"community":target.community,
               "before":1,"state":"needs reconciliation" if typed else "submitted","hostPid":81,"sessionPid":82,
               "submitted":at,"prompt_sha256":"b" * 64}
    if typed:
        key = archive.sha("\0".join(("deliberation",task,name)).encode())[:32]
        folder = dispatch / "tasks" / key / "2" / name
        receipt.update(task=task,error="ValueError")
    else:
        folder = dispatch / "opening" / name
    folder.mkdir(parents=True)
    error = {"codexErrorInfo":"usageLimitExceeded","message":"private fabricated subscription message","additionalDetails":None}
    actor = {**person,"state":"failed","thread_id":"private fabricated thread","turn_id":turn,"completed_turn":turn,
             "dispatched_at":at,"ended":at,"resolved_model":person["model"],"error":error}
    events = [{"state":"starting-turn","at":at,"agent":name,"thread_id":actor["thread_id"],"resolved_model":person["model"]},
              {"state":"dispatched","at":at,"agent":name,"turn_id":turn,"dispatched_at":at},
              {"state":"failed","at":at,"agent":name,"ended":at,"error":error}]
    for filename, value in (("roster.json",[person]),("turn.json",receipt),
                            ("recovery-status.json",{"at":at,"pid":81,"counts":{"failed":1},"agents":{name:actor}})):
        (folder / filename).write_bytes(json.dumps(value, indent=2).encode())
    if typed:
        (folder / "scheduler.json").write_bytes(b'{"lane":"deliberation"}')
    (folder / "recovery-events.jsonl").write_bytes(b"\r\n".join(json.dumps(e).encode() for e in events) + b"\r\n")
    for entry in ("io-log","request-state","wait-state","workdir"):
        (folder / entry).mkdir()
    with patch("koinonia.dispatch_waits.host_alive",return_value=False):
        assert reconcile_usage_limit(folder / "turn.json", receipt, person)
    return folder


def run(check, denied):
    people = roster()[:1]
    person = people[0]
    with TemporaryDirectory() as directory:
        base = Path(directory)
        dispatch, private = base / "dispatch", base / "private"
        check("an unavailable dispatcher cannot establish zero historical refusals",
              denied(lambda: custody.capture_refusals(base / "absent", dispatch, people)))
        # Ordinary HTTP refusal has no provider certificate or reconciled provider turn.
        log = dispatch / "community" / "io-log"
        log.mkdir(parents=True)
        (log / "fixture.jsonl").write_text('{"status":429,"admitted":false}')
        empty = custody.capture_refusals(base / "empty", dispatch, people)
        check("a community HTTP 429 produces zero subscription refusals", empty["count"] == 0)
        folders = [fabricated(dispatch, person, typed) for typed in (False, True)]
        orphan = dispatch / "unfinished" / person["agent"] / "subscription-refusal.json"
        orphan.parent.mkdir(parents=True)
        orphan.write_bytes((folders[0] / orphan.name).read_bytes())
        with patch("koinonia.dispatch_waits.host_alive",return_value=False):
            check("an orphan certificate prevents a partial provider inventory",
                  denied(lambda: custody.capture_refusals(private,dispatch,people)))
            orphan.unlink()
            summary = custody.capture_refusals(private,dispatch,people)
        raw = (private / custody.PRIVATE).read_bytes()
        bundle = json.loads(raw)
        check("original terminal receipts and certificate bytes survive private capture",
              {row["certificateUtf8"].encode() for row in bundle["rows"]} ==
              {(folder / "subscription-refusal.json").read_bytes() for folder in folders}
              and {row["turnUtf8"].encode() for row in bundle["rows"]} == {(folder / "turn.json").read_bytes() for folder in folders})
        public = archive.encoded(summary)
        check("the two public commitments disclose neither operative, private text, task nor provider session",
              summary["count"] == 2 and summary["code"] == "usageLimitExceeded" and
              all(x not in public for x in ("private fabricated",person["agent"],"fabricated vote","turnUtf8","prompt","session")))
        dispatch.rename(base / "retired")
        data = base / "bag" / "data"
        data.mkdir(parents=True)
        (data / custody.PUBLIC).write_bytes(public.encode())
        (data / "index.json").write_text(json.dumps({"provider_refusals_sha256":archive.sha(public.encode())}))
        with patch("koinonia.dispatch_waits.host_alive",side_effect=AssertionError("offline replay inspected a live PID")):
            check("reverification and immutable reuse succeed with an absent dispatcher and historical PIDs",
                  archive.verify_private_refusals(data.parent, private, people)["verified"] == 2 and
                  custody.capture_refusals(private, dispatch, people) == summary)
        report = {"execution":{"providers":{"openai":{"receipt_states":{"subscription refused":1}}}}}
        check("a frozen report undercount is detected", denied(lambda: custody.check_report(summary,report)))
        row = bundle["rows"][0]
        proof = json.loads(row["certificateUtf8"])
        def recheck(proof):
            altered = {**row,"certificateUtf8":archive.encoded(proof)}
            return custody.public_summary(archive.encoded({**bundle,"rows":[altered]}).encode(), people)
        changed = json.loads(proof["sourceUtf8"]["recovery-status.json"])
        changed["agents"][person["agent"]]["turn_id"] = "another provider turn"
        source = archive.encoded(changed)
        check("a rehashed private certificate with a forged provider turn fails substantive offline checking",
              denied(lambda: recheck({**proof,"sourceUtf8":{**proof["sourceUtf8"],"recovery-status.json":source},
                                      "sources":{**proof["sources"],"recovery-status.json":archive.sha(source.encode())}})))
        check("an unexpected private source path is rejected before materialisation",
              denied(lambda: recheck({**proof,"sourceUtf8":{**proof["sourceUtf8"],"../secret":"test"}})))
        check("duplicate terminal provider identities cannot inflate the refusal count",
              denied(lambda: custody.public_summary(archive.encoded({**bundle,"rows":[row,row]}).encode(), people)))
        (private / custody.PRIVATE).write_bytes(archive.encoded({**bundle,"rows":[row]}).encode())
        check("an omitted private refusal violates the public custody commitment",
              denied(lambda: archive.verify_private_refusals(data.parent,private,people)))
        (data / "index.json").write_text("{}")
        check("historical archives explicitly report unavailable provider evidence",
              "coverage" in archive.verify_private_refusals(data.parent,private,people))
