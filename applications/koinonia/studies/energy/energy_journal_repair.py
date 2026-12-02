"""Archive and select the verified continuation of the November 29 public-read journal fork."""

import argparse
from contextlib import contextmanager
import hashlib
import json
import os
from pathlib import Path
import socket
from tempfile import NamedTemporaryFile, TemporaryDirectory

import studypath  # noqa: E402,F401
from energy_manuscript import STORES, api, encoded
from koinonia.behaviour import fields_of
from koinonia.dispatch_waits import dispatcher_locks, host_alive
from science import archive

TRIAL = "humanist-1"
HOME = "energy-coal-cooperative"
PORT = 9431
COMMON = 1030
SIDE_END = 1032
PINS = ("9ed2f2c793d712db6f8238d349c4734803e4c91ebe700b46957e891e73889090",
        "084afd885d62067d1575e3cc9ab93d69e08cb812ac6158949055a8166e9805f9",
        "21ec995c5681dbb040001013fb74245d8fa6f5cf1224ae78955eb504e1f18deb")


def require(ok, message):
    if not ok:
        raise ValueError(message)


def sha(raw):
    return hashlib.sha256(raw).hexdigest()


def raw_json(value):
    return (encoded(value) + "\n").encode("utf-8")


def host_bytes(value):
    # Thesmos retains insertion order when an arbitrary structured act field becomes text.
    return (json.dumps(value, ensure_ascii=False, separators=(",", ":")) + "\n").encode("utf-8")


def chain(entries):
    fault = archive.first_journal_fault(entries)
    require(fault is None, f"Journal chain fails at entry {fault}")
    return entries[-1]["seal"] if entries else archive.GENESIS


def joined(hosted, journal):
    session = api.Session(hosted["constitution"], [], hosted["record"], seals=hosted["seals"], journal=journal)
    try:
        require(session.opened["replays"] and not session.opened["refused"] and api.join(session)["holds"],
                "The continuation does not join every admitted act.")
        heads = session.heads()
        return {k:{f:heads[k][f] for f in ("size","root")} for k in ("head","journal")}
    finally:
        session.close()


def selection(raw, baseline, common, side_end, pins):
    hosted, before = json.loads(raw), json.loads(baseline)
    require(hosted["name"] == before["name"] == HOME and hosted["constitution"] == before["constitution"],
            "The host and checkpoint name different communities or constitutions.")
    for k in ("record","seals","journal"):
        require(before[k] == hosted[k][:len(before[k])], "The original gateway checkpoint is not an exact prefix.")
    j=hosted["journal"]
    require(len(before["journal"]) <= common and side_end == common + 2 and len(j) > side_end,
            "The checkpoint does not precede a single public-read fork.")
    require((j[common-1]["seal"],j[side_end-1]["seal"],j[side_end]["seal"]) == pins, "The observed seals differ from this incident.")
    side_read, side_outcome = j[common:side_end]
    require(side_read["what"]=="episode" and side_read["who"]=="public" and fields_of(side_read["about"]).get("operation")=="read"
            and side_outcome["what"]=="outcome" and side_outcome["who"]=="public"
            and side_outcome["about"]=="episode:"+side_read["seal"]+"\x1eno act",
            "The alternate branch contains something other than a public read without an act.")
    require(all(a["fields"].get("episode") != side_read["seal"] for a in hosted["record"]),
            "The public branch constituted an admitted act.")
    require(j[side_end]["seal"] != archive.seal(j[side_end-1]["seal"],j[side_end]),
            "The journal is already a single chain.")
    side, main = j[:side_end], j[:common]+j[side_end:]
    side_tip, main_tip = chain(side), chain(main)
    complete = host_bytes({**hosted,"journal":main})
    candidate = json.loads(complete)
    require(host_bytes(hosted["record"]) == host_bytes(candidate["record"]),
            "Serialization changed the original order of admitted act fields.")
    replay = api.run(candidate["constitution"], [], candidate["record"], candidate["seals"])
    require(replay["replays"],
            f"The serialized continuation fails native fold replay at {replay.get('differs_at')}.")
    roots = joined(candidate,candidate["journal"])
    files = {"original-hosted.json":raw,"gateway-checkpoint.json":baseline,"public-read-branch.json":raw_json(side),
             "continuation-branch.json":raw_json(main),"canonical-hosted.json":complete}
    receipt = {"format":"noetarium.climate-journal-fork/2", "trial":TRIAL,"community":HOME,
               "choice":"continuation verified against every admitted act; concurrent public read retained in full",
               "common entries":common, "common last seal":pins[0],"public branch tip":side_tip,
               "continuation first seal":pins[2],"continuation tip":main_tip,"verified heads":roots,
               "files":{k:sha(v) for k,v in files.items()}}
    return receipt, files


@contextmanager
def offline(port, pid):
    require(type(pid) is int and pid>0 and not host_alive(pid), "The specified former server process is still alive or missing.")
    with socket.socket(socket.AF_INET,socket.SOCK_STREAM) as guard:
        if hasattr(socket,"SO_EXCLUSIVEADDRUSE"):
            guard.setsockopt(socket.SOL_SOCKET,socket.SO_EXCLUSIVEADDRUSE,1)
        try:
            guard.bind(("127.0.0.1",port))
        except OSError as error:
            raise ValueError("Cannot reserve the stopped trial's exact address.") from error
        yield


def preserve(folder, files):
    if not folder.exists():
        with TemporaryDirectory(dir=folder.parent,prefix=".fork-") as tmp:
            stage=Path(tmp)/"archive"
            stage.mkdir()
            for name, payload in files.items():
                with (stage/name).open("xb") as stream:
                    stream.write(payload)
                    stream.flush()
                    os.fsync(stream.fileno())
            stage.rename(folder)
    require(all((folder/name).read_bytes()==payload for name,payload in files.items()),
            "The immutable archive differs from the expected evidence.")


def replace_offline(source, current, candidate):
    with NamedTemporaryFile(dir=source.parent, delete=False) as stream:
        temp=Path(stream.name)
        stream.write(candidate)
        stream.flush()
        os.fsync(stream.fileno())
    try:
        require(source.read_bytes()==current, "An external writer changed the stopped host.")
        os.replace(temp, source)
    finally:
        temp.unlink(missing_ok=True)
    require(source.read_bytes()==candidate, "The installed hosted document differs.")


def digest_arg(value):
    return isinstance(value,str) and len(value)==64 and all(c in "0123456789abcdef" for c in value)


def correct_order(source, baseline_path, backups, *, original_sha, expected=None, pid=None, port=PORT,
                  common=COMMON, side_end=SIDE_END, pins=PINS):
    """Correct only the byte-exact v1 derivative, keeping that release and both fork branches."""
    require(digest_arg(original_sha), "Supply the original fork archive's byte digest.")
    old_dir=backups/("humanist-1-cooperative-"+original_sha)
    new_dir=backups/("humanist-1-cooperative-key-order-"+original_sha)
    old_receipt=json.loads((old_dir/"repair.json").read_bytes())
    original=(old_dir/"original-hosted.json").read_bytes()
    baseline=baseline_path.read_bytes()
    require(sha(original)==original_sha, "The archived original does not match its address.")
    receipt, files=selection(original, baseline, common, side_end, pins)
    canonical=files["canonical-hosted.json"]
    previous=raw_json(json.loads(canonical))
    old_files={**files, "canonical-hosted.json":previous}
    old_expected={**receipt, "format":"noetarium.climate-journal-fork/1",
                  "files":{k:sha(v) for k,v in old_files.items()}}
    require(old_expected==old_receipt and all((old_dir/k).read_bytes()==v for k,v in old_files.items()),
            "The legacy receipt, original branches or sorted derivative differ.")
    current=source.read_bytes()
    require(current==previous or current==canonical and new_dir.is_dir(),
            "The recorded sorted derivative has changed since the incident.")
    supplementary={"legacy-sorted-hosted.json":previous, "canonical-hosted.json":canonical}
    record={"format":"noetarium.climate-journal-key-order/1", "trial":TRIAL, "community":HOME,
            "original_sha256":original_sha, "incident_archive":old_dir.name,
            "legacy_receipt_sha256":sha((old_dir/"repair.json").read_bytes()),
            "verified heads":receipt["verified heads"], "native_fold_replays":True, "native_session_replays":True,
            "files":{k:sha(v) for k,v in supplementary.items()}}
    supplementary["repair.json"]=raw_json(record)
    result={"archive":str(new_dir), "source_sha256":sha(current), "receipt":record}
    if expected is None:
        return {**result,"mode":"verified in memory"}
    require(expected==sha(previous), "The expected digest does not identify the recorded sorted derivative.")
    with dispatcher_locks(backups, ["energy-journal-fork"]), dispatcher_locks(source.parent.parent.parent, ("gateway",)), offline(port, pid):
        require(all((old_dir/k).read_bytes()==v for k,v in old_files.items())
                and json.loads((old_dir/"repair.json").read_bytes())==old_expected,
                "The source archive changed during verification.")
        preserve(new_dir,supplementary)
        if source.read_bytes()==canonical:
            return {**result,"mode":"already installed"}
        replace_offline(source, previous, canonical)
        return {**result,"mode":"installed"}


def install(source, baseline_path, backups, *, expected=None, pid=None, port=PORT, common=COMMON, side_end=SIDE_END, pins=PINS):
    # Read-only verification is the default. An offline apply first retains both branches in an immutable directory.
    if expected is None:
        receipt,_=selection(source.read_bytes(),baseline_path.read_bytes(),common,side_end,pins)
        return {"mode":"verified in memory","source_sha256":receipt["files"]["original-hosted.json"],"receipt":receipt}
    require(digest_arg(expected), "Supply the byte digest of the offline host.")
    backups.mkdir(parents=True,exist_ok=True)
    trial_store = source.parent.parent.parent
    with dispatcher_locks(backups, ["energy-journal-fork"]), dispatcher_locks(trial_store, ("gateway",)), offline(port, pid):
        archive_dir=backups / ("humanist-1-cooperative-"+expected)
        raw, baseline=source.read_bytes(),baseline_path.read_bytes()
        if sha(raw)!=expected and archive_dir.is_dir():
            saved=json.loads((archive_dir/"repair.json").read_bytes())
            candidate_raw=(archive_dir/"original-hosted.json").read_bytes()
            repeat,files=selection(candidate_raw,baseline,common,side_end,pins)
            require(repeat==saved and sha(candidate_raw)==expected and raw==files["canonical-hosted.json"]
                    and all((archive_dir/k).read_bytes()==v for k,v in files.items()),
                    "The installed record or preserved branches changed after repair.")
            return {"mode":"already installed","archive":str(archive_dir),"receipt":saved}
        require(sha(raw)==expected,"The offline host changed since its digest was checked.")
        receipt,files=selection(raw,baseline,common,side_end,pins)
        preserve(archive_dir, {**files,"repair.json":raw_json(receipt)})
        replace_offline(source, raw, files["canonical-hosted.json"])
        return {"mode":"installed","archive":str(archive_dir),"receipt":receipt}


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--apply",action="store_true",help="Apply the verified repair while the exact gateway is stopped.")
    parser.add_argument("--expected-sha256",help="Byte digest of the stopped original from the verification output.")
    parser.add_argument("--stopped-pid",type=int,help="PID of the retired gateway at port 9431.")
    parser.add_argument("--repair-key-order",metavar="ORIGINAL_SHA256",
                        help="Correct the exact legacy sorted derivative using its immutable original fork archive.")
    args=parser.parse_args()
    if args.apply != bool(args.expected_sha256 and args.stopped_pid):
        parser.error("--apply requires both --expected-sha256 and --stopped-pid")
    api.ENGINE.keep(1)
    snapshots=STORES.parent/"koinonia-energy-dispatch/gateway-snapshots"
    paths=(STORES/TRIAL/"communities"/HOME/"hosted.json", snapshots/"20261128-180908"/TRIAL/(HOME+".json"),
           snapshots/"journal-forks")
    options={"expected":args.expected_sha256 if args.apply else None,"pid":args.stopped_pid}
    result=(correct_order(*paths, original_sha=args.repair_key_order, **options) if args.repair_key_order
            else install(*paths, **options))
    print(json.dumps(result,indent=2))
