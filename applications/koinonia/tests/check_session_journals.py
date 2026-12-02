"""Detached regressions for branch-free session journal appends and gateway maintenance."""

import copy
import json
import socket
import subprocess
import sys
import tempfile
import threading
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from unittest.mock import patch
from urllib.parse import urlsplit

from nodecase import APP
from koinonia.dispatch_waits import dispatcher_locks
from koinonia import node as node_module
from koinonia.node import Hosted, Node
from science import archive, communities


def check(name, condition):
    print(json.dumps({"kind": "assert", "name": "session journal: " + name, "ok": bool(condition)}), flush=True)
    assert condition, name


def observation(who):
    return {"observe": {"party": who, "operation": "reading"}}


def sessions():
    host = communities.Host()
    session = communities.Session(communities.preset("commons"), host_=host)
    old = copy.copy(session)
    old.journal = list(session.journal)
    session.step([observation("first")])
    try:
        old.step([observation("stale")])
    except communities.Stale:
        pass
    else:
        raise AssertionError("stale conduct appended an observation")
    check("a conduct-only stale holder is refused before the engine changes", session.heads()["journal"]["size"] == 2)
    try:
        old.reopen()
    except communities.Stale:
        pass
    else:
        raise AssertionError("a stale cache replaced a more recent native session")
    check("a stale holder cannot reopen over a later native read", session.heads()["journal"]["size"] == 2)

    native_done, publish, wanting = (threading.Event() for _ in range(3))
    ask = host.ask
    def wait_after_native(op, **req):
        result = ask(op, **req)
        if op == "step":
            native_done.set()
            assert publish.wait(10)
        return result
    def reopen():
        wanting.set()
        session.reopen()
    with patch.object(host, "ask", side_effect=wait_after_native), ThreadPoolExecutor(max_workers=2) as pool:
        step = pool.submit(session.step, [observation("second")])
        assert native_done.wait(10)
        other = pool.submit(reopen)
        try:
            assert wanting.wait(10)
            check("reopen waits for publication of the native step to the retained record", not other.done())
        finally:
            publish.set()
        step.result()
        other.result()
    session.step([observation("third")])
    check("an overlapping reopen leaves one full verified journal", len(session.journal) == 6
          and archive.first_journal_fault(session.journal) is None and communities.join(session)["holds"])

    prior = list(session.journal)
    def fork(op, **request):
        answer = ask(op, **request)
        if op == "step":
            entries = answer["journal"]["entries"]
            entries[0]["seal"] = archive.seal(prior[-3]["seal"], entries[0])
        return answer
    with patch.object(host, "ask", side_effect=fork):
        try:
            session.step([observation("side branch")])
        except communities.EngineError as error:
            assert "previously confirmed head" in str(error)
        else:
            raise AssertionError("a divergent journal delta was accepted")
    check("a returned side branch cannot change the retained journal", session.journal == prior)
    try:
        session.step([observation("partial"), dict(observation("invalid"), at="\x7f\x1f")])
    except communities.EngineError:
        pass
    else:
        raise AssertionError("invalid journal field was accepted")
    session.step([observation("fourth")])
    check("a partially applied native batch is discarded before the next step", session.journal[:-2] == prior
          and archive.first_journal_fault(session.journal) is None and communities.join(session)["holds"])

    # The first replacement process will reuse the first process's session-1.
    host.close()
    fresh = communities.Session(communities.preset("commons"), host_=host)
    stale = copy.copy(fresh)
    host.close()
    survivor = communities.Session(communities.preset("commons"), host_=host)
    reused = survivor.id == stale.id
    stale.reopen()
    check("an old native ID cannot replace the new process's unrelated session", reused and survivor.id != stale.id
          and host.ask("view", session=survivor.id, what="head")["head"] == survivor.heads()["head"])
    host.close()


def drain(folder):
    Node(folder).save()
    command = [sys.executable, "-B", str(APP / "serve.py"), "--port", "0", "--store", str(folder)]
    proc = subprocess.Popen(command, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    try:
        greeting = proc.stdout.readline()
        assert greeting.startswith("Koinonia at "), greeting
        port = urlsplit(greeting.split()[-1]).port
        with socket.create_connection(("127.0.0.1", port), timeout=10) as accepted:
            accepted.sendall(b"GET /.well-known/noetarium.json HTTP/1.0\r\n")
            assert subprocess.run(command + ["--drain"], capture_output=True, timeout=15).returncode == 0
            deadline = time.monotonic() + 10
            while time.monotonic() < deadline:
                try:
                    with socket.create_connection(("127.0.0.1", port), timeout=0.2):
                        pass
                except OSError:
                    break
                time.sleep(0.1)
            else:
                raise AssertionError("draining gateway still accepts clients")
            try:
                with dispatcher_locks(folder, ("gateway",)):
                    raise AssertionError("gateway released store while an accepted request was still pending")
            except RuntimeError:
                pass
            check("drain closes the listener while retaining the store lock and the accepted worker", proc.poll() is None)
            accepted.sendall(b"\r\n")
            assert b"200 OK" in accepted.recv(4096)
        assert proc.wait(timeout=15) == 0
        with dispatcher_locks(folder, ("gateway",)):
            check("the store is available for maintenance only after the accepted request and exit",
                  (folder / "drain-gateway").exists() and "drained and closed" in proc.stdout.read())
    finally:
        if proc.poll() is None:
            proc.kill()
            proc.wait()


def snapshot(folder):
    node = Node(folder)
    held = Hosted("one", {})
    node.communities[held.name] = held
    metadata, copied = threading.Event(), threading.Event()
    write = node_module.write_into
    def write_file(path, text):
        write(path, text)
        if path.name == "node.json":
            metadata.set()
    def serialize():
        copied.set()
        return {"record": held.record, "seals": held.seals, "journal": held.journal}
    with patch.object(node_module, "write_into", write_file), patch.object(held, "to_json", serialize), ThreadPoolExecutor(1) as workers:
        with held.lock:
            held.record.append({"test": True})
            future = workers.submit(node.save)
            assert metadata.wait(3)
            assert not copied.wait(0.2)
            held.seals.append("confirmed")
            held.journal.append({"test": "observed"})
        future.result(3)
    saved = json.loads((folder/"communities"/"one"/"hosted.json").read_bytes())
    check("a node-wide save waits for the community's complete record, seals and journal",
          saved == {"record": held.record, "seals": held.seals, "journal": held.journal})


if __name__ == "__main__":
    sessions()
    with tempfile.TemporaryDirectory(prefix="koinonia-gateway-drain-") as scratch:
        snapshot(Path(scratch)/"snapshot")
        drain(Path(scratch)/"gateway")
