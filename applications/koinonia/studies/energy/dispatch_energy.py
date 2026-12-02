"""Run one Book 2 participation round with local first-party subscriptions and isolated trial nodes."""

import argparse
import asyncio
from collections import Counter, defaultdict
from contextlib import nullcontext
from datetime import datetime
import hashlib
import http.client
from itertools import zip_longest
import json
import os
from pathlib import Path
import subprocess

import studypath  # noqa: E402,F401
from energy_roster import COMMUNITIES, MATTER, grant_for, household_for, onboarding, roster, target_for
from koinonia.dispatch import client
from koinonia.dispatch.host import Cohort, save
from koinonia.dispatch.transport import DYNAMIC_TOOLS
from koinonia.dispatch_waits import dispatcher_locks, now


ROOT = Path(__file__).resolve().parents[4] / "data/cache/koinonia-energy-dispatch"
STORES = ROOT.parent / "koinonia-energy-nodes"
INSTRUCTIONS = ("Use only the attached community tools for all information, coordination, and work. "
                "They supply your own passport. Use an empty body to present. Inspect @last to read your previous "
                "response. When a task depends on someone else, record what is needed and end this turn.")


def read_node(target, route, *, timeout=90):
    connection = http.client.HTTPConnection("127.0.0.1", target.port, timeout=timeout)
    try:
        connection.request("GET", route, headers={"Accept": "application/json"})
        response = connection.getresponse()
        if response.status != 200:
            raise ValueError(f"Trial port {target.port} returned HTTP {response.status} for {route}.")
        return json.loads(response.read())
    finally:
        connection.close()


def trial_store(person):
    return STORES / (person["arm"] + "-" + str(person["replication"]))


def verify_node(person, target, *, timeout=None):
    def get(route):
        return read_node(target, route) if timeout is None else read_node(target, route, timeout=timeout)
    store = trial_store(person)
    receipt = json.loads((store / "book-two-founding.json").read_bytes())
    if ((receipt["kind"], receipt["scope"], receipt["url"], receipt["arm"], receipt["replicate"])
            != ("Book 2 public founding", MATTER, target.origin + "/", person["arm"], person["replication"])):
        raise ValueError("The sealed founding receipt belongs to a different trial.")
    status = get("/.well-known/noetarium.json")
    names = {c["name"] for c in status["communities"]}
    if (status.get("format") != "noetarium.node/1" or status.get("url", "").rstrip("/") != target.origin
            or "completion" in names or not set(COMMUNITIES).issubset(names)
            or target.community not in names or "platform-league" not in names):
        raise ValueError(f"Trial port {target.port} does not advertise the required distinct Book 2 communities.")
    get("/c/platform-league/registry/registry")
    for community, head in receipt["heads"].items():
        sealed = json.loads((store / "communities" / community / "hosted.json").read_bytes())["seals"]
        size = head["size"]
        if not size or size > len(sealed):
            raise ValueError("Trial store is missing its founding record.")
        if (next((a["seal"] for a in get(f"/c/{community}/acts?after={size-1}")["acts"]
                  if a["n"] == size), None) != sealed[size - 1]):
            raise ValueError("Live community and the verified trial store have different founding records.")


def private_preflight(person, folder, target):
    operative = client.Community(person["agent"], folder, target)
    passport = operative.passport
    expected = grant_for(person)
    if (passport["issuer"]["community"] != household_for(person) or passport["issuer"]["node"].rstrip("/") != target.origin
            or passport["holder"]["id"] != expected["operative"] or passport["holder"].get("controller") != "author"
            or passport["holder"].get("provider") != person["provider"] or passport["holder"].get("model") != person["model"]
            or passport["mandate"].get("holder") != expected["operative"] or passport["mandate"].get("principal") != "author"
            or set(passport["mandate"]["kinds"]) != set(expected["kinds"])):
        raise ValueError(f"The passport for {person['agent']} differs from the required role and control.")
    return passport


def token_counters(params):
    """The installed app-server v2 schema's cumulative breakdown for one fresh thread."""
    usage = params.get("tokenUsage")
    total = usage.get("total") if isinstance(usage, dict) else None
    names = {"inputTokens":"input_tokens", "outputTokens":"output_tokens", "totalTokens":"total_tokens",
             "cachedInputTokens":"cached_input_tokens", "reasoningOutputTokens":"reasoning_output_tokens"}
    if not isinstance(total, dict) or any(type(total.get(k)) is not int or total[k] < 0 for k in names):
        return None
    return {field:total[k] for k,field in names.items()}


class EnergyHost(Cohort):
    def __init__(self, folder, person, target, task=None):
        save(folder / "roster.json", [person])
        super().__init__(folder, target=target)
        self.name = person["agent"]
        from energy_reconciliation import GuardedCommunity
        from energy_sponsor_passport import client_request
        class Participant(GuardedCommunity):
            def request(self, method, path, route, body):
                return client_request(self,method,path,route,body,GuardedCommunity.request)
        participant = Participant(self.name, self.io.logs, target, ROOT)
        participant.sponsor_person, participant.sponsorship_task = person, task
        self.io.clients[self.name] = participant
        from energy_home_exit import EXIT, scoped_tools
        if EXIT.fullmatch(task or ""):
            self.io.call = scoped_tools(self.io, person, target)
        from energy_charter_round import ORIGIN
        from energy_followup import TASK
        self.optional_turn = bool(ORIGIN.fullmatch(task or "") or TASK.fullmatch(task or ""))
        self.state[self.name] = {**person, "state": "preparing"}
        self.finished = asyncio.Event()
        self.usage_by_turn = {}

    def mark(self, name, **info):
        super().mark(name, **info)
        if "turn_id" in info or "ended" in info:
            self.snapshot()

    async def handle(self, message):
        await super().handle(message)
        params = message.get("params", {})
        if self.ids.get(params.get("threadId")) != self.name:
            return
        if message["method"] == "thread/tokenUsage/updated":
            turn = params.get("turnId")
            counters = token_counters(params)
            if isinstance(turn, str) and turn and counters is not None:
                self.usage_by_turn[turn] = counters
        elif message["method"] == "turn/completed":
            turn = params["turn"].get("id")
            self.state[self.name]["completed_turn"] = turn
            if turn in self.usage_by_turn:
                self.state[self.name]["usage"] = self.usage_by_turn[turn]
            self.dirty = True
            self.finished.set()

    async def run(self, prompt, submit):
        reader = None
        try:
            reader = await self.boot(subscription_only=True)
            account = await self.request("account/read", {"refreshToken": False})
            if (account.get("account") or {}).get("type") != "chatgpt":
                raise ValueError("Codex requires the first-party ChatGPT login.")
            # Participants reach the trial through their scoped community tools.
            tools = [t for t in DYNAMIC_TOOLS if t["name"] != "wait_for_community"]
            self.before_submit = submit
            instructions = ("Use only your attached community tools and the public sources of your own trial. "
                            "You may complete this optional invitation without making any community act."
                            if self.optional_turn else INSTRUCTIONS)
            await self.start(self.name, instructions=instructions, tools=tools, service_tier="default", public_prompt=prompt)
            if self.state[self.name]["state"] != "launch-failed":
                async with asyncio.TaskGroup() as group:
                    finished = group.create_task(self.finished.wait())
                    await asyncio.wait((finished, reader), return_when=asyncio.FIRST_COMPLETED)
                    finished.cancel()
            state = self.state[self.name]
            if state.get("state") != "completed":
                raise ValueError("Codex did not complete the turn. Consult its existing session receipt before retrying.")
            return {"model": state.get("resolved_model"), "thread": state.get("thread_id"),
                    **({"turn":state["completed_turn"]} if state.get("completed_turn") else {}),
                    **({"usage":state["usage"]} if "usage" in state else {})}
        finally:
            self.snapshot()
            await self.io.close()
            if hasattr(self, "proc") and self.proc.returncode is None:
                self.proc.stdin.close()
                try:
                    await asyncio.wait_for(self.proc.wait(), timeout=30)
                except TimeoutError:
                    if self.proc.returncode is None:
                        self.proc.terminate()
                    await self.proc.wait()
            if reader:
                await reader
            self.events.close()

    async def request(self, method, params):
        if method == "turn/start":
            self.before_submit()
        return await super().request(method, params)


async def run_one(person, run, conference, notice=None, *, guidance=None, task=None):
    if person["provider"] != "openai":
        raise ValueError("The active Book 2 participants use the ChatGPT subscription.")
    if bool(guidance) != bool(task):
        raise ValueError("An editorial or deliberative turn needs both a task identifier and its public instructions.")
    target = target_for(person, conference=conference)
    folder = run / person["agent"]
    folder.mkdir(exist_ok=True)
    receipt = folder / "turn.json"
    prior = json.loads(receipt.read_bytes()) if receipt.is_file() else {}
    if prior.get("state") == "completed":
        return
    if prior.get("state") in {"submitted", "needs reconciliation", "subscription refused"}:
        raise ValueError("This attempt already has a submission receipt: " + person["agent"])
    record = {"agent": person["agent"], "provider": person["provider"], "node": target.origin,
              "community": target.community}
    if notice:
        record["request"] = {k: notice[k] for k in ("community", "author", "n", "seal")}
    if task:
        record["task"] = task

    def submit():
        record.update(state="submitted", submitted=now(), hostPid=os.getpid(), sessionPid=host.proc.pid)
        save(receipt, record)

    try:
        private_preflight(person, folder, target)
        from energy_home_exit import EXIT, opportunity
        from energy_charter_round import ORIGIN, verified_invitation
        from energy_followup import TASK, lane, verified_prompt
        departure = EXIT.fullmatch(task or "")
        origin = ORIGIN.fullmatch(task or "")
        followup = TASK.fullmatch(task or "")
        if departure:
            from energy_run import receipt_index
            name = person["agent"]
            paths = receipt_index(ROOT, {name: person})[name]
            verified = opportunity(person, paths, STORES, ROOT, {})
            if conference or notice or not verified or verified["key"] != task:
                raise ValueError("The participant's previous departure no longer has a verified open opportunity.")
            prompt = verified["prompt"]
        elif origin or followup:
            planned_lane = "manuscript" if origin else lane(followup)
            delivery = hashlib.sha256(("\0".join((planned_lane,task,person["agent"]))).encode()).hexdigest()[:32]
            if (conference or notice or run.parent != ROOT/"tasks"/delivery or not run.name.isdecimal()
                    or int(run.name)<1 or json.loads((folder/"scheduler.json").read_bytes())["lane"]!=planned_lane):
                raise ValueError("The optional opportunity must be delivered in its original lane and home.")
            reader = verified_invitation if origin else verified_prompt
            prompt = await asyncio.to_thread(reader, person, task, root=ROOT, stores=STORES)
        else:
            prompt = onboarding(person, target)
        if notice:
            prompt += (f"\n\nA participant addressed you at {notice['community']}, act {notice['n']}, seal {notice['seal']}. "
                       "Read @coordination for the actual public request and decide what your own mandate permits.")
        if guidance and not (departure or origin or followup):
            prompt += ("\n\nThis is a subsequent turn. Check your own current briefing first. A passport already "
                       "presented and a position already held need no repeated presentation or application. "
                       "Your prior community acts remain in its record.\n\n" + guidance)
        before = (await asyncio.to_thread(read_node, target, target.base + "/head", timeout=10))["head"]["size"]
        record.update(before=before, prompt_sha256=hashlib.sha256(prompt.encode()).hexdigest())
        async with asyncio.timeout(30 * 60):
            host = EnergyHost(folder, person, target, task=task)
            usage = await host.run(prompt, submit)
        acts = await asyncio.to_thread(read_node, target, target.base + "/acts?after=" + str(before))
        record.update(state="completed", ended=now(), session=usage, acts=[
            {"n": a["n"], "kind": a["kind"], "seal": a["seal"]} for a in acts["acts"] if a["author"] == "author/" + person["agent"]])
    except Exception as exc:
        record["state"] = "needs reconciliation" if record.get("state") == "submitted" else "preflight failed"
        record["error"] = type(exc).__name__
        raise
    finally:
        save(receipt, record)


async def dispatch(people, run, concurrency, conference, *, serial_per_trial=False):
    # One process owns the round and stops assigning on a failed participant.
    leaders = sorted((p for p in people if p["convener"]), key=lambda p: p["model"] != "gpt-6.2-astra")
    by_trial = defaultdict(list)
    for person in people:
        if not person["convener"]:
            by_trial[person["port"]].append(person)
    remaining = iter([*leaders, *(p for group in zip_longest(*by_trial.values()) for p in group if p)])
    failures = []
    gates = {p["port"]: asyncio.Lock() for p in people} if serial_per_trial else {}

    async def worker():
        while not failures:
            person = next(remaining, None)
            if person is None:
                break
            try:
                async with gates.get(person["port"], nullcontext()):
                    if not failures:
                        await run_one(person, run, conference)
            except Exception as exc:
                failures.append(f"{person['agent']}: {type(exc).__name__}: {exc}")
    await asyncio.gather(*(worker() for _ in range(concurrency)))
    if failures:
        raise RuntimeError(" ; ".join(failures))


def only_refused_presentations(path, person, target):
    """A complete, identity-bound turn whose only mutations explicitly received HTTP 429."""
    return only_refused_mutations(path, person, target, "/present")


def only_refused_mutations(path, person, target, endpoint, *, task=None, kinds=None):
    """Verify a terminal turn's refused authenticated writes to the specified native endpoint."""
    try:
        turn = json.loads(path.read_bytes())
        if (turn["state"] != "completed" or turn["acts"] != [] or not turn["session"]
                or task is not None and turn.get("task") != task
                or turn.get("protectedMutations") or turn.get("unattributedActs")
                or (turn["agent"], turn["provider"], turn["node"], turn["community"]) !=
                (person["agent"], person["provider"], target.origin, target.community)):
            return False
        start, end = (datetime.fromisoformat(turn[k]) for k in ("submitted", "ended"))
        if any((path.parent / "request-state").rglob("*.inflight")):
            return False
        saw_refusal = False
        with (path.parent / "io-log" / (person["agent"] + ".jsonl")).open(encoding="utf-8") as log:
            for line in log:
                row = json.loads(line)
                if not start <= datetime.fromisoformat(row["at"]) <= end:
                    return False
                if row.get("method") == "GET":
                    continue
                if ("method" not in row and row.get("event") == "shared-public-response"
                        and row.get("directContact") is False and row.get("authenticated") is False):
                    continue
                if (row.get("method") != "POST" or row.get("path") != target.base + endpoint
                        or kinds is not None and row.get("kind") not in kinds
                        or row.get("status") != 429 or row.get("admitted") is not False
                        or row.get("directContact") is not True or row.get("authenticated") is not True):
                    return False
                saw_refusal = True
        return saw_refusal
    except (OSError, KeyError, TypeError, ValueError):
        return False


def limited_presentations(people, round_number, root=None):
    """Select from earlier community rounds only. Unknown outcomes and partial home records are ineligible."""
    if round_number < 2:
        raise ValueError("A recovery uses a later community round.")
    root = ROOT if root is None else Path(root)
    histories = {p["agent"]: [] for p in people}
    for path in root.rglob("turn.json"):
        if path.parent.name in histories:
            histories[path.parent.name].append(path)
    authors = {}
    selected = []
    for person in people:
        name = person["agent"]
        paths = histories[name]
        if root / "community-1" / name / "turn.json" not in paths:
            continue
        target = target_for(person)
        for path in paths:
            stage = path.parent.parent
            prefix, _, suffix = stage.name.partition("-")
            if (stage.parent != root or prefix != "community" or not suffix.isascii() or not suffix.isdecimal()
                    or not 1 <= int(suffix) < round_number or not only_refused_presentations(path, person, target)):
                break
        else:
            key = (target.port, target.community)
            if key not in authors:
                record = read_node(target, target.base + "/acts")
                acts = record["acts"]
                if (not acts or len(acts) != record["head"]["size"]
                        or any(a["n"] != n for n, a in enumerate(acts, 1))):
                    raise ValueError("Incomplete home chronicle for " + target.community)
                authors[key] = {a["author"] for a in acts}
            if "author/" + name not in authors[key]:
                selected.append(person)
    return selected


def addressed_requests(people, *, record_reader=None):
    recipients = {p["agent"] for p in people}
    by_port = {}
    requested_ports = {p["port"] for p in people}
    for person in roster():
        if person["port"] in requested_ports:
            by_port.setdefault(person["port"], {})[person["agent"]] = person
    requests = []
    for members in by_port.values():
        target = target_for(next(iter(members.values())))
        for community in target.public_coordination:
            acts = record_reader(target, community) if record_reader else read_node(target, "/c/" + community + "/acts")["acts"]
            for act in acts:
                notice = client.coordination_notice(community, act, target.matter)
                if not notice or not notice["wake"]:
                    continue
                sender = members.get(notice["author"].removeprefix("author/"))
                recipient = members.get(notice["recipient"])
                if (recipient and recipient["agent"] in recipients and sender and sender != recipient and sender["community"] == community
                        and (sender["convener"] or recipient["convener"])):
                    requests.append((recipient, notice))
    return requests


def notice_attempt(signal, who, state_at):
    run, attempt = signal, 1
    while state_at(run / who / "turn.json") == "subscription refused":
        attempt += 1
        run = signal / ("attempt-" + str(attempt))
    return run


async def follow_once(people, opening, conference, concurrency):
    jobs = {}
    counts = Counter()
    for person, notice in await asyncio.to_thread(addressed_requests, people):
        previous = opening / person["agent"] / "turn.json"
        if not previous.is_file() or json.loads(previous.read_bytes())["state"] != "completed":
            counts["waiting for initial turn"] += 1
            continue
        signal = ROOT / "notices" / str(person["port"]) / notice["community"] / notice["seal"]
        written = signal / person["agent"] / "turn.json"
        state = json.loads(written.read_bytes())["state"] if written.is_file() else None
        if state in {"completed", "submitted", "needs reconciliation", "subscription refused"}:
            counts[state] += 1
            continue
        jobs.setdefault(person["agent"], []).append((person, signal, notice))

    queue = iter(jobs.values())
    async def worker():
        for notices in queue:
            # Two different requests for one operative run in order. Other operatives can act in parallel.
            for person, signal, notice in notices:
                signal.mkdir(parents=True, exist_ok=True)
                try:
                    await run_one(person, signal, conference, notice)
                except (ValueError, OSError, RuntimeError, KeyError, subprocess.SubprocessError, http.client.HTTPException):
                    counts["participant fault"] += 1
                    break
                counts["completed"] += 1
    await asyncio.gather(*(worker() for _ in range(concurrency)))
    return dict(counts)


async def watch_requests(people, opening, conference, concurrency, interval):
    while True:
        try:
            with dispatcher_locks(ROOT, ["energy-cohort"]):
                counts = await follow_once(people, opening, conference, concurrency)
            outcome = {"state": "watching addressed requests", "requests": counts}
        except (ValueError, OSError, RuntimeError, KeyError, http.client.HTTPException) as exc:
            outcome = {"state": "waiting for cohort or trial nodes", "reason": type(exc).__name__}
        save(ROOT / "notice-watch.json", {"observed": now(), **outcome})
        await asyncio.sleep(interval)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dispatch", action="store_true", help="Use only after the experiment setup and subscriptions are approved")
    parser.add_argument("--check", action="store_true", help="Check the registered trial nodes and issued passports, without invoking a model")
    parser.add_argument("--stage", choices=("community", "conference"), default="community")
    parser.add_argument("--round", type=int, default=1, help="Approved round under this stage. Reusing the same round skips completed turns.")
    parser.add_argument("--max-active", type=int, choices=range(1, 5), default=4)
    parser.add_argument("--watch-notices", action="store_true", help="Wake only recipients of new individually addressed requests after their initial turn")
    parser.add_argument("--retry-limited-presentations", action="store_true",
                        help="Select proven opening passport refusals (HTTP 429) in a later community round")
    parser.add_argument("--interval", type=int, default=90)
    parser.add_argument("--agent", help="Limit to a single planned participant")
    parser.add_argument("--provider", choices=("openai",), help="Dispatch the active Codex subscription cohort")
    args = parser.parse_args()
    if args.round < 1 or args.interval < 1 or (args.watch_notices and args.agent):
        parser.error("Use a positive round and interval; the notice watcher observes the full approved roster.")
    people = [p for p in roster() if (not args.agent or p["agent"] == args.agent)
              and (not args.provider or p["provider"] == args.provider)]
    if not people:
        parser.error("Unknown Book 2 participant")
    conference = args.stage == "conference"
    run = ROOT / (args.stage + "-" + str(args.round))
    if args.retry_limited_presentations:
        if conference or args.round < 2 or args.watch_notices or args.check == args.dispatch:
            parser.error("Presentation recovery requires --stage community, --round 2 or later, and either --check or --dispatch.")
        with dispatcher_locks(ROOT, ["energy-cohort"]) if args.dispatch else nullcontext():
            people = limited_presentations(people, args.round)
            for p in {p["port"]: p for p in people}.values():
                verify_node(p, target_for(p))
            if people and args.dispatch:
                run.mkdir(exist_ok=True, parents=True)
                asyncio.run(dispatch(people, run, args.max_active, False, serial_per_trial=True))
        print(json.dumps({"stage": args.stage, "round": args.round, "participants": len(people),
                          "agents": [p["agent"] for p in people]}))
        return
    if args.check or args.dispatch or args.watch_notices:
        for p in {p["port"]: p for p in people}.values():
            verify_node(p, target_for(p, conference=conference))
        for person in people:
            private_preflight(person, run, target_for(person, conference=conference))
    if args.dispatch:
        ROOT.mkdir(exist_ok=True, parents=True)
        run.mkdir(exist_ok=True)
        with dispatcher_locks(ROOT, ["energy-cohort"]):
            asyncio.run(dispatch(people, run, args.max_active, conference))
    if args.watch_notices:
        ROOT.mkdir(exist_ok=True, parents=True)
        with dispatcher_locks(ROOT, ["energy-notice-watcher-" + (args.provider or "all")]):
            asyncio.run(watch_requests(people, run, conference, args.max_active, args.interval))
    counts = Counter()
    for p in people:
        receipt = run / p["agent"] / "turn.json"
        counts[json.loads(receipt.read_bytes())["state"] if receipt.exists() else "planned"] += 1
    print(json.dumps({"stage": args.stage, "round": args.round, "participants": len(people), "states": counts}))


if __name__ == "__main__":
    main()
