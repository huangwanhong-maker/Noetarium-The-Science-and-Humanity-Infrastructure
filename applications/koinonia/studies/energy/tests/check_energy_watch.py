"""Fixture checks of unattended Book 2 observations. No model or trial node is contacted."""

from contextlib import ExitStack
import json
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
import energy_watch as watch
from energy_roster import original_roster


def check(name, value):
    print(json.dumps({"kind": "assert", "name": "Book 2 overnight: " + name, "ok": bool(value)}))
    assert value, name


def main():
    clock = "2026-11-28T18:00:00+00:00"
    prior = "2026-11-28T17:59:00+00:00"
    people = [next(p for p in original_roster() if p["provider"] == provider) for provider in watch.PROVIDERS]
    codex, claude = people
    addresses = [(p, {"seal": str(i + 1) * 64, "community": p["community"]}) for i, p in enumerate(people)]
    feed = {"asOf": clock, "title": watch.TITLE, "roster": 2, "trials": [
        {"id": "humanist-1", "port": 9431, "faults": 0, "missing": 0,
         "communities": [{"id": name, "status": "verified"} for name in watch.COMMUNITIES]}], "faults": 0, "invalidReceipts": 0,
        "acts": 0, "actors": 0, "status": "complete", "recentActs": []}
    with TemporaryDirectory() as directory, ExitStack() as mocks:
        root = Path(directory)
        http = mocks.enter_context(patch.object(watch, "read_feed", return_value=feed))
        notices = mocks.enter_context(patch.object(watch.dispatch, "addressed_requests", return_value=addresses + addresses))
        limited = mocks.enter_context(patch.object(watch.dispatch, "limited_presentations", create=True, return_value=[]))
        spawn = mocks.enter_context(patch.object(watch, "spawn_dispatch", return_value=123))
        def read(previous=None):
            return watch.observe(root, previous or {}, instant=clock, people=people)
        def receipt(path, person, state):
            path.parent.mkdir(parents=True, exist_ok=True)
            row = {"agent":person["agent"], "provider":person["provider"], "node":"http://127.0.0.1:9431",
                   "state":state, "submitted":prior}
            if state == "completed":
                row.update(ended=prior, session={"stub":"fixture"})
            watch.save(path, row)
        for index, person in enumerate(people):
            if index == 0:
                receipt(root / "community-1" / person["agent"] / "turn.json", person, "completed")
        heart = root / "notice-watch.json"
        watch.save(heart, {"observed":clock, "state":"watching addressed requests"})
        result = read()
        check("signed wake requests are deduplicated per recipient and pending is attributed by provider",
              result["state"] == "Invitations awaiting OpenAI" and result["pendingInvitations"] == {"openai":1,"anthropic":1}
              and result["waitingForOpening"] == {"openai":0,"anthropic":1})
        check("last activity uses receipt and admitted act time, independently of heartbeat",
              result["lastActivity"] == prior and result["noticeWorker"]["observed"] == clock)
        check("healthy community records establish that no conference has been founded despite a completion label",
              result["completion"] == "unfinished: no conference founded" and result["conferencesObserved"] == 0)
        feed["trials"][0]["communities"].append({"id":watch.CONFERENCE, "status":"verified"})
        conference = read()
        check("a verified conference is counted while book closure awaits evidence",
              conference["completion"] == "closure not verified" and conference["conferencesObserved"] == 1)
        feed["trials"][0]["communities"].pop()
        route = root / "notices" / "9431" / codex["community"] / addresses[0][1]["seal"] / codex["agent"] / "turn.json"
        receipt(route, codex, "submitted")
        result = read()
        check("pending result is distinguished and inhibits another recovery", result["state"] == "Provider result pending"
              and watch.recover(root, result) is None and not spawn.called)
        late = watch.observe(root, {}, people=people, instant="2026-11-28T18:16:00+00:00")
        check("an overdue result remains a submitted receipt and is separately flagged for reconciliation",
              late["overdueSubmissions"] == [codex["agent"]] and late["turns"]["submitted"] == 1)
        with patch.object(watch, "read_feed", return_value={**feed, "asOf":"2026-11-28T18:16:00+00:00"}):
            late = watch.observe(root, {}, people=people, instant="2026-11-28T18:16:00+00:00")
        check("an overdue submission blocks any new turn even when all observation sources are healthy",
              late["state"] == "Receipt reconciliation required" and watch.recover(root, late) is None and not spawn.called)
        receipt(route, codex, "needs reconciliation")
        result = read()
        check("an uncertain prior submission inhibits recovery", result["state"] == "Receipt reconciliation required"
              and watch.recover(root, result) is None and not spawn.called)
        receipt(route, codex, "completed")
        result = read()
        check("remaining invitations can belong only to the other provider",
              result["state"] == "Invitations awaiting Anthropic" and result["pendingInvitations"]["openai"] == 0)
        limited.return_value = [codex]
        result = read()
        check("only confirmed restricted presentations qualify", result["state"] == "Recoverable opening presentations"
              and result["recoveryAgents"] == [codex["agent"]])
        receipt(route, codex, "needs reconciliation")
        check("a submission becoming uncertain after the snapshot inhibits a launch under the cohort lock",
              watch.recover(root, result)["action"] == "deferred for newer receipt" and not spawn.called)
        receipt(route, codex, "completed")
        with watch.dispatcher_locks(root, ["energy-cohort"]):
            action = watch.recover(root, result)
        check("an occupied dispatch lock defers to its owner", action["action"] == "cohort lock busy" and not spawn.called)
        watch.recover(root, result)
        arguments = spawn.call_args.args[0]
        check("recovery launches only the named OpenAI agent via guarded round two",
              arguments == ["--retry-limited-presentations","--provider","openai","--agent",codex["agent"],
                            "--round","2","--max-active","1","--dispatch"])
        check("a recently started worker is not duplicated", watch.recover(root, result) is None and spawn.call_count == 1)
        watch.save(root / "overnight-launches.json", {codex["agent"]: {"observed":prior,"count":watch.MAX_LAUNCH_ATTEMPTS}})
        capped = read()
        check("preflight startups are bounded across supervisor restarts even without a target receipt",
              capped["state"] == "Presentation repair requires inspection" and not capped["recoveryAgents"]
              and capped["deferredRecoveryAgents"] == [codex["agent"]] and watch.recover(root,capped) is None)
        limited.return_value = []
        notices.return_value = []
        result = read()
        check("an empty eligible queue leaves the unfounded conference visible", result["state"] == "Eligible requests exhausted"
              and result["completion"] == "unfinished: no conference founded")
        http.side_effect = OSError()
        result = read(result)
        check("feed outages retain the last good reading and inhibit recovery", result["faults"] == ["energy feed unavailable"]
              and result["lastGoodObserved"] == clock and result["lastActivity"] == prior and watch.recover(root,result) is None)
        check("an offline feed cannot establish an absent conference",
              result["completion"] == "observation unavailable" and result["conferencesObserved"] is None)
        http.side_effect = None
        feed["trials"][0]["missing"] = 1
        partial = read()
        check("a partial trial blocks recovery and confers no closure evidence",
              partial["state"] == "Observation incomplete" and partial["conferencesObserved"] is None)
        feed["trials"][0]["missing"] = 0
        watch.save(heart, {"observed":"2026-11-20T18:00:00+00:00", "state":"watching addressed requests"})
        result = read()
        with watch.dispatcher_locks(root, ["energy-notice-watcher-openai"]):
            check("a slow notice worker holding its lock stays in place", watch.recover(root,result) is None)
        action = watch.recover(root,result)
        check("an expired absent worker is restarted only through its native OpenAI watcher",
              action["action"] == "notice watcher started" and spawn.call_args.args[0] ==
              ["--watch-notices","--provider","openai","--max-active","4"])
        with patch.object(watch, "observe", return_value=result):
            before = spawn.call_count
            (root / "overnight-last-good.json").write_text("interrupted write", encoding="utf-8")
            (root / "overnight-status.json").write_text("[]", encoding="utf-8")
            watch.tick(root, False)
            watch.tick(root, False)
            events = (root / "overnight-history.jsonl").read_text(encoding="utf-8").splitlines()
            check("observation persists a heartbeat and only state changes without starting workers",
                  len(events) == 1 and watch.read_json(root / "overnight-status.json")["observed"] == clock
                  and spawn.call_count == before)
    with TemporaryDirectory() as directory, ExitStack() as mocks:
        root = Path(directory)
        edition = root / "run" / "edition"
        p = watch.roster()[0]
        run_status = root / "energy-run-status.json"
        healthy = {"participants":200,"observed":clock,"lastSuccessfulObservation":clock,"state":"waiting for community records"}
        watch.save(run_status, healthy)
        observed = lambda at=clock: watch.guard_supervisor(root, instant=at, destination=edition)
        launch = watch.spawn_supervisor
        start = mocks.enter_context(patch.object(watch, "spawn_supervisor", return_value=777))
        mocks.enter_context(patch.object(watch, "spawn_dispatch", side_effect=AssertionError("legacy dispatcher called")))
        with watch.dispatcher_locks(root, ["energy-run-supervisor"]):
            check("a healthy holder can be idle without a duplicate or any provider call",
                  observed()["state"] == "dispatcher owns its singleton" and not start.called)
        (root/"drain-supervisor").touch()
        check("the rolling watchdog preserves a manual drain", observed()["state"] == "manual drain" and not start.called)
        (root/"drain-supervisor").unlink()
        watch.save(run_status, {**healthy,"state":"edition and run archived"})
        check("an archived run remains terminal", observed()["state"] == "run archived" and not start.called)
        watch.save(run_status, healthy)
        version = "a" * 64
        edition.mkdir(parents=True)
        watch.save(edition/"final-edition.json", {"version":version})
        bag = edition.parent/"run-archive"/version
        (bag/"data").mkdir(parents=True)
        watch.save(bag/"data/index.json", {"version":version})
        with patch("energy_archive.verify_public", return_value="tag") as verify:
            check("a verified bound archive suppresses a launch even if the last worker heartbeat predates filing",
                  observed()["state"] == "run archived" and not start.called and verify.call_args.args == (bag,))
        (edition/"final-edition.json").unlink()
        with watch.dispatcher_locks(root, ["energy-cohort"]):
            check("an external dispatcher owns its cohort through the entire wave",
                  observed()["state"] == "another process owns the cohort" and not start.called)
        pending = root/"community-1"/p["agent"]/"turn.json"
        pending.parent.mkdir(parents=True)
        watch.save(pending, {"agent":p["agent"],"node":"http://127.0.0.1:"+str(p["port"]),"provider":"openai",
                             "community":p["community"],"state":"submitted","submitted":prior,"sessionPid":155})
        with patch.object(watch, "host_alive", return_value=True):
            check("an orphaned live provider session prevents a competing launch",
                  observed()["state"] == "awaiting a prior subscription session" and not start.called)
        incomplete = watch.read_json(pending)
        watch.save(pending, {**incomplete, "sessionPid":None})
        check("a prior submission with unknown provider liveness remains suspended",
              observed()["state"] == "awaiting a prior subscription session" and not start.called)
        watch.save(pending, incomplete)
        with patch.object(watch, "host_alive", return_value=False):
            check("the missing worker can restart with its normal receipt reconciliation protections",
                  observed()["workerPid"] == 777 and start.call_count == 1)
            check("a startup reservation survives a monitor restart", observed()["state"] == "startup cooldown" and start.call_count == 1)
            watch.save(root/"dispatcher-watch-launches.json", {"observed":prior,"consecutive":watch.MAX_LAUNCH_ATTEMPTS})
            check("consecutive unsuccessful launches have a durable limit", observed()["state"] == "restart limit reached")
        with watch.dispatcher_locks(root, ["energy-run-supervisor"]):
            later = "2026-11-28T18:05:00+00:00"
            watch.save(run_status, {**healthy,"observed":later})
            check("an observed healthy recovery clears the prior crash streak",
                  observed(later)["consecutiveLaunches"] == 0)
        with patch.object(watch.subprocess, "Popen") as process:
            process.return_value.pid = 111
            # Independently exercise the real launch command while intercepting the OS process.
            check("the only child command is the four-slot rolling supervisor with no resume flag",
                  launch() == 111 and process.call_args.args[0][3:] ==
                  [str(watch.APP/"energy_run.py"),"--watch","--max-active","4"])


if __name__ == "__main__":
    main()
