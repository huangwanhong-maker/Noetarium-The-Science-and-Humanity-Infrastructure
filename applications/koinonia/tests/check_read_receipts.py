"""Concurrent community GET receipts, against the same reads taken one by one on a detached node."""

import json
import shutil
import tempfile
import threading
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from unittest.mock import patch

from nodecase import Case
from koinonia.behaviour import episode
from koinonia.node import Node
from science import communities


def check(name, condition):
    print(json.dumps({"kind": "assert", "name": "community GET receipts: " + name, "ok": bool(condition)}), flush=True)
    assert condition, name


def queued(gateway, count):
    deadline = time.monotonic() + 15
    while time.monotonic() < deadline:
        with gateway._read_lock:
            if len(gateway._pending_reads.get("completion", [])) == count:
                return
        time.sleep(0.005)
    raise TimeoutError("read did not reach the community queue")


def run(folder):
    case = Case(folder / "node")
    gateway, node = case.gateway, case.node
    hosted = node.hosted("completion")
    path = node.folder / "communities" / "completion" / "hosted.json"
    shutil.copytree(node.folder, folder / "serial")
    serial = Node(folder / "serial", clock=case.clock)
    original = path.read_bytes()
    reads = [episode("test-reader-" + str(i), "read", route="items/s-" + str(i), method="GET", address="local",
                     bearer="test-principal-" + str(i), provider="test-provider-" + str(i), model="test-model-" + str(i),
                     begun=f"2026-12-03T00:00:0{i}Z", ended=f"2026-12-03T00:00:0{i+1}Z", status=200, ms=i)
             for i in range(4)]
    expected = [serial.observe("completion", ep.copy()) for ep in reads]
    act = node.act("keeper", "request", {"id": "s-burst", "work": "section", "spec": "plan", "matter": "the book"})
    act["conduct"] = episode("keeper", "act", route="page", address="local", act="request")
    serial.step("completion", [act])

    owner_holds, drain, saving, release = (threading.Event() for _ in range(4))
    saves = []
    save = node.save

    def gated_save(community):
        saves.append(community)
        if len(saves) == 1:
            saving.set()
            if not release.wait(15):
                raise TimeoutError("test save gate was never released")
        save(community)

    def lock_owner():
        with hosted.lock:
            owner_holds.set()
            if not drain.wait(15):
                raise TimeoutError("lock owner was never released")
            return gateway.record_read("completion", reads[-1])

    with patch.object(node, "save", side_effect=gated_save), ThreadPoolExecutor(max_workers=5) as pool:
        owner = pool.submit(lock_owner)
        assert owner_holds.wait(15)
        followers = []
        for i, ep in enumerate(reads[:-1], 1):
            followers.append(pool.submit(gateway.record_read, "completion", ep))
            queued(gateway, i)
        writer = pool.submit(node.step, "completion", [act])
        drain.set()
        try:
            assert saving.wait(15)
            check("the read and write callers wait through persistence, while the old disk snapshot remains readable",
                  not any(f.done() for f in [owner, writer, *followers]) and path.read_bytes() == original)
        finally:
            release.set()
        actual = [f.result(timeout=15) for f in [*followers, owner]]
        written = writer.result(timeout=15)

    check("four overlapping reads receive their individual serial receipts in queue order", actual == expected)
    check("the existing lock owner drains the reads, and the interleaved request retains its own save",
          saves == ["completion", "completion"] and written["outcomes"][0]["admitted"])
    reopened = Node(node.folder).session("completion")
    reference = serial.session("completion")
    check("reopening reproduces the serial chronicle, every journal entry and seal, and the act-to-episode join",
          reopened.opened["replays"] and reopened.record == reference.record and reopened.seals == reference.seals
          and reopened.journal == reference.journal and communities.join(reopened)["holds"])

    before_failure = path.read_bytes()
    with patch.object(node, "save", side_effect=OSError("test save failure")) as failed, ThreadPoolExecutor(max_workers=2) as pool:
        with hosted.lock:
            a = pool.submit(gateway.record_read, "completion", reads[0])
            queued(gateway, 1)
            b = pool.submit(gateway.record_read, "completion", reads[1])
            queued(gateway, 2)
            try:
                gateway.record_read("completion", reads[2])
            except OSError as error:
                owner_failure = error
            else:
                raise AssertionError("the lock owner acknowledged a failed save")
        check("one failed save reaches each participating caller and preserves the prior disk snapshot",
              failed.call_count == 1 and all(str(e) == "test save failure" for e in
                [owner_failure, a.exception(timeout=15), b.exception(timeout=15)]) and path.read_bytes() == before_failure)
    with patch.object(node, "save", wraps=save) as saved:
        check("a subsequent single HTTP GET completes with one ordinary save",
              case.call("GET", "/c/completion/work")[0] == 200 and saved.call_count == 1)


if __name__ == "__main__":
    communities.ENGINE.keep(1)
    with tempfile.TemporaryDirectory(prefix="koinonia-read-receipts-") as scratch:
        run(Path(scratch))
