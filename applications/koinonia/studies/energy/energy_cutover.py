"""Custody receipt for the November 29 trial gateway replacement and three unanswered POSTs."""

import argparse
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "api/python"))
import studypath  # noqa: E402,F401
from science import communities as api, archive
from energy_progression import save as keep
from energy_roster import roster, target_for
from koinonia import behaviour

STAMP = "20261128-180908"
SCRIPT = "5abbc92273e27a5fbd8802e0670870b7db305a00b88031a2888bd009df1aa58e"
CASES = {"energy-gpt-134": (9433, 35880, 20752, "say"), "energy-gpt-171": (9436, 12012, 35824, "apply"),
         "energy-gpt-196": (9438, 41184, 27340, "apply")}
DISPATCHER = 25800


def require(ok):
    if not ok:
        raise ValueError("The gateway cutover and its preserved evidence do not agree.")


def digest(raw):
    return hashlib.sha256(raw).hexdigest()


def read(path):
    return json.loads(path.read_bytes())


def receipt_path(root):
    return Path(root) / "gateway-snapshots" / STAMP / "terminal-request-barrier.json"


def windows_witness(port, old, new, trial):
    # Only allowlisted public process metadata leaves this check.
    command = r"""
    $ErrorActionPreference='Stop'
    $nowProc=Get-CimInstance Win32_Process -Filter 'ProcessId = NEWPID'
    $socket=@(Get-NetTCPConnection -State Listen -LocalPort PORTNUM | Where-Object {$_.LocalAddress -eq '127.0.0.1'})
    $oldProc=Get-CimInstance Win32_Process -Filter 'ProcessId = OLDPID'
    $hostProc=Get-CimInstance Win32_Process -Filter 'ProcessId = 25800'
    $cut=[DateTimeOffset]::Parse('2026-11-28T18:09:13Z').UtcDateTime
    @{pid=[int]$nowProc.ProcessId; port=PORTNUM; bound=($socket.Count -eq 1 -and $socket[0].OwningProcess -eq NEWPID);
      trial=($nowProc.Name -eq 'python.exe' -and $nowProc.CommandLine -like '*applications/koinonia/serve.py*' -and
             $nowProc.CommandLine -like '*--port PORTNUM *' -and $nowProc.CommandLine -like '*koinonia-energy-nodes/TRIALID*');
      started=$nowProc.CreationDate.ToUniversalTime().ToString('o'); oldExited=(!$oldProc -or $oldProc.CreationDate.ToUniversalTime() -gt $cut);
      dispatcherExited=(!$hostProc -or $hostProc.CreationDate.ToUniversalTime() -gt $cut)} | ConvertTo-Json -Compress
    """
    command = command.replace("NEWPID", str(new)).replace("OLDPID", str(old)).replace("PORTNUM", str(port)).replace("TRIALID", trial)
    output = subprocess.run(["powershell", "-NoProfile", "-NonInteractive", "-Command", command],
                            capture_output=True, check=True, timeout=45)
    answer = json.loads(output.stdout)
    require(answer["pid"] == new and answer["port"] == port and all(answer[k] is True for k in ("bound", "trial", "oldExited", "dispatcherExited"))
            and answer["started"].startswith(("2026-11-28T18:09:11.", "2026-11-28T18:09:12.")))
    return answer


def heads(raw):
    fold = api.run(raw["constitution"], [], raw["record"], seals=raw["seals"])
    require(fold["replays"] and not fold.get("refused") and api.join(
        {"constitution": raw["constitution"], "parties": [], "acts": raw["record"]}, raw["journal"])["holds"])
    return {"chronicle": fold["head"], "journal": behaviour.series_head(raw["journal"])}


def expected_case(root, stores, person, op, *, saved=None, inspect_live=False):
    name, home = person["agent"], person["community"]
    port, old_pid, new_pid, kind = CASES[name]
    trial = f"{person['arm']}-{person['replication']}"
    require(person["port"] == port and op["kind"] == kind and op["agent"] == name and op["community"] == home
            and home == "energy-island-commons" and op["node"] == target_for(person).origin)
    before_dir = receipt_path(root).parent / trial
    src = before_dir / (home + ".json")
    old_raw = src.read_bytes()
    old = json.loads(old_raw)
    now = read(Path(stores) / trial / "communities" / home / "hosted.json")
    a, j = len(old["seals"]), len(old["journal"])
    require(old["name"] == now["name"] == home and old["constitution"] == now["constitution"]
            and old["record"] == now["record"][:a] and old["seals"] == now["seals"][:a] and old["journal"] == now["journal"][:j])
    founded = (before_dir / "book-two-founding.json").read_bytes()
    require(founded == (Path(stores) / trial / "book-two-founding.json").read_bytes())
    founding = json.loads(founded)
    require(founding["arm"] == person["arm"] and founding["replicate"] == person["replication"]
            and founding["url"].rstrip("/") == op["node"])
    if saved is not None:
        cap = saved["after"]
        n, k = cap["chronicle"]["size"], cap["journal"]["size"]
        require(a <= n <= len(now["seals"]) and j <= k <= len(now["journal"]))
        now = {**now, "record": now["record"][:n], "seals": now["seals"][:n], "journal": now["journal"][:k]}
    old_heads, new_heads = heads(old), heads(now)
    start = datetime.fromisoformat(op["started"]).replace(microsecond=0)
    end = datetime.fromisoformat(op["observedAt"])
    require(start <= end < datetime.fromisoformat("2026-11-28T18:09:08Z"))
    require(not any(x["author"] == "author/" + name and x["kind"] == kind and datetime.fromisoformat(x["when"]) >= start
                    for x in now["record"]))
    if inspect_live:
        import dispatch_energy as dispatch
        public = dispatch.read_node(target_for(person), "/c/" + home + "/acts")
        require(public["acts"][:len(now["seals"])] and [a["seal"] for a in public["acts"][:len(now["seals"])]] == now["seals"])
    return {"agent": name, "community": home, "trial": trial, "kind": kind, "port": port, "priorPid": old_pid,
            "newPid": new_pid, "request_id": op["request_id"], "fingerprint": op["fingerprint"], "origin": op["node"],
            "registration": founding["registration seal"], "originalSourceSha256": digest(old_raw), "foundingSha256": digest(founded),
            "before": old_heads, "after": new_heads, "admissionThroughBarrier": False, "httpOutcome": "unknown"}


def record(root, stores, *, persist=True):
    from energy_reconciliation import reading
    path = receipt_path(root)
    require(digest((Path(root) / "refresh-trial-hosts.ps1").read_bytes()) == SCRIPT)
    cases, witnesses = {}, {}
    installed = path.exists()
    for person in (p for p in roster() if p["agent"] in CASES):
        name = person["agent"]
        turnpath = Path(root) / "community-1" / name / "turn.json"
        turn = read(turnpath)
        if turn["state"] == "completed":
            original = read(turnpath.parent / "terminal-reconciliation.json")
            require(original["sha256"] == turn["originalReceiptSha256"] == digest(original["originalUtf8"].encode()))
            actual = original["resolution"]
        else:
            actual = reading(turnpath, turn, person, stores)
        require(len(actual["protectedMutations"]) == 1)
        op = actual["protectedMutations"][0]
        if installed:
            require(allowance(root, stores, person, op))
            continue
        port, old, new, _ = CASES[name]
        witnesses[name] = windows_witness(port, old, new, f"{person['arm']}-{person['replication']}")
        cases[name] = expected_case(root, stores, person, op, inspect_live=True)
    if installed:
        return read(path)["seal"]
    reg = {c["registration"] for c in cases.values()}
    require(len(reg) == 1)
    registration = reg.pop()
    event = archive.sealed(registration, when=datetime.now(timezone.utc).isoformat(), who="local trial gateway custodian",
                           what="terminal transport custody barrier", about=STAMP, note=json.dumps({
                               "registration": registration, "executedScriptSha256": SCRIPT, "priorDispatcherPid": DISPATCHER,
                               "cases": cases, "processWitnesses": witnesses}, sort_keys=True))
    if persist:
        result = keep(path, event)
        require(result == event)
    return event["seal"]


def witnessed(root, name, op):
    at = receipt_path(root)
    if name not in CASES or not at.exists():
        return None
    event = read(at)
    note = json.loads(event["note"])
    saved = note["cases"][name]
    if saved["request_id"] != op["request_id"]:
        return None
    witness = note["processWitnesses"][name]
    require(event["about"] == STAMP and event["what"] == "terminal transport custody barrier"
            and event["who"] == "local trial gateway custodian" and note["executedScriptSha256"] == SCRIPT
            and note["priorDispatcherPid"] == DISPATCHER and set(note["cases"]) == set(CASES)
            and note["registration"] == saved["registration"] and archive.seal(note["registration"], event) == event["seal"]
            and witness["pid"] == saved["newPid"] and witness["port"] == saved["port"]
            and witness["started"].startswith(("2026-11-28T18:09:11.", "2026-11-28T18:09:12."))
            and all(witness[k] is True for k in ("bound", "trial", "oldExited", "dispatcherExited"))
            and (saved["port"], saved["priorPid"], saved["newPid"], saved["kind"]) == CASES[name]
            and saved["agent"] == name and saved["fingerprint"] == op["fingerprint"]
            and saved["origin"] == op["node"] and saved["community"] == op["community"] and saved["admissionThroughBarrier"] is False)
    return event["seal"], saved


def allowance(root, stores, person, op):
    name = person["agent"]
    verified = witnessed(root, name, op)
    if not verified:
        return None
    seal, saved = verified
    require(saved == expected_case(root, stores, person, op, saved=saved))
    result = {"kind": op["kind"], "community": op["community"], "request_id": op["request_id"], "fingerprint": op["fingerprint"],
              "cutoverSeal": seal, "httpOutcome": "unknown", "admissionThroughBarrier": False}
    if op["kind"] == "apply":
        result["freshApplicationId"] = f"enquire-{name}-after-{seal[:12]}"
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--record", action="store_true")
    mode.add_argument("--check", action="store_true")
    args = parser.parse_args()
    from dispatch_energy import ROOT, STORES
    print(json.dumps({"mode": "record" if args.record else "check", "cutoverSeal": record(ROOT, STORES, persist=args.record)}))
