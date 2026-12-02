"""Exercise a frozen missing-outcomes decision across five temporary community records."""

import hashlib
import json
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
import energy_deliberation as assemblies
import energy_progression as progress
import energy_scoring as scorer
from energy_roster import COMMUNITIES, HOUSEHOLD, MATTER, grant_for, roster, target_for
from koinonia import passports
from koinonia.gateway import Gateway
from koinonia.node import Node
from prepare_energy_ground import prepare
from science import archive, communities as api


def check(name, condition):
    print(json.dumps({"kind": "assert", "name": "energy outcomes: " + name, "ok": bool(condition)}))
    assert condition, name


def refused(fn):
    try:
        fn()
    except ValueError:
        return True
    return False


def invite_receipt(root, p, task, at, *, lane="deliberation"):
    """One synthetic host turn. Its public motion and provider terminal evidence are independent fixtures."""
    name = p["agent"]
    key = hashlib.sha256((lane + "\0" + task + "\0" + name).encode()).hexdigest()
    folder = root / "tasks" / key[:32] / "1" / name
    folder.mkdir(parents=True)
    actor = {**p, "state": "completed", "thread_id": "test-thread", "turn_id": "test-turn", "resolved_model": p["model"], "ended": at}
    (folder / "recovery-status.json").write_text(json.dumps({"pid": 123, "agents": {name: actor}, "at": at}), encoding="utf-8")
    events = [{"state": "starting-turn", "thread_id": actor["thread_id"], "resolved_model": p["model"]},
              {"state": "dispatched", "turn_id": actor["turn_id"], "dispatched_at": at}, {"state": "completed", "ended": at}]
    (folder / "recovery-events.jsonl").write_text("".join(json.dumps({"agent": name, "at": at, **e}) + "\n" for e in events), encoding="utf-8")
    turn = {"agent": name, "state": "completed", "provider": "openai", "community": p["community"], "node": target_for(p).origin,
            "hostPid": 123, "session": {"thread": "test-thread", "turn": "test-turn", "model": p["model"]},
            "task": task, "prompt_sha256": hashlib.sha256(b"synthetic task").hexdigest(), "submitted": at, "ended": at}
    path = folder / "turn.json"
    path.write_text(json.dumps(turn), encoding="utf-8")
    return path, turn


def main():
    trial = "humanist-1"
    _, _, registration = scorer.allocation(scorer.STUDY, trial)
    members = [p for p in roster() if p["arm"] == "humanist" and p["replication"] == 1]
    api.ENGINE.keep(1)
    with TemporaryDirectory() as tmp:
        stores = Path(tmp) / "nodes"
        store = stores / trial
        port = "http://127.0.0.1:9431/"
        prepare(store, port)
        node = Node(store, name="energy-climate-trial", url=port)
        gateway = Gateway(node)
        home = passports.found_household(node, "author", [{"id": "author/" + p["agent"], "provider": "openai"} for p in members], HOUSEHOLD)
        tokens = {}
        sponsors = {name: next(p for p in members if p["community"] == name and "propose" in grant_for(p)["kinds"])
                    for name in COMMUNITIES}

        def post(p, path, body):
            route = f"/c/{p['community']}/{path}"
            headers = {"Authorization": "Bearer " + tokens[p["agent"]]}
            status, result, _, _ = gateway.handle("POST", route, {}, headers, body, "127.0.0.1")
            if status == 429:
                node.tick(p["community"])
                status, result, _, _ = gateway.handle("POST", route, {}, headers, body, "127.0.0.1")
            assert status == 201, (status, result.get("refused"))
            return result

        def proposal(p, phase, name, fields):
            return post(p, "acts", {"kind": "propose", "fields": {"matter": MATTER, "decision": "coordinate enquiry",
                        "stage": str(phase), "registration": registration, "id": name, **fields}})

        def vote(p, name):
            post(p, "acts", {"kind": "vote", "fields": {"matter": MATTER, "id": name, "value": "yes"}})

        for p in members:
            issued = passports.issue(node, home, "author", grant_for(p))
            tokens[p["agent"]] = issued["credential"]
            post(p, "present", {"passport": issued["passport"]})
            post(p, "acts", {"kind": "apply", "fields": {"position": "enquirer", "id": "seat-" + p["agent"]}})
        departed = next(p for p in members if p["community"] == COMMUNITIES[-1] and p != sponsors[COMMUNITIES[-1]])
        post(departed, "acts", {"kind": "leave", "fields": {"position": "all"}})
        silent = next(p for p in members if p["community"] == COMMUNITIES[0] and p != sponsors[COMMUNITIES[0]])
        source = stores.parent / "koinonia-energy-dispatch"
        at = "2026-11-27T00:59:00+00:00"
        homes = {}
        for name, sponsor in sponsors.items():
            proposal(sponsor, 2, "pred", {k: "synthetic " + k for k in assemblies.proposal_fields(2, "humanist")})
            born = dict(node.session(name).head)
            for p in members:
                if p["community"] == name and p not in (departed, silent):
                    vote(p, "pred")
            homes[name] = {"head": dict(node.session(name).head), "proposal": "pred",
                           "decision": {"n": born["size"], "seal": node.hosted(name).seals[born["size"]-1]}}
            if name == silent["community"]:
                task = f"{trial}-{name}-p2-vote-" + homes[name]["decision"]["seal"]
                path, turn = invite_receipt(source, silent, task, at)
                local = sorted("author/" + p["agent"] for p in members if p["community"] == name)
                homes[name]["ballot opportunity"] = {"task": task, "electorate": local,
                    "responded on record": [a for a in local if a != "author/" + silent["agent"]],
                    "invited without a recorded response": ["author/" + silent["agent"]]}
        parts, verifier = progress.roots(stores)
        def seal(previous, num, names):
            return archive.sealed(previous, when="2026-11-27T01:00:00Z", who="synthetic registrar",
                                  what=f"phase {num} closed", about=trial,
                                  note=json.dumps({"registration": registration, "communities": names}, sort_keys=True))
        a = seal(registration, 1, {name: {} for name in COMMUNITIES})
        b = seal(a["seal"], 2, homes)
        progress.save(parts / trial / "phase-one-closure.json", a)
        progress.save(parts / trial / "phase-two-closure.json", b)
        marker = verifier / trial / "active.json"
        active = {"phase": 3, "trial": trial, "registration": registration, "closure": b["seal"]}
        progress.save(marker, active)
        frozen = b["seal"]
        cache = {}
        def jobs(advance=False):
            return scorer.pending(members, trial, stores, cache, advance=advance)
        tasks = jobs()
        for key, value in (("ended", "2026-11-27T02:00:00+00:00"), ("task", "another-motion"),
                           ("session", {**turn["session"], "turn": "different-turn"})):
            path.write_text(json.dumps({**turn, key: value}), encoding="utf-8")
            check("a cached frozen ballot rejects a silent peer's mismatched " + key, refused(jobs))
        path.write_text(json.dumps(turn), encoding="utf-8")
        log = path.parent / "io-log" / (silent["agent"] + ".jsonl")
        log.parent.mkdir()
        log.write_text(json.dumps({"method": "POST", "status": 429, "admitted": False}) + "\n", encoding="utf-8")
        check("a turn stopped at a receiving limit is ineligible as proof of ballot delivery", refused(jobs))
        log.unlink()
        check("a valid freeze offers one neutral deliberation per home without any test result",
              len(tasks) == 5 and all(scorer.CONTINUE in task["prompt"] and scorer.HOLD in task["prompt"]
                  and frozen in task["key"] for _, task in tasks) and progress.document(marker) == active)
        # The scorer checks public receipts by name only, never their opaque contents.
        opaque = verifier / trial / "scorer-commitment.json"
        opaque.write_bytes(b"synthetic opaque evidence - never parse")
        original_document = scorer.document
        def inspect(path):
            assert path != opaque, "opaque scorer data must never enter this reader"
            return original_document(path)
        with patch.object(scorer, "document", inspect):
            check("an unexpected new scorer receipt suspends the missing-data path without opening it", refused(jobs))
        opaque.unlink()
        inventory = scorer.inventory(scorer.STUDY, stores, trial, registration)
        fields = {"frozen": frozen, "inventory": inventory, "predictive validity": scorer.MISSING,
                  "confirmation": scorer.MISSING, "continuation": scorer.CONTINUE, "reason": "synthetic local deliberation"}
        first = COMMUNITIES[0]
        proposal(sponsors[first], 3, "book-phase-3-1", {**fields, "frozen": "wrong"})
        raw, folded = assemblies.snapshot(stores, trial, first, {})
        local = [p for p in members if p["community"] == first]
        with patch("energy_charter_mandates.seat_rights", return_value={sponsors[first]["agent"]: {"propose"}}):
            repair = scorer.repair_reference(raw, folded, local, registration, homes[first], frozen, inventory, {})
            check("a sole eligible author receives one fresh invitation to correct an erroneous custody reference",
                  len(repair) == 1 and repair[0][0] == sponsors[first] and inventory in repair[0][1]["prompt"])
            seen = {(sponsors[first]["agent"], repair[0][1]["key"])}
            check("a delivered voluntary technical repair invitation cannot repeat",
                  not scorer.repair_reference(raw, folded, local, registration, homes[first], frozen, inventory, {"delivered_tasks": seen}))
        now = jobs()
        repaired = [task for p, task in now if p["community"] == first]
        check("a malformed admitted proposal gets a different sponsor, fresh ID and receipt key",
              len(repaired) == 1 and "id='book-phase-3-2'" in repaired[0]["prompt"]
              and repaired[0]["key"] != next(task["key"] for p, task in tasks if p["community"] == first))
        proposal(sponsors[first], 3, "book-phase-3-2", {**fields, "inventory": "wrong"})
        check("repeated malformed proposals exhaust automatic retries and still allow the assembly to act",
              all(p["community"] != first for p, _ in jobs()))
        for name in COMMUNITIES:
            proposal(sponsors[name], 3, "local-choice", {**fields, "continuation": scorer.HOLD if name == first else scorer.CONTINUE})
        count = len(jobs())
        for p in members:
            if p != departed:
                vote(p, "local-choice")
        check("a genuine withdrawal and one home's endorsed hold preserve phase three without a compulsory vote",
              count == 24 and not jobs(True) and progress.document(marker) == active)
        status = progress.document(verifier / trial / "phase-three-deliberation.json")
        check("an idle home that voted to hold is observable against its actual proposal",
              status["dispositions"][first]["decision"] == scorer.HOLD and status["dispositions"][first]["act"]["seal"]
              and sum(d["decision"] == scorer.CONTINUE for d in status["dispositions"].values()) == 4)
        proposal(sponsors[first], 3, "reconsidered-choice", fields)
        for p in members:
            if p["community"] == first and p != silent:
                vote(p, "reconsidered-choice")
        last = jobs()
        check("the current ballot still offers the one active member who has not responded", len(last) == 1 and last[0][0] == silent)
        third_task = last[0][1]["key"]
        invite_receipt(source, silent, third_task, "2026-11-27T02:00:00+00:00")
        cache["delivered_tasks"] = {(silent["agent"], third_task)}
        check("a read-only monitor cannot advance even after the five homes approve the deviation",
              not jobs() and progress.document(marker) == active and not (parts / trial / "phase-three-closure.json").exists())
        check("verified votes release one descriptive cutoff for all five homes",
              not jobs(True) and progress.current_phase(trial, stores, registration) == 4 and not jobs(True))
        final = progress.phase_four_release(trial, stores)
        report = json.loads(progress.document(parts / trial / "phase-three-closure.json")["note"])
        check("the signed report retains five authentic decisions, frozen predictions and missing outcomes",
              len(final["heads"]) == 5 and len(report["decisions"]) == 5 and report["frozen"] == frozen
              and report["predictive validity"]["observed tests"] == 0 and report["confirmation"]["result"] is None
              and report["predictive validity"]["e-value"] is None and report["stability"]["estimate"] is None)
        check("the preserved vote totals record the excluded operative by its identity",
              report["decisions"][departed["community"]]["outside the active electorate"] == ["author/" + departed["agent"]]
              and sum(len(row["votes"]) for row in report["decisions"].values()) == 23
              and report["decisions"][first]["ballot opportunity"]["invited without a recorded response"] == ["author/" + silent["agent"]])
        import energy_sponsorship as sponsorship
        from energy_sponsor_passport import issuing
        from energy_charter_mandates import seat_rights
        local = [p for p in members if p["community"] == first]
        for p in local:
            if "propose" in grant_for(p)["kinds"]:
                post(p, "acts", {"kind": "leave", "fields": {"position": "all"}})
        raw, folded = assemblies.snapshot(stores, trial, first, {})
        p3work = sponsorship.route(raw, folded, local, registration, frozen, inventory, homes[first]["head"]["size"], {})[1]
        p4work = sponsorship.phase_four_jobs(members, trial, stores, registration, {})
        volunteer = next(p for p in local if "propose" not in grant_for(p)["kinds"])
        check("a genuinely vacated home offers both scopes in phase three and a distinct optional home-book invitation in phase four",
              any(p == volunteer and sponsorship.BOOK in j["prompt"] and sponsorship.NARROW in j["prompt"] for p,j in p3work)
              and any(p == volunteer and j["key"].startswith("energy-p4-invite-petition-") for p,j in p4work))
        old = sponsorship.petition_fields(volunteer, registration, frozen, inventory)
        post(volunteer, "acts", {"kind": "petition", "fields": old})
        check("an old narrow petition cannot authorize a later home-book passport", not sponsorship.petitions(members, stores=stores))
        wide = sponsorship.petition_fields(volunteer, registration, frozen, inventory, sponsorship.BOOK, final["seal"])
        post(volunteer, "acts", {"kind": "petition", "fields": wide})
        row = sponsorship.petitions(members, stores=stores)[volunteer["agent"]]
        check("the later home-only offer binds a genuine new signed petition and the exact registered release",
              row["scope"] == sponsorship.BOOK and row["phase"] == 4 and row["release"] == final["seal"] and row["source"]["n"] > 0)
        raw, folded = assemblies.snapshot(stores, trial, first, {})
        check("neither a petition alone nor an incorrectly cited act makes the volunteer a sponsor",
              not sponsorship.book_home_sponsors(raw, folded, local)
              and sponsorship.petition_from_act(raw, volunteer, row["source"]["n"], "1"*64, registration, frozen, inventory) is None)
        token, fingerprint = api.credential()
        second = issuing(node, home, {"agent":volunteer["agent"], "petition":row["source"]["seal"], "holder_digest":fingerprint})
        # Presentation comes from the participant's new bearer; their original passport and other permissions still stand.
        real_token = tokens[volunteer["agent"]]
        tokens[volunteer["agent"]] = token
        post(volunteer, "present", {"passport": second["passport"]})
        tokens[volunteer["agent"]] = real_token
        raw, folded = assemblies.snapshot(stores, trial, first, {})
        check("an actual matching home-only presentation restores sponsorship and leaves the conference authority unchanged",
              sponsorship.book_home_sponsors(raw, folded, local) == {volunteer["agent"]}
              and "propose" not in seat_rights(raw, folded, local)[volunteer["agent"]])
        post(volunteer, "acts", {"kind": "say", "fields": {"matter": MATTER, "choice": sponsorship.RETRACT,
             "petition": row["source"]["seal"], "message":"withdraw"}})
        raw, folded = assemblies.snapshot(stores, trial, first, {})
        check("an authenticated retraction removes the request and its optional sponsorship from the live plans",
              not sponsorship.petitions(members, stores=stores) and not sponsorship.book_home_sponsors(raw, folded, local))


if __name__ == "__main__":
    main()
