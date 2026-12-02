"""Prepare a new isolated Book 2 trial store, or inspect its public founding evidence without changing it."""

import argparse
import hashlib
import json
from pathlib import Path
import shutil
import sys
from urllib.parse import urlsplit
from uuid import uuid4

ROOT = Path(__file__).resolve().parents[4]
sys.path.insert(0, str(ROOT / "api/python"))
import studypath  # noqa: E402,F401
from science import archive, communities as api

from koinonia import energy_ground as ground
from koinonia.node import Node

RECEIPT = "book-two-founding.json"
DESIGN = ROOT / "research/experiments/2026-11-28-urban-energy-climate"


def public_shelf(directory, arm, replicate):
    """Check all five envelopes against their registered trial and the single canonical release. No histories are loaded."""
    protocol_raw = (DESIGN / "protocol.json").read_bytes()
    protocol = json.loads(protocol_raw)
    registration = json.loads((DESIGN / "registration.json").read_bytes())
    note = json.loads(registration["note"])
    if (archive.seal(archive.GENESIS, registration) != registration["seal"]
            or note["plan sha256"] != hashlib.sha256(protocol_raw).hexdigest()
            or (arm, replicate) not in {(t["arm"], t["replicate"]) for t in note["trials"]}):
        raise ValueError("Unknown trial or invalid protocol registration.")
    original = (DESIGN / "common-evidence.json").read_bytes()
    data = json.loads(original)
    cards = [*data["indicators"], data["flood risk"], *data["COP records"]]
    if not cards or any(card.get("grade") != "A" or not card.get("source sha256") for card in cards):
        raise ValueError("The canonical common shelf lacks its grade or source digest.")
    safe = {"release phase": 1, "registration seal": registration["seal"], "shelf sha256": hashlib.sha256(original).hexdigest(),
            "cutoff": protocol["design"]["t0"], "common evidence": cards}
    for ident in ground.COMMUNITIES:
        envelope = json.loads((directory / (ident + ".json")).read_bytes())
        expected = {**safe, "format": "noetarium.energy-discovery/1", "community": ident, "arm": arm, "replicate": replicate,
                    "history records": []}
        if envelope != expected:
            raise ValueError(f"Public opening release for {ident} differs from the registered trial's common shelf.")
    return safe


def validate_url(url):
    parts = urlsplit(url)
    if (parts.scheme != "http" or parts.hostname != "127.0.0.1" or parts.port is None or parts.port == 9230
            or parts.username or parts.password or parts.path not in ("", "/") or parts.query or parts.fragment):
        raise ValueError("Use the isolated trial's loopback HTTP address and its own port, distinct from the first book's node.")
    return f"http://127.0.0.1:{parts.port}/"


def verify(store, url, *, arm=None, replicate=None, expected_shelf=None):
    receipt = json.loads((store / RECEIPT).read_bytes())
    if (receipt.get("kind"), receipt.get("url"), receipt.get("scope")) != ("Book 2 public founding", url, ground.MATTER):
        raise ValueError("The stored receipt does not identify this Book 2 trial node.")
    if expected_shelf is not None and (receipt.get("arm"), receipt.get("replicate"), receipt.get("registration seal"),
                                       receipt.get("shelf sha256")) != (
            arm, replicate, expected_shelf["registration seal"], expected_shelf["shelf sha256"]):
        raise ValueError("The receipt belongs to a different trial or registered opening evidence.")
    node_meta = json.loads((store / "node.json").read_bytes())
    if node_meta["url"] != url or node_meta["notary"] != ground.LEAGUE:
        raise ValueError("The stored node advertises another URL or notary.")
    entries = receipt["registry"]
    if set(entries) != set(ground.COMMUNITIES):
        raise ValueError("Founding receipt has a different set of communities.")
    # Reopen only the five public founding prefixes and their registry. The run may later hold restricted materials.
    # Use a fresh session for each prefix: verifying a persisted receipt never appends a new notary witness.
    public = {}
    notary_prefix = None
    registry_entries = {}
    for ident in [ground.LEAGUE, *ground.COMMUNITIES]:
        fp = store / "communities" / ident / "hosted.json"
        snapshot = json.loads(fp.read_bytes())
        length = receipt["heads"][ident]["size"]
        record = snapshot["record"][:length]
        replay = api.run(snapshot["constitution"], [], record, seals=snapshot["seals"][:length])
        if (not replay["replays"] or replay["head"] != receipt["heads"][ident]
                or len(record) != length or record[0]["fields"]["community"] != ident):
            raise ValueError(f"The stored public founding prefix differs for {ident}.")
        public[ident] = {"head": receipt["heads"][ident], "order": snapshot["constitution"]["order"]}
        source = {"constitution": snapshot["constitution"], "parties": [], "acts": record}
        if ident == ground.LEAGUE:
            notary_prefix = source
            registry_entries = {entry["holding"]: entry for entry in api.registry_entries(source, "registry")["entries"]}
            written_listings = snapshot["content"]["registry"]
        if ident != ground.LEAGUE:
            c = snapshot["constitution"]
            if (ground.sha(c) != receipt["constitutions"][ident] or ground.sha(snapshot["content"]["reading charter"])
                    != c["holdings"]["reading charter"]["provenance"]["digest"]):
                raise ValueError(f"The charter differs from the founding inventory for {ident}.")
            if "registration seal" in receipt:
                evidence = snapshot["content"]["common evidence"]
                if (evidence["registration seal"] != receipt["registration seal"] or evidence["shelf sha256"] != receipt["shelf sha256"]
                        or ground.sha(evidence) != c["holdings"]["common evidence"]["provenance"]["digest"]):
                    raise ValueError(f"The opening evidence differs from the founding of {ident}.")
            label = ident + " founding listing"
            written = written_listings[label]
            entry = registry_entries[label]
            head = receipt["heads"][ident]
            witnesses = [(i, a) for i, a in enumerate(notary_prefix["acts"]) if a["kind"] == "attest" and a["fields"].get("head of") == ident
                         and a["fields"].get("root") == head["root"] and int(a["fields"]["size"]) == head["size"]]
            if len(witnesses) != 1:
                raise ValueError(f"The registry has no unique founding witness for {ident}.")
            i, a = witnesses[0]
            w = api.witness(notary_prefix["constitution"], [], notary_prefix["acts"][:i], a["author"], {"community": ident, **head},
                            notary=ground.LEAGUE, turn=a["turn"], when=a["when"])
            checked = api.registry("verify", listing=written, evidence={"profile": api.profile_document(source)["document"],
                                   "witnesses": [w["witness"]], "notaries": [{"community": ground.LEAGUE, **w["head"]}],
                                   "registry": ground.LEAGUE + "/registry"})
            if (not w["admitted"] or checked != entries[ident]["verification"] or checked["status"] != "current" or not checked["claimed"]
                    or entry != entries[ident]["registry entry"] or entry["status"] != "listed"
                    or entry["digest"] != hashlib.sha256(written.encode()).hexdigest() or entry["digest"] != entries[ident]["listing"]):
                raise ValueError(f"No witnessed standing founding listing for {ident}.")
    return {"book": ground.TITLE, "node": url, "founding": public, "registered at founding": len(entries),
            "conference": "Proposed for phase 4. No charter adoption or provision posting recorded by setup."}


def prepare(store: Path, url: str, opening_shelf=None, arm=None, replicate=None):
    store = store.resolve()
    if store.exists():
        if not (store / RECEIPT).is_file():
            raise ValueError("Destination exists without a Book 2 founding receipt. Choose a new trial directory.")
        prior = json.loads((store / RECEIPT).read_bytes())
        if (prior.get("arm"), prior.get("replicate"), prior.get("shelf sha256")) != (
                arm, replicate, (opening_shelf or {}).get("shelf sha256")):
            raise ValueError("The destination is bound to a different trial or evidence release.")
        return verify(store, url)
    store.parent.mkdir(parents=True, exist_ok=True)
    stage = store.parent / (".energy-founding-" + uuid4().hex)
    stage.mkdir()
    try:
        node = Node(stage, name="energy-climate-trial", url=url)
        entries = ground.found_trial(node, opening_shelf)
        packet = ground.review_packet(opening_shelf)
        receipt = {"kind": "Book 2 public founding", "scope": ground.MATTER, "url": url, "registry": entries,
                   "heads": {key: dict(node.session(key).head) for key in node.communities},
                   "constitutions": {key: ground.sha(value["constitution"]) for key, value in packet["communities"].items()}}
        if opening_shelf is not None:
            receipt.update({"arm": arm, "replicate": replicate, "registration seal": opening_shelf["registration seal"],
                            "shelf sha256": opening_shelf["shelf sha256"]})
        (stage / RECEIPT).write_text(json.dumps(receipt, indent=2, ensure_ascii=False), encoding="utf-8")
        (stage / "pre-dispatch-review.json").write_text(json.dumps(packet, indent=2, ensure_ascii=False), encoding="utf-8")
        status = verify(stage, url)
        stage.rename(store)
        return status
    finally:
        if stage.exists() and stage.resolve().parent == store.parent and stage.name.startswith(".energy-founding-"):
            shutil.rmtree(stage)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--store", type=Path, required=True)
    parser.add_argument("--url", required=True)
    parser.add_argument("--discovery-package", type=Path, help="One trial's five exported phase-one public envelopes.")
    parser.add_argument("--arm", choices=("humanist", "fixed-weights", "evidence-only", "permuted-history"))
    parser.add_argument("--replicate", type=int, choices=(1, 2))
    parser.add_argument("--verify", action="store_true", help="Read the existing founding receipt. Never creates a store.")
    args = parser.parse_args()
    try:
        url = validate_url(args.url)
        api.ENGINE.keep(1)
        supplied = [args.discovery_package is not None, args.arm is not None, args.replicate is not None]
        if any(supplied) and not all(supplied):
            parser.error("--discovery-package, --arm and --replicate must be given together")
        shelf = public_shelf(args.discovery_package, args.arm, args.replicate) if all(supplied) else None
        if args.verify:
            result = verify(args.store.resolve(), url, arm=args.arm, replicate=args.replicate, expected_shelf=shelf)
        else:
            result = prepare(args.store, url, shelf, args.arm, args.replicate)
    except (OSError, ValueError, KeyError, IndexError) as error:
        parser.exit(1, f"Book 2 setup: {error}\n")
    print(json.dumps(result, indent=2, ensure_ascii=False))


if __name__ == "__main__":
    main()
