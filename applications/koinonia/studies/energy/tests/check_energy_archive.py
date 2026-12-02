"""Collect a synthetic authenticated record and exercise the climate book's archival boundaries."""

import json
import os
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
import energy_archive as run
import energy_progression as progress
import issue_energy as issuance
from energy_roster import grant_for, household_for, roster, target_for
from koinonia import passports
from koinonia.dispatch.client import Community
from koinonia.gateway import Gateway
from koinonia.node import Node
from prepare_energy_ground import prepare
from science import communities as api


def check(name, result):
    print(json.dumps({"kind": "assert", "name": "energy archive: " + name, "ok": bool(result)}))
    assert result, name


def denied(fn):
    try:
        fn()
    except (OSError, ValueError):
        return True
    return False


def main():
    api.ENGINE.keep(1)
    from check_energy_archive_ballots import run as check_offline_custody
    check_offline_custody(check,denied)
    from check_energy_archive_refusals import fabricated, run as check_provider_refusals
    check_provider_refusals(check, denied)
    people = roster()
    p = people[0]
    target = target_for(p)
    home = target.community
    with TemporaryDirectory() as tmp, patch.dict(os.environ, {"APPDATA": tmp}):
        base = Path(tmp)
        fabricated(base / "koinonia-energy-dispatch", p, typed=True)
        report = {"execution":{"providers":{"openai":{"receipt_states":{"subscription refused":1}}}}}
        store = base / "node"
        prepare(store, target.origin + "/")
        node = Node(store, name="s", url=target.origin + "/")
        principal = passports.found_household(node, "author", [{"id": "author/" + p["agent"], "provider": "openai"}], household_for(p))
        issued = passports.issue(node, principal, "author", {**grant_for(p), "id": issuance.grant_id(p)})
        settings = run.book_agents.settings()
        settings.mkdir(parents=True)
        issuance.save_issued(p, {"admitted": True, **issued}, settings)
        gateway = Gateway(node)
        calls = []
        def exchange(self, method, path, route, wire, headers, body):
            calls.append((method, path))
            status, value, _, _ = gateway.handle(method, route, {}, headers, body, "127.0.0.1")
            return status, json.dumps(value).encode(), value
        private = base / "restricted" / "one.json"
        secret = "private synthetic deliberation x710"
        with patch.object(Community, "exchange", exchange):
            connected = Community(p["agent"], base, target)
            for kind, path, message in (("POST", "/present", {}),
                                        ("POST", "/acts", {"kind": "say", "fields": {"message": secret}})):
                assert connected.request(kind, target.base + path, target.base + path, message)[0] == 201
            out = run.capture(p, home, private)
            check("the authenticated capture is reused without issuing another GET",
                  run.capture(p, home, private) == out and calls.count(("GET", target.base + "/record/mine")) == 1)
        src = store / "communities" / home / "hosted.json"
        public, prov = run.verify_capture(out, src, p, home)
        text = run.encoded([public, prov])
        check("the independent native replay verifies every authenticated act and journal inclusion",
              len(public["acts"]) >= 2 and len(public["journal"]) >= 2 and bool(prov["wasInformedBy"])
              and run.sha(out) == public["response_sha256"])
        check("only prehashed inclusion leaves and scoped native PROV pass the public boundary",
              secret not in text and issued["credential"] not in text and '"envelope"' not in text and '"entry":{' not in text
              and '"passport"' not in text and all(run.behaviour.included_hash(bytes.fromhex(row["leaf_sha256"]),
              row["proof"], public["heads"][head]["root"]) for field, head in (("acts", "chronicle"), ("journal", "journal"))
              for row in public[field]))
        shorter = json.loads(out)
        shorter["package"]["chronicle"]["acts"].pop()
        check("a valid subset cannot impersonate the party's complete exit record",
              denied(lambda: run.verify_capture(json.dumps(shorter).encode(), src, p, home)))
        with patch.object(run, "edition", return_value={"complete": False, "faults": []}), patch.object(run, "capture") as collect:
            check("no private capture starts or directory appears for an unfinished edition",
                  denied(lambda: run.archive_run(people, base / "empty", stores=store)) and not collect.called and not (base / "empty").exists())
        # Exercise publication with the genuine authenticated record. The synthetic
        # edition and collection boundary stand in for eight real finished trials.
        registration = run.sha(b"synthetic registration")
        parts, _ = progress.roots(store)
        prev = registration
        for n, word in enumerate(("one", "two", "three", "four", "five"), 1):
            evt = run.archive.sealed(prev, when="2026-11-29T00:00:00Z", who="fixture",
                                     what=f"phase {n} closed", about="h", note=json.dumps({"registration":registration,
                                     "communities":{},"decisions":{},"private":"restricted-synthetic-phase-contents"}))
            progress.save(parts / "h" / ("phase-" + word + "-closure.json"), evt)
            prev = evt["seal"]
        synthetic = {"complete": True, "faults": [], "trials": {"h": {"closure": {"registration": registration, "seal": prev}}}}
        destination = base / "release" / "edition"
        version = run.sha(run.encoded(synthetic).encode())
        paper = destination / version
        paper.mkdir(parents=True)
        pdf = b"synthetic typeset document"
        (paper / "book.pdf").write_bytes(pdf)
        (paper / "edition.json").write_text(run.encoded(synthetic))
        (destination / "final-edition.json").write_text(json.dumps({"version": version, "pdf_sha256": run.sha(pdf), "pages": 1}))
        with (patch.object(run, "edition", return_value=synthetic), patch.object(run, "checked_pdf", return_value=1),
              patch.object(run, "publication_report", return_value=report) as reporting,
              patch.object(run, "collection_targets", return_value=[(p, "h", home, src)]),
              patch.object(Community, "exchange", exchange)):
            got = run.archive_run(people, destination, stores=store)
            second = run.archive_run(people, destination, stores=store)
            bag = Path(got["bag"])
            check("Archeion validates the public BagIt and a repeat returns the same immutable package",
                  got == second and (bag / "data/journal.jsonl").is_file() and calls.count(("GET", target.base + "/record/mine")) == 2)
            check("the public run report is frozen once and bound to its archive",
                  reporting.call_count == 1 and json.loads((bag / "data/run-report.json").read_bytes()) == report)
            check("an exported terminal BagIt binds the precise provider certificate kept in private custody",
                  json.loads((bag / "data/provider-refusals.json").read_bytes())["count"] == 1 and
                  run.verify_private_refusals(bag,settings.parent / "koinonia-energy-archive" / version,people)["verified"] == 1)
            check("the independent public reader refuses to pass a one-party fixture as the full 200-person archive",
                  denied(lambda: run.verify_public(bag)))
            check("the archival payload excludes the participant's private text and bearer",
                  all(secret.encode() not in f.read_bytes() and issued["credential"].encode() not in f.read_bytes()
                      and b"restricted-synthetic-phase-contents" not in f.read_bytes() and b"private fabricated" not in f.read_bytes()
                      for f in bag.rglob("*") if f.is_file()))
            (bag / "data/index.json").write_bytes(b"corrupt")
            check("a damaged prior bag is detected and never silently overwritten",
                  denied(lambda: run.archive_run(people, destination, stores=store)) and (bag / "data/index.json").read_bytes() == b"corrupt")
        withdrawal = run.archive.sealed(registration, when="2026-11-29T00:01:00Z", who="fixture",
                                       what="trial closed without publication", about="w", note="fixture withdrawal")
        progress.save(parts / "w" / "trial-withdrawal.json", withdrawal)
        terminal = {"complete": False, "all_withheld": True, "faults": [], "trials": {"w": {"withheld": True, "withdrawal": {
            "registration": registration, "phase": 1, "seal": withdrawal["seal"]}}}}
        mixed = {**synthetic, "trials": {**synthetic["trials"], **terminal["trials"]}}
        series = run.trial_receipts(store, mixed, base / "private-mixed")
        check("a mixed edition preserves a completed trial and a withdrawn trial at their own terminal seals",
              len(series["h"]["events"]) == 5 and len(series["w"]["events"]) == 1
              and series["h"]["terminal"] == prev and series["w"]["terminal"] == withdrawal["seal"])
        withdrawn_version = run.sha(run.encoded(terminal).encode())
        held = destination / withdrawn_version
        held.mkdir()
        (held / "edition.json").write_text(run.encoded(terminal))
        (destination / "final-edition.json").write_text(json.dumps({"version": withdrawn_version, "book": False,
                                                                   "pdf": None, "pdf_sha256": None, "pages": 0}))
        with (patch.object(run, "edition", return_value=terminal), patch.object(run, "checked_pdf") as pdf_check,
              patch.object(run, "publication_report", return_value=report),
              patch.object(run, "collection_targets", return_value=[(p, "w", home, src)]),
              patch.object(Community, "exchange", exchange)):
            terminal_bag = Path(run.archive_run(people, destination, stores=store)["bag"])
            chain = json.loads((terminal_bag / "data/experiment-journal.json").read_bytes())["w"]
            check("a verified opt-out archives the terminal withdrawal and real returns without a book or invented phases",
                  not pdf_check.called and len(chain["events"]) == 1 and chain["terminal"] == withdrawal["seal"]
                  and chain["events"][0]["previous"] == registration
                  and json.loads((terminal_bag / "data/index.json").read_bytes())["pdf_sha256"] is None)


if __name__ == "__main__":
    main()
