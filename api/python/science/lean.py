"""Lean 4 + Mathlib edge runner and axiom-audited proof verifier for Noetarium.

Runs Lean 4 (`lake build`, `lake env lean`) either natively on Linux/macOS or via WSL on Windows.
To preserve Windows `C:` disk space and keep git clean of multi-gigabyte Mathlib `.olean` artifacts,
all Lean source files live in `formal/lean/` inside the repository and are synchronised to a
native Linux build/cache workspace (`~/.cache/noetarium-lean` by default, overrideable via
`NOETARIUM_LEAN_WORKDIR`).

Every verification returns a structured certificate dict mirroring `apodeixis::lean::Certificate`:
  - `ok`: True iff exit_code == 0, no error diagnostics, no `sorryAx`, and no undeclared custom axioms
  - `status`: "holds" | "fails" | "undecided"
  - `exit_code`: process exit code
  - `diagnostics`: list of {file, line, column, severity, message}
  - `audits`: list of {theorem_name, standard_axioms, declared_axioms, undeclared_axioms, uses_sorry}
  - `provenance`: {source_sha256, toolchain, workdir, lean_version}
  - `raw_output`: combined stdout + stderr
"""

from __future__ import annotations

import hashlib
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path
from typing import Iterable, Sequence

ROOT = Path(__file__).resolve().parents[3]
FORMAL_LEAN_DIR = ROOT / "formal" / "lean"

STANDARD_LEAN_AXIOMS = frozenset({"propext", "Classical.choice", "Quot.sound"})

_DIAG_RE = re.compile(r"^(.*?):(\d+):(\d+):\s*(error|warning|info)(?:\([^)]*\))?:\s*(.*)$")
_LAKE_DIAG_RE = re.compile(r"^(error|warning|info):\s*(.*?):(\d+):(\d+):\s*(.*)$")
_NO_AXIOMS_RE = re.compile(r"^'([^']+)'\s+does not depend on any axioms\s*$")
_DEP_AXIOMS_RE = re.compile(r"^'([^']+)'\s+depends on axioms:\s*\[(.*)\]\s*$")


def _sha256_text(text: str) -> str:
    return hashlib.sha256(text.encode("utf-8")).hexdigest()


def _is_windows() -> bool:
    return sys.platform == "win32"


def _run_shell(script: str, *, timeout: int = 600) -> subprocess.CompletedProcess[str]:
    """Execute a bash script cleanly (via WSL on Windows, or local bash on POSIX) using strict LF bytes."""
    script_bytes = script.replace("\r\n", "\n").encode("utf-8")
    cmd = ["wsl", "--exec", "bash", "-s"] if _is_windows() else ["bash", "-s"]
    proc = subprocess.run(
        cmd,
        input=script_bytes,
        capture_output=True,
        timeout=timeout,
        check=False,
    )
    return subprocess.CompletedProcess(
        args=proc.args,
        returncode=proc.returncode,
        stdout=proc.stdout.decode("utf-8", errors="replace"),
        stderr=proc.stderr.decode("utf-8", errors="replace"),
    )


def _to_runner_path(path: Path) -> str:
    resolved = path.resolve()
    if not _is_windows():
        return str(resolved)
    drive = resolved.drive.rstrip(":").lower()
    rest = str(resolved)[len(resolved.drive) :].replace("\\", "/").lstrip("/")
    return f"/mnt/{drive}/{rest}"


def default_workdir() -> str:
    return os.environ.get("NOETARIUM_LEAN_WORKDIR", "$HOME/.cache/noetarium-lean")


def lean_toolchain_text(lean_dir: Path = FORMAL_LEAN_DIR) -> str:
    tc = lean_dir / "lean-toolchain"
    return tc.read_text(encoding="utf-8").strip() if tc.exists() else ""


def toolchain_info(lean_dir: Path = FORMAL_LEAN_DIR) -> dict[str, object]:
    """Check whether Lean 4 and Lake are reachable for the repository's pinned `lean-toolchain`."""
    src = _to_runner_path(lean_dir)
    proc = _run_shell(
        'export PATH="$HOME/.elan/bin:$PATH"\n'
        f'cd "{src}"\n'
        "command -v lean >/dev/null 2>&1 || exit 127\n"
        "lean --version\n"
        "lake --version\n",
        timeout=30,
    )
    lines = [ln.strip() for ln in proc.stdout.splitlines() if ln.strip()]
    return {
        "available": proc.returncode == 0,
        "lean_version": lines[0] if len(lines) >= 1 else "",
        "lake_version": lines[1] if len(lines) >= 2 else "",
        "toolchain_file": lean_toolchain_text(),
        "workdir": default_workdir(),
    }


def sync_workspace(lean_dir: Path = FORMAL_LEAN_DIR, workdir: str | None = None) -> dict[str, object]:
    """Synchronise `formal/lean/` sources into the WSL/native build workspace without copying `.lake`."""
    wd = workdir or default_workdir()
    src = _to_runner_path(lean_dir)
    script = f"""set -euo pipefail
export PATH="$HOME/.elan/bin:$PATH"
SRC="{src}"
DST="{wd}"
mkdir -p "$DST"
python3 - "$SRC" "$DST" <<'PY'
import os, shutil, sys
from pathlib import Path

src = Path(sys.argv[1])
dst = Path(sys.argv[2])

# Copy lean-toolchain, lakefile.toml, lake-manifest.json (if present), and all .lean sources.
wanted = []
for name in ("lean-toolchain", "lakefile.toml", "lake-manifest.json"):
    p = src / name
    if p.exists():
        wanted.append(p)
for p in src.rglob("*.lean"):
    if ".lake" in p.parts:
        continue
    wanted.append(p)

kept_rel = set()
for p in wanted:
    rel = p.relative_to(src)
    kept_rel.add(rel)
    target = dst / rel
    target.parent.mkdir(parents=True, exist_ok=True)
    raw = p.read_bytes().replace(b"\\r\\n", b"\\n")
    if not target.exists() or target.read_bytes() != raw:
        target.write_bytes(raw)

# Prune deleted .lean files inside Noetarium/, CaseStudies/, and Tests/ mirrors.
for sub in ("Noetarium", "CaseStudies", "Tests"):
    sub_dst = dst / sub
    if sub_dst.exists():
        for existing in list(sub_dst.rglob("*.lean")):
            if existing.relative_to(dst) not in kept_rel:
                existing.unlink()
PY
"""
    proc = _run_shell(script, timeout=60)
    if proc.returncode != 0:
        raise RuntimeError(f"science.lean.sync_workspace failed: {proc.stderr or proc.stdout}")
    return {"ok": True, "source": str(lean_dir), "workdir": wd}


def parse_certificate(
    exit_code: int,
    stdout_text: str,
    stderr_text: str = "",
    declared_axioms: Iterable[str] = (),
) -> dict[str, object]:
    """Parse Lean 4 compiler diagnostics and `#print axioms` output into a structured certificate."""
    declared = set(declared_axioms)
    raw = stdout_text
    if stderr_text:
        if raw and not raw.endswith("\n"):
            raw += "\n"
        raw += stderr_text

    diagnostics: list[dict[str, object]] = []
    audits: list[dict[str, object]] = []

    lines = [ln.rstrip("\r") for ln in raw.splitlines()]
    idx = 0
    while idx < len(lines):
        line = lines[idx]
        idx += 1
        m_diag = _DIAG_RE.match(line)
        if m_diag:
            diagnostics.append(
                {
                    "file": m_diag.group(1),
                    "line": int(m_diag.group(2)),
                    "column": int(m_diag.group(3)),
                    "severity": m_diag.group(4),
                    "message": m_diag.group(5).strip(),
                }
            )
            continue
        m_lake = _LAKE_DIAG_RE.match(line)
        if m_lake:
            diagnostics.append(
                {
                    "file": m_lake.group(2),
                    "line": int(m_lake.group(3)),
                    "column": int(m_lake.group(4)),
                    "severity": m_lake.group(1),
                    "message": m_lake.group(5).strip(),
                }
            )
            continue
        stripped = line.strip()
        m_no = _NO_AXIOMS_RE.match(stripped)
        if m_no:
            audits.append(
                {
                    "theorem_name": m_no.group(1),
                    "standard_axioms": [],
                    "declared_axioms": [],
                    "undeclared_axioms": [],
                    "uses_sorry": False,
                }
            )
            continue
        # Lean 4 wraps long `'Thm' depends on axioms: [...]` lines across multiple lines.
        if stripped.startswith("'") and "' depends on axioms: [" in stripped:
            assembled = stripped
            while not assembled.endswith("]") and idx < len(lines):
                assembled += " " + lines[idx].strip()
                idx += 1
            stripped = assembled
        m_dep = _DEP_AXIOMS_RE.match(stripped)
        if m_dep:
            std_ax: list[str] = []
            decl_ax: list[str] = []
            undecl_ax: list[str] = []
            uses_sorry = False
            for item in m_dep.group(2).split(","):
                ax = item.strip()
                if not ax:
                    continue
                if "sorryAx" in ax:
                    uses_sorry = True
                elif ax in STANDARD_LEAN_AXIOMS:
                    std_ax.append(ax)
                elif ax in declared:
                    decl_ax.append(ax)
                else:
                    undecl_ax.append(ax)
            audits.append(
                {
                    "theorem_name": m_dep.group(1),
                    "standard_axioms": std_ax,
                    "declared_axioms": decl_ax,
                    "undeclared_axioms": undecl_ax,
                    "uses_sorry": uses_sorry,
                }
            )

    sorry_warning = any("uses 'sorry'" in str(d["message"]) for d in diagnostics)
    if sorry_warning and not any(a["uses_sorry"] for a in audits):
        audits.append(
            {
                "theorem_name": "(unprinted theorem)",
                "standard_axioms": [],
                "declared_axioms": [],
                "undeclared_axioms": [],
                "uses_sorry": True,
            }
        )

    has_errors = exit_code != 0 or any(d["severity"] == "error" for d in diagnostics)
    has_undeclared = any(bool(a["undeclared_axioms"]) for a in audits)
    has_sorry = any(bool(a["uses_sorry"]) for a in audits)

    if has_errors or has_undeclared:
        status = "fails"
    elif has_sorry:
        status = "undecided"
    else:
        status = "holds"

    return {
        "ok": status == "holds",
        "status": status,
        "exit_code": exit_code,
        "diagnostics": diagnostics,
        "audits": audits,
        "raw_output": raw,
    }


def build_library(
    targets: Sequence[str] = ("Noetarium",),
    lean_dir: Path = FORMAL_LEAN_DIR,
    workdir: str | None = None,
    timeout: int = 600,
) -> dict[str, object]:
    """Synchronise `formal/lean/` and build the given Lake targets."""
    sync_workspace(lean_dir=lean_dir, workdir=workdir)
    wd = workdir or default_workdir()
    target_args = " ".join(targets)
    script = f"""set -euo pipefail
export PATH="$HOME/.elan/bin:$PATH"
cd "{wd}"
lake build {target_args}
"""
    proc = _run_shell(script, timeout=timeout)
    cert = parse_certificate(proc.returncode, proc.stdout, proc.stderr)
    cert["targets"] = list(targets)
    cert["workdir"] = wd
    cert["toolchain"] = lean_toolchain_text(lean_dir)
    return cert


def check_source(
    lean_source: str,
    *,
    declared_axioms: Iterable[str] = (),
    filename: str = "_NoetariumCheck.lean",
    sync_first: bool = False,
    lean_dir: Path = FORMAL_LEAN_DIR,
    workdir: str | None = None,
    timeout: int = 300,
) -> dict[str, object]:
    """Type-check an arbitrary Lean 4 source file inside the Noetarium + Mathlib environment."""
    if sync_first:
        sync_workspace(lean_dir=lean_dir, workdir=workdir)
    wd = workdir or default_workdir()
    normalized = lean_source.replace("\r\n", "\n")
    digest = _sha256_text(normalized)
    safe_name = re.sub(r"[^A-Za-z0-9_.-]", "_", filename)
    if not safe_name.endswith(".lean"):
        safe_name += ".lean"

    # Pass source safely via base64 so no shell escaping issues can corrupt Unicode operators (⊢, ∧, →, ∘).
    import base64

    b64 = base64.b64encode(normalized.encode("utf-8")).decode("ascii")
    script = f"""set -euo pipefail
export PATH="$HOME/.elan/bin:$PATH"
cd "{wd}"
mkdir -p ".noetarium_checks"
python3 -c 'import base64, pathlib, sys; pathlib.Path(sys.argv[1]).write_bytes(base64.b64decode(sys.argv[2]))' ".noetarium_checks/{safe_name}" "{b64}"
lake env lean ".noetarium_checks/{safe_name}"
"""
    proc = _run_shell(script, timeout=timeout)
    cert = parse_certificate(proc.returncode, proc.stdout, proc.stderr, declared_axioms=declared_axioms)
    cert["provenance"] = {
        "source_sha256": digest,
        "toolchain": lean_toolchain_text(lean_dir),
        "filename": safe_name,
        "workdir": wd,
    }
    return cert
