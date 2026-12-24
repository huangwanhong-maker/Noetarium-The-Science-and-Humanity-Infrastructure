"""Package the 200 participants' verified records at the author's stop using local replay."""

from collections import defaultdict
from contextlib import closing
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZIP_DEFLATED, ZipFile
import argparse
import json
import sys

HERE = Path(__file__).resolve().parent
STUDY = HERE.parent
ROOT = STUDY.parents[2]
sys.path.insert(0, str(ROOT / "applications/koinonia"))

from energy_manuscript import STORES, api, encoded
from energy_archive import bag_files, inclusion, public_prov, require, sha, validate_bag
from energy_roster import roster
from koinonia import behaviour
from science import archive

STOP = STUDY / "status/2026-11-29-2247-dispatch-stop.json"
STOP_SHA = "8eca6983063548d69149eefb7ed370e1383521b5a9c441d57498d661295b20c7"


def write_json(path, value):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes((encoded(value) + "\n").encode("utf-8"))


def capture_home(data, trial, home, anchor, people):
    source = STORES / trial / "communities" / home / "hosted.json"
    hosted = json.loads(source.read_bytes())
    n, j = anchor["acts"], anchor["journal entries"]
    journal = hosted["journal"][:j]
    require(hosted["name"] == hosted["constitution"]["name"] == home, "Different community.")
    require(len(journal) == j and journal[-1]["seal"] == anchor["last journal seal"], "Different journal.")
    with closing(api.Session(hosted["constitution"], [], hosted["record"][:n],
                             seals=hosted["seals"][:n], journal=journal)) as session:
        heads = session.heads()
        require(session.opened["replays"] and not session.opened["refused"] and api.join(session)["holds"],
                "The stop prefix did not replay.")
        require(heads["head"]["size"] == n and heads["head"]["root"] == anchor["root"]
                and heads["journal"]["size"] == j, "The stop heads changed.")
        rows = []
        for person in sorted(people, key=lambda p: p["agent"]):
            agent = person["agent"]
            party = "author/" + agent
            package = session.exit(party)
            require(package["party"] == party and package["community"] == home
                    and api.verify_exit(package, heads["head"], heads["journal"])["holds"],
                    "Participant proof verification failed.")
            acts = [inclusion(a, a["seal"], a["seal"] + "\x1e" + a["envelope"], heads["head"])
                    for a in package["chronicle"]["acts"]]
            entries = [inclusion(e, e["entry"]["seal"], behaviour.leaf(e["entry"]), heads["journal"])
                       for e in package["journal"]["entries"]]
            projection = {"party": party, "trial": trial, "community": home, "acts": acts, "journal": entries,
                          "heads": {k: {f: heads[k][f] for f in ("root", "size")} for k in ("head", "journal")}}
            write_json(data / "records" / (agent + ".json"), projection)
            write_json(data / "provenance" / (agent + ".json"), public_prov(session, party, home, acts, entries))
            rows.append({"agent": agent, "trial": trial, "home": home, "chronicle_root": heads["head"]["root"],
                         "journal_root": heads["journal"]["root"], "record_sha256": sha((data / "records" / (agent + ".json")).read_bytes())})
        return rows


def verify_stop_bag(folder):
    tag = validate_bag(folder)
    data = folder / "data"
    stop_bytes = (data / "stop-report.json").read_bytes()
    index = json.loads((data / "index.json").read_bytes())
    require(sha(stop_bytes) == index["stop_report_sha256"] == STOP_SHA, "Different stop observation.")
    stop = json.loads(stop_bytes)
    rows = index["records"]
    people = {p["agent"]: (f"{p['arm']}-{p['replication']}", p["community"]) for p in roster()}
    require(len(rows) == len(people) == 200 and {r["agent"] for r in rows} == set(people),
            "The archive does not cover the roster.")
    journal = [json.loads(line) for line in (data / "collection-journal.jsonl").read_bytes().splitlines()]
    require(len(journal) == len(rows) and archive.first_journal_fault(journal) is None,
            "Different collection journal.")
    proofs = 0
    for row, event in zip(rows, journal):
        agent, trial, home = row["agent"], row["trial"], row["home"]
        require((trial, home) == people[agent] and event["about"] == agent and json.loads(event["note"]) == row,
                "Different participant or collection entry.")
        raw = (data / "records" / (agent + ".json")).read_bytes()
        require(sha(raw) == row["record_sha256"], "Different participant record.")
        record = json.loads(raw)
        prov = json.loads((data / "provenance" / (agent + ".json")).read_bytes())
        require(record["party"] == "author/" + agent and (record["trial"], record["community"]) == (trial, home)
                and "noetarium:party/" + record["party"] in prov["agent"], "Participant provenance differs.")
        anchor = stop["trials"][trial]["anchors"][home]
        heads = record["heads"]
        require(heads["head"] == {"size": anchor["acts"], "root": anchor["root"]}
                and row["chronicle_root"] == anchor["root"] and heads["journal"]["size"] == anchor["journal entries"]
                and row["journal_root"] == heads["journal"]["root"], "Different archived head.")
        for kind, head in (("acts", heads["head"]), ("journal", heads["journal"])):
            for item in record[kind]:
                proof = item["proof"]
                require(proof["size"] == head["size"] and proof["leaf"] + 1 == item["place"]
                        and behaviour.included_hash(bytes.fromhex(item["leaf_sha256"]), proof, head["root"]),
                        "A public proof fails against its archived head.")
                proofs += 1
        for act in record["acts"]:
            require(prov["activity"][f"noetarium:act/{act['place']}"]["noetarium:seal"] == act["seal"],
                    "An admission lacks its native provenance activity.")
    print(f"Verified {len(rows)} participant records and {proofs} inclusion proofs. Bag tag SHA-256 {tag}.")


def main():
    raw = STOP.read_bytes()
    require(sha(raw) == STOP_SHA, "The stop observation changed.")
    report = json.loads(raw)
    groups = defaultdict(list)
    for person in roster():
        groups[(f"{person['arm']}-{person['replication']}", person["community"])].append(person)
    require(len(groups) == report["native"]["verified communities"] == 40, "Community coverage differs.")
    cache = ROOT / "data/cache"
    output = HERE / "community-records-at-stop.zip"
    require(not output.exists(), "The archive already exists.")
    api.ENGINE.keep(1)
    with TemporaryDirectory(dir=cache, prefix="energy-stop-bag-") as staged:
        folder = Path(staged) / "community-records-at-stop"
        data = folder / "data"
        data.mkdir(parents=True)
        (data / "stop-report.json").write_bytes(raw)
        rows = []
        for (trial, home), people in sorted(groups.items()):
            rows.extend(capture_home(data, trial, home, report["trials"][trial]["anchors"][home], people))
            print(f"{trial} {home}: {len(rows)} records verified", flush=True)
        require(len(rows) == len({r["agent"] for r in rows}) == report["scopes"]["roster"] == 200,
                "Participant coverage differs.")
        write_json(data / "index.json", {"observation": report["observed"], "stop_report_sha256": STOP_SHA,
                   "scope": "Public proof projections from detached replay of the stopped run. Each record "
                   "contains acts concerning the participant and the associated journal entries. The record "
                   "can include acts authored by others. Source payloads and credentials are excluded. "
                   "The observations precede conference adoption. This archive records no trial closure.",
                   "records": rows})
        previous = archive.GENESIS
        journal = []
        for row in rows:
            event = archive.sealed(previous, when=report["observed"], who="editorial stop archive",
                                   what="participant record at observation", about=row["agent"],
                                   note=encoded(row))
            previous = event["seal"]
            journal.append(event)
        require(archive.first_journal_fault(journal) is None, "Stop collection journal failed verification.")
        (data / "collection-journal.jsonl").write_bytes("".join(encoded(e) + "\n" for e in journal).encode())
        tags = archive.ask("package", payload=bag_files(data), date=report["observed"][:10],
                           info=[["External-Description", "Climate study public records at the author stop"],
                                 ["External-Identifier", STOP_SHA]], timeout=900)["tags"]
        for name, value in tags.items():
            (folder / name).write_bytes(value.encode("utf-8"))
        validate_bag(folder)
        packed = Path(staged) / output.name
        with ZipFile(packed, "w", compression=ZIP_DEFLATED) as z:
            for item in sorted(folder.rglob("*")):
                if item.is_file():
                    z.write(item, item.relative_to(folder.parent).as_posix())
        with ZipFile(packed) as z:
            require(z.testzip() is None, "ZIP integrity check failed.")
        packed.rename(output)
        print(f"Installed {output.name} with {len(rows)} verified participant records.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--verify", type=Path, metavar="UNPACKED_BAG", help="Verify the public archive offline.")
    args = parser.parse_args()
    if args.verify is None:
        main()
    else:
        verify_stop_bag(args.verify)
