"""Collect the completed climate book's authenticated exit records and publish their verified public evidence."""

from contextlib import closing
from datetime import datetime, timezone
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
from tempfile import NamedTemporaryFile, TemporaryDirectory

import studypath  # noqa: E402,F401
import book_agents
from energy_manuscript import edition, encoded
from energy_manuscript_export import checked_pdf
from energy_roster import COMMUNITIES, CONFERENCE, household_for, roster, target_for
from koinonia import behaviour
from koinonia.dispatch.client import Community
from koinonia.dispatch_waits import dispatcher_locks
from science import archive, communities as api


SHA = re.compile(r"[0-9a-f]{64}")


def require(value, explanation):
    if not value:
        raise ValueError(explanation)


def sha(raw):
    return hashlib.sha256(raw).hexdigest()


def write_once(path, raw):
    path.parent.mkdir(parents=True, exist_ok=True)
    with NamedTemporaryFile(dir=path.parent, delete=False) as out:
        temp = Path(out.name)
        out.write(raw)
        out.flush()
        os.fsync(out.fileno())
    try:
        try:
            os.link(temp, path)
        except FileExistsError:
            require(path.read_bytes() == raw, "Conflicting immutable capture.")
    finally:
        temp.unlink(missing_ok=True)


def capture(person, community, dest):
    """The gateway records each authenticated read. A saved response is never requested again."""
    if not dest.exists():
        target = target_for(person, conference=community == CONFERENCE)
        require(target.community == community, "Unexpected collection target.")
        client = Community(person["agent"], dest.parent, target)
        require(client.passport["issuer"]["community"] == household_for(person)
                and client.passport["issuer"]["node"].rstrip("/") == target.origin
                and client.passport["holder"]["provider"] == person["provider"]
                and client.passport["holder"]["model"] == person["model"], "Archive credential scope differs.")
        route = target.base + "/record/mine"
        status, raw, response = client.request("GET", route, route, None)
        require(status == 200 and response["verified"]["holds"] and response["package"]["community"] == community
                and response["package"]["party"] == "author/" + person["agent"], "The authenticated exit record is unavailable.")
        write_once(dest, raw)
    return dest.read_bytes()


def inclusion(row, seal, value, head):
    proof = row["proof"]
    require(SHA.fullmatch(seal) and type(row["place"]) is int and row["place"] == proof["leaf"] + 1
            and proof["size"] == head["size"] and all(SHA.fullmatch(x) for x in proof["path"]), "Malformed exit proof.")
    leaf = hashlib.sha256(b"\x00" + value.encode()).digest()
    require(behaviour.included_hash(leaf, proof, head["root"]), "A public inclusion proof does not reach its source head.")
    return {"place": row["place"], "seal": seal, "leaf_sha256": leaf.hex(),
            "proof": {"size": proof["size"], "leaf": proof["leaf"], "path": proof["path"]}}


def public_prov(session, party, home, acts, journal):
    # Keep only the native graph's linked admission and conduct activities for this
    # package. Payloads, user-selected identifiers, operations and labels are private.
    original = api.provenance(session)
    members = {f"noetarium:party/{party}", "noetarium:party/author", f"noetarium:community/{home}"}
    agents = {k: {"prov:type": v["prov:type"]} for k, v in original["agent"].items() if k in members}
    wanted = {f"noetarium:act/{a['place']}" for a in acts} | {f"noetarium:episode/{e['seal'][:16]}" for e in journal}
    activities = {k: {p: v[p] for p in ("prov:type", "noetarium:seal", "noetarium:entry") if p in v}
                  for k, v in original.get("activity", {}).items() if k in wanted}
    require(all(activities.get(f"noetarium:act/{a['place']}", {}).get("noetarium:seal") == a["seal"] for a in acts),
            "The source provenance diagram omits an authenticated act.")
    doc = {"prefix": original["prefix"], "agent": agents, "activity": activities}
    expect = (("wasAssociatedWith", "prov:activity", activities, "prov:agent", agents),
              ("wasInformedBy", "prov:informed", activities, "prov:informant", activities),
              ("actedOnBehalfOf", "prov:delegate", agents, "prov:responsible", agents))
    for kind, key, left, other, right in expect:
        links = [{key: v[key], other: v[other]} for v in original.get(kind, {}).values()
                 if v.get(key) in left and v.get(other) in right]
        doc[kind] = {f"_:{kind}{i}": v for i, v in enumerate(links)}
    return doc


def verify_capture(raw, path, person, home):
    response = json.loads(raw)
    package = response["package"]
    party = "author/" + person["agent"]
    require(response["verified"]["holds"] and package["format"] == "noetarium.exit/1" and package["community"] == home
            and package["party"] == party, "Exit record scope or verification differs.")
    chronicle, journal = package["chronicle"], package["journal"]
    heads = {"chronicle": chronicle["head"], "journal": journal["head"]}
    hosted = json.loads(path.read_bytes())
    require(hosted["name"] == home and hosted["constitution"]["name"] == home, "Wrong source community.")
    n, j = heads["chronicle"]["size"], heads["journal"]["size"]
    require(type(n) is int and type(j) is int and 0 < n <= len(hosted["record"]) == len(hosted["seals"])
            and 0 <= j <= len(hosted["journal"]), "The repository has no corresponding source heads.")
    with closing(api.Session(hosted["constitution"], [], hosted["record"][:n], seals=hosted["seals"][:n],
                             journal=hosted["journal"][:j])) as source:
        known = source.heads()
        require(source.opened["replays"] and not source.opened["refused"]
                and known["head"]["root"] == heads["chronicle"]["root"] and known["journal"] == heads["journal"]
                and known["head"] == response["heads"]["head"] and known["journal"] == response["heads"]["journal"]
                and source.exit(party) == package and api.verify_exit(package, known["head"], known["journal"])["holds"],
                "The authenticated exit record differs from an independent source replay.")
        acts = [inclusion(a, a["seal"], a["seal"] + "\x1e" + a["envelope"], heads["chronicle"]) for a in chronicle["acts"]]
        entries = [inclusion(e, e["entry"]["seal"], behaviour.leaf(e["entry"]), heads["journal"]) for e in journal["entries"]]
        prov = public_prov(source, party, home, acts, entries)
    return {"party": party, "community": home, "response_sha256": sha(raw),
            "heads": {name: {k: h[k] for k in ("size", "root")} for name, h in heads.items()},
            "acts": acts, "journal": entries}, prov


def collection_targets(people, stores, withheld):
    result = []
    for trial in sorted({f"{p['arm']}-{p['replication']}" for p in people}):
        local = [p for p in people if f"{p['arm']}-{p['replication']}" == trial]
        for home in (*COMMUNITIES, CONFERENCE):
            path = Path(stores) / trial / "communities" / home / "hosted.json"
            if home == CONFERENCE and trial in withheld and not path.exists():
                continue
            hosted = json.loads(path.read_bytes())
            presented = {act["author"] for act in hosted["record"] if act["kind"] == "present"}
            for p in local:
                if home != CONFERENCE and p["community"] != home:
                    continue
                if home == CONFERENCE and "author/" + p["agent"] not in presented:
                    continue
                require("author/" + p["agent"] in presented, "An assigned home lacks a presented passport.")
                result.append((p, trial, home, path))
    require({p["agent"] for p in people} == {p["agent"] for p, _, _, _ in result}, "Participant archive coverage is incomplete.")
    return result


def trial_receipts(stores, snapshot, private):
    from energy_progression import roots
    compartments, _ = roots(stores)
    journal = {}
    for trial, row in snapshot["trials"].items():
        withdrawal = row.get("withdrawal") if row.get("withheld") else None
        terminal = withdrawal or row["closure"]
        registration = terminal["registration"]
        previous = registration
        end = withdrawal["phase"] - 1 if withdrawal else 5
        require(type(end) is int and 0 <= end <= 5, "Unrecognised experiment terminal phase.")
        files = [(f"phase-{word}-closure.json", f"phase {index} closed")
                 for index, word in enumerate(("one", "two", "three", "four", "five"), 1) if index <= end]
        if withdrawal:
            files.append(("trial-withdrawal.json", "trial closed without publication"))
        events = []
        for filename, what in files:
            raw = (compartments / trial / filename).read_bytes()
            event = json.loads(raw)
            require(event["what"] == what and event["about"] == trial and event["seal"] == archive.seal(previous, event),
                    "The trial archive contains an invalid phase or withdrawal event.")
            write_once(private / "phases" / trial / filename, raw)
            events.append({"what": what, "previous": previous, "seal": event["seal"], "source_sha256": sha(raw)})
            previous = event["seal"]
        require(previous == terminal["seal"], "The preserved experiment journal differs from the final disposition.")
        journal[trial] = {"registration": registration, "events": events, "terminal": previous}
    return journal


def bag_files(folder):
    files = {}
    root = folder.resolve()
    for path in folder.rglob("*"):
        require(not path.is_symlink() and path.resolve().is_relative_to(root), "The bag contains an external file link.")
        if path.is_file():
            files[path.relative_to(folder).as_posix()] = archive.path(path)
    return files


def publication_report(people, stores, cache, snapshot):
    from energy_report import build_report
    return build_report(people, stores=stores, cache=cache, snapshot=snapshot)


def validate_bag(folder):
    require(archive.ask("validate", files=bag_files(folder), timeout=900)["valid"], "The public run archive fails BagIt validation.")
    return sha((folder / "tagmanifest-sha256.txt").read_bytes())


def verify_public(folder, *, expected=None):
    """An independent reader can check this bag with no permission to open a private exit record."""
    folder = Path(folder)
    tag = validate_bag(folder)
    data = folder / "data"
    index = json.loads((data / "index.json").read_bytes())
    require(index["report_sha256"] == sha((data / "run-report.json").read_bytes()), "The report digest differs.")
    if "ballot_provenance_sha256" in index:
        require(index["ballot_provenance_sha256"]==sha((data/"ballot-provenance.json").read_bytes()),
                "The ballot evidence commitment differs.")
    if "provider_refusals_sha256" in index:
        from energy_archive_refusals import PUBLIC, check_report
        summary = (data / PUBLIC).read_bytes()
        require(index["provider_refusals_sha256"] == sha(summary), "The provider refusal commitment differs.")
        check_report(json.loads(summary), json.loads((data / "run-report.json").read_bytes()))
    events = (data / "journal.jsonl").read_text(encoding="utf-8").splitlines()
    coverage = {tuple(r[:3]) for r in index["records"]}
    require(index["format"] == "noetarium.energy-public-archive/1" and len(events) == len(index["records"])
            and len(coverage) == len(events), "Archived record counts disagree.")
    if expected is None:
        homes = {(p["agent"], f"{p['arm']}-{p['replication']}", p["community"]) for p in roster()}
        allowed = homes | {(name, trial, CONFERENCE) for name, trial, _ in homes}
        require(homes <= coverage <= allowed, "The public archive differs from the complete registered home assignments.")
    else:
        require(coverage == set(expected), "The published records differ from the source coverage.")
    previous = archive.GENESIS
    for (agent, trial, home, response_hash), line in zip(index["records"], events):
        require(re.fullmatch(r"energy-gpt-\d{3}", agent) and re.fullmatch(r"[a-z-]+(?:-\d+)?", trial)
                and home in (*COMMUNITIES, CONFERENCE) and SHA.fullmatch(response_hash), "Invalid archive index row.")
        key = f"{trial}/{home}/{agent}"
        record = json.loads((data / "records" / (key + ".json")).read_bytes())
        prov = json.loads((data / "provenance" / (key + ".json")).read_bytes())
        event = json.loads(line)
        require(record["party"] == "author/" + agent and record["community"] == home and record["response_sha256"] == response_hash
                and event["about"] == key and event["what"] == "exit record verified" and event["seal"] == archive.seal(previous, event)
                and json.loads(event["note"]) == {"response_sha256": response_hash, "heads": record["heads"]},
                "A public response differs from the archive custody journal.")
        previous = event["seal"]
        for field, series in (("acts", "chronicle"), ("journal", "journal")):
            head = record["heads"][series]
            seen = set()
            for entry in record[field]:
                proof, n = entry["proof"], entry["place"]
                require(type(n) is int and n not in seen and n == proof["leaf"] + 1 and head["size"] == proof["size"]
                        and SHA.fullmatch(entry["seal"]) and SHA.fullmatch(entry["leaf_sha256"])
                        and behaviour.included_hash(bytes.fromhex(entry["leaf_sha256"]), proof, head["root"]),
                        "A public Merkle inclusion or source index differs.")
                seen.add(n)
                if field == "acts":
                    require(prov["activity"].get(f"noetarium:act/{n}", {}).get("noetarium:seal") == entry["seal"],
                            "Provenance and verified act seals differ.")
    require(previous == index["journal"], "Archive journal tail differs.")
    phase_journal = json.loads((data / "experiment-journal.json").read_bytes())
    require(set(phase_journal) == set(index["closures"]), "Missing trial journals.")
    for trial, series in phase_journal.items():
        prior = series["registration"]
        events = series["events"]
        require(1 <= len(events) <= 5 and events[-1]["what"] in ("phase 5 closed", "trial closed without publication"),
                "Missing or invalid terminal disposition.")
        for num, event in enumerate(events, 1):
            require(SHA.fullmatch(prior) and event["previous"] == prior and SHA.fullmatch(event["source_sha256"])
                    and SHA.fullmatch(event["seal"]) and (event["what"] == f"phase {num} closed"
                    or (event["what"] == "trial closed without publication" and num == len(events))),
                    "Experiment journal receipts are inconsistent.")
            prior = event["seal"]
        require(series["events"] and prior == index["closures"][trial] == series["terminal"], "Different terminal trial seal.")
    return tag


def verify_private_ballots(bag, private, people=None):
    from energy_archive_ballots import check_private, phase_cases, public_provenance
    data,private=Path(bag)/"data",Path(private)
    index=json.loads((data/"index.json").read_bytes())
    proof=(data/"ballot-provenance.json").read_bytes()
    require(index["ballot_provenance_sha256"]==sha(proof),"The ballot provenance differs from its index.")
    bundle=json.loads((private/"ballot-evidence.json").read_bytes())
    require(encoded(public_provenance(bundle)).encode()==proof,"Private ballot evidence differs from its public provenance.")
    phases=json.loads((data/"experiment-journal.json").read_bytes())
    for trial,series in phases.items():
        for n,event in enumerate(series["events"],1):
            name="trial-withdrawal.json" if event["what"]=="trial closed without publication" else (
                "phase-"+("one","two","three","four","five")[n-1]+"-closure.json")
            require(sha((private/"phases"/trial/name).read_bytes())==event["source_sha256"],"A private trial certificate changed.")
    early=phase_cases(private,phases)
    known=[{k:v for k,v in c.items() if k not in ("receipts","source acts")} for c in bundle["ballots"] if c["lane"]=="deliberation"]
    require(early==known,"The archived silent ballot coverage differs from the frozen phases.")
    check_private(bundle,roster() if people is None else people,public_records=data/"records")
    return {"private_sha256":sha((private/"ballot-evidence.json").read_bytes()),"ballots":len(bundle["ballots"]),
            "verified_invitations":len(bundle["receipts"])}


def verify_private_refusals(bag, private, people=None):
    from energy_archive_refusals import PRIVATE, PUBLIC, public_summary
    data = Path(bag) / "data"
    index = json.loads((data / "index.json").read_bytes())
    if "provider_refusals_sha256" not in index:
        return {"coverage":"unavailable in this archive version"}
    public = (data / PUBLIC).read_bytes()
    summary = public_summary((Path(private) / PRIVATE).read_bytes(), roster() if people is None else people)
    require(sha(public) == index["provider_refusals_sha256"] and public == encoded(summary).encode(),
            "The private provider refusal evidence differs from the public inventory.")
    return {"verified":summary["count"], "private_sha256":summary["private_sha256"]}


def archive_run(people, destination, *, stores, cache=None):
    from energy_run import validate_roster
    validate_roster(people)
    active = roster()
    require({p["agent"]: p for p in people} == {p["agent"]: p for p in active},
            "The archive requires the complete active roster.")
    people = active
    snapshot = edition(people, stores=stores, cache=cache)
    require((snapshot["complete"] or snapshot.get("all_withheld")) and not snapshot["faults"], "The final community edition is unfinished.")
    destination = Path(destination)
    version = sha(encoded(snapshot).encode())
    paper = destination / version
    receipt = json.loads((destination / "final-edition.json").read_bytes())
    require(receipt["version"] == version and (paper / "edition.json").read_bytes() == encoded(snapshot).encode(),
            "The installed edition differs from the closure records.")
    withheld = {name for name, details in snapshot["trials"].items() if details.get("withheld")}
    if len(withheld) == len(snapshot["trials"]):
        require(receipt.get("book") is False and receipt["pdf"] is None and receipt["pdf_sha256"] is None and receipt["pages"] == 0
                and not (paper / "book.pdf").exists(), "A fully withdrawn run cannot archive a book.")
    else:
        require(receipt["pdf_sha256"] == sha((paper / "book.pdf").read_bytes()) and checked_pdf(paper, snapshot) == receipt["pages"],
                "The installed PDF differs from the closure records.")
    public = destination.parent / "run-archive"
    public.mkdir(parents=True, exist_ok=True)
    private = book_agents.settings().parent / "koinonia-energy-archive" / version
    require(not private.resolve().is_relative_to(public.resolve()), "The private archive cannot reside in the public bag.")
    private.mkdir(parents=True, exist_ok=True, mode=0o700)
    targets = collection_targets(people, stores, withheld)
    expected = [(p["agent"], trial, home) for p, trial, home, _ in targets]
    final = public / version
    with dispatcher_locks(private, ["archive"]):
        experiment_journal = trial_receipts(stores, snapshot, private)
        from energy_archive_ballots import archive_evidence, public_provenance
        evidence=archive_evidence(private,stores,people,experiment_journal)
        ballot_prov=encoded(public_provenance(evidence)).encode()
        if not final.exists():
            report_path = private / "run-report.json"
            if not report_path.exists():
                write_once(report_path, encoded(publication_report(people, stores, cache, snapshot)).encode())
            report = report_path.read_bytes()
            from energy_archive_refusals import PUBLIC, capture_refusals, check_report
            refusals = capture_refusals(private, Path(stores).parent / "koinonia-energy-dispatch", people)
            check_report(refusals, json.loads(report))
            refusal_summary = encoded(refusals).encode()
            clock = private / "started.json"
            if not clock.exists():
                write_once(clock, json.dumps(datetime.now(timezone.utc).isoformat()).encode())
            started = json.loads(clock.read_bytes())
            with TemporaryDirectory(dir=public, prefix=".archive-") as staging:
                bag = Path(staging) / "bag"
                data = bag / "data"
                data.mkdir(parents=True)
                rows, events = [], []
                prev = archive.GENESIS
                for p, trial, home, source in targets:
                    key = f"{trial}/{home}/{p['agent']}"
                    raw = capture(p, home, private / (key + ".json"))
                    record, prov = verify_capture(raw, source, p, home)
                    mark = private / "verified" / (key + ".json")
                    if not mark.exists():
                        write_once(mark, encoded({"when": datetime.now(timezone.utc).isoformat(),
                                                  "response_sha256": record["response_sha256"]}).encode())
                    stamp = json.loads(mark.read_bytes())
                    require(stamp["response_sha256"] == record["response_sha256"], "The original verification receipt differs.")
                    for name, value in (("records", record), ("provenance", prov)):
                        write_once(data / name / (key + ".json"), encoded(value).encode())
                    rows.append([p["agent"], trial, home, record["response_sha256"]])
                    event = archive.sealed(prev, when=stamp["when"], who="edition archive verifier", what="exit record verified",
                                           about=key, note=encoded({"response_sha256": record["response_sha256"], "heads": record["heads"]}))
                    prev = event["seal"]
                    events.append(encoded(event))
                write_once(data / "journal.jsonl", ("\n".join(events) + "\n").encode())
                write_once(data / "experiment-journal.json", encoded(experiment_journal).encode())
                write_once(data / "run-report.json", report)
                write_once(data / "ballot-provenance.json", ballot_prov)
                write_once(data / PUBLIC, refusal_summary)
                index = {"format": "noetarium.energy-public-archive/1", "version": version, "pdf_sha256": receipt["pdf_sha256"], "report_sha256": sha(report),
                         "ballot_provenance_sha256":sha(ballot_prov),
                         "provider_refusals_sha256":sha(refusal_summary),
                         "closures": {k: v["terminal"] for k, v in experiment_journal.items()}, "journal": prev, "records": rows,
                         "disclosure": "Authenticated originals remain in private custody. Public records contain verified prehashed inclusion leaves and linked W3C PROV activities."}
                write_once(data / "index.json", encoded(index).encode())
                tags = archive.ask("package", payload=bag_files(data),
                                   info=[["External-Identifier", version], ["External-Description", "Climate book participant archive"]],
                                   date=started[:10], timeout=900)["tags"]
                for path, value in tags.items():
                    write_once(bag / path, value.encode())
                tag = verify_public(bag, expected=expected)
                verify_private_ballots(bag,private,people)
                verify_private_refusals(bag, private, people)
                write_once(private / "public-bag-sha256.txt", tag.encode())
                bag.rename(final)
        tag = verify_public(final, expected=expected)
        verify_private_ballots(final,private,people)
        verify_private_refusals(final, private, people)
        require((private / "public-bag-sha256.txt").read_bytes() == tag.encode(),
                "The public BagIt tag manifest differs from its private custody pin.")
        index = json.loads((final / "data/index.json").read_bytes())
        require(index["version"] == version and index["pdf_sha256"] == receipt["pdf_sha256"]
                and index["report_sha256"] == sha((private / "run-report.json").read_bytes())
                and (final / "data/experiment-journal.json").read_bytes() == encoded(experiment_journal).encode()
                and [tuple(r[:3]) for r in index["records"]] == expected, "Installed archive coverage differs from the edition.")
        for agent, trial, home, expected_hash in index["records"]:
            require(sha((private / trial / home / (agent + ".json")).read_bytes()) == expected_hash, "Private archive copy differs.")
        return {"bag": str(final.resolve()), "tagmanifest_sha256": tag, "participants": len(people),
                "authenticatedRecords": len(expected), "version": version}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Independently verify a published climate book run archive.")
    parser.add_argument("--verify-public", type=Path, required=True)
    parser.add_argument("--private-custody",type=Path,help="Also recheck archived ballots, nominations and provider refusals offline.")
    args=parser.parse_args()
    result={"tagmanifest_sha256":verify_public(args.verify_public)}
    if args.private_custody:
        result["ballots"]=verify_private_ballots(args.verify_public,args.private_custody)
        result["provider_refusals"]=verify_private_refusals(args.verify_public,args.private_custody)
    print(json.dumps(result))
