"""Book 2 roster, transport, credentials and replay checks. No provider or live community is contacted."""

import asyncio
from collections import Counter
from dataclasses import asdict
import hashlib
import json
import os
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
import book_agents
import dispatch_energy as dispatch
import issue_energy as issuance
from energy_roster import (ARMS, COMMUNITIES, CONFERENCE, EXPERIMENT, HOUSEHOLD, MATTER, SUPPLEMENTAL_HOUSEHOLD,
                          grant_for, household_for, onboarding, original_roster, roster, roster_amendment, target_for)
from koinonia.dispatch.client import Community, DispatchTarget, gateway_path


def check(name, ok):
    print(json.dumps({"kind": "assert", "name": "energy dispatch: " + name, "ok": bool(ok)}))
    assert ok, name


def refused(fn):
    try:
        fn()
    except ValueError:
        return True
    return False


people = roster()
check("all 200 active participants use one subscription and have distinct identities",
      len({p["agent"] for p in people}) == len(people) == 200
      and Counter(p["provider"] for p in people) == {"openai": 200})
original = original_roster()
check("the original 100 OpenAI participants retain their assignments and exact signed scope",
      json.loads((EXPERIMENT / "roster.json").read_bytes()) == original
      and [q for q in people if "predecessor" not in q] == [q for q in original if q["provider"] == "openai"]
      and all("propose" not in grant_for(q)["kinds"] and household_for(q) == HOUSEHOLD for q in original))
changes = roster_amendment()
check("the published amendment reproduces the original roster digest and every successor",
      changes == json.loads((EXPERIMENT / "roster-amendment.json").read_bytes()))
old_by_name = {q["agent"]: q for q in original}
check("each retired assignment has one new principal-issued identity at the same home and position",
      len(changes["replacements"]) == 100 and len({e["predecessor"] for e in changes["replacements"]}) == 100
      and all(all(q[k] == old_by_name[q["predecessor"]][k] for k in ("port", "role", "community", "convener", "arm", "replication"))
              and household_for(q) == SUPPLEMENTAL_HOUSEHOLD and {"propose", "request"} <= set(grant_for(q)["kinds"])
              for q in people if "predecessor" in q))
check("every arm contains two separate five-community replications with the active provider",
      all(len({p["port"] for p in people if p["arm"] == arm}) == 2
          and all(Counter(p["community"] for p in people if p["arm"] == arm and p["replication"] == rep)
                  == dict.fromkeys(COMMUNITIES, 5) for rep in (1, 2))
          and Counter(p["provider"] for p in people if p["arm"] == arm) == {"openai": 50}
          for arm in ARMS) and len({p["port"] for p in people}) == 8)
leaders = [p for p in people if p["model"] == "gpt-6.2-astra"]
check("one Astra Ultra in each arm is mandated to convene and coordinate on record",
      len(leaders) == 4 and set(p["arm"] for p in leaders) == set(ARMS)
      and all(p["convener"] and p["role"] == "steward" and p["effort"] == "ultra"
              and "first admitted community message" in onboarding(p, target_for(p))
              and {"request", "answer", "accept", "assign", "admit"} <= set(grant_for(p)["kinds"]) for p in leaders))
p = leaders[0]
t = target_for(p)
check("every ordinary mandate excludes first-book destinations and permits early participation",
      all(grant_for(q)["matters"] == [MATTER] and grant_for(q)["communities"] == list(target_for(q).communities)
          and (q["convener"] or len(target_for(q).communities) == 2)
          and {"present", "apply", "say", "commit", "deposit", "deliver"} <= set(grant_for(q)["kinds"])
          and "completion" not in onboarding(q, target_for(q)) for q in people))
check("private routes can only target the assigned community and trial origin",
      gateway_path("POST", t.origin + t.base + "/present", t) == (t.base + "/present", t.base + "/present")
          and all(refused(lambda route=route: gateway_path("GET", route, t)) for route in
              ["/c/completion/profile", "/c/completion/work", "/c/" + CONFERENCE + "/acts",
               "http://127.0.0.1:9230" + t.base + "/head", "https://example.com" + t.base + "/head"]))

with TemporaryDirectory() as tmp, patch.dict(os.environ, {"APPDATA": tmp}):
    under = book_agents.settings()
    under.mkdir(parents=True)
    token = "test-token-only"
    def issued(person, origin):
        g = grant_for(person)
        return {"admitted": True, "mandate": issuance.grant_id(person), "credential": token, "passport": {
            "issuer": {"community": household_for(person), "node": origin + "/"},
            "holder": {"id": g["operative"], "controller": "author", "provider": g["provider"], "model": g["model"]},
            "mandate": {**g, "principal": "author", "holder": g["operative"], "id": issuance.grant_id(person),
                        "credential": hashlib.sha256(token.encode()).hexdigest()}}}
    response = issued(p, t.origin)
    issuance.save_issued(p, response, under)
    broker = Community(p["agent"], Path(tmp) / "logs", t)
    check("the issuer stores a coherent pair and never exposes the bearer in the model's prompt",
          dispatch.private_preflight(p, under, t)["mandate"]["id"] == issuance.grant_id(p)
          and token not in onboarding(p, t) and broker.bearer == token
          and refused(lambda: issuance.save_issued(p, response, under)))
    check("reusing the Book 1 broker or a bearer validated against a different URL is refused",
          refused(lambda: Community(p["agent"], under))
          and refused(lambda: broker.request("GET", t.base + "/head", "/c/completion/head", None)))
    with patch.object(broker, "exchange", return_value=(201, b"", {"admitted": True})) as send:
        broker.call("community_act", {"path": t.base + "/present", "body": {}})
        call = send.call_args.args
        check("presentation carries the matched passport and bearer on the scoped POST",
              call[2] == t.base + "/present" and call[4]["Authorization"] == "Bearer " + token
              and json.loads(call[3])["passport"] == response["passport"])
    a = {"n": 5, "when": "2026-11-28", "seal": "a" * 64, "kind": "say", "author": "author/" + p["agent"],
         "fields": {"channel": "book coordination", "matter": MATTER, "recipient": "all", "message": "Please contribute a question."}}
    other = {**a, "fields": {**a["fields"], "channel": "another channel", "message": "not shared"}}
    def public_exchange(method, path, route, wire, headers, body):
        assert method == "GET" and "Authorization" not in headers and path.split("/")[2] in COMMUNITIES and path.endswith("/acts")
        return 200, b"", {"acts": [a, other] if COMMUNITIES[0] in path else []}
    with patch.object(broker, "exchange", public_exchange):
        notices = broker.call("community_read", {"path": "@coordination"})["value"]
        check("cross-community coordination exposes only explicitly published messages and uses no peer bearer",
              len(notices) == 1 and notices[0]["message"] == a["fields"]["message"]
              and refused(lambda: broker.call("community_act", {"path": "/c/" + COMMUNITIES[-1] + "/present", "body": {}})))
    corrupted = issued(people[1], target_for(people[1]).origin)
    corrupted["passport"]["mandate"]["communities"].append("completion")
    check("an overbroad one-time issuer reply writes no credential files",
          refused(lambda: issuance.save_issued(people[1], corrupted, under)) and not (under / people[1]["agent"]).exists())
    run = Path(tmp) / "round"
    run.mkdir()
    folder = run / p["agent"]
    folder.mkdir()
    (folder / "turn.json").write_text('{"state":"submitted"}')
    check("interrupted submissions cannot be repeated by restarting the same round",
          refused(lambda: asyncio.run(dispatch.run_one(p, run, False))))
    (folder / "turn.json").write_text('{"state":"completed"}')
    asyncio.run(dispatch.run_one(p, run, False))
    check("completed turns are skipped before any provider or node request", True)
    dispatched = []
    async def mock_one(person, *args):
        dispatched.append(person)
    with patch.object(dispatch, "run_one", mock_one):
        asyncio.run(dispatch.dispatch(people, run, 4, False))
    check("the actual ordering puts the four Astra conductors first",
          len(dispatched) == 200 and [q["agent"] for q in dispatched[:4]] == [q["agent"] for q in leaders])
    check("non-convener opening turns alternate among separate trial gateways",
          len({q["port"] for q in dispatched[8:16]}) == 8)
    recipient = next(x for x in people if x["port"] == p["port"] and "predecessor" in x)
    another_trial = next(x for x in people if x["port"] != p["port"])
    def message(sender, to, seal, wake=True):
        return {**a, "author": "author/" + sender["agent"], "seal": seal * 64,
                "fields": {**a["fields"], "recipient": to, "wake": "yes" if wake else "no"}}
    records = [message(p, recipient["agent"], "a"), message(p, "all", "b"), message(p, recipient["agent"], "c", False),
               message(another_trial, recipient["agent"], "d"), message(recipient, recipient["agent"], "e"),
               message(p, recipient["predecessor"], "f")]
    def act_stream(target, path):
        return {"acts": records if target.port == p["port"] and path == "/c/" + p["community"] + "/acts" else []}
    initial = run / recipient["agent"]
    initial.mkdir()
    (initial / "turn.json").write_text('{"state":"completed"}')
    resumed = []
    async def consume(person, signal, conference, notice):
        receipts = signal / person["agent"]
        receipts.mkdir()
        resumed.append(notice["seal"])
        (receipts / "turn.json").write_text('{"state":"submitted"}')
    with patch.object(dispatch, "read_node", act_stream), patch.object(dispatch, "ROOT", Path(tmp)):
        expected = dispatch.addressed_requests([recipient])
        check("only the same-trial convener's fresh invitation reaches the successor",
              len(expected) == 1 and expected[0][0] == recipient and expected[0][1]["seal"] == "a" * 64
              and not dispatch.addressed_requests([p]))
        with patch.object(dispatch, "run_one", consume):
            asyncio.run(dispatch.follow_once([recipient], run, False, 4))
            stats = asyncio.run(dispatch.follow_once([recipient], run, False, 4))
        check("a restart deduplicates the source community and admitted act seal, including an uncertain submission",
              resumed == ["a" * 64] and stats == {"submitted": 1})

# A recovery turn has its own receipt. It cannot replace a turn whose mutation might have landed.
with TemporaryDirectory() as tmp:
    root = Path(tmp)
    opening = root / "community-1" / p["agent"]
    opening.mkdir(parents=True)
    original = {"agent": p["agent"], "provider": p["provider"], "node": t.origin, "community": t.community,
                "state": "completed", "session": {"thread": "fixture"}, "acts": [],
                "submitted": "2026-11-29T00:00:00+00:00", "ended": "2026-11-29T00:00:10+00:00"}
    receipt = opening / "turn.json"
    receipt.write_text(json.dumps(original))
    log = opening / "io-log" / (p["agent"] + ".jsonl")
    log.parent.mkdir()
    at = "2026-11-29T00:00:02+00:00"
    denied = {"at": at, "method": "POST", "path": t.base + "/present", "status": 429,
              "admitted": False, "authenticated": True, "directContact": True}
    cached = {"at": at, "event": "shared-public-response", "directContact": False, "authenticated": False}
    def log_rows(*rows):
        log.write_text("".join(json.dumps(row) + "\n" for row in rows))
    def candidates(round_number=2):
        return dispatch.limited_presentations([p], round_number, root)
    chronicle = {"head": {"size": 1}, "acts": [{"n": 1, "author": "founder"}]}
    with patch.object(dispatch, "read_node", return_value=chronicle) as fetch:
        log_rows({"at": at, "method": "GET"}, denied, cached, denied)
        check("only explicit rate-limited presentations with an empty completed opening turn are eligible",
              candidates() == [p] and fetch.call_args.args == (t, t.base + "/acts"))
        for changed in ({"status": None}, {"status": 201}, {"admitted": None}, {"method": "OTHER"},
                        {"path": t.base + "/acts"}, {"authenticated": False}, {"directContact": False},
                        {"at": "2026-11-29T01:00:00+00:00"}):
            log_rows(denied, {**denied, **changed})
            assert not candidates()
        log_rows(cached)
        check("unknown or successful writes, out-of-window logs and a missing refusal exclude recovery", not candidates())
        log_rows(denied)
        log.write_text(log.read_text() + "{truncated")
        assert not candidates()
        log_rows(denied)
        marker = opening / "request-state" / p["agent"] / "operation.inflight"
        marker.parent.mkdir(parents=True)
        marker.touch()
        check("an incomplete request marker or log prevents recovery", not candidates())
        marker.unlink()
        for changes in ({"state": "needs reconciliation"}, {"acts": [{"n": 2}]}, {"node": "http://127.0.0.1:9230"},
                        {"session": None}, {"provider": "other"}):
            receipt.write_text(json.dumps({**original, **changes}))
            assert not candidates()
        receipt.write_text(json.dumps(original))
        chronicle["acts"][0]["author"] = "author/" + p["agent"]
        check("an admitted home act prevents a second turn even if the opening receipt missed it", not candidates())
        chronicle["acts"][0]["author"] = "founder"
        chronicle["head"]["size"] = 2
        check("a partial public chronicle cannot authorize a retry", refused(candidates))
        chronicle["head"]["size"] = 1
        again = root / "community-2" / p["agent"]
        again.mkdir(parents=True)
        (again / "turn.json").write_text(json.dumps({**original, "state": "submitted"}))
        check("a pending second-round submission blocks the same and later rounds", not candidates() and not candidates(3))
        (again / "turn.json").write_text(json.dumps(original))
        new_log = again / "io-log" / log.name
        new_log.parent.mkdir()
        new_log.write_bytes(log.read_bytes())
        check("another explicitly completed refusal needs a distinct later round", not candidates() and candidates(3) == [p])
        elsewhere = root / "notices" / "one-request" / p["agent"] / "turn.json"
        elsewhere.parent.mkdir(parents=True)
        elsewhere.write_text(json.dumps({**original, "state": "needs reconciliation"}))
        check("an outstanding notice turn prevents recovery even under a fresh round number", not candidates(3))

    concurrent_ports = set()
    peak = []
    async def run_fixture(person, *args):
        port = person["port"]
        assert port not in concurrent_ports
        concurrent_ports.add(port)
        peak.append(len(concurrent_ports))
        await asyncio.sleep(0)
        concurrent_ports.remove(port)
    same_trial = [q for q in people if q["port"] == p["port"]][:2]
    other_port = next(q for q in people if q["port"] != p["port"] and not q["convener"])
    with patch.object(dispatch, "run_one", run_fixture):
        asyncio.run(dispatch.dispatch([*same_trial, other_port], root, 4, False, serial_per_trial=True))
    check("recovery serializes turns at each trial gate while allowing independent trials to proceed", max(peak) == 2)

# Replay both local households under the actual gateway, without contacting a real node or subscription.
from urllib.parse import parse_qsl, urlsplit
from prepare_energy_ground import prepare
from koinonia import passports
from koinonia.gateway import Gateway
from koinonia.node import Node
from science import communities as api

api.ENGINE.keep(1)
with TemporaryDirectory() as tmp, patch.dict(os.environ, {"APPDATA": tmp}):
    root = Path(tmp)
    under = book_agents.settings()
    under.mkdir(parents=True)
    store = root / "trial"
    prepare(store, t.origin + "/")
    node = Node(store, name="energy-climate-trial", url=t.origin + "/")
    gateway = Gateway(node)
    prior = [q for q in original_roster() if q["port"] == t.port]
    returning = [q for q in people if q["port"] == t.port and "predecessor" not in q]
    replacements = [q for q in people if q["port"] == t.port and "predecessor" in q]
    passports.found_household(node, "author", [{"id": "author/" + q["agent"], "provider": q["provider"]} for q in prior], HOUSEHOLD)

    def exchange(method, route, body=None, credential=None):
        path = urlsplit(route)
        headers = {"Authorization": "Bearer " + credential} if credential else {}
        status, value, _, _ = gateway.handle(method, path.path, dict(parse_qsl(path.query)), headers, body, "127.0.0.1")
        assert status in (200, 201), status
        return value

    def post_local(target, path, body, credential=None):
        if path == "/api/node/households":
            return {"founded": passports.found_household(node, body["person"], body["operatives"], body["name"])}
        if path == "/api/node/principal":
            return {"credential": passports.principal_credential(node, body["home"], body["person"])}
        return exchange("POST", path, body, credential)

    with (patch.object(issuance, "verify_node"), patch.object(issuance, "trial_store", return_value=store),
          patch.object(issuance, "post", post_local),
          patch.object(issuance, "read_node", side_effect=lambda target, route: exchange("GET", route))):
        check("a partial immutable household is refused before founding it",
              refused(lambda: issuance.issue_trial(replacements[:1], under)) and SUPPLEMENTAL_HOUSEHOLD not in node.communities)
        check("the existing 25-member household issues only its active original operatives",
              issuance.issue_trial(returning, under) == len(returning) and all(not (under / q["agent"]).exists()
                  for q in prior if q["provider"] == "anthropic"))
        check("a fresh supplemental household issues all successors and a retry issues none",
              issuance.issue_trial(replacements, under) == len(replacements)
              and issuance.issue_trial(replacements, under) == issuance.issue_trial(returning, under) == 0)
        first = replacements[0]
        peer = Community(first["agent"], root / "logs", target_for(first))
        accepted = exchange("POST", target_for(first).base + "/present", {"passport": peer.passport}, peer.bearer)
        check("the real trial home admits the successor through its existing recognised notary",
              accepted["admitted"] and accepted["party"] == "author/" + first["agent"]
              and peer.passport["issuer"]["community"] == SUPPLEMENTAL_HOUSEHOLD)
api.ENGINE.keep(0)
