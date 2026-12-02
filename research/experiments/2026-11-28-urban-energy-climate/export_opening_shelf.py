"""Export the same public evidence to each trial. Opening exports contain no constructed histories."""

import hashlib
import json
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(ROOT / "api/python"))
from science import archive
from prepare_protocol import create_once


def export(directory):
    protocol_file = HERE / "protocol.json"
    plan = json.loads(protocol_file.read_bytes())
    registration = json.loads((HERE / "registration.json").read_bytes())
    note = json.loads(registration["note"])
    if (archive.seal(archive.GENESIS, registration) != registration["seal"]
            or note["plan sha256"] != hashlib.sha256(protocol_file.read_bytes()).hexdigest()):
        raise ValueError("Registration seal failed")
    local = (HERE / "common-evidence.json").read_bytes()
    shelf = json.loads(local)
    evidence = [*shelf["indicators"], shelf["flood risk"], *shelf["COP records"]]
    if not all(e["grade"] == "A" and e["source sha256"] and e["url"].startswith("https://") for e in evidence):
        raise ValueError("Opening shelf source metadata incomplete")
    count = 0
    for trial in note["trials"]:
        target = directory / f"{trial['arm']}-{trial['replicate']}"
        target.mkdir(parents=True, exist_ok=True)
        for community in plan["design"]["communities"]:
            item = {"format":"noetarium.energy-discovery/1", "community":community, "arm":trial["arm"],
                    "replicate":trial["replicate"], "cutoff":plan["design"]["t0"], "release phase":1,
                    "registration seal":registration["seal"], "shelf sha256":hashlib.sha256(local).hexdigest(),
                    "common evidence":evidence, "history records":[]}
            if create_once(target / (community+".json"), item) != item:
                raise ValueError("Existing trial package differs; review the registered sources before replacing it")
            count += 1
    return count


if __name__ == "__main__":
    print(f"{export(ROOT/'data/cache/koinonia-energy-trial-shelves')} trial/community opening envelopes verified")
