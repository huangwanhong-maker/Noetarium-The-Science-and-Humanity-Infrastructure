"""Checks of who may read and change what on the civic page, over HTTP, run by applications/koinonia/tests/run-tests.mjs. No model is
asked. One JSON object a line.

A node is served on a port of its own over an empty store and asked as a browser would ask it: with this computer's own names; with a
name that is not this computer's, as a site whose name was made to point here would be (DNS rebinding); through a proxy; and with a
person's own key. The page at this computer acts for the keeper and for seats with no key of their own; a key acts for its person
alone, from any address; with no key nothing is done or read as a person from elsewhere; a page of another site is refused even with
a key; the keeper's own changes come from this computer alone.

    python applications/koinonia/tests/check_page_keys.py
"""

from __future__ import annotations

import http.client
import json
import subprocess
import sys
import tempfile
from pathlib import Path
from urllib.parse import urlsplit

APP = Path(__file__).resolve().parents[1]


def emit(record: dict) -> None:
    print(json.dumps(record, ensure_ascii=False), flush=True)


def assert_(name: str, ok: bool, detail="") -> None:
    emit({"kind": "assert", "name": "koinonia page keys: " + name, "ok": bool(ok), "detail": "" if ok else str(detail)[:900]})


folder = Path(tempfile.mkdtemp(prefix="koinonia-page-keys-"))
command = [sys.executable, "-B", str(APP / "serve.py"), "--port", "0", "--store", str(folder)]
proc = subprocess.Popen(command, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
try:
    greeting = proc.stdout.readline()
    port = urlsplit(greeting.split()[-1]).port if greeting.startswith("Koinonia at ") else 0
    here = f"127.0.0.1:{port}"

    def ask(method: str, path: str, body=None, host: str = here, headers: dict | None = None) -> tuple[int, dict]:
        c = http.client.HTTPConnection("127.0.0.1", port, timeout=300)
        h = {"Host": host, **(headers or {})}
        data = None
        if body is not None:
            data = json.dumps(body).encode("utf-8")
            h["Content-Type"] = "application/json"
        c.request(method, path, body=data, headers=h)
        r = c.getresponse()
        raw = r.read()
        c.close()
        try:
            return r.status, json.loads(raw)
        except ValueError:
            return r.status, {"raw": raw[:200].decode("utf-8", "replace")}

    opened = ask("POST", "/api/civic/open", {"name": "agora", "keeper": "mira"})
    seated = ask("POST", "/api/civic/persons", {"name": "ana"})
    rebound = ask("POST", "/api/civic/act", {"group": "agora", "as": "mira", "kind": "say", "body": "rebound"}, host=f"rebound.example:{port}")
    proxied = ask("POST", "/api/civic/act", {"group": "agora", "as": "mira", "kind": "say", "body": "proxied"}, headers={"X-Forwarded-For": "203.0.113.9"})
    rebound_desk = ask("GET", "/api/civic/desk?as=mira", host=f"rebound.example:{port}")
    public = ask("GET", "/api/civic/society", host=f"rebound.example:{port}")
    described = ask("GET", "/.well-known/noetarium.json", host=f"rebound.example:{port}")
    assert_("the place is opened and a seat given from this computer; a request for a name not this computer's, or through a proxy, acts and reads for "
            "no one, while what anyone may read is read",
            port and opened[0] == 201 and seated[0] == 201 and rebound[0] == 403 and proxied[0] == 403 and rebound_desk[0] == 403 and
            public[0] == 200 and public[1].get("root") == "agora" and described[0] == 200,
            [greeting, opened, seated, rebound, proxied, rebound_desk, public[0], described[0]])

    given = ask("POST", "/api/civic/keys", {"name": "ana"})
    key = given[1].get("key", "")
    bearer = {"Authorization": f"Bearer {key}"}
    keepers = ask("POST", "/api/civic/keys", {"name": "ben"}, host=f"node.example:{port}", headers=bearer)
    own = ask("POST", "/api/civic/act", {"group": "agora", "kind": "say", "body": "From a device of my own."}, host=f"node.example:{port}",
              headers={**bearer, "Origin": f"http://node.example:{port}"})
    other = ask("POST", "/api/civic/act", {"group": "agora", "as": "mira", "kind": "say", "body": "In the keeper's name."}, host=f"node.example:{port}", headers=bearer)
    cross = ask("POST", "/api/civic/act", {"group": "agora", "kind": "say", "body": "From another site."}, host=f"node.example:{port}",
                headers={**bearer, "Origin": "http://elsewhere.example"})
    from_here = ask("POST", "/api/civic/act", {"group": "agora", "as": "ana", "kind": "say", "body": "For ana, from this computer."})
    desk = ask("GET", "/api/civic/desk", host=f"node.example:{port}", headers=bearer)
    unknown = ask("GET", "/api/civic/state", headers={"Authorization": "Bearer " + "0" * 43})
    assert_("with the key given from this computer, a person acts for themselves from another address and reads their own desk; the key makes none of the "
            "keeper's changes and acts for no one else; a page of another site is refused even with the key; the page at this computer acts for the seat no "
            "more; a key that opens no seat is told so",
            given[0] == 201 and len(key) >= 40 and keepers[0] == 403 and own[0] == 201 and own[1].get("admitted") and other[0] == 403 and cross[0] == 403 and
            from_here[0] == 403 and desk[0] == 200 and desk[1].get("person") == "ana" and unknown[0] == 200 and unknown[1].get("key") == "unknown",
            [given[0], keepers, own, other, cross, from_here, desk[0], unknown[1].get("key")])
finally:
    subprocess.run(command + ["--drain"], capture_output=True, timeout=30)
    try:
        proc.wait(timeout=60)
    except subprocess.TimeoutExpired:
        proc.kill()
