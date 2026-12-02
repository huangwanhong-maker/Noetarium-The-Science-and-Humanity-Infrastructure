"""Exercise the Book 2 dashboard with real folded acts and distinct subscription receipt states."""

import json
from datetime import datetime, timedelta, timezone
from pathlib import Path
import sys
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
from energy_dashboard import COMMUNITY_RECENT_LIMIT, RECENT_LIMIT, TRIAL_RECENT_LIMIT, build_energy, dispatch_reading, overnight_reading, provider_lifecycle, published_pdf, study_phase
from energy_roster import COMMUNITIES, grant_for, roster
from prepare_energy_ground import prepare
from koinonia import passports
from koinonia.gateway import Gateway
from koinonia.node import Node
from science import archive, communities as api
from koinonia.energy_phase_access import STUDY, allocation
from energy_progression import roots


def check(name, holds):
    print(json.dumps({"kind": "assert", "name": "Book 2 dashboard: " + name, "ok": bool(holds)}))
    assert holds, name


def main():
    api.ENGINE.keep(1)
    with TemporaryDirectory() as tmp:
        base = Path(tmp)
        from hashlib import sha256
        plain = b'{"fixture":true}'
        version = sha256(plain).hexdigest()
        volume = base / "edition" / version
        volume.mkdir(parents=True)
        (volume/"edition.json").write_bytes(plain)
        check("a publication link appears only after a receipt is installed", published_pdf(volume.parent) is None)
        paper = b"%PDF-fixture"
        (volume/"book.pdf").write_bytes(paper)
        pointer = volume.parent/"final-edition.json"
        pointer.write_text(json.dumps({"version":version,"pdf_sha256":sha256(paper).hexdigest(),"pdf":"ignored"}))
        check("the publication link resolves the digest-addressed book in its edition folder",
              published_pdf(volume.parent) == volume/"book.pdf")
        (volume/"book.pdf").write_bytes(b"altered")
        try:
            published_pdf(volume.parent)
            refused = False
        except ValueError:
            refused = True
        check("a corrupted PDF cannot be served as the community book", refused)
        p = roster()[0]
        trial = f"{p['arm']}-{p['replication']}"
        url = f"http://127.0.0.1:{p['port']}/"
        run, stores = base / "turns", base / "nodes"
        run.mkdir()
        now = datetime.now(timezone.utc)
        status_file = run / "energy-run-status.json"
        due = now + timedelta(hours=2)
        shown = due.astimezone(timezone(timedelta(hours=9)))
        pause = {"observed":now.isoformat(),"state":"waiting for subscription capacity",
                 "subscription":{"nextCheck":shown.isoformat(),"account":"fixture private sentinel"}}
        status_file.write_text(json.dumps(pause))
        dashboard = dispatch_reading(run,now,{"subscription refused":2},{"ended":1})
        check("the dispatcher retains the capacity pause and exposes only its next check in UTC",
              dashboard["state"] == pause["state"] and dashboard["subscription"] == {"nextCheck":due.isoformat()}
              and dashboard["submitted"] == 0 and "fixture private sentinel" not in json.dumps(dashboard))
        pause["subscription"]["nextCheck"] = "unscheduled"
        status_file.write_text(json.dumps(pause))
        deferred = dispatch_reading(run,now+timedelta(hours=1),{}, {})
        check("an undated or stale capacity reading retains the wait without inventing a reset",
              deferred["state"] == pause["state"] and not deferred["fresh"] and "subscription" not in deferred)
        idle = {"state":"waiting for community records","observed":now.isoformat(),"liveSubmitted":0,
                "tasks":{},"plannerFaults":{},"providerPending":[],"unreconciled":[]}
        charter_round = {"round":"charter-origin-1","eligibleNow":8,"completedOpportunities":3,
                         "verifiedTrials":8,"phaseFourTrials":7,"private":"not a public round field"}
        status_file.write_text(json.dumps({**idle,"charterOriginRound":charter_round}))
        round_reading = dispatch_reading(run,now,{}, {})
        public_round = round_reading["charterOriginRound"]
        check("the optional charter round exposes only measured invitation and verified trial counts",
              public_round == {"eligibleNow":8,"completedOpportunities":3,"verifiedTrials":8,"phaseFourTrials":7}
              and round_reading["state"] == "Eligible members await optional charter invitations")
        status_file.write_text(json.dumps({**idle,"charterOriginRound":{**charter_round,"verifiedTrials":6}}))
        check("inconsistent optional charter coverage is withheld from the monitor",
              "charterOriginRound" not in dispatch_reading(run,now,{}, {}))
        status_file.write_text(json.dumps(idle))
        check("a legacy idle heartbeat keeps unknown household coverage visible",
              "Household petition status is incomplete" in dispatch_reading(run,now,{}, {})["state"])
        trials = {f"{p['arm']}-{p['replication']}":{"coverage":"verified","petitions":[]} for p in roster()}
        status_file.write_text(json.dumps({**idle,"householdPetitions":{"trials":trials}}))
        quiet = dispatch_reading(run,now,{}, {})
        status_file.write_text(json.dumps({**idle,"plannerFaults":{"one-trial":"unverified"}}))
        check("an empty verified queue explains zero sessions and a planner fault cannot masquerade as consent",
              quiet["state"] == "No eligible assignments. Watching for new community decisions"
              and dispatch_reading(run,now,{}, {})["state"] != quiet["state"])
        row = {"agent":p["agent"],"home":p["community"],"act":23,"issued":True,"state":"receivingOfficeBlocked",
               "handoff":"unverified","private":"private holder sentinel"}
        trials[trial] = {"coverage":"partial","petitions":[row]}
        status_file.write_text(json.dumps({**idle,"householdPetitions":{"trials":trials,"outstanding":0}}))
        public = dispatch_reading(run,now,{}, {})
        counts = public["householdPetitions"]
        check("zero live model sessions can coexist with a verified blocked petition and an unreadable handoff",
              public["submitted"]==0 and public["state"]=="No eligible model assignments. Household petitions remain open"
              and counts["verifiedOutstanding"]==1 and counts["states"]["receivingOfficeBlocked"]==1
              and counts["issued"]==1 and counts["unverifiedHandoffs"]==1 and counts["outstanding"] is None
              and "private holder sentinel" not in json.dumps(public))
        watch = run / 'overnight-status.json'
        check('a missing overnight observer is distinct from an idle book', overnight_reading(run, now) is None)
        watch.write_text(json.dumps({'observed': now.isoformat(), 'state': 'Invitations awaiting Anthropic',
                                     'pendingInvitations': {'openai': 0, 'anthropic': 25}, 'private': 'withheld'}))
        observed = overnight_reading(run, now)
        check('the observer exposes only selected public figures and dates stale observations',
              observed['pendingInvitations'] == {'openai': 0, 'anthropic': 25} and observed['fresh']
              and 'withheld' not in str(observed) and not overnight_reading(run, now + timedelta(minutes=8))['fresh'])
        planned = build_energy(run, stores)
        check("eight trial links and four Astra conveners are visible before any session starts",
              len(planned["trials"]) == 8 and sum(a["leader"] for a in planned["agents"]) == 4 and planned["status"] == "Not started"
              and {k:v["roster"] for k,v in planned["providers"].items()} == {"openai":200})
        check("missing trials expose five unavailable records and an empty activity list",
              not planned["recentActs"] and all(t["missing"] == 5 and t["communities"] ==
                  [{"id":name,"status":"missing","acts":None,"actors":None,"recentActs":[]} for name in COMMUNITIES] for t in planned["trials"]))
        store = stores / trial
        prepare(store, url)
        receipt = store / "book-two-founding.json"
        data = json.loads(receipt.read_bytes())
        data.update(arm=p["arm"], replicate=p["replication"])
        registration = allocation(STUDY,trial)[2]
        data["registration seal"] = registration
        receipt.write_text(json.dumps(data))
        n = Node(store, name="energy-climate-trial", url=url)
        gateway = Gateway(n)
        party = "author/" + p["agent"]
        home = passports.found_household(n, "author", [{"id":party, "provider":p["provider"]}], name="author-household-energy")
        grant = grant_for(p)
        grant["kinds"] = sorted(set(grant["kinds"]) | {"propose"})
        issued = passports.issue(n, home, "author", grant)
        token = issued["credential"]
        path = "/c/" + p["community"]
        for route, body in [("present", {"passport":issued["passport"]}), ("acts", {"kind":"say","fields":{"message":"private fixture text"}})]:
            status, _, _, _ = gateway.handle("POST", f"{path}/{route}", {}, {"Authorization":"Bearer "+token}, body, "127.0.0.1")
            assert status == 201
        snapshot = build_energy(run, stores)
        check("a real presented operative and its own sealed message count separately from dispatcher receipts",
              snapshot["actors"] == 1 and snapshot["acts"] == 2 and not snapshot["turns"] and not snapshot["faults"])
        observed = snapshot["trials"][0]
        check("only a founded trial bound to its registered allocation displays phase one",
              observed["study"] == {"phase":1,"status":"active","seal":registration}
              and snapshot["phaseCounts"] == {"1":1,"unverified":7} and observed["proposals"]==observed["votes"]==0)
        compartment, verifier = roots(stores)
        root, custody = compartment / trial, verifier / trial
        root.mkdir(parents=True)
        custody.mkdir(parents=True)
        closure = archive.sealed(registration, when=now.isoformat(), who="community record verifier",
                                 what="phase 1 closed", about=trial, note=json.dumps({"registration":registration,
                                 "communities":{h:{"declarations":"fixture private sentinel"} for h in COMMUNITIES}}))
        (root/"phase-one-closure.json").write_text(json.dumps(closure))
        marker = custody/"active.json"
        marker.write_text(json.dumps({"trial":trial,"registration":registration,"phase":2,"closure":closure["seal"]}))
        released = build_energy(run,stores)
        check("the public phase advances only on the registered seal chain and exposes no closure contents",
              released["trials"][0]["study"] == {"phase":2,"status":"active","seal":closure["seal"]}
              and released["phaseCounts"] == {"2":1,"unverified":7} and "fixture private sentinel" not in json.dumps(released))
        marker.write_text(json.dumps({"trial":trial,"registration":registration,"phase":2,"closure":"0"*64}))
        unverified = build_energy(run,stores)
        check("an unrelated release pin leaves the phase unverified while verified activity remains available",
              unverified["trials"][0]["study"] == {"phase":None,"status":"unverified"} and unverified["acts"]==2)
        marker.unlink()
        withdrawal=archive.sealed(registration, when=now.isoformat(), who="community record verifier",
            what="trial closed without publication", about=trial, note=json.dumps({"registration":registration,
            "previous":registration,"phase":1,"reason":"end this trial without publication",
            "communities":{h:{"n":1,"seal":"a"*64} for h in COMMUNITIES}}))
        withdrawal_file=root/"trial-withdrawal.json"
        withdrawal_file.write_text(json.dumps(withdrawal))
        check("a sealed withdrawal is reported separately from an active early phase",
              study_phase(stores,trial,data)=={"phase":1,"status":"withheld","seal":withdrawal["seal"]})
        withdrawal_file.unlink()
        chain=closure["seal"]
        for i,name in enumerate(("two","three","four","five"),2):
            event=archive.sealed(chain, when=now.isoformat(), who="community record verifier",
                                 what=f"phase {i} closed", about=trial, note=json.dumps({"registration":registration}))
            (root/f"phase-{name}-closure.json").write_text(json.dumps(event))
            if i==4:
                marker.write_text(json.dumps({"trial":trial, "registration":registration,"phase":5,"closure":event["seal"]}))
            chain=event["seal"]
        check("the public study reports closure only after the five linked phase seals",
              study_phase(stores,trial,data)=={"phase":5,"status":"closed","seal":chain})
        (root/"phase-five-closure.json").unlink()
        marker.unlink()
        by_name = {c["id"]: c for c in observed["communities"]}
        check("per-community act and participant counts distinguish a verified quiet record",
              by_name[p["community"]] == {"id":p["community"],"status":"verified","acts":2,"actors":1,"recentActs":observed["recentActs"]}
              and all(c["status"] == "verified" and c["actors"] == c["acts"] == 0 and not c["recentActs"]
                      for name, c in by_name.items() if name != p["community"]))
        latest = snapshot["recentActs"][0]
        fp = store / "communities" / p["community"] / "hosted.json"
        public_kind = json.loads(fp.read_bytes())["record"][latest["n"]-1]["kind"]
        check("the activity links to the one-based local sealed act with only public identifying fields",
              snapshot["recentActs"] == observed["recentActs"] and set(latest) == {"agent","community","trial","n","when","kind"}
              and latest["agent"] == p["agent"] and latest["kind"] == "say" and latest["community"] == p["community"]
              and latest["trial"] == trial and latest["when"] and latest["n"] > snapshot["recentActs"][1]["n"]
              and public_kind == latest["kind"])
        different_home = next(name for name in COMMUNITIES if name != p["community"])
        rehomed = build_energy(run, stores, people=[{**p, "community": different_home}])["agents"][0]
        check("the latest agent act uses its sealed community even when the roster shows another home",
              rehomed["home"] == different_home and rehomed["lastAct"] == "say" and rehomed["latestAct"] == latest)
        target = run / "community-1" / p["agent"] / "turn.json"
        target.parent.mkdir(parents=True)
        entry = {"agent":p["agent"], "provider":p["provider"], "community":p["community"], "node":url.rstrip("/"), "submitted":"first"}
        for state in ("submitted","needs reconciliation","completed"):
            entry.update(state=state, ended="last" if state == "completed" else "", session={"model":"fixture"} if state == "completed" else None)
            target.write_text(json.dumps(entry))
            d=build_energy(run,stores)
            assert d["turns"] == {state:1} and d["acts"] == 2
        check("completed, submitted and unresolved outcomes are explicitly distinguished, and no private text is returned",
              token not in json.dumps(d) and "private fixture text" not in json.dumps(d))
        from energy_reconciliation import reconcile_usage_limit
        with TemporaryDirectory(dir=run) as limited_run:
            root = Path(limited_run)
            folder = root / p["agent"]
            folder.mkdir()
            for name in ("io-log","request-state","wait-state","workdir"):
                (folder/name).mkdir()
            stamp = now.isoformat()
            err = {"codexErrorInfo":"usageLimitExceeded","message":"fixture private refusal text"}
            actor = {**p,"state":"failed","thread_id":"t","turn_id":"u","completed_turn":"u","resolved_model":p["model"],
                     "dispatched_at":stamp,"ended":stamp,"error":err}
            (folder/"roster.json").write_text(json.dumps([p]))
            (folder/"recovery-status.json").write_text(json.dumps({"pid":123,"at":stamp,"counts":{"failed":1},"agents":{p["agent"]:actor}}))
            steps = [{"state":"starting-turn","thread_id":"t","resolved_model":p["model"]},
                     {"state":"dispatched","turn_id":"u","dispatched_at":stamp},{"state":"failed","ended":stamp,"error":err}]
            (folder/"recovery-events.jsonl").write_text("".join(json.dumps({"at":stamp,"agent":p["agent"],**e})+"\n" for e in steps))
            limited = {"agent":p["agent"],"provider":p["provider"],"node":url.rstrip("/"),"community":p["community"],
                       "prompt_sha256":"a"*64,"before":0,"hostPid":123,"sessionPid":124,"state":"needs reconciliation","submitted":stamp}
            limit_path=folder/"turn.json"
            limit_path.write_text(json.dumps(limited))
            assert reconcile_usage_limit(limit_path,limited,p)
            denied=build_energy(root,stores,people=[p])
            check("a verified subscription refusal is a terminal participant receipt distinct from completed or running work",
                  denied["turns"] == {"subscription refused":1} and denied["agents"][0]["lastTurn"] == "subscription refused"
                  and not denied["invalidReceipts"] and not denied["providerLifecycle"] and denied["acts"] == 2
                  and err["message"] not in json.dumps(denied))
            changed = json.loads(limit_path.read_bytes())
            limit_path.write_text(json.dumps({**changed,"refusalCode":"unknown"}))
            check("an unrelated provider error cannot inflate the subscription-refusal count",
                  build_energy(root,stores,people=[p])["invalidReceipts"] == 1)
        (target.parent / "roster.json").write_text(json.dumps([p]))
        events = target.parent / "recovery-events.jsonl"
        first = {"agent": p["agent"], "state": "starting-turn", "resolved_model": p["model"], "thread_id": "t"}
        live = {"agent": p["agent"], "state": "dispatched", "turn_id": "u"}
        events.write_text(json.dumps(first) + "\n" + json.dumps(live) + "\n")
        check("an older host's identified dispatch event makes its live status visible before its final snapshot",
              provider_lifecycle(target.parent, p["agent"], p["model"], p["provider"]) == "started")
        with events.open("a") as f:
            f.write(json.dumps({**first, "thread_id":"another"})+"\n")
        check("a newly started thread cannot inherit a prior thread's turn",
              provider_lifecycle(target.parent, p["agent"], p["model"], p["provider"]) == "unverified")
        target.write_text(json.dumps({**entry, "state": "needs reconciliation"}))
        (target.parent / "recovery-status.json").write_text(json.dumps({"agents": {p["agent"]: {
            "provider":"openai", "resolved_model":p["model"], "thread_id":"fixture", "turn_id":"turn",
            "state":"completed", "ended":now.isoformat(), "report":"private fixture report"}}}))
        observed = build_energy(run, stores)
        check("an ended model turn with outstanding gateway work is distinct from an active turn",
              observed["providerLifecycle"] == {"ended":1} and "private fixture report" not in str(observed))
        entry["node"] = "http://127.0.0.1:9230"
        target.write_text(json.dumps(entry))
        d=build_energy(run,stores)
        check("a receipt for another book cannot inflate activity", d["invalidReceipts"] == 1 and not d["turns"])
        snapshot = json.loads(fp.read_bytes())
        cache = {}
        build_energy(run, stores, cache=cache)
        original = fp.read_bytes()
        altered = json.loads(original)
        altered["journal"][-1]["seal"] = "0" * 64
        fp.write_text(json.dumps(altered))
        conduct = build_energy(run, stores, cache=cache)
        damaged = next(c for c in conduct["trials"][0]["communities"] if c["id"] == p["community"])
        check("a journal fault is reported even when the independently verified act record is cached",
              damaged["firstJournalFault"] == len(altered["journal"]) and conduct["acts"] == 2 and conduct["faults"] == 2)
        fp.write_bytes(original)
        # Extend the real fixture through the chronological fold to check the activity bounds and timestamp ties.
        extended = snapshot["record"] + [snapshot["record"][-1]] * RECENT_LIMIT
        folded = api.run(snapshot["constitution"], [], extended)
        assert folded["head"]["size"] == len(extended)
        fp.write_text(json.dumps({**snapshot,"record":extended,"seals":folded["seals"]}))
        busy = build_energy(run, stores)
        check("recent activity keeps the latest actual acts and preserves total counts beyond both display limits",
              len(busy["recentActs"]) == RECENT_LIMIT and len(busy["trials"][0]["recentActs"]) == TRIAL_RECENT_LIMIT
              and [a["n"] for a in busy["recentActs"]] == list(range(len(extended), len(extended)-RECENT_LIMIT, -1))
              and busy["acts"] == 2 + RECENT_LIMIT)
        busy_community = next(c for c in busy["trials"][0]["communities"] if c["id"] == p["community"])
        check("a community keeps its three latest seal numbers in descending local order",
              busy_community["recentActs"] == busy["recentActs"][:COMMUNITY_RECENT_LIMIT]
              and busy["agents"][0]["latestAct"] == busy_community["recentActs"][0])
        snapshot["record"][-1]["fields"]["message"] = "altered"
        fp.write_text(json.dumps(snapshot))
        d = build_energy(run,stores)
        check("an altered chronicle reports a verification fault and contributes zero verified acts", d["acts"] == 0 and d["faults"] == 2)
        broken = next(c for c in d["trials"][0]["communities"] if c["id"] == p["community"])
        check("failed replay contributes no activity or invented zero counters",
              broken == {"id":p["community"],"status":"unverified","acts":None,"actors":None,"recentActs":[]} and not d["recentActs"])
        fp.write_bytes(original)
        for kind, fields in (("apply",{"id":"entry","position":"enquirer"}), ("propose",{"id":"motion","decision":"coordinate enquiry"}),
                             ("vote",{"id":"motion","value":"yes"})):
            status, body, _, _=gateway.handle("POST", f"{path}/acts", {}, {"Authorization":"Bearer "+token},
                                               {"kind":kind,"fields":fields}, "127.0.0.1")
            assert status == 201, (kind, body.get("refused"))
        actual=build_energy(run,stores)["trials"][0]
        check("all replayed proposal and vote acts are counted once under their actual trial",
              actual["proposals"] == actual["votes"] == 1 and actual["acts"]==5)
        data["arm"] = "another-trial"
        receipt.write_text(json.dumps(data))
        unavailable = build_energy(run, stores)["trials"][0]
        check("a founding identity mismatch marks all its community records unverified",
              unavailable["faults"] == 1 and all(c["status"] == "unverified" and c["acts"] is None for c in unavailable["communities"]))


if __name__ == "__main__":
    main()
