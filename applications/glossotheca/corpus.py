"""Glossotheca's own routes (ADR 0215): a project's corpus of language in place and relation, what the linguistics engine makes
of it, its holdings, its export, and the templates its plug-ins bring, on the API's host for project-based works
(studio_host.configure(routes=...)).

A project is a folder under data/cache/glossotheca/projects/<id>/ (the host's project.json beside it):

- ``corpus.json``: the corpus, ``noetarium.corpus/1`` (api/cpp/science/linguistics_forms.hpp): its declared languages (an
  invented one among them, with its grammar), entities (persons, groups, artificial agents, languages, places, artworks,
  buildings, events), items (what was said, signed, written, or drawn from a grammar, each with its time, place, producers,
  glosses, mentions and anchors in materials), materials by their SHA-256, attestations of relations, protocols and consents. It
  is the whole of what the engine is asked about the corpus.
- ``holdings/<sha256>``: the bytes of each material (a recording, a film, an image, a Turtle document, a transcription), named
  by their digest, so that a material and its bytes cannot part; ``holdings.json`` says what each was called when it came, its
  media type and size. A holding is kept once however many materials name it.

Routes, under /api/projects/<project>/:

  GET  corpus                        the corpus, with the SHA-256 it is kept under
  PUT  corpus     {corpus, base}     keep it, read by the engine first (refused when the engine cannot read it, or when it changed
                                     since `base`, with the current one); its faults are kept with it and said
  POST ask        {op, ...}          the engine asked about the project's corpus (the server puts the corpus in the request): a
                                     reading at an instant, a relation's spans, the state along time, a view as a reader would have
                                     it, the languages of a place, a relational event model, lives, a field, the corpus as TriG;
                                     or about a language (parse, generate, coin, derive, family), which needs no corpus
  GET  holdings                      the holdings, by digest, with their names, types and sizes
  POST holdings?name=..&type=..      a file's bytes kept under their digest, and what the engine reads of them
  GET  holdings/<sha256>             a holding's bytes for the page's players and viewers, ranges answered for seeking
  GET  export.trig?reader=..&at=..   the corpus as TriG, as a reader may have it (refused, with its notices, where a protocol
                                     forbids export)
  POST example    {template?}        a plug-in's template laid out in the project: its corpus and its holdings

and, of no project:

  GET  /api/templates                the templates the plug-ins bring
  POST /api/ask   {op, ...}          the engine asked about a language alone

Every change is written in the project's journal (with --people, sealed and told to the others' pages). A file is never read
from a path a page names: the engine reads a holding only from this project's folder, by its digest.
"""

from __future__ import annotations

import hashlib
import importlib.util
import json
import mimetypes
import re
import sys
import threading
from pathlib import Path

APP = Path(__file__).resolve().parent
ROOT = APP.parents[1]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import linguistics as lg  # noqa: E402
from science import studio_host as host  # noqa: E402
from science.engines import EngineError  # noqa: E402

TEXT_LIMIT = 64 * 1024 * 1024
FILE_LIMIT = 512 * 1024 * 1024
PLUGINS = APP / "plugins"
FORMAT = "noetarium.corpus/1"
BY: dict[int, str] = {}
LOCK = threading.Lock()
DIGEST = re.compile(r"^[0-9a-f]{64}$")

# What a page may ask of the engine. A holding's bytes are inspected only by the server, from the project's own folder.
LANGUAGE_OPS = {"linguistics.language.check", "linguistics.language.read", "linguistics.language.parse", "linguistics.language.generate",
                "linguistics.language.coin", "linguistics.language.derive", "linguistics.language.family", "linguistics.gloss.check",
                "linguistics.vitality", "linguistics.shift.fit", "linguistics.shift.run", "linguistics.linked.read"}
CORPUS_OPS = {"linguistics.corpus.check", "linguistics.corpus.view", "linguistics.corpus.graph", "linguistics.corpus.relation",
              "linguistics.corpus.timeline", "linguistics.corpus.referents", "linguistics.landscape", "linguistics.dynamics.model",
              "linguistics.dynamics.lives", "linguistics.dynamics.field", "linguistics.linked.write"}


def sha(text: str) -> str:
    return hashlib.sha256(text.encode("utf-8")).hexdigest()


def who() -> str:
    return BY.get(threading.get_ident(), host.PEOPLE["keeper"])


def check_name(name: str) -> str:
    name = Path(str(name)).name
    if not name or name.startswith(".") or any(c in name for c in '\\/:*?"<>|'):
        raise ValueError(f"not a name: {name!r}")
    return name


# ---- the corpus ----------------------------------------------------------------------------------------------------------------


def blank(project: str) -> dict:
    return lg.corpus(project, "")


def corpus_path(project: str) -> Path:
    return host.project_dir(project) / "corpus.json"


def read_corpus(project: str) -> dict:
    path = corpus_path(project)
    return json.loads(path.read_text(encoding="utf-8")) if path.is_file() else blank(project)


def text_of(corpus: dict) -> str:
    return json.dumps(corpus, ensure_ascii=False, indent=1)


def keep_corpus(project: str, corpus: dict, base: str | None, what: str = "kept the corpus", note: str = "") -> dict:
    """Keep a corpus the engine can read. It is written as the engine wrote it back (so that what is kept is what is read), its
    faults said with it and not refused: a corpus being made is seldom whole."""
    if not isinstance(corpus, dict) or corpus.get("format", FORMAT) != FORMAT:
        raise ValueError(f"a corpus is a JSON object of the format {FORMAT}")
    checked = lg.ask("linguistics.corpus.check", corpus=corpus)   # an EngineError (the engine could not read it) is said as 503
    kept = checked["corpus"]
    path = corpus_path(project)
    with LOCK:
        if base is not None and path.is_file():
            current = path.read_text(encoding="utf-8")
            if sha(current) != base:
                return {"message": "the corpus changed since it was read", "current": json.loads(current), "sha256": sha(current), "conflict": True}
        text = text_of(kept)
        host.replace_file(path, text)   # under the host's own lock on the project's files
    host.record(project, who(), what, kept.get("name") or project, note)
    return {"kept": True, "sha256": sha(text), "faults": checked["faults"], "counts": checked["counts"], "corpus": kept}


def ask(project: str | None, body: dict) -> dict:
    op = str(body.get("op", ""))
    request = {k: v for k, v in body.items() if k != "op"}
    if op in CORPUS_OPS:
        if project is None:
            raise ValueError(f"{op} is asked of a project's corpus")
        request["corpus"] = read_corpus(project)
    elif op not in LANGUAGE_OPS:
        raise ValueError(f"the engine is not asked {op!r} from a page")
    return lg.ask(op, **request)


# ---- holdings ------------------------------------------------------------------------------------------------------------------


def holdings_dir(project: str) -> Path:
    return host.project_dir(project) / "holdings"


def holdings(project: str) -> dict:
    try:
        return json.loads((host.project_dir(project) / "holdings.json").read_text(encoding="utf-8"))
    except (OSError, ValueError):
        return {}


def keep_holding(project: str, data: bytes, name: str, media_type: str = "") -> dict:
    """Bytes kept under their SHA-256 (once, however often they come), with what the engine reads of them."""
    name = check_name(name)
    media_type = media_type or mimetypes.guess_type(name)[0] or "application/octet-stream"
    digest = hashlib.sha256(data).hexdigest()
    folder = holdings_dir(project)
    folder.mkdir(parents=True, exist_ok=True)
    target = folder / digest
    with LOCK:
        if not target.is_file():
            part = target.with_suffix(".part")
            part.write_bytes(data)
            part.replace(target)
        index = holdings(project)
        index.setdefault(digest, {"name": name, "media_type": media_type, "bytes": len(data)})
        host.replace_file(host.project_dir(project) / "holdings.json", json.dumps(index, ensure_ascii=False, indent=1))
    read = lg.inspect(target, media_type=media_type)
    host.record(project, who(), "kept a holding", name, f"{media_type}, {len(data)} bytes, SHA-256 {digest[:12]}…")
    return {"sha256": digest, "name": name, "media_type": media_type, "bytes": len(data), "descriptor": read["descriptor"]}


def serve_holding(handler, project: str, digest: str) -> None:
    """A holding's bytes; a Range asked for (a player seeking) is answered with that part alone."""
    if not DIGEST.match(digest):
        return handler.reply_json({"message": "a holding is named by its SHA-256"}, 404)
    path = holdings_dir(project) / digest
    if not path.is_file():
        return handler.reply_json({"message": f"there is no holding {digest[:12]}…"}, 404)
    kind = holdings(project).get(digest, {}).get("media_type", "application/octet-stream")
    size = path.stat().st_size
    start, end, partial = 0, size - 1, False
    asked = handler.headers.get("Range", "")
    m = re.match(r"bytes=(\d*)-(\d*)$", asked.strip())
    if m and (m.group(1) or m.group(2)):
        if m.group(1):
            start = int(m.group(1))
            end = min(size - 1, int(m.group(2))) if m.group(2) else size - 1
        else:
            start = max(0, size - int(m.group(2)))
        if start > end or start >= size:
            handler.send_response(416)
            handler.send_header("Content-Range", f"bytes */{size}")
            handler.end_headers()
            return None
        partial = True
    try:
        handler.send_response(206 if partial else 200)
        handler.send_header("Content-Type", kind)
        handler.send_header("Accept-Ranges", "bytes")
        handler.send_header("Content-Length", str(end - start + 1))
        if partial:
            handler.send_header("Content-Range", f"bytes {start}-{end}/{size}")
        handler.send_header("ETag", f'"{digest}"')
        handler.end_headers()
        with open(path, "rb") as f:
            f.seek(start)
            left = end - start + 1
            while left > 0:
                block = f.read(min(1 << 20, left))
                if not block:
                    break
                handler.wfile.write(block)
                left -= len(block)
    except (ConnectionAbortedError, ConnectionResetError, BrokenPipeError):
        pass
    return None


# ---- export --------------------------------------------------------------------------------------------------------------------


def export(project: str, reader: str | None, roles: list[str], at: str | None) -> dict:
    corpus = read_corpus(project)
    request: dict = {"corpus": corpus}
    if reader:
        request["reader"] = {"id": reader, "roles": roles}
        request["at"] = at or 0
    return lg.ask("linguistics.linked.write", **request)


# ---- what the plug-ins bring ---------------------------------------------------------------------------------------------------


def templates() -> list[dict]:
    out = []
    for path in sorted(PLUGINS.glob("*/plugin.json")):
        try:
            manifest = json.loads(path.read_text(encoding="utf-8"))
        except ValueError:
            continue
        for t in manifest.get("templates", []):
            out.append({"id": f"{path.parent.name}/{t['id']}", "title": t.get("title", t["id"]), "about": t.get("about", ""), "needs": t.get("needs", [])})
    return out


def example(project: str, template: str | None = None) -> dict:
    """A plug-in's template laid out in the project: its builder makes the corpus and its holdings, and the corpus is kept."""
    choices = templates()
    if not choices:
        raise KeyError("no plug-in brings a template")
    ident = template or choices[0]["id"]
    plugin, _, name = ident.partition("/")
    builder = PLUGINS / check_name(plugin) / "template.py"
    if not builder.is_file() or not any(t["id"] == ident for t in choices):
        raise KeyError(f"there is no template {ident}")
    spec = importlib.util.spec_from_file_location(f"glossotheca_template_{plugin}", builder)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    made = module.lay_out(name, keep=lambda data, file, kind: keep_holding(project, data, file, kind))
    kept = keep_corpus(project, made["corpus"], None, "laid out a template", ident)
    return {"template": ident, "name": made["corpus"].get("name", ""), "counts": kept["counts"], "faults": kept["faults"], "notes": made.get("notes", [])}


# ---- the routes ----------------------------------------------------------------------------------------------------------------


def routes(handler, method: str, parts: list[str], query: dict) -> bool:
    """The work's own routes; True when this answered."""
    BY[threading.get_ident()] = host.who(handler)
    if parts[:2] == ["api", "templates"] and method == "GET" and len(parts) == 2:
        handler.answer(lambda: ({"templates": templates()}, 200))
        return True
    if parts[:2] == ["api", "ask"] and method == "POST" and len(parts) == 2:
        body = handler.json_body(TEXT_LIMIT)
        if body is not None:
            handler.answer(lambda: (ask(None, body), 200))
        return True
    if not (len(parts) >= 4 and parts[:2] == ["api", "projects"] and parts[3] in ("corpus", "ask", "holdings", "export.trig", "example")):
        return False
    project, what = parts[2], parts[3]
    if host.PEOPLE["on"] and host.person(handler) is None:
        handler.reply_json({"message": "the corpus is seen by its people: ask the keeper for a key"}, 403)
        return True

    def exists():
        if not (host.project_dir(project) / "project.json").is_file():
            raise KeyError(f"there is no project '{project}'")

    if method == "GET":
        if what == "corpus" and len(parts) == 4:
            def get():
                exists()
                c = read_corpus(project)
                return {"corpus": c, "sha256": sha(text_of(c)) if corpus_path(project).is_file() else None}, 200
            handler.answer(get)
            return True
        if what == "holdings" and len(parts) == 4:
            handler.answer(lambda: (exists(), ({"holdings": holdings(project)}, 200))[1])
            return True
        if what == "holdings" and len(parts) == 5:
            try:
                exists()
            except KeyError as e:
                handler.reply_json({"message": str(e.args[0])}, 404)
                return True
            serve_holding(handler, project, parts[4])
            return True
        if what == "export.trig" and len(parts) == 4:
            try:
                exists()
                got = export(project, query.get("reader"), [r for r in query.get("roles", "").split(",") if r], query.get("at"))
            except (KeyError, ValueError) as e:
                handler.reply_json({"message": str(e)}, 400)
                return True
            except EngineError as e:
                handler.reply_json({"message": str(e)}, 503)
                return True
            if got.get("refused"):
                handler.reply_json({"message": got.get("reason") or "this reading may not be exported", "notices": got.get("notices", []), "refused": True}, 403)
                return True
            data = got["text"].encode("utf-8")
            handler.send_response(200)
            handler.send_header("Content-Type", "application/trig; charset=utf-8")
            handler.send_header("Content-Disposition", f'attachment; filename="{project}.trig"')
            handler.send_header("Content-Length", str(len(data)))
            handler.end_headers()
            handler.wfile.write(data)
            return True
        return False
    # What is computed changes nothing and may be asked by any of the people; what is kept, by a contributor.
    if what == "ask" and method == "POST":
        body = handler.json_body(TEXT_LIMIT)
        if body is not None:
            handler.answer(lambda: (exists(), (ask(project, body), 200))[1])
        return True
    refusal = host.write_refusal(handler)
    if refusal:
        handler.reply_json({"message": refusal}, 403)
        return True
    if what == "corpus" and method == "PUT":
        body = handler.json_body(TEXT_LIMIT)
        if body is not None:
            def put():
                exists()
                answer = keep_corpus(project, body.get("corpus"), body.get("base"), body.get("what") or "kept the corpus", body.get("note", ""))
                return answer, 409 if answer.get("conflict") else 200
            handler.answer(put)
        return True
    if what == "holdings" and method == "POST" and len(parts) == 4:
        data = handler.body(FILE_LIMIT)
        if data is not None:
            handler.answer(lambda: (exists(), (keep_holding(project, data, query.get("name", "holding"), query.get("type", "")), 200))[1])
        return True
    if what == "example" and method == "POST":
        body = handler.json_body(TEXT_LIMIT)
        if body is not None:
            handler.answer(lambda: (exists(), (example(project, body.get("template")), 200))[1])
        return True
    return False
