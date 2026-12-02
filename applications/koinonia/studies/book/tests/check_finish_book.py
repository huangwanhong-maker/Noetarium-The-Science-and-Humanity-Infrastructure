"""The unattended runner on a simulated office transport. No model sessions or live writes."""

from contextlib import nullcontext
from pathlib import Path
import json
import sys
from tempfile import TemporaryDirectory
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
import finish_book as runner


def check(name, condition):
    print(json.dumps({"kind": "assert", "name": "book completion runner: " + name, "ok": bool(condition)}))
    assert condition, name


def item(ident, kind, state, parent=""):
    return {"id": ident, "kind": kind, "state": state, "of": parent, "takings": [], "deliveries": [], "reviews": []}


section = item("s", "section", "delivered")
section["deliveries"] = [{"by": "writer", "artefact": "first", "check": "pending"}]
brief = {"you": {"mandate": {"kinds": ["attest", "answer", "request", "accept"]}},
         "work": [{"kind": "check", "id": "s", "what": "under the section standard"},
                  {"kind": "vote", "id": "assembly"}, {"kind": "answer", "id": "q"}]}
tasks = runner.task_versions([section], brief)
check("only tasks on the routed office briefing and its actual mandate wake the steward",
      [row[:2] for row in tasks] == [("answer", "q"), ("check", "s")])
brief["work"][0]["what"] = "due at a later instant"
check("wording or an unrelated open section does not trigger another paid docket",
      tasks == runner.task_versions([section, item("other", "section", "open")], brief))
brief["work"] = []
open_overview = item("overview", "overview", "open")
offer = {"kind": "award", "id": "writer-offer"}
check("opening the overview or receiving an offer cannot wake a steward whose mandate lacks take",
      not runner.task_versions([open_overview], brief)
      and not runner.task_versions([open_overview], {**brief, "work": [offer]}))
award_brief = {"you": {"mandate": {"kinds": ["take"]}}, "work": [offer]}
check("a routed offer needs the literal take power to wake its office",
      runner.task_versions([open_overview], award_brief) == [("award", "writer-offer", None)])
section["deliveries"][0]["check"] = "passed"
review = item("review", "review", "open", "s")
check("a passed delivery needs review work once and parks while its posted review is open",
      len(runner.task_versions([section], brief)) == 1 and not runner.task_versions([section, review], brief))
review["state"] = "accepted"
section["reviews"] = [{"delivery": 0, "verdict": "adopt"}]
check("a reviewed version does not request review again", not runner.task_versions([section, review], brief))
section["deliveries"].append({"by": "writer", "artefact": "second", "check": "passed"})
check("a new revision receives its own review request despite an earlier accepted review",
      runner.task_versions([section, review], brief)[0][:2] == ("post review", "s"))

with TemporaryDirectory() as tmp:
    path = Path(tmp)
    proposal = "a" * 64
    calls = []
    packet = {"proposal_sha256": proposal}
    directory = path / "steward-session-test"
    directory.mkdir()
    def launch(_packet, _stage, _output, *, before_turn):
        before_turn(directory)
        calls.append(1)
    with patch.object(runner.book_office, "ROOT", path), patch.object(runner.book_office, "exclusive", return_value=nullcontext()), \
            patch.object(runner.book_appointment, "prepare", return_value=packet), patch.object(runner.book_appointment, "local_passport"), \
            patch.object(runner.office, "ready"), patch.object(runner.office, "launch", side_effect=launch):
        first = runner.run_office(path, proposal, tasks)
        second = runner.run_office(path, proposal, tasks)
        check("the same actionable docket survives a restart and starts one turn", len(calls) == 1 and first != second)
        changed = [("answer", "other", None)]
        def interrupted(_packet, _stage, _output, *, before_turn):
            before_turn(directory)
            raise ConnectionError("test interruption")
        with patch.object(runner.office, "launch", side_effect=interrupted):
            try:
                runner.run_office(path, proposal, changed)
            except ConnectionError:
                pass
        check("an uncertain paid submission blocks even a newly changed docket",
              runner.run_office(path, proposal, [("answer", "third", None)]) == "office turn requires reconciliation")
        runner.save(directory / "recovery-status.json", {"agents": {"codex-steward": {"state": "completed"}}})
        check("a definitive terminal receipt reconciles the uncertain attempt without replaying it",
              runner.run_office(path, proposal, changed) == "waiting for docket change" and len(calls) == 1)
        with patch.object(runner.office, "launch", side_effect=OSError("before turn")):
            try:
                runner.run_office(path, proposal, [("answer", "third", None)])
            except OSError:
                pass
        check("a pre-submission infrastructure failure can recover automatically",
              runner.run_office(path, proposal, [("answer", "third", None)]) == "steward turn completed" and len(calls) == 2)
    overview = item("overview", "overview", "waiting")
    with patch.object(runner.book_office, "public", return_value={"work": [section, overview]}), \
            patch.object(runner, "steward_brief") as private, patch.object(runner.book_final, "build", return_value={"pages": 3}) as build:
        check("monitor mode makes no private office reads, appointments or model calls",
              runner.cycle(path, path)["state"] == "watching the community" and not private.called and not build.called)
        section["state"] = overview["state"] = "accepted"
        result = runner.cycle(path, path, proposal)
        check("the final build runs only when the sections and overview are accepted",
              result["state"] == "final edition verified" and result["edition"]["pages"] == 3 and not private.called)
