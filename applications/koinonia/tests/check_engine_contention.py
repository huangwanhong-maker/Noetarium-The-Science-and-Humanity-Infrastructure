"""Exercise the shared WSL build boundary with an isolated fixture compiler."""
import contextlib
import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "api/python"))
from science import engines


def check(name, result):
    print(json.dumps({"kind":"assert", "name":"Concurrent engine builds: "+name, "ok":bool(result)}))
    assert result, name


with TemporaryDirectory() as directory:
    work = Path(directory)
    source = work / "fixture.cpp"
    source.write_text("int main() {}")
    with patch.object(engines, "ENGINES", work), patch.object(engines, "toolchain", return_value="wsl"), patch.object(engines, "include_dirs", return_value=[]), patch.object(engines, "wsl_path", side_effect=str):
        build = engines.Engine("check", source)
        build.out.mkdir()
        build.program.write_bytes(b"previous")
        @contextlib.contextmanager
        def completed_elsewhere(*args):
            (build.out/"build.json").write_text(json.dumps({"sources":build.digest(),"toolchain":"wsl"}))
            yield
        with patch.object(engines,"wsl_lock",completed_elsewhere), patch.object(engines.subprocess,"run") as compiler:
            check("a waiter reuses an engine completed by another process", build.build(log=lambda *_:None) and not compiler.called)
        def compile_fixture(command, **options):
            assert build.program.read_bytes() == b"previous"
            Path(command[-1]).write_bytes(b"new")
            return subprocess.CompletedProcess(command,0)
        with patch.object(engines,"wsl_lock",lambda *_:contextlib.nullcontext()), patch.object(engines.subprocess,"run", return_value=subprocess.CompletedProcess([],1,stderr="fixture")):
            check("a compile failure preserves the previous engine and receipt",
                  not build.build(force=True,log=lambda *_:None) and build.program.read_bytes()==b"previous" and build.status()["current"])
        with patch.object(engines,"wsl_lock",lambda *_:contextlib.nullcontext()), patch.object(engines.subprocess,"run",side_effect=compile_fixture):
            check("the new program and build receipt are installed after a complete compile",
                  build.build(force=True,log=lambda *_:None) and build.program.read_bytes()==b"new" and build.status()["current"])
        build.program.write_bytes(b"\x7fELFpayload")
        (build.out/"build.json").write_text(json.dumps({"toolchain":"native"}))
        with patch.object(engines.os,"name","nt"):
            check("Windows routes a Linux-built ELF through WSL", build.execution_toolchain()=="wsl")
        (build.out/"build.json").write_text(json.dumps({"toolchain":"wsl"}))
        with patch.object(engines.os,"name","posix"), patch.object(engines.sys,"platform","linux"):
            check("Linux runs a WSL-built ELF natively", build.execution_toolchain()=="native")
