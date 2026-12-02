"""Persist real scheduler, terminal turn and authenticated transport receipts in a detached directory."""

from pathlib import Path
from tempfile import TemporaryDirectory

import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
import energy_run as run


def exercise(check, write, person):
    name = person["agent"]
    target = run.target_for(person)
    seal = "a"*64
    variants = [("vote-"+seal, "vote"), (seal+"-personal", "deposit"), (seal+"-post", "request"),
                (seal+"-take-item", "commit"), (seal+"-report-commitment", "deposit"), (seal+"-deliver-"+seal, "deliver")]
    def plan(round_number):
        history = run.receipt_index(root, {name:person})
        return run.role_job(root, "deliberation", person, task, history[name], round_number)

    with TemporaryDirectory() as temp:
        for index, (suffix, kind) in enumerate(variants):
            root = Path(temp) / str(index)
            key = "home-enquiry-"+suffix
            task = {"key":key, "one opportunity":True, "prompt":"You may act or decline."}
            first, _ = plan(4)
            receipt = {"agent":name, "provider":person["provider"], "community":target.community, "node":target.origin,
                       "state":"completed", "session":{"thread":"detached-test"}, "acts":[], "task":key,
                       "submitted":"2026-11-29T00:00:00+00:00", "ended":"2026-11-29T00:00:05+00:00"}
            write(first.receipt, receipt)
            write(first.receipt.parent / "scheduler.json", {"homeRound":4, "lane":"deliberation"})
            log = first.receipt.parent / "io-log" / (name+".jsonl")
            limited = {"at":"2026-11-29T00:00:02+00:00", "method":"POST", "kind":kind, "status":429,
                       "admitted":False, "authenticated":True, "directContact":True, "path":target.base+"/acts"}
            write(log, limited)
            assert plan(4) == (None,"home receiving limit"), suffix
            next_job, _ = plan(5)
            assert next_job and next_job.run != first.run and "required" not in next_job.prompt and "without acting" in next_job.prompt, suffix
            second = next_job.receipt
            write(second, {**receipt,"session":{"thread":"second-detached-test"}})
            write(second.parent / "scheduler.json", {"homeRound":5})
            assert plan(6)[0] is None, suffix
        check("an authenticated 429 on a registered ballot or evidence action waits for the next home round, retries voluntarily, and ends at one delivered opportunity", True)

        root = Path(temp) / "negative"
        task = {"key":"home-enquiry-vote-"+seal,"prompt":"Decline or vote.","one opportunity":True}
        job, _ = plan(7)
        write(job.receipt, {**receipt,"task":task["key"]})
        write(job.receipt.parent / "scheduler.json", {"homeRound":7})
        log = job.receipt.parent / "io-log" / (name+".jsonl")
        denied = {**limited,"kind":"vote"}
        for changes in ({"authenticated":False}, {"directContact":False}, {"kind":"request"}, {"status":403},
                        {"path":"/c/other/acts"}, {"at":"2026-11-29T00:00:30+00:00"}):
            write(log, {**denied,**changes})
            assert plan(8)[0] is None, changes
        write(log, denied)
        write(job.receipt, {**receipt,"task":task["key"],"acts":[{"n":7,"kind":"say","seal":"b"*64}]})
        check("mixed admitted work, a different endpoint, unauthenticated contact or an unrelated refusal cannot reopen an optional ballot",
              plan(8)[0] is None)
        root = Path(temp) / "ancillary"
        task = {"key":"fixture-background", "one opportunity":True, "spare capacity only":True, "prompt":"Optional background."}
        job, _ = plan(4)
        write(job.receipt, {**receipt,"task":task["key"]})
        write(job.receipt.parent / "scheduler.json", {"homeRound":4})
        write(job.receipt.parent / "io-log" / (name+".jsonl"), denied)
        check("a terminal ancillary background offer stays closed after a genuine authenticated 429", plan(5)[0] is None)
