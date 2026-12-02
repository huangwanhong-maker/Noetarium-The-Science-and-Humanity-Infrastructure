"""An isolated final build with an inspectable PDF and two versions of a sealed edition."""

import hashlib
import json
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
from unittest.mock import patch

APP = Path(__file__).resolve().parents[3]  # applications/koinonia
sys.path[:0] = [str(APP), str(APP.parents[1] / "api/python")]
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
from koinonia import book_edition, book_final
from koinonia.dispatch_waits import dispatcher_locks


def check(label, condition):
    print(json.dumps({"kind": "assert", "name": "completed book: " + label, "ok": bool(condition)}), flush=True)
    assert condition, label


def pdf(pages):
    """A small standard PDF with a Helvetica text stream on each page."""
    refs = [4 + 2 * n for n in range(len(pages))]
    objects = ["<< /Type /Catalog /Pages 2 0 R >>",
               f"<< /Type /Pages /Count {len(pages)} /Kids [{' '.join(f'{n} 0 R' for n in refs)}] >>",
               "<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica >>"]
    for ref, lines in zip(refs, pages):
        objects.append(f"<< /Type /Page /Parent 2 0 R /MediaBox [0 0 1000 900] /Resources "
                       f"<< /Font << /F1 3 0 R >> >> /Contents {ref + 1} 0 R >>")
        stream = "BT /F1 10 Tf 15 TL 30 850 Td " + " T* ".join(f"({s}) Tj" for s in lines) + " ET"
        objects.append(f"<< /Length {len(stream)} >>\nstream\n{stream}\nendstream")
    raw = bytearray(b"%PDF-1.4\n")
    offsets = [0]
    for n, obj in enumerate(objects, 1):
        offsets.append(len(raw))
        raw.extend(f"{n} 0 obj\n{obj}\nendobj\n".encode("ascii"))
    xref = len(raw)
    raw.extend(f"xref\n0 {len(offsets)}\n0000000000 65535 f \n".encode("ascii"))
    for offset in offsets[1:]:
        raw.extend(f"{offset:010} 00000 n \n".encode("ascii"))
    raw.extend(f"trailer\n<< /Root 1 0 R /Size {len(offsets)} >>\nstartxref\n{xref}\n%%EOF\n".encode("ascii"))
    return bytes(raw)


def refused(function):
    try:
        function()
    except (RuntimeError, ValueError):
        return True
    return False


with TemporaryDirectory(prefix="book-final-test-") as tmp:
    root = Path(tmp)
    out, store, society = root / "out", root / "node", root / "society"
    society.mkdir()
    hosted = store / "communities/completion/hosted.json"
    hosted.parent.mkdir(parents=True)
    hosted.write_text(json.dumps({"constitution": {}, "record": [], "seals": []}))
    ids = ["c01-1", "c02-1"]
    source = json.dumps({"book": {"sections": dict.fromkeys(ids, {}), "versions": {}}}).encode()
    (society / "society.json").write_bytes(source)
    source_hash = hashlib.sha256(source).hexdigest()
    head = {"size": 12, "root": "a" * 64}
    by = {"agent": "writer", "provider": "openai", "model": "unit"}
    reviewer = {"agent": "reviewer", "provider": "anthropic", "model": "unit"}
    sections = {sid: {"body": {"by": by}, "review": {"by": reviewer, "verdict": "adopt"},
                      "evidence": {"kind": "node", "sha256": hashlib.sha256(sid.encode()).hexdigest()}} for sid in ids}
    edition = book_edition.Edition(sections, dict.fromkeys(ids), head)
    calls = []

    def builder(stage, _store, _society):
        calls.append(stage)
        evidence = {sid: {**s["evidence"], "writer": by, "reviewer": reviewer, "verdict": "adopt"}
                    for sid, s in sections.items()}
        (stage / "edition.json").write_text(json.dumps({"original society sha256": source_hash, "original sections": {},
                                                      "accepted": evidence, "pending": [], "head": head}))
        (stage / "book.pdf").write_bytes(pdf([["COMPLETED EDITION"], ["Authorship Of This Edition", "Completed Edition",
            f"The local snapshot ends at act {head['size']}. Its chronicle head is {head['root']}.",
            *[sid + " Completion community. Writer and reviewer." for sid in ids]],
            *[[f"Section {sid}. Accepted version. SHA-256 {sections[sid]['evidence']['sha256']}"] for sid in ids]]))

    work = [{"kind": "section", "state": "accepted"}, {"kind": "overview", "state": "accepted"}]
    check("the work board waits for accepted sections and the accepted overview",
          book_final.ready(work) and not book_final.ready([]) and not book_final.ready(work[:1]) and not book_final.ready(work[1:])
          and not book_final.ready([*work, {"kind": "section", "state": "delivered"}]))

    def build(using=builder):
        return book_final.build(out, store=store, society=society, builder=using)

    with patch.object(book_edition, "read", return_value=edition) as replay:
        edition.plan["c03-1"] = {}
        check("a missing acceptance stops before running the typesetter", refused(build) and not calls)
        del edition.plan["c03-1"]
        one = build()
        replay.assert_called_with(store, source_hash)
        check("the installed PDF, complete manifest, page count and current pointer agree",
              one["pages"] == 4 and one["head"] == head
              and hashlib.sha256(Path(one["pdf"]).read_bytes()).hexdigest() == one["pdf_sha256"]
              and Path(one["manifest"]).is_file() and json.loads((out / "final-edition.json").read_bytes()) == one)
        (out / "final-edition.json").unlink()
        check("an interrupted pointer installation recovers the verified generation without a rebuild",
              build() == one and len(calls) == 1)
        with dispatcher_locks(out, ("final-build",)):
            check("a concurrent build leaves the installed edition intact", refused(build) and len(calls) == 1)
        head = edition.head = {"size": 32, "root": "b" * 64}
        def stale(stage, st, s):
            builder(stage, st, s)
            (stage / "book.pdf").write_bytes(Path(one["pdf"]).read_bytes())
        check("a stale PDF paired with a current manifest cannot replace the last good edition",
              refused(lambda: build(stale)) and json.loads((out / "final-edition.json").read_bytes()) == one)
        def missing_credit(stage, st, s):
            builder(stage, st, s)
            path = stage / "book.pdf"
            path.write_bytes(path.read_bytes().replace(b"c02-1", b"c99-1"))
        check("a PDF with the right head and a missing section credit is refused", refused(lambda: build(missing_credit)))
        def missing_body(stage, st, s):
            builder(stage, st, s)
            path = stage / "book.pdf"
            path.write_bytes(path.read_bytes().replace(sections[ids[0]]["evidence"]["sha256"].encode(), b"0" * 64))
        check("a complete credit page cannot substitute for an accepted chapter's printed provenance",
              refused(lambda: build(missing_body)))
        def altered(stage, st, s):
            builder(stage, st, s)
            p = stage / "edition.json"
            manifest = json.loads(p.read_bytes())
            manifest["accepted"][ids[0]]["sha256"] = "0" * 64
            p.write_text(json.dumps(manifest))
        check("acceptance evidence in the manifest must match the replay", refused(lambda: build(altered)))
        two = build()
        check("a later completed snapshot retains both verified generations",
              two["head"] == head and Path(one["pdf"]).is_file() and two["pdf"] != one["pdf"])
        path = Path(two["pdf"])
        path.write_bytes(path.read_bytes() + b"\n")
        repaired = build()
        check("a changed installed PDF is rebuilt even if its notice remains readable",
              repaired["pdf"] != two["pdf"] and repaired["pdf_sha256"] == two["pdf_sha256"])
        head = edition.head = {"size": 33, "root": "c" * 64}
        def racing(stage, st, s):
            builder(stage, st, s)
            hosted.write_text(json.dumps({"constitution": {}, "record": ["new act"], "seals": ["new seal"]}))
            edition.head = {"size": 34, "root": "d" * 64}
        check("an intervening act during typesetting preserves the previously selected edition",
              refused(lambda: build(racing)) and json.loads((out / "final-edition.json").read_bytes()) == repaired)
