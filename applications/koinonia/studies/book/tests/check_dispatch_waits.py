"""Portable mock tests for the book dispatcher's saved waits. No community or provider is contacted."""

import asyncio
from collections import defaultdict
from contextlib import suppress
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
from types import SimpleNamespace
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
from koinonia.dispatch_waits import dispatcher_locks, digest, item_path, mark_attempt, observe, owner_transport, saved_waits
from koinonia.dispatch.host import Cohort
from koinonia.dispatch import resource_notice
from koinonia.dispatch.client import BASE, Community, gateway_path
from koinonia.dispatch.transport import DirectIO
from recover_dispatch import run_host
from invite_book_writers import choices, reservations, section_evidence
import invite_book_writers as invitations


def check(name, value):
    print(json.dumps({"kind": "assert", "name": "dispatch: " + name, "ok": bool(value)}))
    if not value:
        raise AssertionError(name)


def wait(item, **fields):
    return {"arguments": {"until": "item_change", "item": item}, "since": "previous run", "pending": True, **fields}


class Transport:
    def __init__(self, data):
        self.data = data
        self.logs = []
        self.wait_locks = defaultdict(asyncio.Lock)
        self.pending = {}
        self.closed = False
        self.poll_seconds = 0.012
        self.states = {}
        self.routes = []

    async def bounded(self, function, *args):
        return function(*args)

    def client(self, identity):
        transport = self

        class Identity:
            @staticmethod
            def request(method, path, route, body):
                transport.routes.append((identity, method, path, route, body))
                status, value = transport.data[identity]
                return status, b"", value
        return Identity()

    def load_wait(self, name):
        return dict(self.states.get(name, {}))

    def save_wait(self, name, state):
        self.states[name] = dict(state)

    async def wait(self, name, args):
        return "normal board rules"

    async def close(self):
        self.closed = True


async def until(test):
    async def check_again():
        while not test():
            await asyncio.sleep(0.003)
    await asyncio.wait_for(check_again(), 1)


async def check_transport():
    a, b = "r-a", "r-b"
    heads = {"root": "A"}
    head_requests = []

    def head(path, logs):
        head_requests.append(path)
        return {"head": dict(heads)}

    data = {a: (200, {"id": "question 1", "status": "open", "reader": a}),
            b: (200, {"id": "question 1", "status": "open", "reader": b})}
    io = owner_transport(Transport, head)(data)
    io.states[a] = wait("question 1", baseline=digest(None))
    w1 = asyncio.create_task(io.wait(a, io.states[a]["arguments"]))
    w2 = asyncio.create_task(io.wait(b, {"until": "item_change", "item": "question 1"}))
    await until(lambda: all(io.states.get(n, {}).get("source") == "own-item" for n in (a,b)))
    check("private item requests use the waiting identity and its encoded item URL", io.routes == [
        (n, "GET", "/c/completion/items/question%201", "/c/completion/items/question%201", None) for n in (a,b)])
    check("migrating an absent public baseline establishes the owner's open item without waking the model",
          io.states[a]["pending"] and io.states[a]["baseline"] == digest(data[a][1]) and not w1.done())
    await asyncio.sleep(0.05)
    check("unchanged head coalesces owner polling while public head checks continue", len(io.routes) == 2 and len(head_requests) > 1)
    data[a] = 503, {}
    heads["root"] = "B"
    await until(lambda: len(io.routes) >= 4)
    check("an interrupted read preserves the owner's valid baseline", io.states[a]["baseline"] == digest(
        {"id": "question 1", "status": "open", "reader": a}) and not w1.done())
    data[a] = 200, {"id": "question 1", "status": "ruled", "reader": a}
    signal = await asyncio.wait_for(w1, 1)
    check("one owner's ruling wakes only that owner, even for the same textual ID", signal["state"] == "ruled" and not w2.done())
    check("a recovered signal is submitted at most once", mark_attempt(io, a, signal) and not mark_attempt(io, a, signal))
    check("existing eligibility/work waits keep using their previous routing", await io.wait(a, {"until":"eligible"}) == "normal board rules")
    await io.close()
    with suppress(RuntimeError):
        await w2
    check("shutdown preserves the other agent's durable wait", io.states[b]["pending"])


def check_state():
    state = wait("a1", baseline=digest(None))
    check("a previously decided application survives the missed legacy transition", observe(state,200,{"id":"a1","status":"declined"}))
    state = wait("q1")
    check("missing initial item stays pending", not observe(state,404,{}))
    check("first appearance wakes a previously missing item", observe(state,200,{"id":"q1","status":"open"}))
    state = wait("c20-2")
    work = {"id": "c20-2", "kind": "section", "state": "delivered", "reviews": []}
    check("a writer can park after delivery and wake to a subsequent assessment of its section",
          not observe(state, 200, work) and not observe(state, 200, work) and
          observe(state, 200, {**work, "reviews": [{"verdict": "revise"}]}))
    state = wait("q1")
    check("an inaccessible item reports a refusal without reading as another agent", observe(state,403,{}) and state["details"]["http"] == 403)
    try:
        item_path("../other")
    except ValueError:
        check("item IDs cannot escape their owner-scoped route", True)
    else:
        raise AssertionError("unsafe item ID")
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        (root / "wait-state").mkdir()
        (root / "io-log").mkdir()
        states = {"ended": wait("q"), "left": wait("u"), "ack": {**wait("a"),"pending":False,"recoveryArmed":True,
                  "woke":"old","resumeAttempt":"old"}, "unsent": {**wait("u"),"pending":False,"recoveryArmed":True,"woke":"new"},
                  "legacy_signalled": {**wait("g"),"pending":False,"woke":"ambiguous"}}
        for name, value in states.items():
            (root / "wait-state" / (name+".json")).write_text(json.dumps(value), encoding="utf-8")
        (root / "io-log/left.jsonl").write_text('{"kind":"leave","admitted":true}\n',encoding="utf-8")
        check("recovery restores ended-turn waits and unsent signals while preserving departures and prior attempts",
              set(saved_waits(root, states)) == {"ended", "unsent"})


def check_host():
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        name = "gpt-writer-003"
        person = {"agent":name, "role":"writer", "model":"gpt-6.1-terra", "effort":"low"}
        state = wait("q1", baseline=digest(None))
        (root / "roster.json").write_text(json.dumps([person]), encoding="utf-8")
        (root / "cohort-status.json").write_text(json.dumps({"agents":{name:{"state":"completed","thread_id":"old"}}}), encoding="utf-8")
        (root / "wait-state").mkdir()
        (root / "wait-state" / (name+".json")).write_text(json.dumps(state), encoding="utf-8")
        launched = []

        async def boot(host):
            stopped = asyncio.Event()
            host.proc = SimpleNamespace(stdin=SimpleNamespace(close=stopped.set), wait=stopped.wait)
            return asyncio.create_task(stopped.wait())

        async def node_head(io):
            return "a"

        async def private_read(io, identity, target):
            if (identity,target) != (name,"q1"):
                raise ValueError("wrong identity or route")
            return 200, {"id":"q1","status":"ruled"}

        async def start(host, identity, notice):
            launched.append((identity, host.people[identity]["model"], "ruled" in notice))
            host.mark(identity, state="completed")

        with patch.object(Cohort,"boot",boot), patch.object(Cohort,"start",start), \
             patch.object(DirectIO,"read_head",node_head), patch.object(DirectIO,"read_item",private_read):
            run_host(root, saved_waits(root,[name]))
        report = json.loads((root/"recovery-status.json").read_bytes())["agents"][name]
        check("the repository host reconnects the ended original identity only after its private ruling",
              launched == [(name, "gpt-6.1-terra", True)] and report["state"] == "completed" and report["previous_thread"] == "old")
        check("restarting the host does not resubmit an acknowledged turn", not saved_waits(root,[name]))


def check_exclusive():
    with tempfile.TemporaryDirectory() as tmp:
        command = [sys.executable, "-B", "-c",
                   "from pathlib import Path; import sys; from koinonia.dispatch_waits import dispatcher_locks\n"
                   "with dispatcher_locks(Path(sys.argv[1])): pass", tmp]
        app = Path(__file__).resolve().parents[3]  # applications/koinonia
        with dispatcher_locks(Path(tmp)):
            occupied = subprocess.run(command, cwd=app, capture_output=True, text=True, timeout=10)
        free = subprocess.run(command, cwd=app, capture_output=True, text=True, timeout=10)
        check("another process cannot take over until the previous dispatcher releases both slots",
              occupied.returncode != 0 and "still owns its lock" in occupied.stderr and free.returncode == 0)


def check_notice(already_taken=False):
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        name = "gpt-writer-142"
        roster = [{"agent": name, "role": "writer", "model": "gpt-6.1-terra", "effort": "low"}]
        state = wait("evidence", baseline=digest({"id": "evidence", "status": "open"}))
        (root / "roster.json").write_text(json.dumps(roster))
        (root / "wait-state").mkdir()
        (root / "wait-state" / (name + ".json")).write_text(json.dumps(state))
        waits = saved_waits(root, [name])
        queue = lambda: resource_notice.queue(root, roster, waits, name, "evidence", "c08-4")
        check("one maintenance notice survives duplicate submissions", queue() == "queued" and queue() == "already queued")
        launched = []

        async def boot(host):
            stopped = asyncio.Event()
            host.proc = SimpleNamespace(stdin=SimpleNamespace(close=stopped.set), wait=stopped.wait)
            return asyncio.create_task(stopped.wait())

        async def read_item(io, reader, target):
            if target == "c08-4":
                return 200, {"id": target, "kind": "section", "state": "taken" if already_taken else "open", "deliveries": []}
            assert (reader, target) == (name, "evidence")
            if already_taken and resource_notice.files(root, name)[1].exists():
                return 200, {"id": target, "status": "ruled"}
            return 200, {"id": target, "status": "open"}

        async def start(host, reader, message):
            launched.append((reader, message))
            host.mark(reader, state="completed")

        with patch.object(Cohort, "boot", boot), patch.object(Cohort, "start", start), \
             patch.object(DirectIO, "read_head", return_value="a"), patch.object(DirectIO, "read_item", read_item):
            run_host(root, waits)
        _, attempt = resource_notice.files(root, name)
        if already_taken:
            check("a taken section supersedes the unpaid invitation while its owner can still wake to a real ruling",
                  json.loads(attempt.read_bytes())["state"] == "superseded" and
                  len(launched) == 1 and "ruled" in launched[0][1] and "Host service notice" not in launched[0][1])
            return
        saved = saved_waits(root, [name])[name]
        check("a targeted host notice launches one authentic writer turn without resolving its private question",
              len(launched) == 1 and launched[0][0] == name and "no community decision" in launched[0][1] and
              saved["pending"] and "woke" not in saved and "resumeAttempt" not in saved)
        check("a paid notice claim survives restart independently of the original question",
              json.loads(attempt.read_bytes())["state"] == "attempted" and not resource_notice.write_once(attempt, {}))


def check_deposit_digest():
    client = object.__new__(Community)
    client.bearer = "test-only"
    act = {"kind": "deposit", "fields": {"digest": "sha256:body"}, "body": "First line.\nDeuxième line."}
    import hashlib
    actual = hashlib.sha256(act["body"].encode()).hexdigest()
    with patch.object(client, "exchange", return_value=(201, b"", {"admitted": True})) as send:
        status, _, output = client.request("POST", BASE + "/acts", BASE + "/acts", act)
    wire = json.loads(send.call_args.args[3])
    check("the writer's exact transmitted UTF-8 prose can be cited by its locally computed digest",
          status == 201 and act["fields"]["digest"] == "sha256:body" and wire["body"] == act["body"] and
          wire["fields"]["digest"] == actual == output["submitted body sha256"])


def check_receipt_delivery():
    with tempfile.TemporaryDirectory() as tmp:
        name = "gpt-writer-031"
        def client():
            c = object.__new__(Community)
            c.identity, c.directory, c.bearer, c.passport = name, Path(tmp), "test-only", {"holder": {"id": "author/" + name}}
            return c
        c = client()
        path = BASE + "/acts"
        deposit = {"kind": "deposit", "fields": {"holding": "draft A", "digest": "sha256:body"}, "body": "Original writing."}
        with patch.object(c, "exchange", return_value=(201, b"", {"admitted": True, "seal": "a" * 64, "n": 4})):
            _, _, receipt = c.request("POST", path, path, deposit)
        digest = receipt["submitted body sha256"]
        recorded = {"author": "author/" + name, "kind": "deposit", "n": 3, "seal": "a" * 64,
                    "fields": {"holding": "draft A", "digest": digest}}
        posted = []
        acts = [recorded]

        def exchange(method, uri, route, wire, headers, body):
            if method == "GET":
                after = int(route.split("after=")[1])
                return 200, b"", {"acts": [a for a in acts if a["n"] > after]}
            submitted = json.loads(wire)
            posted.append(submitted)
            acts.append({"kind": "deliver", "author": "author/" + name, "n": 5, "seal": "c" * 64, "fields": submitted["fields"]})
            return 201, b"", {"admitted": True, "n": 5, "seal": "c" * 64}

        c = client()  # process restart
        fields = {"artefact": "sha256:receipt", "holding": "draft A", "deposit receipt": receipt["deposit receipt"], "id": "claim", "item": "c20-2"}
        with patch.object(c, "exchange", side_effect=exchange):
            for bad in ({**fields, "holding": "draft B"}, {**fields, "deposit receipt": 9}):
                try:
                    c.request("POST", path, path, {"kind": "deliver", "fields": bad})
                except ValueError:
                    continue
                raise AssertionError("Unmatched receipt accepted")
            recorded["author"] = "someone else"
            try:
                c.request("POST", path, path, {"kind": "deliver", "fields": fields})
            except ValueError:
                pass
            else:
                raise AssertionError("Wrong author accepted")
            recorded["author"] = "author/" + name
            _, _, accepted = c.request("POST", path, path, {"kind": "deliver", "fields": fields})
            _, _, retried = c.request("POST", path, path, {"kind": "deliver", "fields": fields})
        check("an explicit local receipt binds its author, holding, sealed act and full document digest after a restart",
              len(posted) == 1 and accepted["admitted"] and posted[0]["fields"]["artefact"] == digest and "deposit receipt" not in posted[0]["fields"])
        check("a retry returns the existing signed delivery and avoids a duplicate POST", retried.get("existing delivery") and retried["seal"] == "c" * 64)


def check_invitations():
    with tempfile.TemporaryDirectory() as temp:
        run = Path(temp)
        roster = [{"agent": "gpt-writer-" + n, "role": "writer", "effort": "low"} for n in ("001", "002", "003")]
        names = [p["agent"] for p in roster]
        states = {n: {"state": "waiting"} for n in names}
        waits = {n: wait("q" + n) for n in names}
        board = [{"id": "c08-4", "state": "open", "kind": "section", "deliveries": []}]
        acts = [{"kind": "deposit", "author": "original", "fields": {"within": "facts", "section": "c08-4", "holding": "results c08-4"}}]
        acts.extend({"kind": "question", "author": "author/" + n, "fields": {"id": "q" + n, "subject": "c08-4", "about": "work"}} for n in names)
        acts.extend([{"kind": "deliver", "author": "author/" + names[0], "fields": {}},
                     {"kind": "leave", "author": "author/" + names[1], "fields": {}}])
        supported = {"c08-4": (0, -12)}
        available = choices(acts, board, roster, waits, states, run, set(), supported)
        check("restoration offers exclude departed writers and all prior deliverers", [c[1] for c in available] == names[2:])
        writer = names[2]
        resource_notice.queue(run, roster, waits, writer, "q" + writer, "c08-4")
        held, pending = reservations(run, states)
        check("a queued notice holds its section and capacity before the next process starts",
              held == {"c08-4"} and pending == 1 and not choices(acts, board, roster, waits, states, run, held, supported))
        request, _ = resource_notice.files(run, writer)
        resource_notice.write_once(request.parent / "deferred-listener.json", {"pid": 123, "thread_id": "parked"})
        states[writer]["thread_id"] = "parked"
        check("a legacy unarmed mailbox releases its section and charges zero turns only for that specific controller",
              reservations(run, states, 123) == (set(), 0) and reservations(run, states, 456) == ({"c08-4"}, 1))
        _, attempt = resource_notice.files(run, writer)
        resource_notice.write_once(attempt, {"at": "2026-11-28T03:00:00Z", "state": "attempted"})
        states[writer]["ended"] = "2026-11-28T04:00:00Z"
        check("a returned writer releases the section while its own notice stays deduplicated",
              reservations(run, states) == (set(), 0) and not choices(acts, board, roster, waits, states, run, set(), supported))


def check_supported_sources():
    from koinonia import completion
    sections = ["c01-1", "c01-2", "c01-3"]
    board = [{"id": sid, "state": "open", "kind": "section"} for sid in sections]
    content = {"plan": {sid: {"words": 300, "title": sid} for sid in sections}}
    content["plan"]["c01-4"] = {"words": 300, "title": "A new section", "question": "Which series cover this topic?"}
    board.append({"id": "c01-4", "state": "open", "kind": "section"})
    fields = [{"holding": "the plan of the completion", "digest": "plan"}]
    for i, sid in enumerate(sections):
        length = 12 if i == 1 else 300
        for within, ending in (("first attempt", "v1"), ("facts", "results")):
            f = {"holding": sid + " " + ending, "within": within, "section": sid, "digest": sid + ending}
            fields.append(f)
            content[f["digest"]] = ({"text": "paragraph " * length, "claims": [{"fact": sid + ".k1: income", "value": 9 if i == 2 else 2}]}
                                    if ending == "v1" else {sid + ".k1": {"facts": {"income": 2}}})
    acts = [{"author": completion.STEWARD["id"], "kind": "deposit", "fields": f} for f in fields]
    with patch.object(completion, "carried_content", side_effect=lambda store, f: {"content": content[f["digest"]]}):
        ranked, research = section_evidence(None, acts, board, {})
        # Use the names that carried source consultations resolve on the real archive.
        requests = [{**a, "fields": {**a["fields"], "holding": "results " + a["fields"]["section"]}}
                    if a["fields"].get("within") == "facts" else a for a in acts]
        restored = invitations.requested_source_holdings(None, requests, board)
        modified = {"author": "another", "kind": "modify", "fields": {"holding": "results " + sections[0]}}
        superseded = invitations.requested_source_holdings(None, [*requests, modified], board)
        added = {"author": "author/another", "kind": "deposit", "fields": {"holding": "run h1", "kind": "result", "digest": "new-calculation"}}
        shared = {"author": "author/another", "kind": "say", "fields": {"holding": "run h1", "item": "c01-4"}}
        _, refreshed = section_evidence(None, [*acts, added, shared], board, {})
    check("source invitations require the plan's length check and every archival claim value to hold", set(ranked) == {sections[0]})
    check("requested access depends on available source bytes independently of manuscript quality",
          set(restored) == set(sections) and set(superseded) == set(sections[1:]))
    check("an unwritten plan section can receive one research offer and new findings change its evidence basis",
          research["c01-4"]["priority"] < research["c01-2"]["priority"] and research["c01-4"]["basis"] != refreshed["c01-4"]["basis"])


def check_changed_wait_notice():
    with tempfile.TemporaryDirectory() as tmp:
        run = Path(tmp)
        name = "gpt-writer-006"
        person = {"agent": name, "role": "writer", "model": "gpt-6.1-terra", "effort": "low"}
        (run / "roster.json").write_text(json.dumps([person]))
        (run / "wait-state").mkdir()
        (run / "wait-state" / (name + ".json")).write_text(json.dumps({"arguments": {"until": "community_change"}, "pending": True}))
        original_wake = DirectIO.wake
        turns = []

        async def boot(host):
            stopped = asyncio.Event()
            host.proc = SimpleNamespace(stdin=SimpleNamespace(close=stopped.set), wait=stopped.wait)
            return asyncio.create_task(stopped.wait())

        async def wake(io, who):
            state = io.load_wait(who)
            if state["arguments"]["until"] == "community_change":
                state.update(pending=False, woke="1")
                io.save_wait(who, state)
                return {"condition": "community_change", "woke": "1"}
            return await original_wake(io, who)

        async def start(host, who, initial):
            host.io.save_wait(who, wait("source"))
            host.mark(who, state="waiting")
            host.ended[who] = asyncio.Event()
            host.ended[who].set()
            host.arm(who, "existing-thread")
            resource_notice.queue(run, [person], saved_waits(run, [who]), who, "source", "c20-1")

        async def existing_turn(host, method, params):
            turns.append((method, params["threadId"], params["input"][0]["text"]))
            host.mark(name, state="completed")

        async def read_item(io, who, target):
            if target == "c20-1":
                return 200, {"id": target, "kind": "section", "state": "open", "deliveries": []}
            return 200, {"id": target, "status": "open"}

        with patch.object(Cohort, "boot", boot), patch.object(Cohort, "start", start), patch.object(Cohort, "request", existing_turn), \
             patch.object(DirectIO, "wake", wake), patch.object(DirectIO, "read_head", return_value="1"), patch.object(DirectIO, "read_item", read_item):
            run_host(run, saved_waits(run, [name]))
        check("a writer switching from community changes to a question receives the notice in its existing thread",
              len(turns) == 1 and turns[0][:2] == ("turn/start", "existing-thread") and "source" in turns[0][2] and
              saved_waits(run, [name])[name]["pending"])


def check_focused_research():
    with tempfile.TemporaryDirectory() as tmp:
        run = Path(tmp)
        roster = [{"agent": "gpt-writer-" + suffix, "role": "writer", "effort": "low"} for suffix in ("111", "112")]
        names = [p["agent"] for p in roster]
        snapshot = {"pid": 100, "agents": {n: {"state": "waiting"} for n in names}}
        (run / "recovery-status.json").write_text(json.dumps(snapshot))
        (run / "wait-state").mkdir()
        board = [{"kind": "section", "state": "open", "id": s, "deliveries": []} for s in ("c13-1", "c20-2")]
        recorded = [{"kind": "deposit", "fields": {"holding": "results c20-2", "section": "c20-2", "within": "facts"}, "author": "archive"}]
        for name in names:
            (run / "wait-state" / (name + ".json")).write_text(json.dumps(wait(name)))
            recorded.append({"kind": "question", "fields": {"id": name, "subject": "section commit procedure", "about": "work"}, "author": "author/" + name})
        for i, a in enumerate(recorded, 1):
            a.update(n=i, seal=str(i))
        def public(route, logs):
            if route.startswith("/c/completion/acts?"):
                return {"acts": recorded[int(route.split("=")[1]):]}
            if route.startswith("/c/completion/holdings/shelf"):
                return {"content": {"indicators": [{"code": "NY.GDP.TOTL.RT.ZS"}]}}
            if route.endswith("/work"):
                return {"work": board}
            return next(item for item in board if route.endswith("/" + item["id"]))
        def private(reader, logs):
            def get(method, path, route, body):
                if path.endswith("/briefing"):
                    return 200, b"", {"you": {"mandate": {"status": "standing", "remaining": {"bench runs": 1}}},
                                      "positions": [{"position": "writer"}], "acts": [{"kind": k} for k in ("commit", "deposit", "deliver", "use")]}
                return 200, b"", {"id": reader, "status": "open"}
            return SimpleNamespace(request=get)
        archives = ({"c20-2": (0, -1)}, {"c13-1": {"priority": (1, 0), "basis": "verified"}})
        with patch.object(invitations, "host_alive", return_value=True), patch.object(invitations, "public_read", public), \
             patch.object(invitations, "LoggedCommunity", private), patch.object(invitations, "section_evidence", return_value=archives):
            args = (run, roster, [], 3, None, {}, ("c13-1", "NY.GDP.TOTL.RT.ZS"))
            first = invitations.step(*args)
            second = invitations.step(*args)
        check("one shelf-verified research invite can run alongside drafting and the next opportunity returns to drafts",
              first.endswith("c13-1 for research") and second.endswith("c20-2"))


def check_requested_sources():
    with tempfile.TemporaryDirectory() as tmp:
        run = Path(tmp)
        name = "gpt-writer-063"
        section = "c10-7"
        question = "reader-request"
        snapshot = {"pid": 123, "agents": {name: {"state": "waiting", "requested_sources_notice": True}}}
        (run / "recovery-status.json").write_text(json.dumps(snapshot))
        (run / "wait-state").mkdir()
        (run / "wait-state" / (name + ".json")).write_text(json.dumps(wait(question)))
        person = {"agent": name, "role": "writer", "effort": "low"}
        item = {"id": question, "status": "open", "yours": True, "author": "author/" + name,
                "subject": "How can I access source facts for c10-7 on the bench?", "about": "holding"}
        work = {"id": section, "kind": "section", "state": "open", "deliveries": []}
        acts = [{"n": 1, "seal": "1", "kind": "deposit", "author": "archive",
                 "fields": {"holding": "results " + section, "within": "facts", "section": section}},
                {"n": 2, "seal": "2", "kind": "question", "author": item["author"], "fields": item}]
        def select():
            return choices(acts, [work], [person], {name: wait(question)}, snapshot["agents"], run, set(),
                           {section: False}, requested_only=True)
        original_subject = item["subject"]
        assert select()
        for other in ["Access to source facts?", "How to commit to c10-7?", "How to access facts for c10-7 and c10-4?",
                      "How to access a prior version for c10-7?", "Where are sources for a section such as c10-7?"]:
            item["subject"] = other
            assert not select(), other
        item["subject"] = original_subject
        snapshot["agents"][name]["requested_sources_notice"] = False
        assert not select()
        item["subject"] += " Where is the section standard?"
        check("only the owner's single named available source is eligible and legacy wording requires a request for technical guidance", select())
        private_path = item_path(question)
        check("a participant's ordinary read transport accepts the private item content selector",
              gateway_path("GET", private_path + "?content=1") == (private_path, private_path + "?content=1"))
        for method, suffix in [("GET", "?content=2"), ("GET", "?other=1"), ("POST", "?content=1")]:
            try:
                gateway_path(method, private_path + suffix)
            except ValueError:
                pass
            else:
                raise AssertionError("accepted an invalid question content request")
        holdings = [{"holding": h, "aim": a, "verdict": "permitted"} for h, a in (("results " + section, "consult"), ("bench", "use"))]
        budget = {"bench runs": 0}
        brief = {"you": {"mandate": {"status": "standing", "remaining": budget}},
                 "positions": [{"position": "writer"}], "acts": [{"kind": k} for k in ("commit", "deposit", "deliver", "use")],
                 "holdings": holdings}
        public = {"/c/completion/acts?after=0": {"acts": acts}, "/c/completion/work": {"work": [work]},
                  "/c/completion/work/" + section: work, "/c/completion/holdings/bench": {"tools": ["examined"]}}
        private_routes = []
        def private(reader, logs):
            def request(method, path, route, body):
                private_routes.append((path, route))
                if route.endswith("/briefing"):
                    return 200, b"", brief
                if route == private_path + "?content=1":
                    return 200, b"", item
                return 200, b"", {k: v for k, v in item.items() if k not in {"content", "question act", "question seal"}}
            return SimpleNamespace(request=request)
        def poll():
            return invitations.step(run, [person], [], 1, None, {}, requested_only=True)
        with patch.object(invitations, "host_alive", return_value=True), patch.object(invitations, "public_read", side_effect=lambda route, logs: public[route]), \
             patch.object(invitations, "LoggedCommunity", private), patch.object(invitations, "requested_source_holdings", return_value={section: None}):
            assert poll().startswith("no available")
            budget["bench runs"] = 1
            item["yours"] = False
            assert poll().startswith("no available")
            item["yours"] = True
            item.update({"subject": "c10-7", "content": "Where can I consult the source facts, section standard, and bench?",
                         "question act": 2, "question seal": "another question"})
            assert poll().startswith("no available")
            item.update({"question act": 1, "question seal": "2"})
            assert poll().startswith("no available")
            item["question act"] = 2
            budget["bench runs"] = 0
            assert poll().startswith("no available")
            budget["bench runs"] = 1
            item["content"] += " Also c10-4."
            assert poll().startswith("no available")
            item["content"] = "Where can I consult the source facts, section standard, and bench?"
            assert poll().startswith("queued")
            check("the actual private GET includes the content selector and its authorization path stays canonical",
                  (private_path, private_path + "?content=1") in private_routes)
            request, _ = resource_notice.files(run, name)
            notice = json.loads(request.read_bytes())
            check("the owner's private body is bound to the question seal and number and can qualify one request without entering its receipt",
                  notice["section"] == section and item["content"] not in json.dumps(notice))
            check("requested access respects the private owner, bench budget and reservation and carries only a service update",
                  poll() == "waiting for capacity" and notice.get("requested sources") and "research" not in notice
                  and resource_notice.message(notice).endswith("Your community question remains open."))


def check_launch_hint():
    with tempfile.TemporaryDirectory() as tmp:
        run = Path(tmp)
        name = "gpt-writer-111"
        party = "author/" + name
        request, attempt = resource_notice.files(run, name)
        note = {"writer": name, "section": "c13-1", "question": "private-question", "research": "a" * 64,
                "focused series": "NY.GDP.TOTL.RT.ZS", "unexpected private value": "hidden"}
        snapshot = {"pid": os.getpid(), "agents": {name: {"state": "working", "thread_id": "test-thread",
                    "notice_question": "private-question", "notice_section": "c13-1"}}}
        status = run / "recovery-status.json"
        status.write_text(json.dumps(snapshot))
        resource_notice.write_once(request, note)
        assert resource_notice.current_research_hint(run, party) is None
        resource_notice.write_once(attempt, {**note, "state": "attempted", "at": "2026-11-28T04:00:00+00:00"})
        hint = resource_notice.current_research_hint(run, party)
        check("only a live paid researcher receives an allowlisted dispatch hint from its own immutable receipts",
              hint and hint["candidate shelf series"] == "NY.GDP.TOTL.RT.ZS" and "private" not in json.dumps(hint)
              and not resource_notice.current_research_hint(run, "author/gpt-writer-112") and not resource_notice.current_research_hint(None, party))
        snapshot["agents"][name]["ended"] = "2026-11-28T04:02:00+00:00"
        status.write_text(json.dumps(snapshot))
        check("later turns and completed research do not inherit an earlier launch hint", not resource_notice.current_research_hint(run, party))


if __name__ == "__main__":
    check_state()
    asyncio.run(check_transport())
    check_host()
    check_exclusive()
    check_notice()
    check_notice(already_taken=True)
    check_deposit_digest()
    check_receipt_delivery()
    check_invitations()
    check_supported_sources()
    check_changed_wait_notice()
    check_focused_research()
    check_requested_sources()
    check_launch_hint()
