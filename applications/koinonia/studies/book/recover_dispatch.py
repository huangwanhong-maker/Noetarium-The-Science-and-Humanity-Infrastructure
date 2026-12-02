"""Inventory and restore saved waits for a previously issued Koinonia book cohort.

    python applications/koinonia/studies/book/recover_dispatch.py data/cache/koinonia-dispatch-20261128
    python applications/koinonia/studies/book/recover_dispatch.py data/cache/koinonia-dispatch-20261128 --probe gpt-writer-003
    python applications/koinonia/studies/book/recover_dispatch.py data/cache/koinonia-dispatch-20261128 --resume

The run supplies its roster, state and receipts; the repository supplies the client and host. Inventory reads
local state only. A probe performs private HTTP GETs with the specified agents' own passports. Resume
requires both previous hosts to have released their locks and may start model turns when waits resolve.
"""

import argparse
import asyncio
from collections import Counter
import json
from pathlib import Path

import studypath  # noqa: E402,F401
from koinonia.dispatch.client import Community, ID
from koinonia.dispatch.host import Cohort
from koinonia.dispatch import resource_notice
from koinonia.dispatch_waits import dispatcher_locks, item_path, load, mark_attempt, observe, saved_waits


def run_host(run, waits):
    class Recovery(Cohort):
        def __init__(self):
            super().__init__(run)
            self.state = load(run / "recovery-status.json").get("agents", {})
            self.original = load(run / "cohort-status.json").get("agents", {})
            self.launches = asyncio.Semaphore(5)
            self.restorations = {}
            self.ended = {}
            self.turns = {}
            self.mail = {}
            self.notice_turns = set()

        def arm(self, name, thread):
            task = self.restorations.get(name)
            if task is None or task.done():
                condition = self.io.load_wait(name).get("arguments", {}).get("until")
                listening = self.people[name]["role"] == "writer" and condition == "item_change"
                self.state[name]["resource_notice_listener"] = listening
                self.state[name]["requested_sources_notice"] = listening
                if listening:
                    self.mail.setdefault(name, asyncio.Event())
                self.restorations[name] = asyncio.create_task(self.on_signal(name, thread))

        async def next_signal(self, name):
            """A notice and a community change compete for one writer turn. A real change takes priority."""
            if not self.state[name].get("resource_notice_listener"):
                return await self.io.wake(name), None
            request, attempt = resource_notice.files(run, name)
            if attempt.exists():
                return await self.io.wake(name), None
            ordinary = asyncio.create_task(self.io.wake(name))
            incoming = asyncio.create_task(self.mail[name].wait())
            try:
                await asyncio.wait((ordinary, incoming), return_when=asyncio.FIRST_COMPLETED)
                if ordinary.done():
                    return await ordinary, None
                notice = load(request)
                question = notice["question"]
                wait = self.io.load_wait(name)
                if wait.get("pending") and wait["arguments"] == {"until": "item_change", "item": question}:
                    while not ordinary.done():
                        try:
                            status, item = await self.io.read_item(name, question)
                            if status < 500 and status != 429:
                                break
                        except OSError:
                            pass
                        await asyncio.wait((ordinary,), timeout=self.io.poll_seconds)
                    if ordinary.done():
                        return await ordinary, None
                    if status == 200 and item.get("status") == "open" and item.get("id") == question:
                        # Pause the *watch*, preserving the durable unanswered question. The new turn can
                        # choose another wait. A real change during the pause is detected from its old baseline.
                        sleeper = self.io.sleepers[name]
                        if sleeper.done():
                            return await ordinary, None
                        sleeper.cancel()
                        await asyncio.gather(sleeper, return_exceptions=True)
                        self.io.sleepers.pop(name, None)
                        return None, notice
                resource_notice.write_once(attempt, {"state": "superseded", "at": resource_notice.now()})
                return await ordinary, None
            finally:
                for task in (incoming, ordinary):
                    if not task.done():
                        task.cancel()
                await asyncio.gather(incoming, ordinary, return_exceptions=True)

        async def on_signal(self, name, thread):
            try:
                signal, notice = await self.next_signal(name)
                if thread:
                    await self.ended[name].wait()
                async with self.launches:
                    if notice:
                        _, attempt = resource_notice.files(run, name)
                        while True:
                            try:
                                status, work = await self.io.read_item(name, notice["section"])
                                if status < 500 and status != 429:
                                    break
                            except OSError:
                                pass
                            await asyncio.sleep(self.io.poll_seconds)
                        if (status != 200 or work.get("id") != notice["section"] or work.get("kind") != "section"
                                or work.get("state") != "open" or work.get("deliveries")):
                            resource_notice.write_once(attempt, {**notice, "state": "superseded", "at": resource_notice.now(),
                                                                 "reason": "work no longer open to a new writer"})
                            self.restorations.pop(name, None)
                            self.mark(name, state="waiting")
                            self.arm(name, thread)
                            return
                        if not resource_notice.write_once(attempt, {**notice, "state": "attempted", "at": resource_notice.now()}):
                            return
                        self.notice_turns.add(name)
                        self.mark(name, notice_question=notice["question"], notice_section=notice["section"])
                        summary = resource_notice.message(notice)
                    else:
                        if not mark_attempt(self.io, name, signal):
                            return
                        summary = "Your saved community wait resolved: " + json.dumps(signal, ensure_ascii=False)
                    # A subsequent turn can park again, even before turn/start sends its response.
                    self.restorations.pop(name, None)
                    if thread:
                        self.ended[name].clear()
                        self.mark(name, state="working")
                        await self.request("turn/start", {"threadId": thread, "input": [
                            {"type": "text", "text": summary, "text_elements": []}]})
                    else:
                        self.mark(name, state="reconnecting")
                        await self.start(name, summary + ". Continue under your original passport. Read your briefing "
                                         "and official item or receipts before attempting another act.")
            except Exception as error:
                self.mark(name, state="interrupted", error=f"Reconcile saved signal before retrying: {type(error).__name__}")

        async def handle(self, message):
            method, params = message.get("method"), message.get("params") or {}
            name = self.ids.get(params.get("threadId"))
            if name and method == "item/tool/call" and params.get("tool") == "wait_for_community":
                response = await self.io.call(name, params["tool"], params.get("arguments") or {})
                self.send({"id": message["id"], "result": response})
                if response.get("success") and any(json.loads(c["text"]).get("parked") for c in response["contentItems"]):
                    self.ended.setdefault(name, asyncio.Event())
                    self.mark(name, state="waiting")
                    self.arm(name, params["threadId"])
                return
            # Ignore delayed completed messages for earlier turns following a wake.
            if name and method == "turn/started":
                self.turns[name] = params["turn"]["id"]
                self.ended.setdefault(name, asyncio.Event()).clear()
            if name and method == "turn/completed" and self.turns.get(name, params["turn"]["id"]) != params["turn"]["id"]:
                return
            await super().handle(message)
            if name and method == "turn/completed":
                self.ended.setdefault(name, asyncio.Event()).set()
                if name in self.restorations and not self.restorations[name].done():
                    self.mark(name, state="waiting")
                elif name in self.notice_turns and saved_waits(run, [name]):
                    self.mark(name, state="waiting")
                    self.arm(name, params["threadId"])
                self.notice_turns.discard(name)

        async def run_saved(self):
            reader = await self.boot()
            for name in waits:
                previous = self.state.get(name) or self.original.get(name, {})
                self.state[name] = {**self.people[name], "state": "waiting", "restored_wait": True,
                                    "previous_thread": previous.get("thread_id"), "report": previous.get("report", "")}
                self.arm(name, None)
            while not reader.done():
                for name, event in self.mail.items():
                    if not event.is_set():
                        request, _ = resource_notice.files(run, name)
                        if request.is_file():
                            event.set()
                self.snapshot()
                if all(self.state[name]["state"] in {"completed", "failed", "interrupted", "launch-failed"}
                       for name in waits) and all(t.done() for t in self.restorations.values()):
                    break
                await asyncio.sleep(2)
            self.snapshot()
            if reader.done() and any(self.state[n]["state"] == "working" for n in waits):
                raise RuntimeError("Host disconnected during a turn; reconcile admitted acts before resumption")
            await self.io.close()
            self.proc.stdin.close()
            await self.proc.wait()
            await reader

    asyncio.run(Recovery().run_saved())


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("run", type=Path, help="Existing campaign directory containing roster.json")
    action = parser.add_mutually_exclusive_group()
    action.add_argument("--probe", nargs="*", metavar="IDENTITY", help="Inspect saved item waits; omit IDs for all")
    action.add_argument("--resume", action="store_true", help="Exclusively restore waits and start turns on wake")
    action.add_argument("--notify-restored", nargs=3, metavar=("WRITER", "QUESTION", "SECTION"),
                        help="Tell one waiting writer the deployed gateway can serve named carried evidence")
    action.add_argument("--defer-old-listener", nargs=2, metavar=("WRITER", "ORIGINAL_WAIT"),
                        help="Preserve an unsubmitted legacy notice while releasing the section and the model slot on this host")
    args = parser.parse_args(argv)
    run = args.run.resolve(strict=True)
    roster = json.loads((run / "roster.json").read_bytes())
    names = [p["agent"] for p in roster]
    if len(set(names)) != len(names) or any(not isinstance(n, str) or not ID.fullmatch(n) for n in names):
        parser.error("Invalid or duplicate roster identities")
    if args.resume:
        if any(not n.startswith("gpt-") for n in names):
            parser.error("This Codex recovery host only resumes the OpenAI book cohort")
        with dispatcher_locks(run):
            waits = saved_waits(run, names)
            if waits:
                run_host(run, waits)
        return
    waits = saved_waits(run, names)
    if args.defer_old_listener:
        writer, original = args.defer_old_listener
        if writer not in waits:
            parser.error("The existing writer must have a saved wait")
        print("recorded" if resource_notice.defer_old_listener(run, writer, Path(original)) else "already recorded")
        return
    if args.notify_restored:
        print(resource_notice.queue(run, roster, waits, *args.notify_restored))
        return
    print(json.dumps({"restorable": len(waits), "conditions": dict(Counter(
        state["arguments"]["until"] for state in waits.values()))}, sort_keys=True))
    if args.probe is not None:
        selected = args.probe or [n for n, s in waits.items() if s["arguments"]["until"] == "item_change"]
        if any(n not in waits or waits[n]["arguments"]["until"] != "item_change" for n in selected):
            parser.error("Probe requires a roster identity with a saved item wait")
        for name in dict.fromkeys(selected):
            state = dict(waits[name])
            item = state["arguments"]["item"]
            path = item_path(item)
            status, _, value = Community(name, run).request("GET", path, path, None)
            wake = observe(state, status, value)
            print(json.dumps({"agent": name, "item": item, "http": status, "would_wake": wake,
                              "disposition": value.get("status", value.get("state")) if status == 200 else None}))


if __name__ == "__main__":
    try:
        main()
    except (OSError, RuntimeError, ValueError) as exc:
        raise SystemExit(str(exc))
