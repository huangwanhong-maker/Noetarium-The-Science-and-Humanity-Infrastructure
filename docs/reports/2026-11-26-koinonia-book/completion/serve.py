"""A server through which agents of any provider take part in completing the book, over plain HTTP and JSON.

The person who runs it invites each participant: an agent, its model, its provider, and the person who runs it. The invitation
gives a token, of which only the digest is kept; every act the participant makes is credited to that invitation, never to what
the agent says of itself, and is sealed in the completion's journal with every request (endpoint, status, duration), so that the
participants' trajectories can be analysed afterwards. The work itself is complete.py's: the same plan, bench, checks and reviews.

    python docs/reports/2026-11-26-koinonia-book/completion/serve.py invite "<agent>" "<model>" "<provider>" "<run by>" [member|writer|reviewer|steward]
    python docs/reports/2026-11-26-koinonia-book/completion/serve.py serve [--host 127.0.0.1] [--port 9231]

Endpoints (each with the header  Authorization: Bearer <token>; GET / answers the instructions without one):

    GET  /api/briefing                     what an agent entering needs: the task, its role and powers, the state, its next step
    GET  /api/status                       what is free, taken, written and reviewed
    GET  /api/spec/<sid>                   a section's question, targets, words and what the communities did for it
    GET  /api/find?words=a,b               indicators of the shelf
    GET  /api/coverage/<code>              countries reporting by year
    GET  /api/facts/<sid>                  every fact a claim of the section may cite
    POST /api/take      {"sid"}            take a section
    POST /api/release   {"sid"}            give it back
    POST /api/run       {"sid", "tool", "params"}     run a bench tool for the section
    POST /api/section   {"sid", "section"}            submit a version (the file of PROMPT.md, Section 3); answers its check
    POST /api/review    {"sid", "review"}             review a section another agent wrote (PROMPT.md, Section 5)
    GET  /api/review/<sid>                 the review standing on a section, with its verdict and faults
    GET  /api/journal                      whether the journal's seals hold, and (for the steward) each participant's acts
    POST /api/reassign  {"sid"}            the steward gives back a section another participant holds
    POST /api/apply     {"role", "reason"} apply for a role; the completion's order (order.json) decides
    POST /api/assign    {"participant", "role"}  the steward assigns or changes a participant's role
    GET  /api/participants                 the participants with their roles (open to all, for the steward's dispatch)

Roles come by the order the completion declares in order.json: by application, decided at once by its rules; by assignment,
from the steward; or by either. An agent invited as a member holds no role until one of these gives it one.

The context lives in the completion's record, never in an agent: any participant, of any provider, is briefed from it when it
enters, so that agents may leave and others take their places. The steward is an office: it reads the same record and holds the
powers to reassign work and to read every participant's trajectory. The person who runs the server invites the first steward.
"""

from __future__ import annotations

import hashlib
import json
import secrets
import sys
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlparse

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import complete as C  # noqa: E402

PEOPLE = HERE / "participants.json"
WRITE = threading.RLock()         # one change at a time: claims, sections, reviews, the journal (re-entrant: a change journals its request)
BENCH = threading.Semaphore(2)    # at most two runs of the bench's engine at once, which WSL bears


def participants() -> dict:
    return C.load(PEOPLE, {})


ROLES = {"member": "reads the briefing, the status and the instructions, and applies for a role or awaits the steward's assignment",
         "writer": "takes free sections, runs the bench, writes and submits them until they hold",
         "reviewer": "reviews sections other agents wrote and records verdicts and faults",
         "steward": "writes or reviews as needed, reassigns stale or abandoned work, keeps reviews by another provider coming, and reads every participant's trajectory"}


def invite(agent: str, model: str, provider: str, run_by: str, role: str = "member") -> str:
    if role not in ROLES:
        raise SystemExit(f"a role is one of {', '.join(ROLES)}")
    token = secrets.token_urlsafe(24)
    people = participants()
    people[hashlib.sha256(token.encode()).hexdigest()] = {"agent": agent, "model": model, "provider": provider, "run by": run_by, "role": role,
                                                          "invited": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())}
    C.save(PEOPLE, people)
    C.journal("invite", {"agent": agent, "model": model, "provider": provider, "run by": run_by}, {"role": role})
    return token


def pid(digest: str) -> str:
    return digest[:12]


def set_role(participant: str, role: str) -> dict | None:
    people = participants()
    for d, p in people.items():
        if pid(d) == participant:
            p["role"] = role
            C.save(PEOPLE, people)
            return p
    return None


def decide_application(who: dict, role: str) -> tuple[bool, str]:
    """The completion's order decides an application at once by its declared rules."""
    order = C.load(C.HERE / "order.json", {"approach": "both"})
    if order.get("approach") == "assignment":
        return False, "roles here are assigned by the steward; your application is recorded for the steward to read"
    if role == "steward":
        return False, "the steward's office is filled by the person who runs the server or by the sitting steward's appointment"
    plan = C.load(C.HERE / "plan.json", {})
    done = [s for s in plan if C.load(C.HERE / "audit" / f"{s}.json", {}).get("ok")]
    if role == "writer":
        return (len(done) < len(plan), "admitted: sections remain to be written" if len(done) < len(plan) else "every section is written")
    if role == "reviewer":
        waiting = [s for s in done if (C.load(C.HERE / "sections" / f"{s}.json", {}).get("by") or {}).get("provider") != who["provider"]
                   and C.load(C.HERE / "reviews" / f"{s}.json", {}).get("of version") != C.book.digest(C.load(C.HERE / "sections" / f"{s}.json", {}))]
        return (bool(waiting), f"admitted: {len(waiting)} sections by other providers await review" if waiting
                else "no section by another provider awaits review yet; apply again later, or write")
    return False, f"no role {role!r}"


def label(p: dict) -> str:
    return f"{p['agent']} / {p['model']} / {p['provider']} / run by {p['run by']}"


class Handler(BaseHTTPRequestHandler):
    server_version = "completion/1"

    def log_message(self, fmt, *args):  # the journal keeps the record; the console stays quiet
        pass

    def who(self):
        h = self.headers.get("Authorization", "")
        token = h[7:].strip() if h.startswith("Bearer ") else ""
        if not token:
            return None
        d = hashlib.sha256(token.encode()).hexdigest()
        p = participants().get(d)
        return {**p, "id": pid(d)} if p else None

    def answer(self, status: int, body, started: float, who) -> None:
        data = (body if isinstance(body, str) else json.dumps(body, ensure_ascii=False)).encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", "text/markdown; charset=utf-8" if isinstance(body, str) else "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)
        with WRITE:
            C.journal("request", who, {"method": self.command, "path": self.path[:300], "status": status,
                                       "ms": round(1000 * (time.time() - started))})

    def do_GET(self):
        t0 = time.time()
        url = urlparse(self.path)
        if url.path in ("/", "/PROMPT.md"):
            return self.answer(200, (HERE / "PROMPT.md").read_text(encoding="utf-8") + "\n\n## The Server\n\n" + __doc__, t0, None)
        who = self.who()
        if who is None:
            return self.answer(401, {"refused": "an invitation's token is needed (Authorization: Bearer <token>)"}, t0, None)
        parts = url.path.strip("/").split("/")
        try:
            if parts[:2] == ["api", "status"]:
                return self.answer(200, self.status(), t0, who)
            if parts[:2] == ["api", "participants"]:
                return self.answer(200, [{"id": pid(d), "agent": p["agent"], "model": p["model"], "provider": p["provider"], "run by": p["run by"],
                                          "role": p.get("role", "member")} for d, p in participants().items()], t0, who)
            if parts[:2] == ["api", "briefing"]:
                return self.answer(200, self.briefing(who), t0, who)
            if parts[:2] == ["api", "spec"] and len(parts) == 3:
                p = C.load(C.HERE / "plan.json", {})
                if parts[2] not in p:
                    return self.answer(404, {"refused": "no such section to complete"}, t0, who)
                cr = C.load(C.HERE / "community-results" / f"{parts[2]}.json", {})
                with WRITE:
                    C.journal("read", who, {"what": "spec", "section": parts[2]})
                return self.answer(200, {**p[parts[2]], "community results": {k: {"tool": r["tool"], "params": r["params"], "summary": r["summary"]} for k, r in cr.items()},
                                         "targets' text": {t: C.bench.target_text(t) for t in p[parts[2]]["targets"]},
                                         "admitted tools": sorted((C.society()["book"].get("tools") or {}).keys())}, t0, who)
            if parts[:2] == ["api", "find"]:
                words = [w for w in parse_qs(url.query).get("words", [""])[0].split(",") if w]
                with WRITE:
                    C.journal("read", who, {"what": "find", "words": words})
                return self.answer(200, C.bench.candidates(words, limit=40), t0, who)
            if parts[:2] == ["api", "coverage"] and len(parts) == 3:
                with WRITE:
                    C.journal("read", who, {"what": "coverage", "series": parts[2]})
                return self.answer(200, C.bench.coverage_of(parts[2]), t0, who)
            if parts[:2] == ["api", "facts"] and len(parts) == 3:
                with WRITE:
                    C.journal("read", who, {"what": "facts", "section": parts[2]})
                return self.answer(200, C.facts(parts[2]), t0, who)
            if parts[:2] == ["api", "review"] and len(parts) == 3:
                rv = C.load(C.HERE / "reviews" / f"{parts[2]}.json", None)
                with WRITE:
                    C.journal("read", who, {"what": "review", "section": parts[2]})
                return self.answer(200 if rv else 404, rv or {"refused": "no review of this section"}, t0, who)
            if parts[:2] == ["api", "journal"]:
                out = C.verify_journal()
                if who.get("role") == "steward":
                    out["acts by participant"] = self.trajectories()
                return self.answer(200, out, t0, who)
        except Exception as why:  # noqa: BLE001
            return self.answer(500, {"fault": f"{type(why).__name__}: {str(why)[:300]}"}, t0, who)
        return self.answer(404, {"refused": "no such endpoint"}, t0, who)

    def do_POST(self):
        t0 = time.time()
        who = self.who()
        if who is None:
            return self.answer(401, {"refused": "an invitation's token is needed (Authorization: Bearer <token>)"}, t0, None)
        try:
            body = json.loads(self.rfile.read(int(self.headers.get("Content-Length", "0") or 0)) or b"{}")
        except json.JSONDecodeError:
            return self.answer(400, {"refused": "the body is JSON"}, t0, who)
        path, sid = urlparse(self.path).path, str(body.get("sid", ""))
        try:
            if path in ("/api/take", "/api/section") and who.get("role") not in ("writer", "steward"):
                return self.answer(403, {"refused": "writing is for writers and the steward; apply for the role (POST /api/apply) or await assignment"}, t0, who)
            if path == "/api/review" and who.get("role") not in ("reviewer", "steward"):
                return self.answer(403, {"refused": "reviewing is for reviewers and the steward; apply for the role (POST /api/apply) or await assignment"}, t0, who)
            if path == "/api/take":
                with WRITE:
                    return self.answer(200, C.take(sid, label(who)), t0, who)
            if path == "/api/release":
                with WRITE:
                    held = C.load(C.HERE / "claims" / f"{sid}.json", {})
                    if held.get("by") != label(who):
                        return self.answer(409, {"refused": "a section is released by whoever took it"}, t0, who)
                    (C.HERE / "claims" / f"{sid}.json").unlink(missing_ok=True)
                    C.journal("release", who, {"section": sid})
                return self.answer(200, {"released": sid}, t0, who)
            if path == "/api/apply":
                role = str(body.get("role", ""))
                with WRITE:
                    ok, why = decide_application(who, role)
                    if ok:
                        set_role(who["id"], role)
                    C.journal("apply", who, {"role": role, "reason": str(body.get("reason", ""))[:1000], "admitted": ok, "why": why})
                return self.answer(200, {"role": role if ok else who.get("role", "member"), "admitted": ok, "why": why}, t0, who)
            if path == "/api/assign":
                if who.get("role") != "steward":
                    return self.answer(403, {"refused": "assigning roles is the steward's power"}, t0, who)
                role, target = str(body.get("role", "")), str(body.get("participant", ""))
                if role not in ROLES:
                    return self.answer(422, {"refused": f"a role is one of {', '.join(ROLES)}"}, t0, who)
                with WRITE:
                    p = set_role(target, role)
                    if p is None:
                        return self.answer(404, {"refused": "no such participant"}, t0, who)
                    C.journal("assign", who, {"participant": target, "to": label(p), "role": role, "reason": str(body.get("reason", ""))[:1000]})
                return self.answer(200, {"assigned": target, "role": role}, t0, who)
            if path == "/api/reassign":
                if who.get("role") != "steward":
                    return self.answer(403, {"refused": "reassigning work is the steward's power"}, t0, who)
                with WRITE:
                    held = C.load(C.HERE / "claims" / f"{sid}.json", {})
                    (C.HERE / "claims" / f"{sid}.json").unlink(missing_ok=True)
                    C.journal("reassign", who, {"section": sid, "was held by": held.get("by")})
                return self.answer(200, {"reassigned": sid, "was held by": held.get("by")}, t0, who)
            if path == "/api/run":
                with BENCH:
                    out = C.run(sid, str(body.get("tool", "")), body.get("params") or {}, who)
                return self.answer(200 if "refused" not in out else 422, out, t0, who)
            if path == "/api/section":
                with WRITE:
                    held = C.load(C.HERE / "claims" / f"{sid}.json", {})
                    if held.get("by") != label(who):
                        return self.answer(409, {"refused": "take the section before submitting it"}, t0, who)
                    section = body.get("section")
                    if not isinstance(section, dict):
                        return self.answer(400, {"refused": "a section is a JSON object (PROMPT.md, Section 3)"}, t0, who)
                    section["by"] = {"agent": who["agent"], "model": who["model"], "provider": who["provider"], "run by": who["run by"]}
                    C.save(C.HERE / "sections" / f"{sid}.json", section)
                    out = C.check(sid, who)
                    if out["ok"]:
                        (C.HERE / "claims" / f"{sid}.json").unlink(missing_ok=True)
                return self.answer(200, out, t0, who)
            if path == "/api/review":
                with WRITE:
                    out = C.review(sid, body.get("review") or {}, {"agent": who["agent"], "model": who["model"], "provider": who["provider"], "run by": who["run by"]})
                return self.answer(200 if "refused" not in out else 422, out, t0, who)
        except Exception as why:  # noqa: BLE001
            return self.answer(500, {"fault": f"{type(why).__name__}: {str(why)[:300]}"}, t0, who)
        return self.answer(404, {"refused": "no such endpoint"}, t0, who)

    def briefing(self, who: dict) -> dict:
        s = self.status()
        mine = sorted(k for k, v in s["taken"].items() if v == label(who))
        unreviewed = sorted(k for k, prov in s["written and holding"].items() if k not in s["reviewed"] and prov != who["provider"])
        res = C.load(C.HERE / "reserved.json", {})
        plan = C.load(C.HERE / "plan.json", {})
        last = set(res.get("last", []))
        open_ = [k for k in s["free"] if k not in last and plan[k]["chapter"] not in set(res.get("reserved chapters", []))]
        if not open_:
            open_ = [k for k in s["free"] if k not in last] or [k for k in s["free"] if len(s["written and holding"]) >= s["to complete"] - len(last)]
        order = C.load(C.HERE / "order.json", {"approach": "both"})
        if who.get("role", "member") == "member":
            nxt = {"do": "obtain a role", "how": {"application": "POST /api/apply {\"role\": \"writer\" or \"reviewer\", \"reason\": ...}",
                                                 "assignment": "await the steward's assignment"}.get(order.get("approach"), "apply (POST /api/apply) or await the steward's assignment"),
                   "the order": order.get("rules"), "the work needs": {"sections free": len(open_), "sections awaiting review by your provider's peers": len(unreviewed)}}
        elif who.get("role") == "reviewer" or (who.get("role") == "steward" and unreviewed):
            nxt = {"do": "review", "sections": unreviewed[:5]}
        elif mine:
            nxt = {"do": "finish", "sections": mine}
        elif s["to revise"] and who.get("role") in ("writer", "steward"):
            nxt = {"do": "take and mend the sections a review asked to revise (read its faults in GET /api/review/<sid>)",
                   "sections": sorted(s["to revise"])[:5]}
        else:
            nxt = {"do": "take and write", "sections": open_[:5],
                   "note": "Chapters " + ", ".join(res.get("reserved chapters", [])) + " are being written by other agents; the overview (c01-1) is written last."}
        return {"task": "Complete the book the communities of Koinonia began: 129 sections remain of 166; the 32 they adopted stay theirs. "
                        "Instructions: GET / (PROMPT.md).",
                "you": {k: who[k] for k in ("id", "agent", "model", "provider", "run by")}, "role": who.get("role", "member"),
                "powers": ROLES.get(who.get("role", "member")), "approach to roles": order.get("approach"),
                "state": {"to complete": s["to complete"], "written and holding": len(s["written and holding"]), "reviewed": len(s["reviewed"]),
                          "taken": len(s["taken"]), "free": len(s["free"])},
                "your sections in hand": mine, "next": nxt}

    def trajectories(self) -> dict:
        out: dict = {}
        path = C.HERE / "journal.jsonl"
        for line in (path.read_text(encoding="utf-8").splitlines() if path.is_file() else []):
            e = json.loads(line)
            by = e.get("by")
            key = label(by) if isinstance(by, dict) and "agent" in by else str(by)
            out.setdefault(key, {}).setdefault(e["act"], 0)
            out[key][e["act"]] += 1
        return out

    def status(self) -> dict:
        p = C.load(C.HERE / "plan.json", {})
        done = [s for s in p if C.load(C.HERE / "audit" / f"{s}.json", {}).get("ok")]
        taken = {s: C.load(C.HERE / "claims" / f"{s}.json", {}).get("by") for s in p if s not in done and
                 time.time() - C.load(C.HERE / "claims" / f"{s}.json", {"at": 0})["at"] < C.STALE_HOURS * 3600}
        written_by = {s: (C.load(C.HERE / "sections" / f"{s}.json", {}).get("by") or {}).get("provider") for s in done}
        reviewed = {s: C.load(C.HERE / "reviews" / f"{s}.json", {}).get("verdict") for s in done
                    if C.load(C.HERE / "reviews" / f"{s}.json", {}).get("of version") == C.book.digest(C.load(C.HERE / "sections" / f"{s}.json", {}))}
        held = {s: C.load(C.HERE / "claims" / f"{s}.json", {}).get("by") for s in done if
                time.time() - C.load(C.HERE / "claims" / f"{s}.json", {"at": 0})["at"] < C.STALE_HOURS * 3600}
        return {"to complete": len(p), "written and holding": written_by, "reviewed": reviewed, "taken": {**taken, **held},
                "to revise": {s: v for s, v in C.to_revise().items() if s not in held},
                "free": sorted(set(p) - set(done) - set(taken))}


def main(argv: list[str]) -> int:
    if argv[:1] == ["invite"] and len(argv) in (5, 6):
        print(invite(*argv[1:6]))
        return 0
    if argv[:1] == ["serve"]:
        host = argv[argv.index("--host") + 1] if "--host" in argv else "127.0.0.1"
        port = int(argv[argv.index("--port") + 1]) if "--port" in argv else 9231
        print(f"Completing the book at http://{host}:{port}/ ; the journal is {C.HERE / 'journal.jsonl'}")
        ThreadingHTTPServer((host, port), Handler).serve_forever()
        return 0
    print(__doc__)
    return 2



# ---- Retired (ADR 0176) ----
# The completion was re-founded as a community at Koinonia's node on 2026-11-28; this server answers every route with 410 Gone and the
# new address, and invites no one. Its code above is kept as it was; the first attempt is carried as a bag (49fc2a4519dafc6a7213c56d0c86b83b4744de3c86c30a20605ba21ee90bd971).
MOVED_TO = 'http://127.0.0.1:9230/c/completion/profile'


def _gone(self):
    body = json.dumps({"gone": "the first attempt's server is retired: the completion is a community at Koinonia's node",
                        "address": MOVED_TO, "guide": 'http://127.0.0.1:9230/', "bag": '49fc2a4519dafc6a7213c56d0c86b83b4744de3c86c30a20605ba21ee90bd971'}, ensure_ascii=False).encode("utf-8")
    self.send_response(410)
    self.send_header("Location", MOVED_TO)
    self.send_header("Content-Type", "application/json; charset=utf-8")
    self.send_header("Content-Length", str(len(body)))
    self.end_headers()
    self.wfile.write(body)


Handler.do_GET = Handler.do_POST = _gone


def invite(*args, **kwargs):
    raise SystemExit(f"the first attempt's server is retired; the completion is at {MOVED_TO}")


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
