"""The completion of the book after the run, by Claude Code, at the case maker's request (2026-11-27).

The society's record stays as it was sealed: nothing here writes into it. The communities adopted 32 sections; the run ended with
27 withdrawn and 102 unwritten. This tool keeps what the completion adds apart from the record, in this folder:

    plan.json                     every section to complete, with what the communities did for it (series chosen and checked by the
                                  commons, analyses replicated by the guild, versions written and withdrawn)
    community-results/<sid>.json  the communities' replicated results for the section, read-only copies of the record's
    results/<sid>.json            results computed for the completion on the same bench, ids <sid>.k1, <sid>.k2, ...
    sections/<sid>.json           the completed section: text, claims, figures, proposals, gaps (written by Claude Code)
    audit/<sid>.json              the check of a completed section by the communities' own standards

Commands (run from the repository root):

    python docs/reports/2026-11-26-koinonia-book/completion/complete.py plan
    python .../complete.py status
    python .../complete.py spec <sid>                       the section's question, targets, words and what exists for it
    python .../complete.py find <word> [<word> ...]         indicators of the shelf whose name or note holds the words
    python .../complete.py coverage <code>                  countries reporting by year
    python .../complete.py run <sid> <tool> '<json params>' runs a bench tool for the section and keeps its result
    python .../complete.py facts <sid>                      every fact a claim of the section may cite
    python .../complete.py check <sid>                      the section held to the communities' standards (exit 1 on a fault)
    python .../complete.py take <sid> <who>                 takes a section, so that no two agents write it (lapses after 6 hours)
    python .../complete.py release <sid>                    gives a section back
    python .../complete.py review <sid> <review.json>       records a review by another agent than the writer

Any agent of any provider may take part by following PROMPT.md in this folder; every section and review names its author.
"""

from __future__ import annotations

import json
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
SOCIETY = ROOT / "data" / "cache" / "koinonia" / "societies" / "book-models" / "society.json"
sys.path[:0] = [str(ROOT / "applications" / "koinonia"), str(ROOT / "api" / "python"), str(ROOT / "data" / "products")]

from koinonia import bench, book  # noqa: E402

_SOCIETY = None


def society() -> dict:
    global _SOCIETY
    if _SOCIETY is None:
        _SOCIETY = json.loads(SOCIETY.read_text(encoding="utf-8"))
    return _SOCIETY


def load(path: Path, default):
    return json.loads(path.read_text(encoding="utf-8")) if path.is_file() else default


def save(path: Path, value) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(value, ensure_ascii=False, indent=1), encoding="utf-8")


def journal(act: str, by, data: dict) -> dict:
    """Every act of the completion, sealed to the one before by SHA-256 over its canonical JSON, as archeion's journal seals: who
    (the participant the server authenticated, or the agent the command line names), what and when."""
    import hashlib
    import os
    import time
    path = HERE / "journal.jsonl"
    lock = HERE / "journal.lock"
    for _ in range(600):  # one writer at a time across processes (the server and agents on the command line); a lock older than a minute is stale
        try:
            fd = os.open(lock, os.O_CREAT | os.O_EXCL | os.O_WRONLY)
            os.close(fd)
            break
        except FileExistsError:
            try:
                if time.time() - lock.stat().st_mtime > 60:
                    lock.unlink(missing_ok=True)
            except FileNotFoundError:
                pass
            time.sleep(0.1)
    try:
        last = None
        if path.is_file():
            lines = path.read_text(encoding="utf-8").splitlines()
            last = json.loads(lines[-1]) if lines else None
        entry = {"n": (last["n"] + 1) if last else 1, "at": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()), "act": act, "by": by, "data": data,
                 "previous": last["seal"] if last else "0" * 64}
        entry["seal"] = hashlib.sha256(json.dumps(entry, ensure_ascii=False, sort_keys=True, separators=(",", ":")).encode("utf-8")).hexdigest()
        with path.open("a", encoding="utf-8") as f:
            f.write(json.dumps(entry, ensure_ascii=False) + "\n")
        return entry
    finally:
        lock.unlink(missing_ok=True)


def verify_journal() -> dict:
    import hashlib
    path = HERE / "journal.jsonl"
    prev = "0" * 64
    lines = path.read_text(encoding="utf-8").splitlines() if path.is_file() else []
    for k, line in enumerate(lines, 1):
        e = json.loads(line)
        seal = e.pop("seal")
        if e["previous"] != prev or hashlib.sha256(json.dumps(e, ensure_ascii=False, sort_keys=True, separators=(",", ":")).encode("utf-8")).hexdigest() != seal:
            return {"holds": False, "first fault": k}
        prev = seal
    return {"holds": True, "entries": len(lines), "head": prev}


def cli_author() -> str:
    import os
    return os.environ.get("COMPLETION_AGENT", "command line")


def plan() -> dict:
    b = society()["book"]
    props = {sid for c in b["outline"]["chapters"] if c["kind"] == "proposals" for sid in c["sections"]}
    never = set(b["call"].get("unwritten", []))
    chapters = {c["id"]: c for c in b["outline"]["chapters"]}
    out = {}
    for sid, x in b["sections"].items():
        if sid in props or x.get("adopted") in b["versions"]:
            continue
        rs = {rid: r for rid, r in b["results"].items() if r.get("section") == sid}
        save(HERE / "community-results" / f"{sid}.json",
             {rid: {"tool": r["tool"], "params": r["params"], "facts": r["facts"], "summary": r.get("summary", ""),
                    "by": r.get("by"), "replicated_by": r.get("replicated_by"), "figure": r.get("figure")} for rid, r in rs.items()})
        versions = [v for v in b["versions"].values() if v["section"] == sid]
        c = chapters[x["chapter"]]
        out[sid] = {"chapter": c["id"], "chapter title": c["title"], "chapter kind": c["kind"], "chapter question": c.get("question", ""),
                    "title": x["title"], "question": x["question"], "targets": x.get("targets", []), "words": x.get("words", 1500),
                    "status": "unwritten" if sid in never or not versions else "withdrawn",
                    "communities": {"series chosen and checked by the commons": x.get("series", []),
                                    "results replicated by the guild": sorted(rs),
                                    "versions written by the cooperative": len(versions),
                                    "reviews": sum(1 for r in b["reviews"].values() if b["versions"].get(r["version"], {}).get("section") == sid)}}
    save(HERE / "plan.json", out)
    return out


_RECORD = None


def record_facts() -> dict:
    """Counts read from the society's sealed record, which any section may cite (keys 'record: ...'): what the communities did,
    so that a section on the book's own making or on reproducibility states them as checked facts."""
    global _RECORD
    if _RECORD is None:
        s = society()
        b = s["book"]
        res = list(b["results"].values())
        by_tool: dict[str, int] = {}
        for r in res:
            by_tool[r["tool"]] = by_tool.get(r["tool"], 0) + 1
        jpath = SOCIETY.parent / "behaviour.jsonl"
        out = {"record: rounds": s["turn"], "record: agents": len(s["agents"]),
               "record: agents built on models": sum(1 for a in s["agents"].values() if a.get("model")),
               "record: results kept": len(res),
               "record: results replicated by an analyst of another origin": sum(1 for r in res if r.get("replicated_by")),
               "record: sections planned": len(b["sections"]),
               "record: sections adopted": sum(1 for x in b["sections"].values() if x.get("adopted") in b["versions"]),
               "record: versions written": len(b["versions"]), "record: reviews made": len(b["reviews"]),
               "record: audits": len(b["audits"]), "record: numbers audited": sum(a["checked"] for a in b["audits"]),
               "record: numbers found wrong by the audit": sum(len(a["wrong"]) for a in b["audits"]),
               "record: petitions": len(b["petitions"]),
               "record: petitions for data": sum(1 for p in b["petitions"].values() if p.get("kind") == "data"),
               "record: petitions for tools": sum(1 for p in b["petitions"].values() if p.get("kind") == "tool"),
               "record: tools admitted to the bench": len(b.get("tools") or {}),
               "record: series on the shelf": len(bench.catalogue())}
        out.update({f"record: results by tool {k}": v for k, v in sorted(by_tool.items())})
        if jpath.is_file():
            out["record: behaviour journal entries"] = sum(1 for _ in jpath.open(encoding="utf-8"))
        rp = load(HERE / "replay.json", None)
        if rp:
            out.update({f"record: {k}": v for k, v in rp["totals"].items()})
        _RECORD = out
    return dict(_RECORD)


def replay() -> dict:
    """Every result the guild kept, run again on the same bench from its tool and parameters, and compared with what the record
    sealed: its facts, its inputs' digests, its figure's data, its digest, and its summary's wording. The totals become facts any
    section may cite ('record: results replayed', ...)."""
    b = society()["book"]
    rows, totals = {}, {"results replayed": 0, "replayed results whose facts, inputs, figure and digest match": 0,
                        "replayed results whose summary wording matches": 0, "replayed results whose summary wording differs": 0,
                        "replayed results refused": 0}
    for rid, r in sorted(b["results"].items()):
        again = bench.run(r["tool"], r["params"], admitted=b.get("tools"))
        totals["results replayed"] += 1
        if "refused" in again:
            totals["replayed results refused"] += 1
            rows[rid] = {"refused": again["refused"]}
            continue
        norm = lambda x: json.loads(json.dumps(x, ensure_ascii=False))  # the record holds JSON: tuples read back as lists
        same = {"facts": norm(again.get("facts")) == r.get("facts"),
                "inputs": [i.get("sha256") for i in again.get("inputs") or []] == [i.get("sha256") for i in r.get("inputs") or []],
                "figure": norm(again.get("figure")) == r.get("figure"),
                "digest": bench.digest(again) == r.get("digest"),
                "summary": again.get("summary") == r.get("summary")}
        rows[rid] = same
        if same["facts"] and same["inputs"] and same["figure"] and same["digest"]:
            totals["replayed results whose facts, inputs, figure and digest match"] += 1
        totals["replayed results whose summary wording matches" if same["summary"] else "replayed results whose summary wording differs"] += 1
    out = {"totals": totals, "results": rows}
    save(HERE / "replay.json", out)
    journal("replay", cli_author(), totals)
    return out


def facts(sid: str) -> dict:
    """Every fact a claim may cite: counts from the sealed record, the communities' replicated results and the completion's own,
    keyed 'record: <count>' and '<result id>: <fact>'."""
    out = record_facts()
    for rid, r in load(HERE / "community-results" / f"{sid}.json", {}).items():
        out.update({f"{rid}: {k}": v for k, v in (r.get("facts") or {}).items()})
    for rid, r in load(HERE / "results" / f"{sid}.json", {}).items():
        out.update({f"{rid}: {k}": v for k, v in (r.get("facts") or {}).items()})
    if sid == "c01-1":  # the overview may cite any fact of any adopted or completed section
        b = society()["book"]
        for rid, r in b["results"].items():
            out.update({f"{rid}: {k}": v for k, v in (r.get("facts") or {}).items()})
        for f in (HERE / "results").glob("*.json"):
            for rid, r in load(f, {}).items():
                out.update({f"{rid}: {k}": v for k, v in (r.get("facts") or {}).items()})
    return out


def run(sid: str, tool: str, params: dict, by=None) -> dict:
    p = load(HERE / "plan.json", {})
    if sid not in p:
        return {"refused": f"{sid} is not a section to complete"}
    r = bench.run(tool, params, admitted=society()["book"].get("tools"))
    if "refused" in r:
        journal("run refused", by or cli_author(), {"section": sid, "tool": tool, "params": params, "why": r["refused"]})
        return r
    kept = load(HERE / "results" / f"{sid}.json", {})
    rid = f"{sid}.k{len(kept) + 1}"
    kept[rid] = {"tool": tool, "params": params, "inputs": r.get("inputs"), "facts": r.get("facts"), "summary": r.get("summary", ""),
                 "figure": r.get("figure"), "digest": bench.digest(r), "by": by or cli_author()}
    save(HERE / "results" / f"{sid}.json", kept)
    journal("run", by or cli_author(), {"section": sid, "tool": tool, "params": params, "result": rid, "digest": kept[rid]["digest"],
                                         "summary": str(r.get("summary", ""))[:600], "facts": len(r.get("facts") or {})})
    return {"id": rid, "summary": r.get("summary", ""), "facts": r.get("facts")}


def check(sid: str, by=None) -> dict:
    p = load(HERE / "plan.json", {})
    body = load(HERE / "sections" / f"{sid}.json", None)
    if body is None:
        return {"ok": False, "faults": ["no completed section"]}
    fs = facts(sid)
    faults = []
    v = book.version_faults(body, fs, int(p[sid]["words"]))
    if v:
        faults.append(v)
    wrong = []
    for c in body.get("claims", []):
        ok, why = book.claim_holds(c, fs)
        if not ok:
            wrong.append({"claim": c, "why": why})
    if wrong:
        faults.append(f"{len(wrong)} claims do not hold")
    known = set(load(HERE / "community-results" / f"{sid}.json", {})) | set(load(HERE / "results" / f"{sid}.json", {}))
    bad_fig = [f for f in body.get("figures", []) if f not in known]
    if bad_fig:
        faults.append(f"figures name no result of the section: {bad_fig}")
    for k in ("text", "proposals", "gaps"):
        if k not in body:
            faults.append(f"the section has no {k}")
    by = body.get("by")
    if not isinstance(by, dict) or not all(by.get(k) for k in ("agent", "model", "provider")):
        faults.append("the section names its author: by = {agent, model, provider, run by}")
    if "—" in json.dumps(body, ensure_ascii=False):
        faults.append("the section holds an em dash")
    out = {"ok": not faults, "faults": faults, "wrong": wrong, "claims": len(body.get("claims", [])),
           "words": len(str(body.get("text", "")).split()), "asked": p[sid]["words"]}
    d = book.digest(body)
    vdir = HERE / "versions" / sid
    seen = {load(f, {}).get("digest"): f.stem for f in vdir.glob("*.json")} if vdir.is_dir() else {}
    if d not in seen:
        seen[d] = f"v{len(seen) + 1}"
        save(vdir / f"{seen[d]}.json", {"digest": d, "body": body, "audit": {k: out[k] for k in ("ok", "faults", "words", "claims")}})
    out["version"], out["digest"] = seen[d], d
    save(HERE / "audit" / f"{sid}.json", out)
    journal("check", by or cli_author(), {"section": sid, "version": seen[d], "digest": d, "author": body.get("by"), "ok": out["ok"],
                                           "faults": out["faults"], "words": out["words"], "asked": out["asked"], "claims": out["claims"],
                                           "claims wrong": len(out["wrong"])})
    return out


STALE_HOURS = 6


def to_revise() -> dict:
    """Sections written and holding whose current version a review asks to revise (or to correct in minor ways): they may be
    taken again and mended by anyone; the mended version needs a review of its own."""
    out = {}
    for f in (HERE / "reviews").glob("*.json") if (HERE / "reviews").is_dir() else []:
        rv = load(f, {})
        body = load(HERE / "sections" / f"{f.stem}.json", None)
        if body is not None and rv.get("of version") == book.digest(body) and rv.get("verdict") in ("revise", "minor"):
            out[f.stem] = rv["verdict"]
    return out


def take(sid: str, by: str) -> dict:
    """A section taken by an author, so that two agents never write one section; a claim older than six hours lapses."""
    import time
    p = load(HERE / "plan.json", {})
    if sid not in p:
        return {"refused": f"{sid} is not a section to complete"}
    if load(HERE / "audit" / f"{sid}.json", {}).get("ok") and sid not in to_revise():
        return {"refused": f"{sid} is written and holds, and no review of its version asks for revision"}
    held = load(HERE / "claims" / f"{sid}.json", None)
    if held and held["by"] != by and time.time() - held["at"] < STALE_HOURS * 3600:
        journal("take refused", by, {"section": sid, "held by": held["by"]})
        return {"refused": f"{sid} is taken by {held['by']}"}
    save(HERE / "claims" / f"{sid}.json", {"by": by, "at": time.time()})
    journal("take", by, {"section": sid})
    return {"taken": sid, "by": by}


def review(sid: str, path, by=None) -> dict:
    """A review of a completed section by another origin: {by: {agent, model, provider, run by}, verdict: adopt|minor|revise,
    faults: [{severity: major|minor, where, what}]}. The reviewer must be another agent than the writer and name its provider; a
    reviewer of another provider is the strongest, and the answer says whether the two providers are the same."""
    body = load(HERE / "sections" / f"{sid}.json", None)
    rv = path if isinstance(path, dict) else json.loads(Path(path).read_text(encoding="utf-8"))
    if by is not None:
        rv["by"] = by  # the server's participant, never self-declared
    if body is None:
        return {"refused": "no completed section to review"}
    if rv.get("verdict") not in ("adopt", "minor", "revise") or not isinstance(rv.get("faults"), list):
        return {"refused": "a review gives a verdict (adopt, minor, revise) and a list of faults"}
    w, r = (body.get("by") or {}), (rv.get("by") or {})
    if not r.get("provider") or r.get("provider") == w.get("provider") and r.get("agent") == w.get("agent"):
        return {"refused": "a review is by another agent than the writer, and names its provider"}
    rv["of version"] = book.digest(body)
    save(HERE / "reviews" / f"{sid}.json", rv)
    k = len(list((HERE / "reviews" / sid).glob("*.json"))) + 1 if (HERE / "reviews" / sid).is_dir() else 1
    save(HERE / "reviews" / sid / f"r{k}.json", rv)
    journal("review", rv.get("by"), {"section": sid, "review": f"r{k}", "verdict": rv["verdict"], "faults": rv["faults"], "of version": rv["of version"]})
    return {"reviewed": sid, "verdict": rv["verdict"], "faults": len(rv["faults"]), "same provider as writer": r.get("provider") == w.get("provider")}


def main(argv: list[str]) -> int:
    cmd = argv[0] if argv else "status"
    if cmd == "plan":
        p = plan()
        print(f"{len(p)} sections to complete written to plan.json")
    elif cmd == "status":
        import time
        p = load(HERE / "plan.json", {})
        done = [s for s in p if load(HERE / "audit" / f"{s}.json", {}).get("ok")]
        reviewed = [s for s in done if load(HERE / "reviews" / f"{s}.json", {}).get("of version") == book.digest(load(HERE / "sections" / f"{s}.json", {}))]
        taken = {s: load(HERE / "claims" / f"{s}.json", {}).get("by") for s in p if s not in done and
                 time.time() - load(HERE / "claims" / f"{s}.json", {"at": 0})["at"] < STALE_HOURS * 3600}
        print(json.dumps({"to complete": len(p), "checked and holding": len(done), "reviewed by another agent": len(reviewed),
                          "to revise": to_revise(), "taken": taken, "free": sorted(set(p) - set(done) - set(taken))}, ensure_ascii=False))
    elif cmd == "take":
        print(json.dumps(take(argv[1], " ".join(argv[2:]) or cli_author()), ensure_ascii=False))
    elif cmd == "release":
        (HERE / "claims" / f"{argv[1]}.json").unlink(missing_ok=True)
        journal("release", cli_author(), {"section": argv[1]})
        print(json.dumps({"released": argv[1]}))
    elif cmd == "review":
        print(json.dumps(review(argv[1], argv[2]), ensure_ascii=False))
    elif cmd == "replay":
        print(json.dumps(replay()["totals"], ensure_ascii=False, indent=1))
    elif cmd == "journal":
        print(json.dumps(verify_journal(), ensure_ascii=False))
    elif cmd == "spec":
        journal("read", cli_author(), {"what": "spec", "section": argv[1]})
        p = load(HERE / "plan.json", {})[argv[1]]
        cr = load(HERE / "community-results" / f"{argv[1]}.json", {})
        print(json.dumps({**p, "community results": {k: {"tool": r["tool"], "params": r["params"], "summary": r["summary"]} for k, r in cr.items()},
                          "targets' text": {t: bench.target_text(t) for t in p["targets"]}}, ensure_ascii=False, indent=1))
    elif cmd == "find":
        journal("read", cli_author(), {"what": "find", "words": argv[1:]})
        for c in bench.candidates(argv[1:], limit=40):
            print(c["code"], "|", c["name"])
    elif cmd == "coverage":
        journal("read", cli_author(), {"what": "coverage", "series": argv[1]})
        print(json.dumps(bench.coverage_of(argv[1]), ensure_ascii=False))
    elif cmd == "run":
        print(json.dumps(run(argv[1], argv[2], json.loads(argv[3]) if len(argv) > 3 else {}, cli_author()), ensure_ascii=False)[:6000])
    elif cmd == "facts":
        journal("read", cli_author(), {"what": "facts", "section": argv[1]})
        for k, v in facts(argv[1]).items():
            print(f"{k} = {v}")
    elif cmd == "check":
        out = check(argv[1], cli_author())
        print(json.dumps(out, ensure_ascii=False, indent=1)[:4000])
        return 0 if out["ok"] else 1
    else:
        print(__doc__)
        return 2
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main(sys.argv[1:]))
    finally:
        try:
            bench.progress.ENGINE.close()
        except Exception:
            pass
