"""Exercise the climate book scheduler without starting subscriptions or touching a live trial."""

import asyncio
from contextlib import ExitStack
from datetime import datetime, timedelta, timezone
import json
import os
from pathlib import Path
import sys
import threading
from tempfile import TemporaryDirectory
from types import SimpleNamespace
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
import energy_run as run


def check(name, condition):
    print(json.dumps({"kind": "assert", "name": "Book 2 scheduler: " + name, "ok": bool(condition)}))
    assert condition, name


def refused(call):
    try:
        call()
    except ValueError:
        return True
    return False


def write(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(data), encoding="utf-8")


def main():
    people = run.roster()
    run.validate_roster(people)
    p = people[0]
    who = p["agent"]
    from check_energy_home_background import run as check_background
    check_background(check)
    from check_energy_household_status import run as check_household
    check_household(check)
    from check_energy_enquiry_retry import exercise as check_enquiry_retry
    check_enquiry_retry(check, write, p)
    target = run.target_for(p)
    from energy_quota import allowance, windows
    from unittest.mock import AsyncMock
    stamp = datetime(2026, 11, 29, tzinfo=timezone.utc)
    with TemporaryDirectory() as temp:
        root = Path(temp)
        limits = AsyncMock(return_value={"primary":{"usedPercent":0,"resetsAt":(stamp + timedelta(days=6)).isoformat()}})
        observation = {"lastSubscriptionRefusal":(stamp - timedelta(hours=1)).isoformat()}
        def slots(when):
            return asyncio.run(allowance(root, observation, instant=when, inspect=limits))["slots"]
        check("an advertised open window after a provider refusal reserves one real assignment", slots(stamp) == 1)
        check("restarting the watcher cannot issue a second probe immediately", slots(stamp) == 0 and limits.await_count == 1)
        observation["lastSubscriptionRefusal"] = (stamp + timedelta(seconds=3)).isoformat()
        check("a second provider refusal backs off even with advertised capacity", slots(stamp + timedelta(minutes=16)) == 0)
        limits.return_value["primary"]["usedPercent"] = 100
        check("an exhausted subscription never submits a probe", slots(stamp + timedelta(minutes=31)) == 0 and limits.await_count == 2)
        observation["lastSuccessfulSubmission"] = (stamp + timedelta(hours=2)).isoformat()
        check("a subsequent successful participant submission restores ordinary concurrency", slots(stamp + timedelta(hours=3)) == 4)
        check("malformed or undated subscription windows cannot authorize a turn", refused(lambda: windows({"rateLimits":{"primary":{"usedPercent":0}}})))
        signal = root / "notices" / "seal"
        previous = signal / who / "turn.json"
        check("an unserved notice retries in a new directory and preserves the refused attempt",
              run.dispatch.notice_attempt(signal, who, {previous:"subscription refused"}.get) == signal / "attempt-2")
    began, ended = "2026-11-28T15:01:00+00:00", "2026-11-28T15:02:00+00:00"
    receipt = {"agent": who, "provider": "openai", "node": target.origin, "community": p["community"],
               "submitted": began, "before": 10, "state": "needs reconciliation"}
    check("the active provider is checked at the participant entry point",
          refused(lambda: asyncio.run(run.dispatch.run_one({**p, "provider": "anthropic"}, Path("."), False))))
    check("duplicate or wrong-provider identities cannot form the subscription roster",
          refused(lambda: run.validate_roster([*people[:-1], people[0]])) and
          refused(lambda: run.validate_roster([*people[:-1], {**people[-1], "provider": "anthropic"}])))
    with TemporaryDirectory() as temp:
        root = Path(temp)
        jobs = [run.Job("opening", person, root) for person in people]
        jobs += [run.Job("notice", p, root), run.Job("manuscript", people[4], root)]
        waves = [run.fair_wave(jobs, 4, i) for i in range(12)]
        volunteer = next(x for x in people if x["agent"] == "energy-gpt-175")
        optional = run.Job("manuscript",volunteer,root,spare_capacity=True)
        local = run.Job("manuscript",volunteer,root)
        other = run.Job("deliberation",p,root)
        check("a voluntary background invitation can fill spare capacity but never displace primary work",
              all(run.fair_wave([optional,other],1,i)==[other] and run.fair_wave([optional,other],2,i)==[other,optional]
                  and run.fair_wave([optional,local,other],3,i)==run.fair_wave([local,other],3,i) for i in range(8)))
        task = {"key":"fixture-background","prompt":"Read your own open question.","spare capacity only":True,"one opportunity":True}
        issued = run.role_job(root,"manuscript",volunteer,task,{},4)[0]
        check("one completed volunteer turn consumes the invitation even after a transport receiving limit",
              issued.spare_capacity and run.role_job(root,"manuscript",volunteer,task,{issued.receipt:{"state":"completed"}},5)[0] is None)
        check("four slots, distinct speakers and homes, across isolated trials",
              all(len(w) == len({j.person["agent"] for j in w}) ==
                  len({(j.person["port"], j.person["community"]) for j in w}) == 4 for w in waves))
        check("opening, manuscript and addressed notices each get turns under load",
              {j.lane for w in waves for j in w} == {"opening", "manuscript", "notice"})
        firsts = [run.Job("opening", person, root/"community-1") for person in people[100:]]
        joins = [run.Job("membership", person, root/"tasks") for person in people[:100]]
        choices = [run.fair_wave(firsts+joins,1,i)[0].lane for i in range(len(run.LANES))]
        check("fresh openings retain slots alongside earlier participants' membership repairs",
              choices.count("opening") > choices.count("membership") > 0)
        empty, _ = run.opening_job(root, p, {}, 4)
        check("a new participant gets the normal auditable entry point", empty.run == root / "community-1")
        path = empty.receipt
        write(path, receipt)
        check("a missing provider receipt cannot be assumed successful", not run.reconcile(path, receipt, p))
        actor = {"state": "completed", "ended": ended, "resolved_model": p["model"],
                 "thread_id": "test-thread", "turn_id": "test-turn"}
        status = path.parent / "recovery-status.json"
        write(status, {"agents": {who: actor}})
        seal = "b" * 64
        event = {"author": "author/" + who, "n": 11, "kind": "say", "seal": seal}
        with patch.object(run.dispatch, "read_node", return_value={"acts": [event]}):
            check("a live act missing its authenticated transport receipt blocks replay",
                  not run.reconcile(path, receipt, p))
            log = path.parent / "io-log" / (who + ".jsonl")
            write(log, {"method": "POST", "status": 201, "admitted": True, "seal": seal, "authenticated": True})
            marker = path.parent / "request-state" / "request.inflight"
            write(marker, {})
            check("an outstanding transport blocks replay even after a host terminal status",
                  not run.reconcile(path, receipt, p))
            marker.unlink()
            check("exact agreement restores the original thread and its single act without a model call",
                  run.reconcile(path, receipt, p) and run.read(path)["session"]["thread"] == "test-thread"
                  and len(run.read(path)["acts"]) == 1)
        with patch.object(run.dispatch, "only_refused_presentations", return_value=True):
            write(path.parent / "scheduler.json", {"homeRound": 4})
            blocked, why = run.opening_job(root, p, {path: run.read(path)}, 4)
            retry, _ = run.opening_job(root, p, {path: run.read(path)}, 5)
            check("a receiving refusal waits for the community's actual next round",
                  blocked is None and why == "home receiving limit" and retry.run == root / "community-2")
        task = {"key": "proposal-1", "prompt": "Read the public text and respond under your mandate."}
        first, _ = run.role_job(root, "manuscript", p, task, {}, 5)
        write(first.receipt, {**receipt, "state": "completed", "task": task["key"]})
        g = {first.receipt: run.read(first.receipt)}
        check("a just-completed task cannot immediately buy a new turn", run.role_job(root, "manuscript", p, task, g, 5)[0] is None)
        old = datetime.now(timezone.utc).timestamp() - 700
        os.utime(first.receipt, (old, old))
        second, _ = run.role_job(root, "manuscript", p, task, g, 5)
        write(second.receipt, g[first.receipt])
        os.utime(second.receipt, (old, old))
        g[second.receipt] = run.read(second.receipt)
        check("a substantive repair has a distinct receipt and a repeated unchanged invitation stops",
              second.receipt != first.receipt and run.role_job(root, "manuscript", p, task, g, 5)[0] is None)
        check("a public task cannot send a person into a different trial home",
              refused(lambda: run.role_job(root, "manuscript", p, {**task, "community": "completion"}, {}, 5)))
        wrong = path.parent / "turn.json"
        write(wrong, {**receipt, "provider": "anthropic"})
        check("receipt identity is checked before scheduling", refused(lambda: run.receipt_index(root, {who: p})))

    with TemporaryDirectory() as temp, ExitStack() as m:
        root = Path(temp)
        m.enter_context(patch.object(run, "public_participants", return_value=(set(), set(), set(), {who: 2})))
        m.enter_context(patch.object(run.dispatch, "addressed_requests", return_value=[]))
        original = run.plan
        def bad(people, *, stores, cache, advance):
            assert advance is False
            raise RuntimeError("incomplete implementation")
        m.enter_context(patch.object(run, "planner", side_effect=lambda name, cache:
                                     SimpleNamespace(pending=bad) if name == "energy_deliberation" else None))
        tasks, result = original([p], root, root, {})
        check("an unfinished planner and an absent module leave genuine opening work available",
              len(tasks) == 1 and tasks[0].lane == "opening" and set(result["plannerFaults"]) ==
              {"deliberation-"+str(p["port"]), "manuscript", "conference", "withholding"})
        write(root / "community-1" / who / "turn.json", receipt)
        tasks, result = original([p], root, root, {})
        check("an ambiguous submission blocks that operative across every lane",
              not tasks and result["unreconciled"] == [who])
        turn = root / "community-1" / who / "turn.json"
        write(turn, {**receipt, "state":"submitted", "hostPid":123, "sessionPid":456})
        with patch.object(run, "host_alive", return_value=False), patch.object(run, "planner", return_value=None), \
             patch.object(run, "reconcile", side_effect=AssertionError("an active scoped turn was reconciled")):
            tasks, active = original([p], root, root, {}, repair=True, active_actors={who})
        with patch.object(run, "host_alive", return_value=True):
            _, external = original([p], root, root, {})
            write(turn.parent/"recovery-status.json", {"agents":{who:{"thread_id":"A","turn_id":"T","resolved_model":p["model"],
                  "provider":p["provider"], "state":"completed", "ended":ended}}})
            _, finished = original([p], root, root, {}, active_actors={who})
        check("an owned or externally live submission occupies its provider slot before terminal evidence",
              not tasks and active["providerPending"] == external["providerPending"] == [who] and not active["unreconciled"])
        check("the terminal provider receipt wins over a live host or a local finishing assignment",
              finished["unreconciled"] == [who] and not finished["providerPending"])
        run.persist(root, external, "waiting for community records")
        check("a known external pending turn is visible without a local assignment",
              run.read(root/"energy-run-status.json")["liveSubmitted"] == 1)
        with patch.object(run, "host_alive", return_value=True):
            run.external_status(root, [p])
        status = run.read(root/"energy-run-status.json")
        check("an external observation reports a finished model separately from its pending gateway receipt",
              status["liveSubmitted"] == 0 and status["submittedReceipts"] == status["providerEndedAwaitingGateway"] == 1)
        for key in ("opportunity", "limited"):
            place = root / "tasks" / key / who
            write(place/"turn.json", {**receipt,"state":"completed","ended":ended,"session":{"turn":"T"},"task":key})
            if key == "limited":
                write(place/"io-log"/(who+".jsonl"), {"method":"POST","status":429,"admitted":False})
        delivered = {}
        def gather(people, *, stores, cache, advance):
            delivered.update(cache)
            return []
        with patch.object(run, "planner", side_effect=lambda name, cache:
                          SimpleNamespace(pending=gather) if name == "energy_deliberation" else None):
            original([p], root, root, {})
        check("one completed opportunity is visible before exhaustion and a transport refusal supplies none",
              delivered["delivered_tasks"] == {(who,"opportunity")} and not delivered["exhausted_tasks"])
        other = next(x for x in people if x["port"] != p["port"])
        def one_refusal(group, stores, cache):
            if group == [p]:
                raise ValueError("wrong home source seal")
            return set(), set(), set(), {other["agent"]:4}
        m.enter_context(patch.object(run, "public_participants", side_effect=one_refusal))
        tasks, result = original([p, other], root, root, {})
        check("one unhealthy trial cannot suppress another trial's opening",
              [j.person for j in tasks] == [other] and "home-record-"+str(p["port"]) in result["plannerFaults"])
        m.enter_context(patch.object(run, "public_participants", return_value=({other["agent"]},set(),{other["agent"]},{other["agent"]:4})))
        tasks, result = original([other], root, root, {})
        check("a historic presentation followed by voluntary exit never triggers a rejoin invitation",
              not tasks and result["present"] == result["withdrawn"] == 1 and result["enquirers"] == 0)

    trial_members = [next(p for p in people if p["port"]==port) for port in sorted({p["port"] for p in people})[:4]]
    barrier = threading.Barrier(4, timeout=2)
    def gateway_probe(target, route, *, timeout):
        assert timeout == 4 and route.endswith("/head")
        barrier.wait()
        if target.port == trial_members[0]["port"]:
            raise TimeoutError()
        return {"head":{"size":10}}
    with patch.object(run.dispatch,"read_node",side_effect=gateway_probe):
        checked = {(p["port"],p["community"]) for p in trial_members}
        check("trial heads are probed concurrently and one timeout leaves the remaining trials eligible",
              asyncio.run(run.responsive_trials(trial_members, checked=checked)) == {trial_members[0]["port"]:"TimeoutError"})
        check("a returning gateway must verify its founding record again before receiving a turn",
              checked == {(p["port"],p["community"]) for p in trial_members[1:]})
    with TemporaryDirectory() as temp, ExitStack() as m:
        root = Path(temp)
        m.enter_context(patch.object(run,"plan",return_value=([],{"providerPending":[]})))
        m.enter_context(patch.object(run,"responsive_trials",return_value={trial_members[0]["port"]:"ConnectionRefusedError"}))
        m.enter_context(patch.object(run,"allowance",side_effect=AssertionError("an idle check contacted the provider")))
        m.enter_context(patch.object(asyncio,"sleep",side_effect=StopAsyncIteration()))
        try:
            asyncio.run(run.supervise(trial_members,root,root,4,45,root/"edition"))
        except StopAsyncIteration:
            pass
        status = run.read(root/"energy-run-status.json")
        check("an idle supervisor reports an unreachable gateway without consuming a model turn",
              status["state"] == "trial gateway unavailable" and status["liveSubmitted"] == 0 and
              status["unreachableTrials"] == {str(trial_members[0]["port"]):"ConnectionRefusedError"})
    from energy_followup import verified_prompt
    from energy_charter_round import unavailable
    with TemporaryDirectory() as temp, ExitStack() as m:
        root = Path(temp)
        name = p["agent"]
        task = "opening-commitment-delivery-" + "a"*64
        history = {name:{}}
        m.enter_context(patch("energy_followup.allocation",return_value=({},None,"registration")))
        phase = m.enter_context(patch("energy_progression.current_phase",return_value=4))
        m.enter_context(patch.object(run,"receipt_index",return_value=history))
        m.enter_context(patch("energy_home_open_commitment.jobs",return_value=[(p,{"key":task,"prompt":"digest-bound prompt"})]))
        checked_prompt = lambda: verified_prompt(p,task,root=root,stores=root)
        check("the scoped follow-up returns the prompt verified against the recipient's own offer",
              checked_prompt() == "digest-bound prompt")
        history[name][root/"turn.json"] = {"state":"completed","task":task}
        check("a completed narrow follow-up without any act closes delivery", refused(checked_prompt))
        history[name][root/"turn.json"] = {"state":"submitted","task":task}
        check("a pending subscription cannot receive a second narrow follow-up",
              name in unavailable([p],history) and refused(checked_prompt))
        history[name].clear()
        phase.return_value = 5
        check("a phase transition before submitting cancels a stale administrative notice",refused(checked_prompt))
    with TemporaryDirectory() as temp, ExitStack() as m:
        root = Path(temp)
        pending = [run.Job("opening",p,root/str(i)) for i,p in enumerate(people[:5])]
        slow, extra = pending[0].person["agent"], pending[-1].person["agent"]
        sequence = []
        async def showing():
            gate = asyncio.Event()
            async def launch(person, *args, **kwargs):
                name = person["agent"]
                if name==slow:
                    await gate.wait()
                if name==extra:
                    gate.set()
                sequence.append(name)
            async def refill(active, ended, free):
                assert free >= 1 and slow in {j.person["agent"] for j in active}
                return [pending[-1]] if extra not in sequence else []
            m.enter_context(patch.object(run.dispatch,"run_one",side_effect=launch))
            m.enter_context(patch.object(run.dispatch,"verify_node",return_value=None))
            await asyncio.wait_for(run.run_wave(pending[:4],root,{},set(),refill=refill,cap=4), timeout=5)
        asyncio.run(showing())
        check("a slow participant keeps its own slot while another eligible actor uses a free slot",
              extra in sequence and sequence.index(extra)<sequence.index(slow))
    with TemporaryDirectory() as temp:
        root = Path(temp)
        check("the running supervisor monitors changes to the participant's native reading and transport",
              {"energy_published_charters.py","koinonia/energy_phase_access.py",
               "koinonia/dispatch/client.py","koinonia/dispatch/transport.py"} <= run.source_versions().keys())
        with patch.object(run,"source_versions",side_effect=[{"helper":1},{"helper":2}]), \
             patch.object(run,"plan",side_effect=AssertionError("A mixed-generation planner scheduled a turn")):
            result = asyncio.run(run.supervise(people,root,root,4,45,root/"edition"))
        check("a changed planner dependency requests a clean interpreter before another participant submission",
              result == run.RELOAD and run.read(root/"energy-run-status.json")["state"] == run.RELOAD)
        write(root / run.DRAIN, {"requested":"fixture"})
        with patch.object(run,"plan",side_effect=AssertionError("A drained supervisor scheduled work")):
            asyncio.run(run.supervise(people,root,root,4,45,root/"edition"))
        observed = run.read(root/"energy-run-status.json")
        check("a drained supervisor exits without scheduling or consuming the standing signal",
              observed["state"]=="drained and exited" and observed["liveSubmitted"]==0 and (root/run.DRAIN).is_file())
        write(root/"energy-run-status.json", {"state":"edition and run archived","archive":{"version":"verified"}})
        with patch.object(run,"plan",side_effect=AssertionError("an archived run scheduled new work")):
            asyncio.run(run.supervise(people,root,root,4,45,root/"edition"))
        check("a contender arriving after archival preserves the terminal receipt even when a drain coincides",
              run.read(root/"energy-run-status.json")["state"] == "edition and run archived")


if __name__ == "__main__":
    main()
