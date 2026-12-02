"""Read released charter terms through the participant transport on an isolated native trial."""

import asyncio
from dataclasses import replace
import json
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
from unittest.mock import patch

APP = Path(__file__).resolve().parents[3]  # applications/koinonia
sys.path[:0] = [str(APP), str(APP.parents[1]/"api/python")]
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
import energy_published_charters as shelf
from energy_manuscript import CHARTER, HOLDING, SERIES, encoded, hashed
from energy_roster import COMMUNITIES, MATTER, grant_for, roster, target_for
from koinonia import energy_ground, passports
from koinonia.dispatch.client import Community, PUBLISHED_CHARTERS
from koinonia.dispatch.transport import CampaignTransport
from koinonia.gateway import Gateway
from koinonia.node import Node
from science import communities as api


def check(name, good):
    print(json.dumps({"kind": "assert", "name": "Published charters: " + name, "ok": bool(good)}), flush=True)
    assert good, name


def denied(read):
    try:
        read()
    except ValueError as exc:
        return str(exc) == shelf.DENIED
    return False


def main():
    api.ENGINE.keep(1)
    people = [p for p in roster() if p["arm"] == "humanist" and p["replication"] == 1]
    person, neighbor = [next(p for p in people if p["community"] == h) for h in COMMUNITIES[:2]]
    who, target = person["agent"], target_for(person)
    trial, registration = "humanist-1", "f"*64
    with TemporaryDirectory() as temp:
        base = Path(temp)
        stores = base/"nodes"
        node = Node(stores/trial, url=target.origin+"/", rate=6000)
        energy_ground.found_trial(node)
        (node.folder/"book-two-founding.json").write_text(json.dumps(
            {"arm":"humanist", "replicate":1, "registration seal":registration, "scope":MATTER}))
        enrolled = [p for p in people if p["community"] == person["community"]] + [neighbor]
        home = passports.found_household(node, "author", [
            {"id":"author/"+p["agent"], "provider":"openai"} for p in enrolled], "author-fixture")
        reader_without_consult = enrolled[1]
        passes = {}
        for p in enrolled:
            grant = grant_for(p)
            if p == reader_without_consult:
                grant["kinds"].remove("consult")
            passes[p["agent"]] = passports.issue(node, home, "author", grant)
        gateway = Gateway(node)

        def post(p, route, body):
            node.tick(p["community"])
            status, row, _, _ = gateway.handle("POST", "/c/"+p["community"]+"/"+route, {},
                {"Authorization":"Bearer "+passes[p["agent"]]["credential"]}, body, "127.0.0.1")
            assert status == 201, row.get("refused")
            return row

        for p in enrolled:
            post(p, "present", {"passport":passes[p["agent"]]["passport"]})
            post(p, "acts", {"kind":"apply", "fields":{"position":"enquirer","id":"entry-"+p["agent"]}})
        release = {"registration":registration, "seal":"a"*64, "heads":{h:dict(node.session(h).head) for h in COMMUNITIES}}
        number = 0

        def deposit(p, publish=True, fields=None, **extra):
            nonlocal number
            number += 1
            payload = encoded({"publish":publish, **{k:f"Term {number} for {k}." for k in CHARTER}, **extra})
            f = {"holding":f"fixture {number}", "within":HOLDING, "kind":"document", "matter":MATTER, "series":SERIES,
                 "round":shelf.ROUND, "registration":registration, "release":release["seal"], "document":"charter",
                 "topic":"charter", "digest":hashed(payload.encode()), **(fields or {})}
            return post(p, "acts", {"kind":"deposit","fields":f,"body":payload})["seal"]

        first = deposit(person, appendix="unrequested attachment")
        second = deposit(neighbor)
        deposit(neighbor, False, membership="reserved text")
        deposit(neighbor, **{"consulted draft":second})
        deposit(neighbor, membership="")
        for fields in ({"round":"different"}, {"registration":"b"*64}, {"release":"c"*64}, {"document":"review"}):
            deposit(neighbor, fields=fields)
        auth = {"authorizedAt":"2000-01-01T00:00:00+00:00","registration":registration}
        with patch.object(shelf, "STORES", stores), patch.object(shelf, "authorization", return_value=auth), \
                patch.object(shelf, "phase_four_release", return_value=release), \
                patch.object(shelf, "current_phase", return_value=4) as phase:
            rows = shelf.participant_shelf(who, target)
            check("two homes' expressly released originals carry exact references and eight terms",
                  [r["seal"] for r in rows] == [second, first] and all(set(r["value"]) == set(CHARTER)
                  and set(r) == {"home","n","seal","author","digest","value"} for r in rows)
                  and rows[0]["author"] == neighbor["agent"] and rows[1]["author"] == who)
            check("reserved bodies, attachments, amendments, malformed charters and other rounds stay outside the view",
                  "reserved text" not in str(rows) and "unrequested attachment" not in str(rows) and len(rows) == 2)
            homes, docs, _ = shelf.home_reading(trial, people, stores, release, {})
            current = homes[neighbor["community"]][1]["state"]["holdings"]
            holding = next(h for h in current if h["id"] == "fixture 2")
            for change in ({"pending":True},{"withdrawn":True},{"visibility":"members"},{"digest":"6"*64}):
                with patch.dict(holding, change):
                    remaining = shelf.published_sources(homes, docs, release, auth["authorizedAt"])
                    assert [r["seal"] for r in remaining] == [first]
            check("a changed native digest, nonpublic, pending or withdrawn holding removes the exact source", True)
            check("the trial gateway, home target, matter and operative must all match",
                  all(denied(lambda: shelf.participant_shelf(who, wrong)) for wrong in
                      (replace(target, port=target.port+1), target_for(neighbor), replace(target,matter="the book"),
                       target_for(person,conference=True)))
                  and denied(lambda: shelf.participant_shelf("gpt-001",target)))
            check("a serving member whose presented mandate lacks consult cannot read", denied(lambda:
                  shelf.participant_shelf(reader_without_consult["agent"],target_for(reader_without_consult))))
            phase.return_value=3
            check("early phases deny the shelf", denied(lambda: shelf.participant_shelf(who,target)))
            phase.return_value=4

            async def through_transport():
                transport = CampaignTransport(base/"transport", target=target, request_window=30)
                client = Community.__new__(Community)
                client.identity,client.target,client.last=who,target,None
                transport.clients[who]=client
                async def call(path, **args):
                    out = await transport.call(who, "community_read", {"path":path, **args})
                    return out["success"], json.loads(out["contentItems"][0]["text"])
                ok, first_page = await call(PUBLISHED_CHARTERS, limit=1)
                check("the normal dynamic tool pages sorted source references without a shared-discovery receipt",
                      ok and first_page["total"]==2 and first_page["nextOffset"]==1
                      and first_page["value"][0]["seal"]==second and "publicReceipt" not in first_page)
                ok, term = await call("@last", select="/1/value/membership", offset=0, limit=6)
                check("a participant can page a specific term on a fresh authorized reading",
                      ok and term["value"]=="Term 1" and term["nextOffset"]==6)
                # A collected, deferred read must also follow later eligibility and phase changes.
                op = {"identity":who, "id":"d"*32, "key":"e"*64, "started":"synthetic", "tool":"community_read",
                      "view":{"select":"/1/value/membership","limit":6}}
                transport.store_request(op, ({"success":True},client.last,None))
                receipt = json.loads(transport.request_path(who,op["id"]).read_bytes())
                check("a deferred shelf receipt persists only its selection", "shelfView" in receipt and "response" not in receipt)
                phase.return_value=5
                closed, _ = await call("@last")
                repeated, _ = await call("@request/"+op["id"])
                check("both last page and deferred receipt lose access when phase four closes", not closed and not repeated)
                phase.return_value=4
                post(person,"acts",{"kind":"leave","fields":{"position":"enquirer","matter":MATTER}})
                departed, _ = await call("@last")
                check("a fresh home replay ends repeat access after the member leaves", not departed)
                await transport.close()
            asyncio.run(through_transport())


if __name__ == "__main__":
    main()
