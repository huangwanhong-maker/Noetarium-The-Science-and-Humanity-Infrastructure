"""Book 2 public founding, actual office authority and the registered opening evidence in an isolated node."""

import json
import hashlib
from pathlib import Path
import sys
import tempfile

APP = Path(__file__).resolve().parents[3]  # applications/koinonia
ROOT = APP.parents[1]
sys.path[:0] = [str(APP), str(ROOT / "api/python")]
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401

import prepare_energy_ground as setup
from koinonia import energy_ground as ground, passports
from koinonia.gateway import Gateway
from koinonia.node import Node
from science import communities as api


def check(name, condition):
    print(json.dumps({"kind": "assert", "name": "Book 2: " + name, "ok": bool(condition)}))
    assert condition, name


def post(gateway, community, route, body, token):
    status, result, _, _ = gateway.handle("POST", f"/c/{community}/{route}", {}, {"Authorization": "Bearer " + token}, body, "127.0.0.1")
    assert status == 201, (status, result.get("reason") or result.get("refused") or result.get("error"))
    return result


def test():
    api.ENGINE.keep(1)
    local = "energy-grid-guild"
    port = "http://127.0.0.1:19341/"
    with tempfile.TemporaryDirectory() as tmp:
        store = Path(tmp) / "trial"
        built = setup.prepare(store, port)
        check("five standing and witnessed founding listings and a separate platform league", built["registered at founding"] == 5
              and set(built["founding"]) == {ground.LEAGUE, *ground.COMMUNITIES})
        check("a second preparation reproduces the same founding and creates no new records", setup.prepare(store, port) == built)
        n = Node(store, name="energy-climate-trial", url=port)
        g = Gateway(n)
        for cid in ground.COMMUNITIES:
            board = n.session(cid).work()["work"]
            assert len(board) == 1 and board[0]["id"] == "opening-agenda" and board[0]["state"] == "open"
        check("five posted opening tasks are open on witnessed Book 2 communities", True)
        check("phase four conference has a proposed constitution and zero recorded acts", ground.CONFERENCE not in n.communities)
        home = passports.found_household(n, "author", [{"id": "author/energy-test", "provider": "openai"}], name="author-household-energy")
        principal = passports.principal_credential(n, home, "author")
        data = {"operative": "author/energy-test", "model": "fixture", "kinds": ["present", "apply", "request", "commit", "say"],
                "matters": [ground.MATTER], "communities": [local, ground.CONFERENCE]}
        issue, info, _, _ = g.handle("POST", f"/c/{home}/passports", {}, {"Authorization": "Bearer " + principal}, data, "127.0.0.1")
        assert issue == 201
        token = info["credential"]
        post(g, local, "present", {"passport": info["passport"]}, token)
        post(g, local, "acts", {"kind": "apply", "fields": {"position": "enquirer", "id": "first-seat"}}, token)
        post(g, local, "acts", {"kind": "commit", "fields": {"item": "opening-agenda", "id": "my-agenda", "matter": ground.MATTER}}, token)
        post(g, local, "acts", {"kind": "request", "fields": {"work": "coordination", "id": "agent-commission", "matter": ground.MATTER,
                                                              "spec": "coordination remit"}}, token)
        check("a real scoped passport can present, enter as enquirer, take opening work and commission work as a convener",
              {w["id"] for w in n.session(local).work()["work"]} == {"opening-agenda", "agent-commission"})
        s, _, _, _ = g.handle("POST", "/c/energy-island-commons/present", {}, {"Authorization": "Bearer " + token},
                              {"passport": info["passport"]}, "127.0.0.1")
        check("a community outside the passport scope cannot admit that passport", s != 201)
        check("authentic new participant acts preserve the six verified founding prefixes", setup.verify(store, port) == built)
        c = ground.conference_template()
        work = c["work"]["kinds"]["section"]
        check("a proposed provision needs an actual steward check, another provider's adoption and stewardship acceptance",
              work["review"]["by"] == "another provider" and work["review"]["accepts"] == ["adopt"]
              and work["deliverable"]["checked by"] == work["accepted by"] == "steward"
              and all(entry["spec"] in c["holdings"] for entry in ground.review_packet()["conference"]["work"]))
        league_file = store / "communities" / ground.LEAGUE / "hosted.json"
        league = json.loads(league_file.read_bytes())
        league["content"]["registry"][local + " founding listing"] += " "
        league_file.write_text(json.dumps(league), encoding="utf-8")
        try:
            setup.verify(store, port)
        except ValueError:
            check("a mutation of the listed document is detected even when its cached receipt says current", True)
        else:
            raise AssertionError("accepted altered listing bytes")

        release = Path(tmp) / "phase-one"
        release.mkdir()
        raw = (setup.DESIGN / "common-evidence.json").read_bytes()
        record = json.loads(raw)
        plan = json.loads((setup.DESIGN / "protocol.json").read_bytes())
        reg = json.loads((setup.DESIGN / "registration.json").read_bytes())
        envelope = {"format": "noetarium.energy-discovery/1", "arm": "humanist", "replicate": 1,
                    "shelf sha256": hashlib.sha256(raw).hexdigest(), "registration seal": reg["seal"], "release phase": 1,
                    "cutoff": plan["design"]["t0"], "common evidence": [*record["indicators"], record["flood risk"], *record["COP records"]],
                    "history records": []}
        for ident in ground.COMMUNITIES:
            (release / (ident + ".json")).write_text(json.dumps({**envelope, "community": ident}), encoding="utf-8")
        projected = setup.public_shelf(release, "humanist", 1)
        check("the public shelf carries the registered Grade A cards without a trial assignment or historical acts",
              "arm" not in projected and "replicate" not in projected and "history records" not in projected
              and projected["common evidence"] == envelope["common evidence"])
        changed = release / (local + ".json")
        for update in [{"history records": ["fixture only"]}, {"arm": "fixed-weights"}, {"common evidence": []}, {"release phase": 2}]:
            changed.write_text(json.dumps({**envelope, "community": local, **update}), encoding="utf-8")
            try:
                setup.public_shelf(release, "humanist", 1)
            except ValueError:
                continue
            raise AssertionError("accepted a changed opening release")
        check("a later-phase package, trial swap, altered common shelf or unexpected history prevents opening", True)


if __name__ == "__main__":
    test()
