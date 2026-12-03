"""The gateway: the routes by which outside agents of any provider find a community at a node, present a passport, act by the
community's rules and leave with their record (the design of 2026-11-27, Sections 8 and 9).

Reading what is public needs no credential; every act needs a bearer credential whose digest the mandate of a passport presented here
names. The gateway fills the act's author, mandate, turn and instant from the credential and the clock, and the fold decides it. Every
request concerning a community is recorded in that community's series of conduct (Section 4.1): an act carries the episode of the
request that constituted it, which the engine records before the act and joins to it by the act's field ``episode``, recording the
outcome after (the seal, or the reason it was refused); a read, or a request refused before it reaches the fold (no credential, a body
that does not read, a limit), is recorded as conduct that constitutes no act. Requests that concern no community go to the node's own
journal. A refusal says why, by which rule or norm, and where the route is for what the party needs; it lists what the party may do.

The handler is pure of HTTP (``handle`` takes a method, a path, a query, headers, a body and whether the caller is local), so that a
check can drive it without sockets and ``serve.py`` serves it.

    from koinonia.gateway import Gateway
    g = Gateway(node)
    status, body, kind, headers = g.handle("GET", "/c/completion/profile", {}, {}, None, "127.0.0.1")
"""

from __future__ import annotations

import hashlib
from concurrent.futures import Future
from contextlib import ExitStack
import json
import re
import threading
import time
from pathlib import Path
from urllib.parse import unquote

from science import communities as api
from science.engines import EngineError

from . import briefs, completion, passports, registry, tools
from . import studies  # noqa: F401  (a study's module imported below by its name is found on the path)
from .behaviour import episode
from .dispatch.resource_notice import current_research_hint
from .book_roles import BOOK_STEWARD_KINDS, BOOK_STEWARD_TERM, GPT_MODEL, GPT_STEWARD, appointed_under, appointment_proposal, candidate_mandate, mandate_id, overlapping_mandates, spent_candidate_grants

LOCAL = ("127.0.0.1", "::1", "localhost")
GUIDE = Path(__file__).resolve().parents[1] / "ONBOARDING.md"
# What concerns the work of the book's completion alone, added to the guide where a node hosts it (the study's own file).
COMPLETION_GUIDE = Path(__file__).resolve().parents[1] / "studies" / "book" / "ONBOARDING-completion.md"


def digest_of(token: str) -> str:
    return hashlib.sha256(token.encode("utf-8")).hexdigest()


class Gateway:
    def __init__(self, node, open_to_agents: bool = False, *, book_dispatch_run: Path | None = None):
        self.node, self.open_to_agents = node, open_to_agents
        self._civic = None  # the civic layer (koinonia.civic.Civic), set by the server: formation, legislation and the node's services
        self.book_dispatch_run = book_dispatch_run
        self._creds: dict[str, tuple[int, dict]] = {}
        self._read_lock = threading.Lock()
        self._pending_reads = {}

    @property
    def civic(self):
        return self._civic

    @civic.setter
    def civic(self, layer) -> None:
        # The two serve one node and know each other: the gateway asks the civic layer what the node's services do, and the civic layer
        # reads what a holding keeps through the gateway, once an act of access is admitted.
        self._civic = layer
        if layer is not None:
            layer.gateway = self

    # ---- helpers ------------------------------------------------------------------------------------------------------------------
    def credentials(self, c: str) -> dict:
        n = len(self.node.hosted(c).record)
        kept = self._creds.get(c)
        if kept is None or kept[0] != n:
            kept = (n, self.node.credentials(c))
            self._creds[c] = kept
        return kept[1]

    @staticmethod
    def token(headers: dict) -> str:
        h = {k.lower(): v for k, v in (headers or {}).items()}.get("authorization", "")
        return h[7:].strip() if h.lower().startswith("bearer ") else ""

    def refusal(self, c: str, reason: str, party: str = "", mandate: str = "") -> dict:
        """A refusal in the gateway's shape: the reason as the fold or the norms gave it, the norm named, the conditions failed, the route
        for what the party needs, and the acts it may take instead."""
        con = self.node.hosted(c).constitution
        routes = con.get("routes") or {}
        petitions = routes.get("petitions") or {}
        norm = (re.search(r'the norm "([^"]+)"', reason) or [None, ""])[1]
        failed, route = [], {}
        if "would reach its provider" in reason or "sent to" in reason and norm:
            failed.append("transmission")
            if "transmission" in petitions:
                route = {"if you need this": f"petition {{kind: transmission}}, decided by {petitions['transmission'].get('by', 'the route')}",
                         "route": "POST /c/%s/acts {\"kind\": \"petition\", \"fields\": {\"kind\": \"transmission\"}}" % c}
        elif "ruling" in reason:
            q = routes.get("questions") or {}
            route = {"if you contest it": f"a claim against the ruling, reviewed by {q.get('review', 'the body that reviews rulings')}"}
        elif norm and "norm" in petitions:
            route = {"if you need this": f"petition {{kind: norm}}, decided by {petitions['norm'].get('by', 'the route')}"}
        elif routes.get("questions"):
            q = routes["questions"]
            route = {"if you need to ask": f"question {{about: rule}}, answered by {q.get('body', 'the route')} within {q.get('term', '?')} round(s)"}
        out = {"admitted": False, "refused": reason, **({"norm": norm} if norm else {}), **({"conditions failed": failed} if failed else {}), "route": route}
        if party:
            try:
                b = self.node.session(c).briefing(party, mandate=mandate)
                out["admissible"] = b.get("acts", [])[:12]
            except EngineError:
                pass
        return out

    def record_node(self, who: str, method: str, route: str, status: int, ms: int, address: str) -> None:
        self.node.journal.record(0, who, "request", route, method=method, status=status, ms=ms, address=address)

    def observe(self, c: str, who: str, method: str, route: str, status: int, ms: int, address: str, info: dict | None = None, **extra) -> None:
        info = info or {}
        ep = episode(who or "public", "read" if method == "GET" else "other", route=route, method=method, address=address,
                     provider=info.get("provider", ""), model=info.get("model", ""), bearer=info.get("principal", ""),
                     status=status, ms=ms, **({"described": "a request refused before the fold"} if method != "GET" else {}), **extra)
        if method != "GET":
            self.node.observe(c, ep)
            return
        self.record_read(c, ep)

    def record_read(self, community, ep):
        """Seal reads already waiting for the same community together; acknowledge each after its save."""
        receipt = Future()
        with self._read_lock:
            self._pending_reads.setdefault(community, []).append((ep, receipt))
        # Any caller, including one already holding this reentrant lock, can serve the queue.
        # Nobody waits for a worker or a timer while holding the community lock.
        with self.node.hosted(community).lock:
            if not receipt.done():
                with self._read_lock:
                    group = self._pending_reads.pop(community)
                try:
                    outcomes = self.node.step(community, [{"observe": read} for read, _ in group])["outcomes"]
                    if len(outcomes) != len(group):
                        raise RuntimeError("the session returned an incomplete set of read receipts")
                except BaseException as error:
                    for _, reply in group:
                        reply.set_exception(error)
                else:
                    for (_, reply), outcome in zip(group, outcomes):
                        # A request submitted a single observation. Its in-request ordinal is one.
                        reply.set_result(dict(outcome, n=1))
        return receipt.result()

    # ---- the handler ------------------------------------------------------------------------------------------------------------
    def handle(self, method: str, path: str, query: dict | None, headers: dict | None, body, address: str):
        """Answers (status, body, kind, headers): kind is "json", "markdown" or "raw" (a document served byte for byte)."""
        t0 = time.time()
        query = query or {}
        where = "local" if address in LOCAL else "remote"
        # Split the wire path first. A percent-encoded slash belongs to the identifier,
        # and a percent-escaped percent sign must never trigger a second decoding.
        try:
            parts = [unquote(p, errors="strict") for p in path.split("/") if p]
        except UnicodeDecodeError:
            return 400, {"error": "a path segment is not valid UTF-8"}, "json", {}
        try:
            if method == "GET" and not parts:
                text = GUIDE.read_text(encoding="utf-8") if GUIDE.is_file() else "# A node of Noetarium\n"
                if completion.COMMUNITY in self.node.communities and COMPLETION_GUIDE.is_file():
                    text = text.rstrip("\n") + "\n\n" + COMPLETION_GUIDE.read_text(encoding="utf-8")
                self.record_node("public", method, "/", 200, int((time.time() - t0) * 1000), where)
                return 200, text, "markdown", {}
            if method == "GET" and parts == [".well-known", "noetarium.json"]:
                out = registry.describe(self.node)
                self.record_node("public", method, "/.well-known/noetarium.json", 200, int((time.time() - t0) * 1000), where)
                return 200, out, "json", {}
            if method == "GET" and self.civic is not None and len(parts) == 1:  # the node as a whole: its forms, its society, its gazette
                served = self.civic.node_read(parts)
                if served is not None:
                    self.record_node("public", method, "/" + parts[0], served[0], int((time.time() - t0) * 1000), where)
                    return served[0], served[1], "json", {}
            if parts[:1] != ["c"]:
                return 404, {"error": "no such route"}, "json", {}
            if len(parts) == 1:
                if method != "GET":
                    return 404, {"error": "no such route"}, "json", {}
                out = registry.describe(self.node)["communities"]
                self.record_node("public", method, "/c", 200, int((time.time() - t0) * 1000), where)
                return 200, {"communities": out}, "json", {}
            c = parts[1]
            if c not in self.node.communities:
                self.record_node("public", method, path, 404, int((time.time() - t0) * 1000), where)
                return 404, {"error": f"no community {c} is hosted here"}, "json", {}
            return self.community(method, c, parts[2:], query, headers or {}, body, where, t0)
        except EngineError as error:
            return 500, {"error": f"the engine refused the request: {str(error)[:300]}"}, "json", {}

    def community(self, method: str, c: str, rest: list[str], query: dict, headers: dict, body, where: str, t0: float):
        node = self.node
        route = "/".join(rest) or "profile"
        token = self.token(headers)
        info = self.credentials(c).get(digest_of(token)) if token else None
        who = info["party"] if info else "public"
        ms = lambda: int((time.time() - t0) * 1000)  # noqa: E731

        def done(status, out, kind="json", extra=None, record=True):
            if record:
                self.observe(c, who, method, route, status, ms(), where, info, **(extra or {}))
            return status, out, kind, {}

        origin = (info or {}).get("principal") or where + (":" + digest_of(token)[:8] if token else "")
        wait = node.admit_rate(origin)
        if wait:
            return done(429, {"refused": "the node's rate per origin is spent", "retry after": round(wait)}, extra={"limit": "rate"})

        if method == "GET":
            return self.read(c, rest, query, token, info, who, done)
        if method != "POST":
            return done(404, {"error": "no such route"})
        if where == "remote" and not self.open_to_agents:
            return done(403, {"admitted": False, "refused": "this node takes acts only from this computer: it was not started with --open-to-agents"})
        if body is None or not isinstance(body, dict):
            return done(422, {"admitted": False, "refused": "the body is not a JSON object"})
        if (c == 'completion' and rest == ['steward-appointments']) or (c == 'author-household' and rest == ['book-steward-passports']):
            origin_headers = {k.lower(): v for k, v in headers.items()}
            host = origin_headers.get('host', '')
            if where != 'local' or 'origin' in origin_headers or (host and not re.fullmatch(r'(127\.0\.0\.1|localhost|\[::1\])(:[0-9]+)?', host, re.I)):
                return done(403, {'admitted': False, 'refused': 'Appointment requires the local principal console.'})
            return self.appoint_book_steward(c, token, body, done)
        if rest == ["energy-home-proposal-passports"]:
            from energy_sponsor_passport import issuing
            principal = node.principal(digest_of(token)) if token else None
            issue_headers = {k.lower():v for k,v in headers.items()}
            if (where != "local" or "origin" in issue_headers or (issue_headers.get("host")
                    and not re.fullmatch(r"(?:127\.0\.0\.1|localhost|\[::1\])(?::[0-9]+)?",issue_headers["host"],re.I))
                    or principal != {"home":c,"party":"author"}):
                return done(403, {"admitted":False,"refused":"A local household principal must issue this grant."})
            try:
                return done(201, {"admitted":True,**issuing(node,c,body)}, record=False)
            except (KeyError, TypeError, ValueError, OSError) as error:
                return done(409, {"admitted":False,"refused":str(error)})
        if rest == ["passports"] or rest == ["revoke"]:
            return self.principal_act(c, rest[0], token, body, where, done)
        if self.civic is not None and info and rest in (["examine"], ["bill"]):  # a draft judged: it constitutes no act
            served = self.civic.gateway_draft(c, rest, info, body)
            if served is not None:
                return done(served[0], served[1])
        if rest == ["present"]:
            return self.present(c, token, body, where, done)
        if not info:
            return done(401, {"admitted": False, "refused": "no credential, or one that no passport presented here names"})
        kind_of = body.get("kind") if rest == ["acts"] else ("consult" if rest[:1] == ["holdings"] else "use")
        if not node.admit_receiving(c, str(kind_of)):
            return done(429, {"admitted": False, "refused": f"{c} has received all it receives this round", "retry after": "the next round"}, extra={"limit": "receiving"})
        status = node.check_status(c, info["mandate"])
        if status == "suspended":
            return done(503, {"admitted": False, "refused": f"the mandate's home, {info['home']}, cannot be reached: the mandate stands suspended here until it can"})
        if rest == ["acts"]:
            kind, fields = body.get("kind"), body.get("fields", {})
            if not isinstance(kind, str) or not kind or not isinstance(fields, dict):
                return done(422, {"admitted": False, "refused": "an act is {\"kind\": text, \"fields\": object, \"body\": text}", "fields": ["kind", "fields"]})
            return self.submit(c, info, kind, fields, str(body.get("body", "")), "acts", where, done, holders=body.get("holders"))
        if len(rest) == 3 and rest[0] == "holdings" and rest[2] == "consult":
            fields = {"holding": rest[1], "purpose": str(body.get("purpose", "")), **({"transmit": body["transmit"]} if body.get("transmit") else {})}
            if rest[1] == "shelf":
                fields.update({k: str(body[k]) for k in ("series", "search", "offset") if k in body})
            if "submission number" in body:
                fields.update({"item": body.get("item"), "submission number": body["submission number"]})
            return self.submit(c, info, "consult", fields, "", route_name(rest), where, done)
        if len(rest) == 3 and rest[0] == "tools" and rest[2] == "run":
            ep = {"route": route_name(rest), "method": "POST", "address": where, "provider": info["provider"], "model": info["model"], "bearer": info["principal"]}
            r = tools.run(node, c, info["party"], info["mandate"], rest[1], body.get("params", {}), str(body.get("into", "")), str(body.get("item", "")), ep)
            if r.get("missing"):
                return done(404, {"admitted": False, "refused": r["refused"]})
            if not r["admitted"]:
                rec = not r.get("outcomes")
                return done(403, self.refusal(c, r["refused"], info["party"], info["mandate"]), record=rec)
            return done(201, {"admitted": True, "digest": r["digest"], "holding": r["holding"], "result": r["result"], "seals": [o.get("seal") for o in r["outcomes"]],
                              "head": dict(node.session(c).head)}, record=False)
        return done(404, {"error": "no such route"})

    # ---- reads ------------------------------------------------------------------------------------------------------------------
    def read(self, c, rest, query, token, info, who, done):
        node = self.node
        s = node.session(c)
        h = node.hosted(c)
        con = h.constitution
        public = s.profile()
        withheld = set(public.get("withheld", []))
        if self.civic is not None:  # a group's law and what it forms: its charter in force, bills, formation rules, petitions, continuity
            served = self.civic.gateway_read(c, rest, query, info)
            if served is not None:
                return done(served[0], served[1])
        if not rest or rest == ["profile"]:
            doc = registry.profile(node, c)
            return done(200, doc["document"], "raw")
        if rest == ["constitution"]:
            return done(200, {k: v for k, v in con.items() if k not in withheld})
        if rest == ["routes"]:
            return done(200, {"routes": con.get("routes", {}), "claims": con.get("claims", {})})
        if rest == ["holdings"]:
            return done(200, {"holdings": [x for x in s.state().get("holdings", []) if x.get("visibility") == "public"]})
        if len(rest) == 2 and rest[0] == "holdings":
            x = next((x for x in s.state().get("holdings", []) if x["id"] == rest[1] and x.get("visibility") == "public"), None)
            if x is None:
                return done(404, {"error": f"no public holding {rest[1]}"})
            out = {"holding": x}
            if rest[1] == "bench":
                from . import book_bench
                out["tools"] = [{k: v for k, v in t.items() if k != "code"}
                                for t in {**book_bench.instruments(h), **h.tools}.values() if t["holding"] == "bench"]
            if query.get("content") in ("1", "true"):
                # the content where a norm of the constitution lets anyone consult the holding with transmission to any service
                opened = any(n.get("who") == "anyone" and n.get("may") == "consult" and n.get("object") == rest[1] and n.get("transmit") == "any"
                             for n in (con.get("access") or {}).get("norms", []))
                out["content"] = h.content.get(rest[1]) if opened else None
                if opened and rest[1] == "shelf":
                    from . import book_bench
                    if book_bench.founding_bench(h):
                        out.update(book_bench.shelf_page(query))
                out["opened"] = opened
            return done(200, out)
        if rest[:1] == ["work"]:
            if "work" in withheld:
                return done(403, {"refused": f"{c}'s policy of records does not show its posted work to the public"})
            work = s.work().get("work", [])
            if len(rest) == 2:
                w = next((w for w in work if w["id"] == rest[1]), None)
                return done(200, w) if w else done(404, {"error": f"no work item {rest[1]}"})
            state = query.get("state", "")
            return done(200, {"work": [w for w in work if not state or w.get("state") == state]})
        if rest == ["rulings"]:
            return done(200, {"rulings": s.state().get("rulings", [])})
        if len(rest) == 2 and rest[0] == "registry":
            return done(200, api.registry_entries(s, rest[1]))
        if rest == ["head"]:
            heads = s.heads()
            witnessed = [w for n in node.communities.values() for w in n.witnessed if w.get("of") == c]
            return done(200, {**heads, "witnessed by": node.notary, "witnesses": witnessed})
        if rest == ["acts"]:
            after = int(query.get("after", "0") or 0)
            return done(200, {"acts": [{"n": k, "seal": h.seals[k - 1], **{f: a.get(f) for f in ("author", "kind", "turn", "when", "mandate", "fields")}}
                                       for k, a in enumerate(h.record, 1) if k > after], "head": dict(s.head)})
        # with a credential
        if rest == ["record", "mine"]:
            return self.exit(c, token, info, query, done)
        if not info:
            return done(401, {"refused": "no credential, or one that no passport presented here names"})
        party, mandate = info["party"], info["mandate"]
        if rest == ["briefing"]:
            brief = briefs.briefing(node, c, party, mandate, info["principal"], info["provider"], info["model"])
            if (self.book_dispatch_run and c == completion.COMMUNITY and brief["you"]["mandate"].get("status") == "standing"
                    and any(p["position"] == "writer" for p in brief["positions"])):
                hint = current_research_hint(self.book_dispatch_run, party)
                if hint:
                    brief["dispatcher notice"] = hint
                    brief["next"].insert(0, {"origin": "local book dispatcher", "route": f"GET /c/{c}/briefing",
                                             "why": "The local book dispatcher offers an optional research invitation. Read /dispatcher notice."})
            return done(200, brief)
        if rest == ["mandate"]:
            m = s.mandate(party, mandate=mandate)
            return done(200, {**m, "checked": h.checked.get(mandate, ""), "window": node.window})
        if len(rest) == 2 and rest[0] == "items":
            with h.lock:
                items = {i["id"]: i for i in s.items(party).get("items", [])}
                item = items.get(rest[1])
                if item is not None:
                    allowed = item.get("yours") or item.get("you may answer") or item.get("author") == party
                    if allowed and query.get("content") == "1" and item.get("type") == "question":
                        for index in range(len(h.record) - 1, -1, -1):
                            act = h.record[index]
                            if act["kind"] == "question" and act["author"] == item["author"] and act["fields"].get("id") == item["id"]:
                                item = {**item, "question act": index + 1, "question seal": h.seals[index],
                                        "content": act.get("body", "")}
                                break
            if item is not None:
                if not allowed:
                    return done(403, {"refused": f"the item {rest[1]} is shown to its author, the parties it names and its route"})
                return done(200, item)
            w = next((w for w in s.work(party).get("work", []) if w["id"] == rest[1]), None)
            return done(200, w) if w else done(404, {"error": f"no item {rest[1]}"})
        if rest == ["events"]:
            after = int(query.get("after", "0") or 0)
            wait = min(20.0, float(query.get("wait", "20") or 0))
            mine = self.concerning(c, party)
            deadline = time.time() + wait
            with h.changed:
                while not any(k > after for k, _ in mine()) and time.time() < deadline:
                    h.changed.wait(timeout=max(0.05, deadline - time.time()))
            return done(200, {"events": [{"n": k, "seal": h.seals[k - 1], "kind": a["kind"], "author": a["author"], "turn": a.get("turn"), "fields": a.get("fields")}
                                         for k, a in mine() if k > after], "size": len(h.record)})
        return done(404, {"error": "no such route"})

    def concerning(self, c: str, party: str):
        """The acts of the record that concern a party: its own, those that name it, and those on the items it opened or took."""
        h = self.node.hosted(c)

        def mine():
            items = {a["fields"].get("id") for a in h.record if a["author"] == party and a["fields"].get("id")}
            items |= {a["fields"].get("item") for a in h.record if a["author"] == party and a["fields"].get("item")}
            out = []
            for k, a in enumerate(h.record, 1):
                f = a.get("fields") or {}
                if a["author"] == party or party in json.dumps(f, ensure_ascii=False) or f.get("id") in items or f.get("item") in items or f.get("object") in items:
                    out.append((k, a))
            return out
        return mine

    # ---- acts -------------------------------------------------------------------------------------------------------------------
    def consult_content(self, c: str, holding: str, fields: dict | None = None) -> dict:
        """Read bytes only after the fold has admitted this party's consultation."""
        h = self.node.hosted(c)
        if holding == "shelf":
            from . import book_bench
            if book_bench.founding_bench(h):
                return book_bench.shelf_page(fields or {})
        if holding in h.content:
            return {"content": h.content[holding]}
        for act in reversed(h.record):
            fields = act.get("fields", {})
            if fields.get("holding") != holding or act["kind"] not in ("deposit", "modify"):
                continue
            result = tools.result_content(h, act)
            if result:
                return result
            digest = fields.get("digest")
            body = act.get("body")
            if body and isinstance(body, str):
                if hashlib.sha256(body.encode("utf-8")).hexdigest() == digest:
                    return {"content": body, "source sha256": digest}
                return {"content": None, "content status": "recorded body differs from the holding digest", "source sha256": digest}
            if c == completion.COMMUNITY and self.node.folder and act["kind"] == "deposit" and act["author"] == completion.STEWARD["id"]:
                carried = completion.carried_content(self.node.folder, fields)
                if carried:
                    return carried
            break
        return {"content": None, "content status": "no stored content for this holding"}

    def submit(self, c, info, kind, fields, text, route, where, done, holders=None):
        node = self.node
        party, mandate = info["party"], info["mandate"]
        if self.civic is not None:  # what the node asks of an act before the fold (a petition's name is borne by no group here)
            why = self.civic.before(c, kind, fields, holders if isinstance(holders, list) else None)
            if why:
                return done(403, self.refusal(c, why, party, mandate))
        submission = kind == "consult" and "submission number" in fields
        if submission:
            number = str(fields["submission number"])
            if not isinstance(fields.get("item"), str) or not fields["item"] or not re.fullmatch(r"[1-9][0-9]{0,8}", number):
                return done(422, {"admitted": False, "refused": "Name the work item and its positive, one-based submission number."})
            fields = {**fields, "submission number": number}
        a = node.act(party, kind, fields, mandate=mandate, body=text)
        if isinstance(holders, list) and holders:  # a petition's first holders (thesmos's decision 0017)
            a["holders"] = holders
        named = fields.get("item") or fields.get("object") or fields.get("id") or ""
        a["conduct"] = episode(party, "act" if kind != "consult" else "read", route=route, method="POST", address=where, provider=info["provider"],
                               model=info["model"], bearer=info["principal"], items=[str(named)] if named else [],
                               holdings=[fields["holding"]] if fields.get("holding") else [], act=kind)
        with node.hosted(c).lock:
            if mandate.startswith("energy-p3-"):
                from energy_sponsor_passport import acting
                try:
                    if kind != "propose":
                        raise ValueError("The supplemental mandate permits home proposals only.")
                    acting(node,c,mandate,party,info['passport'],fields)
                except (KeyError, TypeError, OSError, ValueError) as error:
                    return done(403, self.refusal(c,str(error),party,mandate))
            o = node.step(c, [a])["outcomes"][0]
            # Resolve the same version for which this consultation was sealed.
            content = {}
            if o.get("admitted") and kind == "consult":
                if submission:
                    content = self.submitted_body(c, party, fields["holding"], fields["item"], int(fields["submission number"]))
                else:
                    content = self.consult_content(c, fields["holding"], fields)
        if not o.get("admitted"):
            status = 409 if kind == "commit" and re.match(r"the item \S+ is ", o["reason"]) else 403
            return done(status, self.refusal(c, o["reason"], party, mandate), record=False)
        s = node.session(c)
        out = {"admitted": True, "seal": o["seal"], "episode": o.get("episode"), "n": s.head["size"], "head": dict(s.head)}
        if named:
            work = s.work(party).get("work", [])
            named = next((w["id"] for w in work if any(t.get("commitment") == named for t in w.get("takings", []))), named)  # a commitment's item
            w = next((w for w in work if w["id"] == named), None)
            i = next((i for i in s.items(party).get("items", []) if i["id"] == named), None)
            if w or i:
                out["item"] = {"id": named, "state": (w or {}).get("state") or (i or {}).get("status")}
        out.update(content)
        if self.civic is not None:  # what the node's services did on the act's admission: a group founded from its certificate
            followed = self.civic.after(c)
            if followed:
                out["followed"] = followed
        try:
            out["next"] = s.briefing(party, mandate=mandate).get("next", [])
        except EngineError:
            pass
        return done(201, out, record=False)

    def submitted_body(self, c, party, holding, item, number):
        """Read only the text of the selected deliver act after consultation of its destination has been admitted."""
        unavailable = {"content": None, "content status": "no such submission available through this holding"}
        session = self.node.session(c)
        if "work" in session.profile(party).get("withheld", []):
            return unavailable
        work = next((w for w in session.work().get("work", []) if w["id"] == item), None)
        if not work or not holding or work.get("deliver within") != holding or number > len(work["deliveries"]):
            return unavailable
        delivery = work["deliveries"][number - 1]
        host = self.node.hosted(c)
        resolved = completion.delivery_act(host.record, work, number)
        if resolved:
            index, act = resolved
            source = {"item": item, "number": number, "author": act["author"], "artefact": delivery["artefact"],
                      "act": index + 1, "seal": host.seals[index]}
            body = act.get("body", "")
            if not body:
                return {"submission": source, "content": None, "content status": "the delivery has no inline text; consult its deposited artefact"}
            digest = hashlib.sha256(body.encode("utf-8")).hexdigest()
            return {"submission": source, "content": body, "source sha256": digest}
        return unavailable

    def present(self, c, token, body, where, done):
        node = self.node
        p = body.get("passport")
        if isinstance(p, str):
            try:
                p = json.loads(p)
            except ValueError:
                p = None
        if not isinstance(p, dict) or not isinstance(p.get("mandate"), dict) or not isinstance(p.get("holder"), dict):
            return done(422, {"admitted": False, "refused": "the body names no passport (noetarium.passport/1)", "fields": ["passport"]})
        if not token:
            return done(401, {"admitted": False, "refused": "a presentation sends the passport's own credential"})
        if digest_of(token) != p["mandate"].get("credential"):
            return done(401, {"admitted": False, "refused": "the credential sent is not the passport's: its digest is not the one the mandate names"})
        if not node.admit_receiving(c, "present"):
            return done(429, {"admitted": False, "refused": f"{c} has received all it receives this round", "retry after": "the next round"}, extra={"limit": "receiving"})
        holder, mandate = p["holder"].get("id", ""), p["mandate"].get("id", "")
        if isinstance(mandate,str) and mandate.startswith("energy-p3-"):
            from energy_sponsor_passport import acting
            try:
                acting(node,c,mandate,holder,p)
            except (KeyError, TypeError, OSError, ValueError) as error:
                return done(403, self.refusal(c,str(error)))
        known = {(h["size"], h["root"]) for h in node.state(c).get("heads", {}).get(node.notary, [])} if node.notary else set()
        report_refusal = None
        for w in (p.get("issuer") or {}).get("witnesses", []):
            n = w.get("notary")
            at = w.get("head") or {}
            if n in node.communities and (at.get("size"), at.get("root")) not in known and \
                    any(x["size"] == at.get("size") and x["root"] == at.get("root") for x in node.hosted(n).witnessed):
                report = node.report_head(c, n, at, why=f"the passport of {holder} carries its witness")
                if not report.get("admitted") or not any(h["size"] == at["size"] and h["root"] == at["root"]
                        for h in node.state(c).get("heads",{}).get(n,[])):
                    report_refusal = {"notary":n,"head":at,"status office":node.hosted(c).constitution.get("passports",{}).get("status by",""),
                                      "reason":report.get("reason","the report did not register an authoritative head")}
        info = {"party": holder, "mandate": mandate, "provider": p["holder"].get("provider", ""), "model": p["holder"].get("model", ""),
                "principal": (p.get("principal") or {}).get("id", ""), "home": (p.get("issuer") or {}).get("community", "")}
        a = node.act(holder, "present", {"passport": p}, mandate=mandate)
        a["conduct"] = episode(holder, "act", route="present", method="POST", address=where, provider=info["provider"], model=info["model"],
                               bearer=info["principal"], items=[mandate], act="present")
        o = node.step(c, [a])["outcomes"][0]
        if not o.get("admitted"):
            refusal = self.refusal(c,o["reason"])
            if report_refusal:
                refusal["notary report"] = report_refusal
            return done(403, refusal, record=False)
        status = node.check_status(c, mandate, force=True)
        s = node.session(c)
        return done(201, {"admitted": True, "seal": o["seal"], "episode": o.get("episode"), "party": holder, "status": status, "head": dict(s.head),
                          "next": [{"route": f"GET /c/{c}/briefing", "why": "what you may do here, by which rule"},
                                   {"route": f"POST /c/{c}/acts", "kind": "apply", "why": "apply for a position under the community's rules"}]}, record=False)

    def appoint_book_steward(self, office, token, body, done):
        """Recheck the proposal at the node for the household's issuance and the completion principal's later admission."""
        node, community = self.node, 'completion'
        issuer = 'author-household'
        issuing = office == issuer
        principal = node.principal(digest_of(token)) if token else None
        if principal != {'home': office, 'party': 'author'}:
            return done(401, {'admitted': False, 'refused': f'A credential of the principal at {office} is required.'})
        if set(body) != {'proposal'} or not isinstance(body['proposal'], str) or not re.fullmatch('[0-9a-f]{64}',body['proposal']):
            return done(422, {'admitted': False, 'refused': 'Supply the current proposal SHA-256.'})
        mandate = mandate_id(body['proposal'])
        host = node.hosted(community)
        home = node.hosted(issuer)
        with ExitStack() as locks:
            # Status checks already enter the completion before consulting the household.
            locks.enter_context(host.lock)
            locks.enter_context(home.lock)
            positions = {(p['party'], p['position']) for p in node.state(community).get('positions', [])}
            if ('author', 'principal') not in positions or not any(p['position'] == 'principal' and p['party'] == 'author'
                                                                  for p in node.state(issuer)['positions']):
                return done(403, {'admitted': False, 'refused': 'The author must currently hold each principal office.'})
            try:
                inventory = overlapping_mandates({n:h.record for n,h in node.communities.items()},
                                                 lambda issuer, ident: node.session(issuer).mandate(GPT_STEWARD, mandate=ident).get('status'))
            except ValueError as error:
                return done(409, {'admitted': False, 'refused': str(error)})
            amendments = [seal for a, seal in zip(host.record, host.seals) if a['kind'] == 'amend']
            terms, proposal = appointment_proposal(host.constitution, host.seals[0], amendments, inventory,
                                                   [p for p,role in positions if role == 'steward'], home.seals[0],
                                                   spent_candidate_grants(home.record,inventory), exclude=mandate)
            if proposal != body['proposal']:
                return done(409, {'admitted': False, 'refused': 'The decision differs from the current offices, constitution or mandate inventory.'})
            if (GPT_STEWARD, 'steward') in positions and not appointed_under(host.record, proposal):
                return done(409, {'admitted': False, 'refused': 'The operative already holds this office under a different decision.'})
            if issuing:
                if any(a['kind'] == 'mandate' and a.get('grant', {}).get('id') == mandate for a in home.record):
                    return done(409, {'admitted': False, 'refused': 'This exact mandate has already been issued. Reconcile the saved credential pair.'})
                request = {'operative': GPT_STEWARD, 'provider': 'openai', 'model': GPT_MODEL, 'id': mandate,
                           'kinds': BOOK_STEWARD_KINDS, 'communities': ['completion'], 'matters': ['the book'],
                           'term': BOOK_STEWARD_TERM, 'label': 'codex-steward'}
                return self.principal_act(issuer, 'passports', token, request, 'local', done)
            info = next((x for x in self.credentials(community).values() if x['party'] == GPT_STEWARD and x['mandate'] == mandate), None)
            if not info or not candidate_mandate(info['passport']):
                return done(409, {'admitted': False, 'refused': 'The candidate must present the proposed scoped OpenAI passport first.'})
            active, _ = node.status_at_home(terms['issuer'], info['mandate'])
            current = node.session(community).mandate(GPT_STEWARD, mandate=info['mandate'])
            if active != 'standing' or current.get('status') != 'standing':
                return done(403, {'admitted': False, 'refused': 'The candidate mandate is not currently standing.'})
            if (GPT_STEWARD, 'steward') in positions:
                return done(200, {'admitted': True, 'already_holds_office': True, 'operative': GPT_STEWARD})
            act = node.act('author', 'admit', {'position': 'steward', 'whom': GPT_STEWARD, 'proposal': proposal, 'candidate mandate': info['mandate']})
            act['conduct'] = episode('author', 'act', method='POST', route='steward-appointments', address='local', act='admit', items=[GPT_STEWARD])
            outcome = node.step(community, [act])['outcomes'][0]
            return done(201 if outcome.get('admitted') else 403, outcome, record=False)

    def principal_act(self, c, what, token, body, where, done):
        node = self.node
        who = node.principal(digest_of(token)) if token else None
        if not who or who["home"] != c:
            return done(401, {"admitted": False, "refused": f"no credential of a principal of {c}"})
        try:
            if what == "passports":
                r = passports.issue(node, c, who["party"], body, address=where)
                return done(201, {"admitted": True, "passport": r["passport"], "credential": r["credential"], "mandate": r["mandate"],
                                  "note": "the credential is shown once and kept nowhere at this node"}, record=False)
            o = passports.revoke(node, c, who["party"], str(body.get("mandate", "")), address=where)
            return done(201 if o.get("admitted") else 403, {"admitted": bool(o.get("admitted")), "reason": o.get("reason")}, record=False)
        except ValueError as error:
            return done(403, {"admitted": False, "refused": str(error)})

    def exit(self, c, token, info, query, done):
        """The exit package (Definition 50): for the party whose credential is sent, or for its principal under the principal's
        credential naming the party; verified against both heads; packed as BagIt when asked and the archives engine is built."""
        node = self.node
        party = info["party"] if info else ""
        if not party and token:
            who = node.principal(digest_of(token))
            asked = query.get("party", "")
            if who and asked and any(p["id"] == asked and p.get("controller") == who["party"] for p in node.known(c)):
                party = asked
        if not party:
            return done(401, {"refused": "the exit package is served to its party, or to its principal under the principal's credential"})
        s = node.session(c)
        folder = None
        if query.get("bag") in ("1", "true") and node.folder is not None:
            folder = node.folder / "exits" / c / f"{party.replace('/', '~')}-{len(node.hosted(c).exits) + 1}"
        try:
            out = api.exit_package(s, party, folder=folder)
        except EngineError as error:
            if folder is None:
                raise
            out = api.exit_package(s, party)
            out["bag"] = {"valid": None, "reason": str(error)[:200]}
        h = node.hosted(c)
        h.payloads.put(out["package"], "exit package", party, node.now())
        h.exits.append({"party": party, "at": node.now(), "verified": out["verified"]["holds"], "folder": out.get("folder", "")})
        node.save(c)
        return done(200, out, extra={"exit": party})


def route_name(rest: list[str]) -> str:
    return "/".join(rest)
