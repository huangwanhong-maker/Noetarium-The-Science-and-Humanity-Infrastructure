"""Exercise the Book 2 dashboard with real folded acts and distinct subscription receipt states."""

import json
from pathlib import Path
import sys
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from energy_dashboard import COMMUNITY_RECENT_LIMIT, RECENT_LIMIT, TRIAL_RECENT_LIMIT, build_energy
from energy_roster import COMMUNITIES, MATTER, roster
from koinonia.behaviour import episode
from koinonia import passports
from koinonia.gateway import Gateway
from koinonia.node import Node
from science import communities as api


def check(name, holds):
    print(json.dumps({"kind": "assert", "name": "Book 2 dashboard: " + name, "ok": bool(holds)}))
    assert holds, name


def main():
    api.ENGINE.keep(1)
    with TemporaryDirectory() as tmp:
        base = Path(tmp)
        p = roster()[0]
        trial = f"{p['arm']}-{p['replication']}"
        url = f"http://127.0.0.1:{p['port']}/"
        run, stores = base / "turns", base / "nodes"
        planned = build_energy(run, stores)
        check("eight trial links and four Astra conveners are visible before any session starts",
              len(planned["trials"]) == 8 and sum(a["leader"] for a in planned["agents"]) == 4 and planned["status"] == "Not started"
              and {k:v["roster"] for k,v in planned["providers"].items()} == {"openai":100,"anthropic":100})
        check("missing trials expose five unavailable records and an empty activity list",
              not planned["recentActs"] and all(t["missing"] == 5 and t["communities"] ==
                  [{"id":name,"status":"missing","acts":None,"actors":None,"recentActs":[]} for name in COMMUNITIES] for t in planned["trials"]))
        store = stores / trial
        # Found ordinary fixture communities and give the observed participant its own signed passport.
        n = Node(store, name="fixture", url=url)
        n.found("notary", "commons", "keeper", [["keeper", "steward"]], [{"id": "keeper", "kind": "person"}])
        n.notary = "notary"
        for name in COMMUNITIES:
            n.found(name, "completion", "author", [["author", "principal"], ["keeper", "steward"]],
                    [{"id": "author", "kind": "person"}, {"id": "keeper", "kind": "person"}])
            act = n.act("keeper", "recognise", {"of": "notary", "level": "evidence"})
            act["conduct"] = episode("keeper", "act", route="fixture", address="local", act="recognise")
            assert n.step(name, [act])["outcomes"][0]["admitted"]
        receipt = store / "book-two-founding.json"
        data = {"arm": p["arm"], "replicate": p["replication"], "url": url, "scope": MATTER, "registry": {}}
        receipt.write_text(json.dumps(data))
        gateway = Gateway(n)
        party = "author/" + p["agent"]
        home = passports.found_household(n, "author", [{"id": party, "provider": p["provider"]}])
        issued = passports.issue(n, home, "author", {
            "operative": party, "model": p["model"], "communities": [p["community"]],
            "matters": [MATTER], "kinds": ["present", "say"],
        })
        token = issued["credential"]
        path = "/c/" + p["community"]
        for route, body in [("present", {"passport":issued["passport"]}), ("acts", {"kind":"say","fields":{"matter":MATTER,"message":"private fixture text"}})]:
            status, _, _, _ = gateway.handle("POST", f"{path}/{route}", {}, {"Authorization":"Bearer "+token}, body, "127.0.0.1")
            assert status == 201
        snapshot = build_energy(run, stores)
        check("a real presented operative and its own sealed message count separately from dispatcher receipts",
              snapshot["actors"] == 1 and snapshot["acts"] == 2 and not snapshot["turns"] and not snapshot["faults"])
        observed = snapshot["trials"][0]
        by_name = {c["id"]: c for c in observed["communities"]}
        check("per-community act and participant counts distinguish a verified quiet record",
              by_name[p["community"]] == {"id":p["community"],"status":"verified","acts":2,"actors":1,"recentActs":observed["recentActs"]}
              and all(c["status"] == "verified" and c["actors"] == c["acts"] == 0 and not c["recentActs"]
                      for name, c in by_name.items() if name != p["community"]))
        latest = snapshot["recentActs"][0]
        fp = store / "communities" / p["community"] / "hosted.json"
        public_kind = json.loads(fp.read_bytes())["record"][latest["n"]-1]["kind"]
        check("the activity links to the one-based local sealed act with only public identifying fields",
              snapshot["recentActs"] == observed["recentActs"] and set(latest) == {"agent","community","trial","n","when","kind"}
              and latest["agent"] == p["agent"] and latest["kind"] == "say" and latest["community"] == p["community"]
              and latest["trial"] == trial and latest["when"] and latest["n"] > snapshot["recentActs"][1]["n"]
              and public_kind == latest["kind"])
        different_home = next(name for name in COMMUNITIES if name != p["community"])
        rehomed = build_energy(run, stores, people=[{**p, "community": different_home}])["agents"][0]
        check("the latest agent act uses its sealed community even when the roster shows another home",
              rehomed["home"] == different_home and rehomed["lastAct"] == "say" and rehomed["latestAct"] == latest)
        target = run / "community-1" / p["agent"] / "turn.json"
        target.parent.mkdir(parents=True)
        entry = {"agent":p["agent"], "provider":p["provider"], "community":p["community"], "node":url.rstrip("/"), "submitted":"first"}
        for state in ("submitted","needs reconciliation","completed"):
            entry.update(state=state, ended="last" if state == "completed" else "", session={"model":"fixture"} if state == "completed" else None)
            target.write_text(json.dumps(entry))
            d=build_energy(run,stores)
            assert d["turns"] == {state:1} and d["acts"] == 2
        check("completed, submitted and unresolved outcomes are explicitly distinguished, and no private text is returned",
              token not in json.dumps(d) and "private fixture text" not in json.dumps(d))
        entry["node"] = "http://127.0.0.1:9230"
        target.write_text(json.dumps(entry))
        d=build_energy(run,stores)
        check("a receipt for another book cannot inflate activity", d["invalidReceipts"] == 1 and not d["turns"])
        snapshot = json.loads(fp.read_bytes())
        # Extend the real fixture through the chronological fold to check the activity bounds and timestamp ties.
        extended = snapshot["record"] + [snapshot["record"][-1]] * RECENT_LIMIT
        folded = api.run(snapshot["constitution"], [], extended)
        assert folded["head"]["size"] == len(extended)
        fp.write_text(json.dumps({**snapshot,"record":extended,"seals":folded["seals"]}))
        busy = build_energy(run, stores)
        check("recent activity keeps the latest actual acts and preserves total counts beyond both display limits",
              len(busy["recentActs"]) == RECENT_LIMIT and len(busy["trials"][0]["recentActs"]) == TRIAL_RECENT_LIMIT
              and [a["n"] for a in busy["recentActs"]] == list(range(len(extended), len(extended)-RECENT_LIMIT, -1))
              and busy["acts"] == 2 + RECENT_LIMIT)
        busy_community = next(c for c in busy["trials"][0]["communities"] if c["id"] == p["community"])
        check("a community keeps its three latest seal numbers in descending local order",
              busy_community["recentActs"] == busy["recentActs"][:COMMUNITY_RECENT_LIMIT]
              and busy["agents"][0]["latestAct"] == busy_community["recentActs"][0])
        snapshot["record"][-1]["fields"]["message"] = "altered"
        fp.write_text(json.dumps(snapshot))
        d = build_energy(run,stores)
        check("an altered chronicle reports a verification fault and contributes zero verified acts", d["acts"] == 0 and d["faults"] == 2)
        broken = next(c for c in d["trials"][0]["communities"] if c["id"] == p["community"])
        check("failed replay contributes no activity or invented zero counters",
              broken == {"id":p["community"],"status":"unverified","acts":None,"actors":None,"recentActs":[]} and not d["recentActs"])
        data["arm"] = "another-trial"
        receipt.write_text(json.dumps(data))
        unavailable = build_energy(run, stores)["trials"][0]
        check("a founding identity mismatch marks all its community records unverified",
              unavailable["faults"] == 1 and all(c["status"] == "unverified" and c["acts"] is None for c in unavailable["communities"]))


if __name__ == "__main__":
    main()
