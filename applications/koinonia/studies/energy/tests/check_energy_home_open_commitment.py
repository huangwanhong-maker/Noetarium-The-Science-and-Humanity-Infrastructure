"""A member's own undelivered opening report on a disposable native work board."""

from datetime import datetime, timezone
from hashlib import sha256
import json
from pathlib import Path
import shutil
import sys
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
import energy_home_open_commitment as follow
from energy_roster import MATTER, grant_for, household_for, roster, target_for
from issue_energy import grant_id
from koinonia import energy_ground, passports
from koinonia.gateway import Gateway
from koinonia.node import Node
from science import communities as api


def check(label, condition):
    print(json.dumps({"kind": "assert", "name": label, "ok": bool(condition)}), flush=True)
    assert condition, label


def main():
    trial, home, agent = "humanist-2", "energy-island-commons", "energy-gpt-121"
    people = [p for p in roster() if f"{p['arm']}-{p['replication']}" == trial and p["community"] == home]
    owner = next(p for p in people if p["agent"] == agent)
    peer = next(p for p in people if p != owner)
    registration = "f" * 64
    api.ENGINE.keep(1)
    with TemporaryDirectory() as temp:
        root = Path(temp)
        live = Node(root / "original" / trial, url=target_for(owner).origin + "/", rate=6000)
        energy_ground.found_trial(live)
        grants = {}
        def act(node, person, kind, fields, body=None):
            node.tick(home)
            grant = grants[person["agent"]]
            url = f"/c/{home}/" + ("present" if kind == "present" else "acts")
            data = {"passport": grant["passport"]} if kind == "present" else {"kind": kind, "fields": fields}
            if body is not None:
                data["body"] = body
            status, out, _, _ = Gateway(node).handle("POST", url, {}, {"Authorization": "Bearer " + grant["credential"]},
                                                     data, "127.0.0.1")
            assert status == 201, (kind, status, out.get("refused"))
            return {k: out[k] for k in ("n", "seal") if k in out}
        for household in {household_for(p) for p in people}:
            group = [p for p in people if household_for(p) == household]
            passports.found_household(live, "author", [{"id": "author/" + p["agent"], "provider": "openai"} for p in group], household)
            for p in group:
                grants[p["agent"]] = passports.issue(live, household, "author", {**grant_for(p), "id": grant_id(p)})
                act(live, p, "present", {})
                act(live, p, "apply", {"id": "member-" + p["agent"], "position": "enquirer", "matter": MATTER})

        ident, item = agent + "-opening-agenda", "opening-agenda"
        report = "The opening agenda records the member's own coordination question."
        digest = sha256(report.encode()).hexdigest()
        take = act(live, owner, "commit", {"id": ident, "item": item, "matter": MATTER})
        deposited = act(live, owner, "deposit", {"holding": ident + "-report", "within": "coordination reports",
                        "kind": "document", "matter": MATTER, "digest": digest}, report)
        raw, _ = follow.snapshot(live.folder.parent, trial, home, {})
        n = next(i for i, a in enumerate(raw["record"], 1) if a["kind"] == "request" and a["fields"]["id"] == item)
        entry = {"format": follow.FORMAT, "registration": registration, "preparedAt": datetime.now(timezone.utc).isoformat(),
                 "trial": trial, "home": home, "agent": agent, "request": {"n": n, "seal": raw["seals"][n-1]},
                 "taking": take, "deposit": deposited, "cutoff": deposited}
        path = root / "opening-commitment-followup.json"
        def planned(stores=None, cache=None):
            return follow.jobs(trial, people, stores or live.folder.parent, registration, cache or {}, index=path)
        check("opening commitment needs a prospective administrative index", not planned())
        for field, bad in (("agent", peer["agent"]), ("cutoff", {"n": deposited["n"], "seal": "0"*64}),
                           ("taking", deposited), ("registration", "c"*64), ("preparedAt", "2001-01-01T00:00:00+00:00")):
            path.write_text(json.dumps({**entry, field: bad}), encoding="utf-8")
            check("opening commitment rejects a substituted " + field, not planned())
        path.write_text(json.dumps(entry), encoding="utf-8")
        options = planned()
        check("a signed taking and matching report reach only the owner once", len(options) == 1 and options[0][0] == owner
              and options[0][1]["one opportunity"] and digest in options[0][1]["prompt"])
        key = options[0][1]["key"]
        check("past delivery turns close this offer even without a delivery", not planned(cache={"delivered_tasks": {(agent, key)}})
              and not planned(cache={"delivered_tasks": {(agent, "deliver-" + ident)}}))

        for action in ("deliver", "release", "leave", "addressed notice"):
            stores = root / action
            shutil.copytree(live.folder, stores / trial)
            branch = Node(stores / trial, url=target_for(owner).origin + "/", rate=6000)
            if action == "deliver":
                act(branch, owner, action, {"id": ident, "item": item, "holding": ident + "-report", "artefact": digest, "matter": MATTER})
            elif action == "release":
                energy_ground.act(branch, home, "author", action, {"id": ident, "matter": MATTER})
            elif action == "leave":
                act(branch, owner, action, {"position": "all", "matter": MATTER})
            else:
                act(branch, peer, "say", {"channel": "book coordination", "matter": MATTER, "recipient": agent, "wake": "yes",
                    "message": "You may deliver or leave open your own earlier taking " + ident})
            check("native " + action + " suppresses the indexed opening invitation", not planned(stores))


if __name__ == "__main__":
    main()
