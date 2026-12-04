"""Checks of Glossotheca's server (ADR 0215), run by tests/run-tests.mjs or alone:

    python applications/glossotheca/tests/check_glossotheca.py

The server is started on a store of its own and a free port. Its templates are listed; a project is made and the Melbourne template
laid out: the City's catalogue of public art read as a corpus (each work an entity at its place and date, each record an item of the
City's, each inscription a sign whose language the record does not say) with the invented layer on top, every part of which says
it is invented. The engine finds no fault in it. Its six materials are kept by their SHA-256 and served with ranges; the
corpus reads, at instants, Ana's love of a work holding on her word, Chen's denial and her reply contested over the months they
meet, and Ben's love begun and ended; his conversation is withheld from the public and shown to his family in winter, and its
export refused with the notice he gave. Telari parses its motto and draws again, from each drawn item's seed, the sentence the item
holds. The relational event model fitted to the invented visits recovers the inertia and nearness they were drawn with. A corpus
kept over another's change is refused with the current one; an operation that reads files is never asked from a page; an
operation on a corpus is not asked without a project. A holding brought by a person is inspected and kept by its digest. One JSON
object a line, as the API's checks report.
"""

from __future__ import annotations

import hashlib
import json
import shutil
import socket
import struct
import subprocess
import sys
import tempfile
import time
import urllib.error
import urllib.request
import zlib
from pathlib import Path

APP = Path(__file__).resolve().parents[1]
ROOT = APP.parents[1]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science.engines import toolchain  # noqa: E402


def emit(record: dict) -> None:
    print(json.dumps(record, ensure_ascii=False), flush=True)


def assert_(name: str, ok: bool, detail="") -> None:
    emit({"kind": "assert", "name": "glossotheca: " + name, "ok": bool(ok), "detail": "" if ok else str(detail)[:900]})


def free_port() -> int:
    with socket.socket() as s:
        s.bind(("127.0.0.1", 0))
        return s.getsockname()[1]


if not toolchain():
    emit({"kind": "skip", "name": "glossotheca: no C++ compiler (g++ natively or in WSL) for the linguistics engine"})
    sys.exit(0)

PRODUCT = ROOT / "data" / "cache" / "products" / "languages-of-place" / "melbourne.json"
if not PRODUCT.is_file():
    emit({"kind": "skip", "name": "glossotheca: the data library's languages of Melbourne are not in the cache (run the work's recipe, or data/products/languages_of_place.py)"})
    sys.exit(0)

PORT = free_port()
BASE = f"http://127.0.0.1:{PORT}"
STORE = Path(tempfile.mkdtemp(prefix="glossotheca-"))
child = subprocess.Popen([sys.executable, str(APP / "serve.py"), "--port", str(PORT), "--store", str(STORE)],
                         stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, stdin=subprocess.DEVNULL, cwd=str(APP))


def call(method: str, path: str, body=None, raw: bool = False, headers: dict | None = None, data: bytes | None = None):
    payload = data if data is not None else (None if body is None else json.dumps(body).encode("utf-8"))
    request = urllib.request.Request(BASE + path, data=payload, method=method,
                                     headers={"Content-Type": "application/json", "Origin": BASE, **(headers or {})})
    try:
        with urllib.request.urlopen(request, timeout=900) as f:
            got = f.read()
            return f.status, (got if raw else json.loads(got or b"{}")), dict(f.headers)
    except urllib.error.HTTPError as e:
        got = e.read() or b"{}"
        try:
            return e.code, json.loads(got), dict(e.headers)
        except json.JSONDecodeError:
            return e.code, {"message": got.decode("utf-8", "replace")}, dict(e.headers)


def png(width: int, height: int) -> bytes:
    """A small PNG of one colour, made here so that the check brings its own holding."""
    def chunk(kind: bytes, data: bytes) -> bytes:
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)
    rows = b"".join(b"\x00" + bytes([176, 74, 120]) * width for _ in range(height))
    return b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(rows)) + chunk(b"IEND", b"")


try:
    status = None
    for _ in range(240):
        try:
            s, status, _ = call("GET", "/api/status")
            if s == 200:
                break
        except (urllib.error.URLError, ConnectionError):
            pass
        time.sleep(0.5)
    assert_("the server starts on a store of its own and names its work", isinstance(status, dict) and (status.get("work") or {}).get("name") == "glossotheca",
            (status, child.stderr.read(2000) if child.poll() is not None else ""))

    s, t, _ = call("GET", "/api/templates")
    ids = [x["id"] for x in t.get("templates", [])]
    assert_("the templates are listed from the plug-ins' manifests, Melbourne's public art among them", s == 200 and "melbourne/public-art" in ids, t)

    s, p, _ = call("POST", "/api/projects", {"title": "Public art and the languages of home"})
    name = p.get("name")
    assert_("a project is made", s == 200 and bool(name), p)

    s, c0, _ = call("GET", f"/api/projects/{name}/corpus")
    assert_("a new project's corpus is empty and has no digest yet", s == 200 and c0["corpus"]["items"] == [] and c0["sha256"] is None, c0)

    started = time.time()
    s, laid, _ = call("POST", f"/api/projects/{name}/example", {"template": "melbourne/public-art"})
    counts = laid.get("counts", {})
    assert_("the template is laid out and the engine finds no fault in it", s == 200 and laid.get("faults") == [] and counts.get("items", 0) > 1000 and counts.get("materials") == 6
            and counts.get("languages") == 2, {k: laid.get(k) for k in ("faults", "counts", "message")})
    emit({"kind": "note", "name": f"glossotheca: the template laid out in {time.time() - started:.1f} s: {json.dumps(counts)}"})

    s, got, _ = call("GET", f"/api/projects/{name}/corpus")
    c, digest = got["corpus"], got["sha256"]
    items = {i["id"]: i for i in c["items"]}
    ents = {e["id"]: e for e in c["entities"]}
    assert_("the corpus is kept as the engine wrote it back, under its digest", s == 200 and digest == hashlib.sha256(json.dumps(c, ensure_ascii=False, indent=1).encode("utf-8")).hexdigest())

    works = [e for e in c["entities"] if e["kind"] == "artwork"]
    records = [i for i in c["items"] if i["id"].startswith("rec-")]
    signs = [i for i in c["items"] if i["id"].startswith("ins-")]
    assert_("the City's works are entities at their places, with the catalogue's identifiers", len(works) > 200 and all(e.get("place") and any(x.startswith("melbourne-public-art:") for x in e.get("identifiers", [])) for e in works),
            len(works))
    assert_("each catalogue record is an item of the City's, attested and not invented; each inscription a sign whose language is undetermined",
            records and all(i.get("origin", "attested") == "attested" for i in records) and signs and all(i["languages"] == ["und"] and i.get("origin") == "transcribed" for i in signs),
            (len(records), len(signs)))
    made = [a for a in c["attestations"] if a["relation"] == "made"]
    assert_("who made what is attested by the City's records at grade A", made and all(a["grade"] == "A" and a["item"].startswith("rec-") for a in made), len(made))
    invented = [i for i in c["items"] if i.get("origin") == "invented"]
    assert_("every invented item says it is invented", invented and all("invented" in (i.get("note") or "").lower() for i in invented),
            [i["id"] for i in invented if "invented" not in (i.get("note") or "").lower()][:5])
    assert_("every invented resident says it is invented", all("invented" in (ents[r].get("note") or "").lower() for r in ("ana", "ben", "chen", "hana")),
            [ents[r].get("note") for r in ("ana", "ben")])

    s, h, _ = call("GET", f"/api/projects/{name}/holdings")
    held = h.get("holdings", {})
    types = sorted(v["media_type"] for v in held.values())
    assert_("six materials kept by their SHA-256: two recordings, an image, a film, a transcription and linked data",
            s == 200 and types == ["audio/wav", "audio/wav", "image/png", "text/turtle", "text/xml", "video/mp4"], types)
    by_digest = {m["sha256"]: m for m in c["materials"]}
    assert_("every material of the corpus names a holding the project keeps", set(by_digest) <= set(held), set(by_digest) - set(held))
    ok_bytes = True
    for d in held:
        s, data, _ = call("GET", f"/api/projects/{name}/holdings/{d}", raw=True)
        ok_bytes &= s == 200 and hashlib.sha256(data).hexdigest() == d
    assert_("each holding served is the bytes its digest names", ok_bytes)
    film = next(d for d, v in held.items() if v["media_type"] == "video/mp4")
    s, part, hd = call("GET", f"/api/projects/{name}/holdings/{film}", raw=True, headers={"Range": "bytes=0-99"})
    assert_("a film is served in ranges, so that a page can seek in it", s == 206 and len(part) == 100 and (hd.get("Content-Range") or "").startswith("bytes 0-99/"), (s, hd.get("Content-Range")))
    s, _, _ = call("GET", f"/api/projects/{name}/holdings/{'0' * 64}", raw=True)
    assert_("a holding the project does not keep is not found", s == 404, s)

    layer = {"lowest": "C", "generated": True, "invented": True}

    def relation(rel: str, subject: str, obj: str, at: str) -> dict:
        s, r, _ = call("POST", f"/api/projects/{name}/ask", {"op": "linguistics.corpus.relation", "relation": rel, "subject": subject, "object": obj, "at": at, "layer": layer})
        assert s == 200, r
        return r

    ana_art = next(a["object"] for a in c["attestations"] if a.get("item") == "say-ana")
    r = relation("loves", "ana", ana_art, "2025-06-01")
    assert_("Ana's “I love this art.” attests that she loves the work it mentions, holding on her word, proposed since she is invented",
            r["reading"]["state"] == "holds" and r["standing"] == "proposed" and any(m["entity"] == ana_art for m in items["say-ana"].get("mentions", [])), r)
    r = relation("loves", "ana", ana_art, "2026-04-15")
    assert_("Chen's denial and Ana's reply are contested over the months they meet", r["reading"]["state"] == "contested", r["reading"])
    ben = next(a for a in c["attestations"] if a["subject"] == "ben" and a["relation"] == "loves")
    r1, r2 = relation("loves", "ben", ben["object"], "2025-01-01"), relation("loves", "ben", ben["object"], "2026-09-01")
    assert_("Ben's love holds by inertia from its beginning, and has ended after he said so", r1["reading"]["state"] == "holds" and r1["reading"]["by_inertia"] and r2["reading"]["state"] == "ended",
            (r1["reading"], r2["reading"]))
    s, strict, _ = call("POST", f"/api/projects/{name}/ask", {"op": "linguistics.corpus.graph", "at": "2026-06-01", "layer": {"lowest": "C"}})
    assert_("the default layer admits no invented item: none of the invented relations is read", s == 200 and not any(e["subject"] in ("ana", "ben", "chen") for e in strict["edges"]),
            [e for e in strict["edges"] if e["subject"] in ("ana", "ben")][:3])

    conv = "conv-ben"
    s, pub, _ = call("POST", f"/api/projects/{name}/ask", {"op": "linguistics.corpus.view", "reader": {"id": "anyone", "roles": []}, "at": "2026-07-20"})
    s2, fam, _ = call("POST", f"/api/projects/{name}/ask", {"op": "linguistics.corpus.view", "reader": {"id": "a cousin", "roles": ["family"]}, "at": "2026-07-20"})
    assert_("Ben's conversation is withheld from the public with its reason, and shown to his family in winter",
            s == 200 and conv in pub["withheld"] and s2 == 200 and conv not in fam["withheld"] and any(i["id"] == conv for i in fam["corpus"]["items"]), (pub.get("withheld", {}).get(conv), fam.get("withheld")))
    s, trig, _ = call("GET", f"/api/projects/{name}/export.trig", raw=True)
    assert_("the corpus as the archive's people read it is exported as TriG", s == 200 and b"@prefix" in trig[:4000] and len(trig) > 100000, (s, trig[:200]))
    s, refused, _ = call("GET", f"/api/projects/{name}/export.trig?reader=cousin&roles=family&at=2026-07-20")
    assert_("the family's reading is not exported: the protocol forbids it, and the notice Ben gave is said", s == 403 and refused.get("refused") and any("Family only" in n for n in refused.get("notices", [])),
            refused)

    telari = next(lang for lang in c["languages"] if lang["id"] == "telari")
    bare = {k: v for k, v in telari.items() if k != "digest"}
    s, parsed, _ = call("POST", "/api/ask", {"op": "linguistics.language.parse", "language": bare, "sentence": items["telari-motto"]["text"]})
    assert_("Telari parses its motto into a tree and a gloss, without a project", s == 200 and parsed.get("bracketed", "").startswith("[S [PRO Mi]") and parsed.get("gloss"), parsed)
    drawn = [i for i in c["items"] if i.get("origin") == "generated" and i.get("generator") == "telari"]
    same = True
    for i in drawn:
        s, g, _ = call("POST", "/api/ask", {"op": "linguistics.language.generate", "language": bare, "seed": i["seed"], "count": 1})
        same &= s == 200 and g["sentences"][0]["text"] == i["text"] and g["sentences"][0]["language_digest"] == i["generator_digest"]
    assert_("each drawn item is drawn again from its grammar's digest and seed", len(drawn) == 6 and same, len(drawn))

    s, m, _ = call("POST", f"/api/projects/{name}/ask", {"op": "linguistics.dynamics.model", "relations": ["visits"], "statistics": ["inertia", "popularity"], "nearness": True,
                                                        "train_share": 0.8, "layer": layer})
    co = {k["name"]: k for k in m.get("coefficients", [])}
    near, inert = co.get("nearness", {}), co.get("inertia", {})
    assert_("the relational event model recovers the inertia and nearness the invented visits were drawn with (1.0 and 1.5), within three standard errors",
            s == 200 and abs(inert.get("beta", 9) - 1.0) < 3 * inert.get("se", 0) and abs(near.get("beta", 9) - 1.5) < 3 * near.get("se", 0), co)

    # what is kept, and what is refused
    s, kept, _ = call("PUT", f"/api/projects/{name}/corpus", {"corpus": {**c, "name": c["name"] + " (renamed)"}, "base": digest, "what": "renamed the corpus"})
    assert_("a corpus kept on the digest last read is written back by the engine with a new digest", s == 200 and kept.get("kept") and kept["sha256"] != digest, {k: kept.get(k) for k in ("kept", "message")})
    s, stale, _ = call("PUT", f"/api/projects/{name}/corpus", {"corpus": c, "base": digest, "what": "an old change"})
    assert_("a corpus kept over another's change is refused with the current one", s == 409 and stale.get("conflict") and stale["sha256"] == kept["sha256"], (s, stale.get("message")))
    s, x, _ = call("POST", f"/api/projects/{name}/ask", {"op": "linguistics.material.inspect", "path": "/etc/hostname"})
    assert_("an operation that reads a file is never asked from a page", s == 400 and "not asked" in x.get("message", ""), (s, x))
    s, x, _ = call("POST", "/api/ask", {"op": "linguistics.corpus.graph", "at": "2026-01-01"})
    assert_("an operation on a corpus is not asked without a project", s == 400, (s, x))
    s, x, _ = call("GET", "/api/projects/no-such-project/corpus")
    assert_("a project that is not there is said not to be", s == 404, (s, x))

    image = png(24, 12)
    s, kept_png, _ = call("POST", f"/api/projects/{name}/holdings?name=swatch.png&type=image/png", data=image, headers={"Content-Type": "application/octet-stream"})
    looked = kept_png.get("inspected") or kept_png.get("descriptor") or {}
    assert_("a holding brought by a person is kept by its digest and inspected: a PNG of 24 by 12",
            s == 200 and kept_png.get("sha256") == hashlib.sha256(image).hexdigest() and "24" in json.dumps(looked) and "12" in json.dumps(looked), kept_png)
finally:
    child.terminate()
    try:
        child.wait(timeout=20)
    except subprocess.TimeoutExpired:
        child.kill()
    shutil.rmtree(STORE, ignore_errors=True)
