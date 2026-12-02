"""Register the Book 2 design before opening a trial; compare its eventual report with Peira."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import secrets
import sys
import tempfile
from datetime import datetime, timezone

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(ROOT / "api/python"))
from science import archive
from science.engines import Engine

ENGINE = Engine("koinonia/energy-protocol", source=HERE / "compare_protocol.cpp")
SOURCE = HERE / "protocol.json"


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def create_once(path, content):
    """Expose either a complete JSON document or no file, even after interruption."""
    with tempfile.NamedTemporaryFile(dir=path.parent, delete=False) as tmp:
        staging = Path(tmp.name)
    try:
        staging.write_text(json.dumps(content, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
        try:
            os.link(staging, path)
        except FileExistsError:
            pass
    finally:
        staging.unlink(missing_ok=True)
    return json.loads(path.read_bytes())


def register(path):
    plan = json.loads(SOURCE.read_bytes())
    typed = ENGINE.ask("register", plan=plan)
    participants = plan["design"]
    n = len(plan["arms"]) * participants["replications_per_arm"]
    if typed["replications"] != n or n * participants["agents_per_replication"] != 200:
        raise ValueError("The registered experimental units and agent roster disagree")
    now = datetime.now(timezone.utc)
    if plan["registered"] > now.astimezone().date().isoformat():
        raise ValueError("Registration in the future")
    path.parent.mkdir(parents=True, exist_ok=True)
    if not path.is_file():
        if plan["registered"] != now.astimezone().date().isoformat():
            raise ValueError("The proposed registration date must match the day it is sealed")
        rng = secrets.SystemRandom()
        communities = participants["communities"]
        trials = []
        for arm in plan["arms"]:
            for replicate in range(1, participants["replications_per_arm"] + 1):
                row = {"arm": arm, "replicate": replicate, "seed": secrets.token_hex(16)}
                if arm == "permuted-history":
                    permuted = rng.sample(communities, len(communities))
                    while any(a == b for a,b in zip(communities, permuted)):
                        permuted = rng.sample(communities, len(communities))
                    row["source histories"] = dict(zip(communities, permuted))
                trials.append(row)
        note = json.dumps({"plan sha256": digest(SOURCE), "trials": trials}, sort_keys=True)
        record = archive.sealed(archive.GENESIS, when=now.isoformat(), who="experiment registrar",
                                what="protocol registered", about=plan["id"], note=note)
        create_once(path, record)
    kept = json.loads(path.read_bytes())
    note = json.loads(kept["note"])
    if (archive.seal(archive.GENESIS, kept) != kept["seal"] or note["plan sha256"] != digest(SOURCE)
            or kept["about"] != plan["id"] or kept["what"] != "protocol registered"):
        raise ValueError("The registered record and the submitted plan differ")
    rows = note["trials"]
    expected = {(a,b) for a in plan["arms"] for b in range(1,participants["replications_per_arm"]+1)}
    if (len(rows) != n or len({r["seed"] for r in rows}) != n
            or {(r["arm"],r["replicate"]) for r in rows} != expected):
        raise ValueError("Invalid registered trial allocation")
    for trial in rows:
        if trial["arm"] == "permuted-history":
            mapping = trial["source histories"]
            if (set(mapping) != set(participants["communities"]) or set(mapping.values()) != set(mapping)
                    or any(k == v for k,v in mapping.items())):
                raise ValueError("Placebo histories are not a derangement")
    return {"registration": kept["seal"], **typed, "agents": n * participants["agents_per_replication"]}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--registration", type=Path, default=HERE / "registration.json")
    parser.add_argument("--report", type=Path, help="Compare a completed empirical report with the registered plan")
    args = parser.parse_args()
    if not ENGINE.build():
        raise SystemExit("Peira protocol engine unavailable")
    registered = register(args.registration)
    if args.report:
        print(json.dumps(ENGINE.ask("compare", plan=json.loads(SOURCE.read_bytes()), report=json.loads(args.report.read_bytes()))))
    else:
        print(json.dumps(registered))
