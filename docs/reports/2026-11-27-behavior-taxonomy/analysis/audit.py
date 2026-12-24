"""Audit the five deterministic three-community arrangements from the pinned Git objects.

Run 'python analysis/audit.py' from the paper's directory to regenerate the TSVs.
Add '--check' to compare the recomputed bytes with the distributed results.
Only the Python standard library, Git, and this checkout's Git objects are required.
"""

import argparse
import csv
import hashlib
import io
import json
from pathlib import Path
import subprocess


REVISION = "8bdd29a0628617c8cfd4e65ce00add6105129449"
ARCHIVE = "research/experiments/2026-11-26-koinonia-cases"
ARRANGEMENTS = ("gift", "credit", "transferable-credit", "cleared-credit", "provision")
HERE = Path(__file__).resolve().parent


def git(*args):
    return subprocess.check_output(["git", "-C", str(HERE), *args])


def digest(data):
    return hashlib.sha256(data).hexdigest()


def require(condition, message):
    if not condition:
        raise ValueError(message)


def read_archive(run):
    location = f"{REVISION}:{ARCHIVE}/{run}/"
    manifest = git("show", location + "manifest-sha256.txt").decode().splitlines()
    hashes = {}
    for line in manifest:
        checksum, path = line.split("  ", 1)
        hashes[path] = checksum

    def payload(name):
        path = "data/" + name
        data = git("show", location + path)
        require(digest(data) == hashes[path], f"{run}/{path}: payload digest differs")
        return data

    entries = [json.loads(line) for line in payload("behaviour.jsonl").splitlines()]
    return entries, json.loads(payload("society.json")), json.loads(payload("summary.json"))


def check_journal(run, entries, terminal):
    # Reproduce koinonia.behaviour.verify and science.archive.seal at REVISION.
    previous = digest(b"")
    for n, entry in enumerate(entries, start=1):
        body = {key: entry[key] for key in ("n", "turn", "who", "what", "about", "data")}
        canonical = json.dumps(body, ensure_ascii=False, separators=(",", ":"), sort_keys=True)
        when = f"{entry['turn']:06d}.{n:07d}"
        fields = (when, entry["who"], entry["what"], entry["about"], digest(canonical.encode()))
        previous = digest((previous + "\0" + "\x1f".join((*fields, ""))).encode())
        require(entry["n"] == n and entry["seal"] == previous, f"{run}: invalid entry {n}")
    require(terminal == {"entries": len(entries), "head": previous}, f"{run}: terminal mismatch")


def outcome_key(act):
    return act["turn"], act["author"], act["kind"], act["fields"]


def journal_key(entry):
    return entry["turn"], entry["who"], entry["data"]["kind"], entry["data"]["fields"]


def check_outcomes(run, submissions, society):
    for community in society["communities"]:
        name = community["name"]
        local = [e for e in submissions if e["about"] == name]
        admitted = [journal_key(e) for e in local if e["what"] == "act"]
        refused = [(journal_key(e), e["data"]["reason"]) for e in local if e["what"] == "refused"]
        require(admitted == [outcome_key(a) for a in community["record"]], f"{run}/{name}: admissions")
        recorded_refusals = [(outcome_key(r["act"]), r["reason"]) for r in community["refused"]]
        require(refused == recorded_refusals, f"{run}/{name}: refusals")
    names = {community["name"] for community in society["communities"]}
    require(all(e["about"] in names for e in submissions), f"{run}: unknown submission venue")
    for e in submissions:
        admitted = e["what"] == "act"
        require(e["data"]["admitted"] is admitted, f"{run}: outcome flag at {e['n']}")
        require(bool(e["data"]["seal"]) == admitted, f"{run}: institutional seal at {e['n']}")


def audit(regime):
    run = f"three-60-{regime}-stand-in"
    entries, society, summary = read_archive(run)
    require(run == summary["society"] == society["name"], f"{run}: run identity")
    require(summary["journal"] == society["journal"], f"{run}: journal summaries differ")
    check_journal(run, entries, summary["journal"])
    submissions = [e for e in entries if e["what"] in ("act", "refused")]
    check_outcomes(run, submissions, society)
    releases = []
    for e in submissions:
        d = e["data"]
        if d["kind"] == "release":
            releases.append({
                "arrangement": regime, "journal_entry": e["n"], "round": e["turn"],
                "actor": e["who"], "community": e["about"], "commitment": d["fields"]["id"],
                "admitted": int(d["admitted"]), "actor_reason": d["why"],
                "engine_reason": d["reason"], "act_field_why": d["fields"].get("why", ""),
            })

    result = {
        "arrangement": regime, "rounds": summary["rounds"], "journal_entries": len(entries),
        "turn_zero_submissions": sum(e["turn"] == 0 for e in submissions),
        "submissions": len(submissions), "admitted": sum(e["what"] == "act" for e in submissions),
        "refused": sum(e["what"] == "refused" for e in submissions),
        "release_submissions": len(releases), "release_admitted": sum(e["admitted"] for e in releases),
        "withheld_entries": sum(e["what"] == "withheld" for e in entries),
    }
    return result, releases


def tsv(rows):
    stream = io.StringIO()
    writer = csv.DictWriter(stream, fieldnames=rows[0], delimiter="\t", lineterminator="\n")
    writer.writeheader()
    writer.writerows(rows)
    return stream.getvalue().encode("utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    expected = {f"three-60-{r}-stand-in" for r in ARRANGEMENTS}
    archived = git("ls-tree", "--full-tree", "--name-only", f"{REVISION}:{ARCHIVE}").decode().splitlines()
    require({r for r in archived if r.startswith("three-60-")} == expected, "case selection differs")
    runs, releases = [], []
    for regime in ARRANGEMENTS:
        run_counts, release_rows = audit(regime)
        runs.append(run_counts)
        releases.extend(release_rows)
    for name, rows in (("results.tsv", runs), ("release-events.tsv", releases)):
        path = HERE / name
        result = tsv(rows)
        if args.check:
            require(path.read_bytes() == result, f"{name}: recomputation differs")
        else:
            path.write_bytes(result)
        print(f"{name}: {len(rows)} rows")


if __name__ == "__main__":
    main()
