"""Two real native read branches in a temporary store, with no running trial gateway."""

import json
import os
from pathlib import Path
import socket
import sys
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
import energy_journal_repair as r
from koinonia.behaviour import episode
from koinonia.energy_ground import act, local_constitution
from koinonia.node import Node


def check(name, value):
    print(json.dumps({"kind":"assert","name":"Climate journal repair: "+name,"ok":bool(value)}))
    assert value,name


def rejects(fn):
    try:
        fn()
    except (ValueError,RuntimeError,OSError):
        return True
    return False


def main():
    r.api.ENGINE.keep(1)
    with TemporaryDirectory() as temp:
        base=Path(temp)
        n=Node(base/"store")
        n.found(r.HOME,"cooperative","author",[["author","board"]],[{"kind":"person","id":"author"}],
                constitution=local_constitution(r.HOME))
        act(n,r.HOME,"author","report",{"matter":"history","detail":{"z":"first","a":"second"}})
        path=n.folder/"communities"/r.HOME/"hosted.json"
        checkpoint=base/"checkpoint.json"
        checkpoint.write_bytes(path.read_bytes())
        raw=json.loads(checkpoint.read_bytes())
        common=len(raw["journal"])
        side=r.api.Session(raw["constitution"],[],raw["record"],seals=raw["seals"],journal=raw["journal"])
        side.step([{"observe":episode("public","read",route="a",community=r.HOME,address="local")}])
        extra=side.journal[common:]
        side.close()
        n.observe(r.HOME,episode("public","read",route="b",community=r.HOME,address="local"))
        n.observe(r.HOME,episode("public","read",route="c",community=r.HOME,address="local"))
        main=json.loads(path.read_bytes())
        damaged={**main,"journal":main["journal"][:common]+extra+main["journal"][common:]}
        original=json.dumps(damaged,indent=3).encode()
        path.write_bytes(original)
        pins=(raw["journal"][-1]["seal"],extra[-1]["seal"],main["journal"][common]["seal"])
        args=(path,checkpoint,base/"preserved")
        options={"common":common,"side_end":common+2,"pins":pins}
        verify=r.install(*args,**options)
        check("dry verification does not alter the source or create an archive",
              verify["source_sha256"]==r.sha(original) and path.read_bytes()==original and not args[-1].exists())
        wrong={**options,"pins":tuple(reversed(pins))}
        check("unrecognised forks refuse selection",rejects(lambda:r.install(*args,**wrong)))
        with socket.socket() as running:
            running.bind(("127.0.0.1",0));running.listen()
            port=running.getsockname()[1]
            kw={**options,"expected":r.sha(original),"pid":2000000000,"port":port}
            check("a listening gateway and a live PID each prevent application",
                  rejects(lambda:r.install(*args,**kw)) and rejects(lambda:r.install(*args,**{**kw,"pid":os.getpid()})))
        check("a stale compare-and-swap digest cannot change the source",
              rejects(lambda:r.install(*args,**{**kw,"expected":"9"*64})) and path.read_bytes()==original)
        with r.dispatcher_locks(n.folder, ("gateway",)):
            check("a live gateway lifetime lock independently refuses offline application",
                  rejects(lambda:r.install(*args,**kw)) and path.read_bytes()==original)
        installed=r.install(*args,**kw)
        folder=Path(installed["archive"])
        check("the byte-original, prior checkpoint, two original-seal branches and canonical copy are fixed",
              (folder/"original-hosted.json").read_bytes()==original and (folder/"gateway-checkpoint.json").read_bytes()==checkpoint.read_bytes()
              and all(r.sha((folder/k).read_bytes())==v for k,v in installed["receipt"]["files"].items()))
        check("canonical replay keeps every original admitted act and every continuation seal",
              json.loads(path.read_bytes())==main and installed["receipt"]["verified heads"]["head"]["size"]==len(raw["record"]))
        check("repeated repair re-verifies without replacing the installed record",
              r.install(*args,**kw)["mode"]=="already installed")
        fixed=path.read_bytes()
        sorted_derivative=r.raw_json(json.loads(fixed))
        legacy=json.loads(sorted_derivative)
        check("alphabetising a structured field changes its native act seal",
              not r.api.run(legacy["constitution"],[],legacy["record"],legacy["seals"])["replays"])
        legacy_dir=base/"legacy"
        old_receipt={**installed["receipt"],"format":"noetarium.climate-journal-fork/1"}
        old_files={name:(folder/name).read_bytes() for name in old_receipt["files"]}
        old_files["canonical-hosted.json"]=sorted_derivative
        old_receipt["files"]={name:r.sha(payload) for name,payload in old_files.items()}
        old_files["repair.json"]=r.raw_json(old_receipt)
        legacy_dir.mkdir()
        r.preserve(legacy_dir/folder.name,old_files)
        path.write_bytes(sorted_derivative)
        correct_args=(path,checkpoint,legacy_dir)
        ckw={**options,"original_sha":r.sha(original)}
        dry=r.correct_order(*correct_args,**ckw)
        check("dry correction verifies the emitted candidate without touching the sorted derivative",
              dry["receipt"]["native_fold_replays"] and dry["receipt"]["native_session_replays"]
              and path.read_bytes()==sorted_derivative and not Path(dry["archive"]).exists())
        apply_kw={**ckw,"expected":r.sha(sorted_derivative),"pid":kw["pid"],"port":port}
        check("a wrong derivative digest cannot change the installed source",
              rejects(lambda:r.correct_order(*correct_args,**{**apply_kw,"expected":"0"*64})))
        corrected=r.correct_order(*correct_args,**apply_kw)
        check("key-order correction retains both earlier branches and the flawed derivative byte-for-byte",
              path.read_bytes()==fixed and all((legacy_dir/folder.name/name).read_bytes()==b for name,b in old_files.items())
              and (Path(corrected["archive"])/"legacy-sorted-hosted.json").read_bytes()==sorted_derivative)
        check("the key-order correction is idempotent",
              r.correct_order(*correct_args,**apply_kw)["mode"]=="already installed")
        path.write_bytes(fixed+b" ")
        check("a subsequent external update prevents replacement even if parsed data are equal",
              rejects(lambda:r.correct_order(*correct_args,**apply_kw)) and path.read_bytes()==fixed+b" ")


if __name__=="__main__":
    main()
