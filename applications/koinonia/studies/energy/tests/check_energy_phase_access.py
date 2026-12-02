"""Synthetic phase-two custody, real community replay, and denial across all eight trials."""
from copy import deepcopy
import hashlib
import json
from pathlib import Path
import secrets
import sys
from tempfile import TemporaryDirectory
from unittest.mock import patch

APP = Path(__file__).resolve().parents[3]  # applications/koinonia
sys.path.insert(0, str(APP))
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
from koinonia import energy_phase_access as phase
from koinonia.node import Node
from koinonia.behaviour import episode
from science import archive, communities as api


def write(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(data, ensure_ascii=False), encoding="utf-8")


def check(name, condition):
    print(json.dumps({"kind": "assert", "name": "Energy phase access: " + name, "ok": bool(condition)}))
    assert condition, name


def denied(call):
    try:
        call()
    except phase.PhaseUnavailable:
        return True
    return False


def main():
    api.ENGINE.keep(1)
    with TemporaryDirectory() as temp:
        root = Path(temp)
        study = root / "study"
        # The public plan and allocation contain no historical inputs. All test evidence is invented here.
        for file in ("protocol.json", "registration.json"):
            study.mkdir(exist_ok=True)
            (study / file).write_bytes((phase.STUDY / file).read_bytes())
        reg = phase.document(study / "registration.json")["seal"]
        cutoff = phase.document(study / "protocol.json")["design"]["t0"]
        histories = {h: [{"id": h + "-one", "date": "2020-02-03", "source": "Constructed test minute",
                          "grade": "B", "text": "Synthetic source for " + h}] for h in phase.COMMUNITIES}
        write(study / "discovery-histories.json", {"cutoff": cutoff, "histories": histories})
        write(root / "scorer" / "confirmation.json", {"text": "unreleased synthetic marker"})
        write(root / "scorer" / "post-cutoff.json", {"text": "unreleased synthetic marker"})
        base = root / "sample"
        node = Node(base, name="fixture", url="http://127.0.0.1:9899/")
        refs = {}
        vectors = {}
        for i, home in enumerate(phase.COMMUNITIES):
            vectors[home] = {"protection": i + 1, "continuity": 3}
            node.found(home, "commons", "keeper", [["keeper", "steward"]], [{"id": "keeper", "kind": "person"}])
            a = node.act("keeper", "say", {"message": "Combined synthetic declaration",
                                         "digest": phase.digest(vectors[home])})
            a["conduct"] = episode("keeper", "act", route="fixture", address="local")
            outcome = node.step(home, [a])
            assert outcome["outcomes"][0]["admitted"]
            hosted = phase.document(base / "communities" / home / "hosted.json")
            n = len(hosted["record"])
            refs[home] = ({"size": n, "root": node.session(home).head["root"]},
                          {"n": n, "seal": hosted["seals"][-1]})
        reads = []
        real_document = phase.document

        def observed(path):
            reads.append(path)
            assert (root / "scorer") not in path.parents
            return real_document(path)

        fixtures = {}
        for arm in phase.ARMS:
            for replica in (1, 2):
                trial = f"{arm}-{replica}"
                part = root / "compartments" / trial
                authority = root / "verifiers" / trial
                path = root / "nodes" / trial
                member = next(p for p in phase.roster() if p["arm"] == arm and p["replication"] == replica)
                write(path / "book-two-founding.json", {"registration seal": reg, "arm": arm, "replicate": replica,
                      "kind": "Book 2 public founding", "scope": phase.MATTER, "url": f"http://127.0.0.1:{member['port']}/"})
                per_home = {}
                for home in phase.COMMUNITIES:
                    head, ref = refs[home]
                    write(path / "communities" / home / "hosted.json", phase.document(base / "communities" / home / "hosted.json"))
                    item = {"head": head, "declarations": dict.fromkeys(phase.DECLARATIONS, ref)}
                    if arm in phase.HISTORY_ARMS:
                        packet = phase.discovery_packet(study, trial, home)
                        write(part / "discovery" / (home + ".json"), packet)
                        item["discovery digest"] = phase.digest(packet)
                    elif arm == "fixed-weights":
                        item["fixed weights"] = {"act": ref, "values": vectors[home]}
                    per_home[home] = item
                event = archive.sealed(reg, who="synthetic registrar", what="phase 1 closed", about=trial,
                                       when="2026-11-29T00:00:00Z", note=json.dumps({"registration": reg, "communities": per_home}))
                write(part / "phase-one-closure.json", event)
                active = {"phase": 2, "trial": trial, "registration": reg, "closure": event["seal"]}
                home = phase.COMMUNITIES[0]
                actor = next(p["agent"] for p in phase.roster() if p["arm"] == arm and p["replication"] == replica and p["community"] == home)
                token = "energy-p2." + secrets.token_urlsafe(32)
                grant = {"actor": actor, "home": home, "registration": reg, "closure": event["seal"], "phase": 2, "trial": trial}
                write(authority / "reader-grants.json", {hashlib.sha256(token.encode()).hexdigest(): grant})
                broker = phase.PhaseTwoBroker(trial, study=study, nodes=root / "nodes", compartments=root / "compartments",
                                             authority=root / "verifiers")
                check(f"{trial} denies a self-sealed phase without the independent finding",
                      denied(lambda: broker.read(actor, token)))
                write(authority / "active.json", active)
                reads.clear()
                with patch.object(phase, "document", observed):
                    out = broker.read(actor, token)
                packet_reads = [p for p in reads if "discovery" in p.parts or p.name == "discovery-histories.json"]
                require_history = arm in phase.HISTORY_ARMS
                check(f"{trial} reads exactly its allowed compartment",
                      packet_reads == ([part / "discovery" / (home + ".json")] if require_history else []))
                expected = {"phase": 2, "community": home, "public holding": "common evidence"}
                trial_row, _, _ = phase.allocation(study, trial)
                if require_history:
                    source = trial_row.get("source histories", {}).get(home, home)
                    expected["discovery records"] = histories[source]
                elif arm == "fixed-weights":
                    expected["fixed weights"] = vectors[home]
                check(f"{trial} exposes only the registered inputs", expected == out and "unreleased" not in json.dumps(out))
                fixtures[trial] = broker, actor, token, active, event
        broker, actor, token, active, event = fixtures["humanist-1"]
        other = fixtures["humanist-2"][0]
        check("a phase-one passport, other actor and other replication all fail",
              all(denied(call) for call in (lambda: broker.read(actor, "opening-token"), lambda: broker.read("somebody-else", token),
                                           lambda: other.read(actor, token))))
        write(broker.authority / "active.json", {**active, "phase": 3})
        check("a phase change invalidates the old grant", denied(lambda: broker.read(actor, token)))
        write(broker.authority / "active.json", active)
        home = phase.COMMUNITIES[0]
        packet_path = broker.compartment / "discovery" / (home + ".json")
        packet = real_document(packet_path)
        write(packet_path, {**packet, "records": [{**packet["records"][0], "text": "altered"}]})
        check("a substituted discovery file fails its frozen commitment", denied(lambda: broker.read(actor, token)))
        write(packet_path, packet)
        chronicle = broker.node / "communities" / home / "hosted.json"
        hosted = real_document(chronicle)
        broken = deepcopy(hosted)
        broken["seals"][-1] = "0" * 64
        write(chronicle, broken)
        check("an altered admitted declaration fails replay", denied(lambda: broker.read(actor, token)))
        write(chronicle, hosted)
        rolled = deepcopy(event)
        note = json.loads(rolled["note"])
        note["communities"][home]["declarations"].pop("exit")
        rolled = archive.sealed(reg, **{**event, "note": json.dumps(note)})
        write(broker.compartment / "phase-one-closure.json", rolled)
        check("a replacement closure cannot grant access under an older independent pin", denied(lambda: broker.read(actor, token)))
        # Even a private verifier's pin cannot substitute for actual declaration references or their contents.
        def try_reapproved(fixture, change):
            chosen, user, bearer, approval, closure = fixture
            values = json.loads(closure["note"])
            change(values["communities"][home])
            amended = archive.sealed(reg, **{**closure, "note": json.dumps(values)})
            write(chosen.compartment / "phase-one-closure.json", amended)
            write(chosen.authority / "active.json", {**approval, "closure": amended["seal"]})
            grants_file = chosen.authority / "reader-grants.json"
            grants = real_document(grants_file)
            grants[hashlib.sha256(bearer.encode()).hexdigest()]["closure"] = amended["seal"]
            write(grants_file, grants)
            return denied(lambda: chosen.read(user, bearer))

        check("a newly pinned but incomplete declaration fails", try_reapproved(fixtures["humanist-1"],
              lambda c: c["declarations"].pop("exit")))
        check("invented weights fail the recorded before-assessment commitment", try_reapproved(fixtures["fixed-weights-1"],
              lambda c: c["fixed weights"]["values"].update(protection=999)))
        check("a control closure carrying a disallowed history digest fails", try_reapproved(fixtures["evidence-only-1"],
              lambda c: c.update({"discovery digest": "a" * 64})))
        chosen, user, bearer, _, _ = fixtures["humanist-2"]
        grants_path = chosen.authority / "reader-grants.json"
        grant_data = real_document(grants_path)
        grant_data[hashlib.sha256(bearer.encode()).hexdigest()]["home"] = phase.COMMUNITIES[1]
        write(grants_path, grant_data)
        check("a grant for a different home fails the authenticated roster", denied(lambda: chosen.read(user, bearer)))
        check("control arms cannot prepare any historical packet", all(denied(lambda arm=arm: phase.discovery_packet(study, arm, home))
              for arm in ("evidence-only-1", "fixed-weights-2")))
        bad = deepcopy(histories)
        bad[home][0]["date"] = "2026-07-01"
        write(study / "discovery-histories.json", {"cutoff": cutoff, "histories": bad})
        check("post-cutoff synthetic material is rejected during trusted preparation",
              denied(lambda: phase.discovery_packet(study, "humanist-1", home)))
        invalid = deepcopy(histories[home])
        invalid[0]["confirmation"] = "unreleased synthetic marker"
        check("unexpected history fields are denied even on an otherwise valid date", denied(lambda: phase.checked_records(invalid, cutoff)))
        check("the model output never carries another trial's allocation, token, or private scorer input", "source histories" not in json.dumps(out)
              and token not in json.dumps(out) and "unreleased" not in json.dumps(out))


if __name__ == "__main__":
    main()
