"""Single-identity JSON-RPC/MCP transport for the local Koinonia book campaign."""

import argparse
import hashlib
import http.client
import json
import os
import re
import sqlite3
import sys
from dataclasses import dataclass
from pathlib import Path
from urllib.parse import parse_qsl, quote, unquote, urlencode, urlsplit


DEFAULT_RUN = Path(__file__).resolve().parents[4] / 'data' / 'cache' / 'koinonia-book-offices'
COMMUNITY_ID = re.compile(r"[a-z0-9][a-z0-9-]{0,79}")
ID = re.compile(r"gpt-(?:writer|reviewer)-[0-9]{3}|claude-(?:code|review|[0-9]{3})|codex-steward|energy-(?:gpt|claude)-[0-9]{3}")


@dataclass(frozen=True)
class DispatchTarget:
    community: str
    matter: str
    communities: tuple[str, ...]
    port: int = 9230
    public_coordination: tuple[str, ...] = ()

    def __post_init__(self):
        if (not isinstance(self.matter, str) or not self.matter.strip() or self.community not in self.communities
                or not all(isinstance(c, str) and COMMUNITY_ID.fullmatch(c) for c in self.communities)
                or len(set(self.communities)) != len(self.communities)
                or type(self.port) is not int or not 1 <= self.port <= 65535
                or not all(isinstance(c, str) and COMMUNITY_ID.fullmatch(c) for c in self.public_coordination)):
            raise ValueError("Invalid book dispatch target.")

    @property
    def base(self):
        return "/c/" + self.community

    @property
    def origin(self):
        return "http://127.0.0.1:" + str(self.port)

def read_target(path):
    data = json.loads(Path(path).read_bytes())
    return DispatchTarget(data["community"], data["matter"], tuple(data["communities"]), data.get("port", 9230),
                          tuple(data.get("public_coordination", ())))


COMPLETION = DispatchTarget("completion", "the book", ("completion",))
BASE = COMPLETION.base
SEGMENT = r"[A-Za-z0-9_~.'() +-]+"
PUBLIC = re.compile(r"/c/[A-Za-z0-9_-]+/profile")
READ = re.compile(
    r"(?:/(?:profile|constitution|routes|head|acts|rulings|briefing|mandate|events|record/mine"
    rf"|holdings(?:/{SEGMENT})?|work(?:/{SEGMENT})?|items/{SEGMENT}))?"
)
POST = re.compile(rf"/(?:present|acts|holdings/{SEGMENT}/consult|tools/{SEGMENT}/run)")
VERSION = ["2025-11-25", "2025-06-18", "2025-03-26", "2024-11-05"]
SECRET_FIELDS = {"authorization", "bearer token", "credential", "credentials", "passport", "proof", "proofs", "token"}
PUBLISHED_CHARTERS = "@published-charters"
VIEWS = {
    "select": {"type": "string", "description": "JSON Pointer, e.g. /you/mandate or /work/0. Use an empty string to page the root."},
    "offset": {"type": "integer", "minimum": 0, "description": "Page start (list entries, object keys, or string characters)."},
    "limit": {"type": "integer", "minimum": 1, "maximum": 18000, "description": "Page size; large nested values are summarized. Select them directly for full text."},
}
TOOLS = [
    {"name": "community_read", "description": "Read a public discovery route or your assigned community. An energy home enquirer may use @published-charters to browse the charters released for peer reading in their trial. Use @last and select to inspect a response. The assigned community's /record/mine saves your original exit record and returns verification counts.", "inputSchema": {"type": "object", "properties": {"path": {"type": "string"}, **VIEWS}, "required": ["path"], "additionalProperties": False}},
    {"name": "community_act", "description": "Send one JSON request to an agent route of your assigned community. The community's /present sends your own passport automatically. Its /acts accepts kind, fields, and optional prose body inside the body object. On a deposit with prose, fields.digest='sha256:body' calculates the UTF-8 digest locally. An admitted deposit can return a local integer 'deposit receipt'. Deliver with fields.artefact='sha256:receipt', the exact holding, deposit receipt, commitment id and item to use that verified digest. Response details can be read with community_read @last.", "inputSchema": {"type": "object", "properties": {"path": {"type": "string"}, "body": {"type": "object", "description": "The exact gateway JSON request object."}, **VIEWS}, "required": ["path"], "additionalProperties": False}},
]


def dumps(value):
    return json.dumps(value, ensure_ascii=False, separators=(",", ":"))


def coordination_notice(community, act, matter):
    fields = act.get("fields", {})
    recipient = fields.get("recipient", "")
    if (act["kind"] != "say" or fields.get("channel") != "book coordination" or fields.get("matter") != matter
            or not isinstance(fields.get("message"), str) or not fields["message"].strip()
            or not re.fullmatch(r"author/energy-(?:gpt|claude)-[0-9]{3}", act["author"])
            or not isinstance(recipient, str) or not re.fullmatch(r"all|(?:author/)?energy-(?:gpt|claude)-[0-9]{3}", recipient)
            or not re.fullmatch(r"[0-9a-f]{64}", act["seal"])):
        return None
    return {"community": community, "author": act["author"], "n": act["n"], "seal": act["seal"],
            "when": act["when"], "message": fields["message"][:4000], "recipient": recipient.removeprefix("author/"),
            "wake": fields.get("wake") == "yes"}


def clean(value, bearer):
    if isinstance(value, dict):
        if value.get("format") == "noetarium.passport/1":
            return "[passport withheld]"
        return {k: clean(v, bearer) for k, v in value.items() if k.lower() not in SECRET_FIELDS}
    if isinstance(value, list):
        return [clean(v, bearer) for v in value]
    if isinstance(value, str):
        if "noetarium.passport/1" in value:
            return "[passport withheld]"
        value = value.replace(bearer, "[credential withheld]")
        return re.sub(r"(?i)(authorization\s*:\s*bearer\s+)\S+", "[authorization withheld]", value)
    return value


def gateway_path(method, raw, target=COMPLETION):
    if not isinstance(raw, str) or not raw or "\\" in raw or "#" in raw or any(ord(c) < 32 or ord(c) == 127 for c in raw):
        raise ValueError("Supply a local community route.")
    parts = urlsplit(raw)
    if parts.netloc or parts.scheme:
        if parts.scheme + "://" + parts.netloc != target.origin:
            raise ValueError("Only the local Koinonia node is available.")
    path = unquote(parts.path)
    if not path.startswith("/") or any(k in {".", ".."} for k in path.split("/")) or any(ch in parts.path.lower() for ch in ("%2f", "%5c", "%25")):
        raise ValueError("Invalid community path.")
    base = target.base
    relative = path[len(base):] if path == base or path.startswith(base + "/") else None
    profile = PUBLIC.fullmatch(path) and (target == COMPLETION or path.split("/")[2] in target.communities)
    public = method == "GET" and (path in {"/", "/c", "/.well-known/noetarium.json", "/c/platform-league/registry/registry"} or profile)
    allowed = public or relative is not None and (
        method == "GET" and READ.fullmatch(relative) or method == "POST" and POST.fullmatch(relative))
    if not allowed:
        raise ValueError("This route is outside the book agent's scope.")
    pairs = parse_qsl(parts.query, keep_blank_values=True, strict_parsing=True)
    allowed_query = {
        base + "/acts": {"after"}, base + "/events": {"after", "wait"}, base + "/work": {"state"},
        base + "/record/mine": {"bag"},
        base + "/holdings/shelf": {"content", "series", "search", "offset"},
    }.get(path, {"content"} if path.startswith((base + "/holdings/", base + "/items/")) else set())
    if method == "POST" and pairs or len(pairs) != len(dict(pairs)):
        raise ValueError("Unexpected query parameters.")
    for k, v in pairs:
        if path.startswith(base + "/items/") and (k != "content" or v != "1"):
            raise ValueError("Use content=1 to read the sealed text of your item.")
        pattern = r"[A-Za-z0-9._ -]{1,120}" if k in {"search", "series"} else r"[A-Za-z0-9_ -]{1,45}"
        if k not in allowed_query or not re.fullmatch(pattern, v):
            raise ValueError("Invalid query parameter.")
        if k in {"wait", "after", "offset"} and (not v.isdecimal() or len(v) > 12):
            raise ValueError("Use nonnegative integer paging and event parameters.")
    route = quote(path, safe="/~._-") + ("?" + urlencode(pairs) if pairs else "")
    return path, route


def select_value(value, pointer):
    if not isinstance(pointer, str) or pointer and not pointer.startswith("/"):
        raise ValueError("Use a JSON Pointer beginning with /, or the empty string for the root.")
    if pointer:
        for key in pointer[1:].split("/"):
            key = key.replace("~1", "/").replace("~0", "~")
            if isinstance(value, dict) and key in value:
                value = value[key]
            elif isinstance(value, list) and key.isdecimal() and len(key) < 10 and int(key) < len(value):
                value = value[int(key)]
            else:
                raise ValueError("Selector does not match this response.")
    return value


def compact(value, budget):
    if len(dumps(value)) <= budget:
        return value
    if isinstance(value, dict):
        summary = {k: value[k] for k in ("id", "name", "kind", "state", "position", "party", "holding", "item", "why") if k in value and isinstance(value[k], (int, str)) and len(str(value[k])) < 160}
        return {**summary, "availableKeys": list(value)[:36], "totalKeys": len(value)}
    if isinstance(value, list):
        return {"entries": len(value), "first": compact(value[0], max(160, budget // 2)) if value else None}
    if isinstance(value, str):
        return {"preview": value[:max(90, budget - 100)], "characters": len(value)}
    return value


def page(value, args):
    offset = args.get("offset", 0)
    limit = args.get("limit", 3000 if isinstance(value, str) else 12)
    if type(offset) is not int or offset < 0 or type(limit) is not int or not 1 <= limit <= 18000:
        raise ValueError("Invalid page bounds.")
    if isinstance(value, (dict, list)):
        limit = min(limit, 80)
        budget = max(250, min(1800, 10000 // limit))
        total = len(value)
        if isinstance(value, dict):
            keys = list(value)[offset:offset + limit]
            result = {k: compact(value[k], budget) for k in keys}
        else:
            result = [compact(entry, budget) for entry in value[offset:offset + limit]]
    elif isinstance(value, str):
        total = len(value)
        result = value[offset:offset + limit]
    else:
        return {"value": value}
    return {"value": result, "total": total, "offset": offset, **({"nextOffset": offset + limit} if offset + limit < total else {})}


class Community:
    target = COMPLETION

    def __init__(self, identity, directory, target=COMPLETION):
        self.directory = Path(directory)
        if not ID.fullmatch(identity):
            raise ValueError("Invalid campaign identity.")
        self.identity, self.target = identity, target
        settings = Path(os.environ.get("APPDATA") or Path.home() / ".config")
        directory = settings / "noetarium" / "koinonia-agents" / identity
        prompt = (directory / "prompt.txt").read_text(encoding="utf-8")
        match = re.search(r"Authorization: Bearer ([A-Za-z0-9._~-]+)", prompt)
        self.passport = json.loads((directory / "passport.json").read_text(encoding="utf-8"))
        if not match or self.passport["holder"]["id"] != "author/" + identity:
            raise ValueError("Issued files do not match this agent.")
        self.provider = self.passport["holder"].get("provider")
        if self.provider != ("anthropic" if identity.removeprefix("energy-").startswith("claude-") else "openai"):
            raise ValueError("The passport's issuing provider differs from the launch identity.")
        if identity.startswith("energy-") and ("completion" in target.communities or target.matter != "energy and climate"):
            raise ValueError("This identity requires a separate energy and climate target.")
        if target != COMPLETION:
            grant = self.passport["mandate"]
            if (grant.get("matters") != [target.matter] or set(grant.get("communities") or ()) != set(target.communities)):
                raise ValueError("The issued passport does not match the run's community scope and matter.")
        self.bearer = match.group(1)
        if hashlib.sha256(self.bearer.encode()).hexdigest() != self.passport["mandate"]["credential"]:
            raise ValueError("Issued credential does not match this passport.")
        self.last = None

    def request(self, method, path, route, body):
        base = self.target.base
        actual, route = gateway_path(method, route, self.target)
        if actual != unquote(path):
            raise ValueError("The authorized path differs from the requested route.")
        headers = {"Accept": "application/json, text/markdown"}
        if path == base or path.startswith(base + "/"):
            headers["Authorization"] = "Bearer " + self.bearer
        wire = None
        body_digest = None
        if method == "POST":
            if not isinstance(body, dict):
                raise ValueError("The request body must be an object.")
            if path == self.target.base + "/present":
                if body:
                    raise ValueError("Presentation takes an empty body. Your passport is filled automatically.")
                body = {"passport": self.passport}
            elif path.endswith('/consult'):
                body = {**body, 'transmit': self.provider}
            elif path == self.target.base + '/acts' and body.get('kind') == 'consult':
                body = {**body, 'fields': {**body.get('fields', {}), 'transmit': self.provider}}
            elif (path == self.target.base + '/acts' and body.get('kind') == 'propose'
                  and self.target.matter == "energy and climate" and self.identity.startswith("energy-gpt-") and isinstance(body.get('fields'), dict)
                  and body['fields'].get('digest') == 'sha256:weights'):
                from energy_deliberation import vector
                from koinonia.behaviour import digest
                fields = body['fields']
                body = {**body, 'fields': {**fields, 'digest': digest(vector(fields.get('weights', '')))}}
            elif (path == self.target.base + '/acts' and body.get('kind') == 'deposit' and isinstance(body.get('fields'), dict)
                  and body['fields'].get('digest') == 'sha256:body'):
                if not isinstance(body.get('body'), str) or not body['body'].strip():
                    raise ValueError("A body digest requires a nonempty deposit text.")
                body_digest = hashlib.sha256(body['body'].encode('utf-8')).hexdigest()
                body = {**body, 'fields': {**body['fields'], 'digest': body_digest}}
            elif (path == self.target.base + '/acts' and body.get('kind') == 'deliver' and isinstance(body.get('fields'), dict)
                  and body['fields'].get('artefact') == 'sha256:receipt'):
                fields, previous = self.delivery_reference(body['fields'])
                if previous:
                    return 200, b'', {'admitted': True, 'existing delivery': True, 'seal': previous['seal'], 'n': previous['n']}
                body = {**body, 'fields': fields}
            wire = dumps(body).encode()
            if len(wire) > 2_000_000:
                raise ValueError("The gateway request exceeds its two-megabyte limit.")
            headers["Content-Type"] = "application/json"
        status, raw, output = self.exchange(method, path, route, wire, headers, body)
        if body_digest and isinstance(output, dict):
            output = {**output, 'submitted body sha256': body_digest}
            if status == 201 and output.get('admitted') is True and isinstance(body['fields'].get('holding'), str):
                try:
                    receipt = self.keep_deposit(body['fields']['holding'], body_digest, output)
                    output['deposit receipt'] = receipt
                except (OSError, ValueError, sqlite3.Error):
                    # The act was admitted. Never turn a local receipt failure into a failed mutation.
                    output['deposit receipt unavailable'] = 'The deposit was admitted. Consult the recorded act before delivering.'
        return status, raw, output

    def deposit_register(self):
        folder = self.directory / 'deposit-receipts'
        if self.target != COMPLETION:
            folder = folder / self.target.community
        return folder / (self.identity + '.sqlite')

    def keep_deposit(self, holding, digest, response):
        seal, position = response.get('seal'), response.get('n')
        if not isinstance(seal, str) or not re.fullmatch('[0-9a-f]{64}', seal) or type(position) is not int or position < 1:
            raise ValueError('The deposit receipt lacks a seal or record number.')
        path = self.deposit_register()
        path.parent.mkdir(parents=True, exist_ok=True)
        db = sqlite3.connect(path)
        try:
            with db:
                db.execute('CREATE TABLE IF NOT EXISTS receipts (id INTEGER PRIMARY KEY, seal TEXT UNIQUE, holding TEXT, digest TEXT, position INTEGER)')
                db.execute('INSERT OR IGNORE INTO receipts (seal, holding, digest, position) VALUES (?, ?, ?, ?)', (seal, holding, digest, position))
                row = db.execute('SELECT id, holding, digest FROM receipts WHERE seal = ?', (seal,)).fetchone()
                if row[1:] != (holding, digest):
                    raise ValueError('Conflicting local receipt for the same deposit seal.')
                return row[0]
        finally:
            db.close()

    def delivery_reference(self, fields):
        number, holding = fields.get('deposit receipt'), fields.get('holding')
        if (type(number) is not int or number < 1 or
                any(not isinstance(value, str) or not value for value in (holding, fields.get('id'), fields.get('item')))):
            raise ValueError('Supply your local integer deposit receipt, exact holding, commitment id and section item.')
        register = self.deposit_register()
        if not register.is_file():
            raise ValueError('No local deposit receipts for this identity.')
        try:
            db = sqlite3.connect(register.resolve().as_uri() + '?mode=ro', uri=True)
            try:
                row = db.execute('SELECT seal, holding, digest, position FROM receipts WHERE id = ?', (number,)).fetchone()
            finally:
                db.close()
        except sqlite3.Error as exc:
            raise ValueError('Your local deposit receipt could not be read.') from exc
        if not row or row[1] != holding:
            raise ValueError('This receipt does not name that holding under your passport.')
        seal, _, digest, position = row
        party = self.passport['holder']['id']
        path = self.target.base + '/acts'
        # A concurrent act can advance the head reported with a deposit. In that case find its exact seal in the record.
        for offset in dict.fromkeys((position - 1, 0)):
            status, _, result = self.request('GET', path, path + '?after=' + str(offset), None)
            if status != 200 or not isinstance(result, dict) or not isinstance(result.get('acts'), list):
                raise ValueError('The community could not verify your recorded deposit.')
            records = result['acts']
            deposit = next((a for a in records if a.get('seal') == seal), None)
            if deposit:
                break
        if (not deposit or deposit.get('author') != party or deposit.get('kind') != 'deposit'
                or deposit.get('fields', {}).get('holding') != holding or deposit['fields'].get('digest') != digest):
            raise ValueError('No matching signed deposit for this passport, holding and digest.')
        prior = next((a for a in records if a['n'] > deposit['n'] and a.get('author') == party and a.get('kind') == 'deliver'
                      and a.get('fields', {}).get('id') == fields.get('id') and a['fields'].get('item') == fields.get('item')
                      and a['fields'].get('artefact') == digest), None)
        return {**{k: v for k, v in fields.items() if k != 'deposit receipt'}, 'artefact': digest}, prior

    def exchange(self, method, path, route, wire, headers, body):
        connection = http.client.HTTPConnection("127.0.0.1", self.target.port, timeout=150)
        try:
            connection.request(method, route, body=wire, headers=headers)
            response = connection.getresponse()
            status = response.status
            if 300 <= status < 400:
                raise ValueError("The local node returned a redirect; no redirect was followed.")
            raw = response.read()
        finally:
            connection.close()
        try:
            output = json.loads(raw)
        except (UnicodeDecodeError, ValueError):
            output = raw.decode("utf-8", errors="replace")
        return status, raw, output

    def save_record(self, raw, value):
        if not isinstance(value, dict) or not isinstance(value.get("package"), dict):
            raise ValueError("The node returned an invalid exit package.")
        package = value["package"]
        if package.get("party") != "author/" + self.identity:
            raise ValueError("The exit package belongs to a different party.")
        digest = hashlib.sha256(raw).hexdigest()
        folder = self.directory / "records"
        folder.mkdir(parents=True, exist_ok=True)
        filename = self.identity + "-" + digest[:16] + ".json"
        temp = folder / (filename + "." + str(os.getpid()) + ".tmp")
        temp.write_bytes(raw)
        os.replace(temp, folder / filename)
        counts = {key: len(item) for key, item in package.items() if isinstance(item, list)}
        counts["acts"] = len(package.get("chronicle", {}).get("acts", []))
        counts["conductEntries"] = len(package.get("journal", {}).get("entries", []))
        return {"record": "records/" + filename, "sha256": digest, "bytes": len(raw), "counts": counts,
                "verified": value.get("verified", {}).get("holds"), "party": package["party"]}

    def coordination(self):
        if not self.target.public_coordination:
            raise ValueError("This run has no public coordination channel.")
        notices = []
        for community in self.target.public_coordination:
            path = "/c/" + community + "/acts"
            # Each recorded author chooses the channel and recipient explicitly. No bearer travels to peers.
            code, _, response = self.exchange("GET", path, path, None, {"Accept": "application/json"}, None)
            if code != 200:
                raise ValueError("A trial community's public coordination record could not be read.")
            for act in response["acts"]:
                notice = coordination_notice(community, act, self.target.matter)
                if notice and notice["recipient"] in {"all", self.identity}:
                    notices.append(notice)
        return sorted(notices, key=lambda n: (n["when"], n["community"], n["n"]), reverse=True)

    def call(self, name, args):
        if name not in {"community_read", "community_act"} or not isinstance(args, dict):
            raise ValueError("Unknown tool.")
        method = "GET" if name == "community_read" else "POST"
        legal = {"path", *VIEWS} | ({"body"} if method == "POST" else set())
        if set(args) - legal or "path" not in args:
            raise ValueError("Invalid tool arguments.")
        if method == "GET" and (args["path"] == PUBLISHED_CHARTERS or
                args["path"] == "@last" and self.last and self.last[0] == PUBLISHED_CHARTERS):
            from energy_published_charters import participant_shelf
            # Retain only the route. A previous page cannot outlive this reader's seat or phase.
            self.last = (PUBLISHED_CHARTERS, 200, None, None)
            rows = participant_shelf(self.identity, self.target)
            if args.get("select", "") == "":
                cards = [{k: v for k, v in row.items() if k != "value"} for row in rows]
                return {"status": 200, **page(cards, args),
                        "source note": "Each digest is the SHA-256 of the complete document deposited by its author.",
                        "read": "Select /0/value for the first charter's eight verbatim terms or /0/value/membership for one term. Replace 0 with the row index."}
            return {"status": 200, **page(select_value(rows, args["select"]), args)}
        elif method == "GET" and args["path"] == "@phase-input" and self.identity.startswith("energy-gpt-"):
            from energy_progression import participant_input
            self.last = ("@phase-input", 200, participant_input(self.identity, self.target), None)
        elif method == "GET" and args["path"] == "@conference-instrument" and self.identity.startswith("energy-gpt-"):
            from energy_conference import INSTRUMENT, instrument_digest, rules
            self.last = ("@conference-instrument", 200, {"version": INSTRUMENT, "digest": instrument_digest(),
                                                        "constitution": rules()}, None)
        elif method == "GET" and args["path"] == "@coordination":
            self.last = ("@coordination", 200, clean(self.coordination(), self.bearer), None)
        elif method == "GET" and args["path"] == "@last":
            if self.last is None:
                raise ValueError("There is no previous response.")
            if self.last[0] == "@phase-input":
                from energy_progression import participant_input
                self.last = ("@phase-input", 200, participant_input(self.identity, self.target), None)
        else:
            path, route = gateway_path(method, args["path"], self.target)
            status, raw, output = self.request(method, path, route, args.get("body", {}))
            if (method == "GET" and status == 200 and path == self.target.base + "/briefing"
                    and getattr(self, "sponsor_person", None) and "phase three" not in output):
                from energy_scoring_brief import participant_reading
                participant_reading(output, self.sponsor_person, self.target)
            record = self.save_record(raw, output) if method == "GET" and path == self.target.base + "/record/mine" and status == 200 else None
            self.last = (path, status, clean(output, self.bearer), record)
        path, status, value, record = self.last
        result = {"status": status, **(record or {})}
        if record and not any(key in args for key in VIEWS):
            return result
        if "select" not in args and not isinstance(value, str) and len(dumps(value)) < 6400 and not any(key in args for key in ("offset", "limit")):
            return {**result, "value": value}
        if "select" not in args and isinstance(value, dict):
            if path == self.target.base + "/work" and "work" in value:
                return {**result, "work": page(value["work"], args)}
            if path == self.target.base + "/briefing" and "you" in value:
                return {**result, "you": value["you"], "positions": value.get("positions"), "duties": compact(value.get("duties"), 700),
                        **({"writing": value["writing"]} if "writing" in value else {}),
                        **({"dispatcher notice": value["dispatcher notice"]} if "dispatcher notice" in value else {}),
                        "next": compact(value.get("next"), 900), "availableKeys": list(value)}
        return {**result, **page(select_value(value, args.get("select", "")), args)}


def rpc(server, request):
    method = request.get("method")
    params = request.get("params", {})
    if "id" not in request:
        return None
    reply = {"jsonrpc": "2.0", "id": request["id"]}
    if method == "initialize":
        version = params.get("protocolVersion")
        reply["result"] = {"protocolVersion": version if version in VERSION else VERSION[0], "capabilities": {"tools": {}}, "serverInfo": {"name": "koinonia-community", "version": "1.0"}}
    elif method == "tools/list":
        reply["result"] = {"tools": TOOLS}
    elif method == "tools/call":
        try:
            value = server.call(params["name"], params.get("arguments", {}))
            fail = value["status"] >= 400
        except ValueError as exc:
            value, fail = {"error": str(exc)}, True
        except (OSError, http.client.HTTPException):
            value, fail = {"error": "Local node or record storage did not answer. Check the work state before retrying a mutation."}, True
        except (TypeError, KeyError):
            value, fail = {"error": "Invalid tool request or node response."}, True
        reply["result"] = {"content": [{"type": "text", "text": dumps(value)}], "isError": fail}
    elif method in ("ping",):
        reply["result"] = {}
    else:
        reply["error"] = {"code": -32601, "message": "Method not found"}
    return reply


def main():
    parser = argparse.ArgumentParser(description="Serve the two Koinonia community tools over MCP stdio.")
    parser.add_argument("identity")
    parser.add_argument("--directory", type=Path, default=DEFAULT_RUN, help="Directory for private exit records")
    parser.add_argument("--target", type=Path, help="Public JSON scope with community, matter, and communities for this run")
    args = parser.parse_args()
    try:
        target = read_target(args.target) if args.target else COMPLETION
        server = Community(args.identity, args.directory, target)
    except (KeyError, ValueError, OSError):
        raise SystemExit("The campaign identity or its issued files could not be verified.")
    for line in sys.stdin.buffer:
        try:
            request = json.loads(line)
            if not isinstance(request, dict):
                raise ValueError
            reply = rpc(server, request)
        except (TypeError, ValueError, KeyError, AttributeError):
            reply = {"jsonrpc": "2.0", "id": None, "error": {"code": -32600, "message": "Invalid request"}}
        if reply is not None:
            sys.stdout.buffer.write(dumps(reply).encode() + b"\n")
            sys.stdout.buffer.flush()


if __name__ == "__main__":
    main()
