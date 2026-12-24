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

import base64
import hashlib
import json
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

# Exact Lean 4.36.0 kernel-environment-derived registry (Phase VIII / v5),
# derived directly via Environment.getModuleIdxFor? + env.header.moduleNames
# + ConstantInfo + Lean.collectAxioms across all 45 project modules
# (43 declaration-bearing modules + 2 import roots: Noetarium, CaseStudies).
KERNEL_AUDIT_REGISTRY: dict[str, object] = {
    "schema_version": "phase8-lean-audit-v1",
    "derived_from_lean_environment": True,
    "toolchain": "leanprover/lean4:v4.36.0",
    "totals": {
        "total_audited_declarations": 1060,
        "distinct_audited_declarations": 1060,
        "lean_theorem_count": 1059,
        "lean_def_count": 1,
        "non_theorem_declarations": [
            {
                "name": "Noetarium.Category.assemble_epi",
                "module": "Noetarium.Category.Factorization",
                "kind": "def",
                "axioms": ["propext", "Classical.choice", "Quot.sound"],
            }
        ],
        "project_modules_total": 45,
        "declaration_bearing_modules": 43,
        "import_root_modules": ["CaseStudies", "Noetarium"],
        "zero_axiom_count": 110,
        "standard_axiom_count": 950,
        "sorry_count": 0,
        "custom_axiom_count": 0,
    },
    "per_module_theorem_counts": {
        "CaseStudies.EvolutionaryArchiveGovernance": {"total_audited": 8, "theorem_count": 8, "def_count": 0, "zero_axiom": 1, "standard_axiom": 7, "sorry_count": 0, "custom_axiom_count": 0},
        "CaseStudies.UNCLOS121": {"total_audited": 12, "theorem_count": 12, "def_count": 0, "zero_axiom": 2, "standard_axiom": 10, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Category.AlgebraicSpaces": {"total_audited": 7, "theorem_count": 7, "def_count": 0, "zero_axiom": 4, "standard_axiom": 3, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Category.ClosureLattice": {"total_audited": 37, "theorem_count": 37, "def_count": 0, "zero_axiom": 0, "standard_axiom": 37, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Category.Diagram": {"total_audited": 1, "theorem_count": 1, "def_count": 0, "zero_axiom": 1, "standard_axiom": 0, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Category.Factorization": {"total_audited": 16, "theorem_count": 15, "def_count": 1, "zero_axiom": 4, "standard_axiom": 12, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Category.GenerativeInvariantTaxonomy": {"total_audited": 38, "theorem_count": 38, "def_count": 0, "zero_axiom": 1, "standard_axiom": 37, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Category.MorphogeneticCultivation": {"total_audited": 41, "theorem_count": 41, "def_count": 0, "zero_axiom": 0, "standard_axiom": 41, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Category.Procedural": {"total_audited": 3, "theorem_count": 3, "def_count": 0, "zero_axiom": 1, "standard_axiom": 2, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Category.ProcessMining": {"total_audited": 30, "theorem_count": 30, "def_count": 0, "zero_axiom": 4, "standard_axiom": 26, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Category.ProofGenerativity": {"total_audited": 31, "theorem_count": 31, "def_count": 0, "zero_axiom": 0, "standard_axiom": 31, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Category.RepairElegance": {"total_audited": 47, "theorem_count": 47, "def_count": 0, "zero_axiom": 1, "standard_axiom": 46, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Category.RevisionRights": {"total_audited": 35, "theorem_count": 35, "def_count": 0, "zero_axiom": 0, "standard_axiom": 35, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Category.Sheaf": {"total_audited": 3, "theorem_count": 3, "def_count": 0, "zero_axiom": 0, "standard_axiom": 3, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Field.ConstraintStress": {"total_audited": 32, "theorem_count": 32, "def_count": 0, "zero_axiom": 0, "standard_axiom": 32, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Field.DeformationModuli": {"total_audited": 34, "theorem_count": 34, "def_count": 0, "zero_axiom": 5, "standard_axiom": 29, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Field.DualEvolutionaryVerification": {"total_audited": 35, "theorem_count": 35, "def_count": 0, "zero_axiom": 0, "standard_axiom": 35, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Field.HorizonEntrenchment": {"total_audited": 39, "theorem_count": 39, "def_count": 0, "zero_axiom": 0, "standard_axiom": 39, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Field.MaintenanceThermodynamics": {"total_audited": 31, "theorem_count": 31, "def_count": 0, "zero_axiom": 0, "standard_axiom": 31, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Field.MorphogeneticEA": {"total_audited": 34, "theorem_count": 34, "def_count": 0, "zero_axiom": 0, "standard_axiom": 34, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Field.PhysicalProofEngines": {"total_audited": 32, "theorem_count": 32, "def_count": 0, "zero_axiom": 8, "standard_axiom": 24, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Field.ProofSpacetime": {"total_audited": 20, "theorem_count": 20, "def_count": 0, "zero_axiom": 6, "standard_axiom": 14, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Field.Renormalization": {"total_audited": 17, "theorem_count": 17, "def_count": 0, "zero_axiom": 7, "standard_axiom": 10, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Field.VerificationInvariants": {"total_audited": 27, "theorem_count": 27, "def_count": 0, "zero_axiom": 11, "standard_axiom": 16, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Grammar.CWBridge": {"total_audited": 12, "theorem_count": 12, "def_count": 0, "zero_axiom": 5, "standard_axiom": 7, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Kernel.Verdict": {"total_audited": 1, "theorem_count": 1, "def_count": 0, "zero_axiom": 1, "standard_axiom": 0, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Logic.FixationEscape": {"total_audited": 28, "theorem_count": 28, "def_count": 0, "zero_axiom": 0, "standard_axiom": 28, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Logic.Sequent": {"total_audited": 2, "theorem_count": 2, "def_count": 0, "zero_axiom": 2, "standard_axiom": 0, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Semantics.AIScienceVerification": {"total_audited": 47, "theorem_count": 47, "def_count": 0, "zero_axiom": 0, "standard_axiom": 47, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Semantics.ClaimVitality": {"total_audited": 19, "theorem_count": 19, "def_count": 0, "zero_axiom": 2, "standard_axiom": 17, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Semantics.DyingProofDetection": {"total_audited": 41, "theorem_count": 41, "def_count": 0, "zero_axiom": 1, "standard_axiom": 40, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Semantics.Framework": {"total_audited": 4, "theorem_count": 4, "def_count": 0, "zero_axiom": 0, "standard_axiom": 4, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Semantics.MetaTree": {"total_audited": 15, "theorem_count": 15, "def_count": 0, "zero_axiom": 1, "standard_axiom": 14, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Semantics.MortalInvariants": {"total_audited": 30, "theorem_count": 30, "def_count": 0, "zero_axiom": 5, "standard_axiom": 25, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Semantics.OpenCIC": {"total_audited": 32, "theorem_count": 32, "def_count": 0, "zero_axiom": 6, "standard_axiom": 26, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Semantics.OpenFormalismsSynthesis": {"total_audited": 20, "theorem_count": 20, "def_count": 0, "zero_axiom": 0, "standard_axiom": 20, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Semantics.SearchOpenLanguage": {"total_audited": 51, "theorem_count": 51, "def_count": 0, "zero_axiom": 2, "standard_axiom": 49, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Social.BioConstraintClosure": {"total_audited": 29, "theorem_count": 29, "def_count": 0, "zero_axiom": 2, "standard_axiom": 27, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Social.CoemergentEvaluation": {"total_audited": 33, "theorem_count": 33, "def_count": 0, "zero_axiom": 0, "standard_axiom": 33, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Social.EcosystemBowTie": {"total_audited": 7, "theorem_count": 7, "def_count": 0, "zero_axiom": 3, "standard_axiom": 4, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Social.HumanistGovernance": {"total_audited": 35, "theorem_count": 35, "def_count": 0, "zero_axiom": 8, "standard_axiom": 27, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Social.LegalInterpretationFibers": {"total_audited": 32, "theorem_count": 32, "def_count": 0, "zero_axiom": 7, "standard_axiom": 25, "sorry_count": 0, "custom_axiom_count": 0},
        "Noetarium.Social.SocialFact": {"total_audited": 12, "theorem_count": 12, "def_count": 0, "zero_axiom": 9, "standard_axiom": 3, "sorry_count": 0, "custom_axiom_count": 0},
    },
}

_DIAG_RE = re.compile(r"^(.*?):(\d+):(\d+):\s*(error|warning|info)(?:\([^)]*\))?:\s*(.*)$")
_LAKE_DIAG_RE = re.compile(r"^(error|warning|info):\s*(.*?):(\d+):(\d+):\s*(.*)$")
_NO_AXIOMS_RE = re.compile(r"^'(.+)'\s+does not depend on any axioms\s*$")
_DEP_AXIOMS_RE = re.compile(r"^'(.+)'\s+depends on axioms:\s*\[(.*)\]\s*$")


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
        'export PATH="${ELAN_HOME:-$HOME/.elan}/bin:$HOME/.elan/bin:$PATH"\n'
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
export PATH="${{ELAN_HOME:-$HOME/.elan}}/bin:$HOME/.elan/bin:$PATH"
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
export PATH="${{ELAN_HOME:-$HOME/.elan}}/bin:$HOME/.elan/bin:$PATH"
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

    b64 = base64.b64encode(normalized.encode("utf-8")).decode("ascii")
    script = f"""set -euo pipefail
export PATH="${{ELAN_HOME:-$HOME/.elan}}/bin:$HOME/.elan/bin:$PATH"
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


def audit_kernel_environment(
    lean_dir: Path = FORMAL_LEAN_DIR,
    workdir: str | None = None,
    *,
    sync_first: bool = False,
    timeout: int = 300,
) -> dict[str, object]:
    """Query Lean 4's live kernel environment for every `#print axioms` entry in `Tests/AuditAll.lean`.

    Uses `Environment.find?`, `Environment.getModuleIdxFor?`, `env.header.moduleNames`,
    `ConstantInfo` (`thmInfo` vs `defnInfo`), and `Lean.collectAxioms` directly in Lean 4 so
    declaration counts, defining modules, declaration kinds, and axiom sets are 100% kernel-derived.
    """
    if sync_first:
        sync_workspace(lean_dir=lean_dir, workdir=workdir)
    audit_path = lean_dir / "Tests" / "AuditAll.lean"
    if not audit_path.exists():
        raise FileNotFoundError(f"Expected Lean audit file at {audit_path}")
    audit_names = [
        ln.strip()[len("#print axioms ") :]
        for ln in audit_path.read_text(encoding="utf-8").splitlines()
        if ln.strip().startswith("#print axioms ")
    ]
    if len(audit_names) != len(set(audit_names)):
        raise ValueError("Duplicate `#print axioms` entry detected in Tests/AuditAll.lean")

    lean_names = ",\n  ".join(f"`{name}" for name in audit_names)
    meta_source = f"""import Noetarium
import CaseStudies
import Lean

open Lean

private def auditNames : List Name := [
  {lean_names}
]

#eval show CoreM Unit from do
  let env ← getEnv
  let mut rows : List String := []
  for n in auditNames do
    let some ci := env.find? n
      | throwError "Declaration not found in kernel environment: {{n}}"
    let kind := match ci with
      | .thmInfo _ => "theorem"
      | .defnInfo _ => "def"
      | .axiomInfo _ => "axiom"
      | .opaqueInfo _ => "opaque"
      | .quotInfo _ => "quot"
      | .inductInfo _ => "inductive"
      | .ctorInfo _ => "ctor"
      | .recInfo _ => "recursor"
    let modName := match env.getModuleIdxFor? n with
      | some idx => toString (env.header.moduleNames[idx.toNat]!)
      | none => "<current>"
    let axs ← Lean.collectAxioms n
    let axList := axs.toList.map toString
    let axJson := "[" ++ String.intercalate "," (axList.map (fun s => "\\"" ++ s ++ "\\"")) ++ "]"
    rows := rows ++ ["{{\\"name\\":\\"" ++ toString n ++ "\\",\\"module\\":\\"" ++ modName ++ "\\",\\"kind\\":\\"" ++ kind ++ "\\",\\"axioms\\":" ++ axJson ++ "}}"]
  IO.println ("KERNEL_AUDIT_JSON:[" ++ String.intercalate "," rows ++ "]")
"""

    cert = check_source(
        meta_source,
        filename="_KernelEnvironmentAudit.lean",
        sync_first=False,
        lean_dir=lean_dir,
        workdir=workdir,
        timeout=timeout,
    )
    if cert["exit_code"] != 0:
        raise RuntimeError(f"Lean kernel environment audit failed:\n{cert['raw_output']}")

    json_payload = None
    for ln in str(cert["raw_output"]).splitlines():
        if ln.startswith("KERNEL_AUDIT_JSON:"):
            json_payload = ln[len("KERNEL_AUDIT_JSON:") :]
            break
    if json_payload is None:
        raise RuntimeError("Lean kernel environment audit emitted no KERNEL_AUDIT_JSON payload")

    rows: list[dict[str, object]] = json.loads(json_payload)
    per_mod: dict[str, dict[str, int]] = {}
    non_theorems: list[dict[str, object]] = []
    zero_ax = 0
    std_ax = 0
    sorry_cnt = 0
    custom_cnt = 0

    for row in rows:
        mod = str(row["module"])
        kind = str(row["kind"])
        axs = [str(a) for a in row["axioms"]]  # type: ignore[union-attr]
        has_sorry = any("sorryAx" in a for a in axs)
        custom = [a for a in axs if a not in STANDARD_LEAN_AXIOMS and "sorryAx" not in a]
        rec = per_mod.setdefault(
            mod,
            {
                "total_audited": 0,
                "theorem_count": 0,
                "def_count": 0,
                "zero_axiom": 0,
                "standard_axiom": 0,
                "sorry_count": 0,
                "custom_axiom_count": 0,
            },
        )
        rec["total_audited"] += 1
        if kind == "theorem":
            rec["theorem_count"] += 1
        else:
            if kind == "def":
                rec["def_count"] += 1
            non_theorems.append(row)
        if has_sorry:
            rec["sorry_count"] += 1
            sorry_cnt += 1
        if custom:
            rec["custom_axiom_count"] += 1
            custom_cnt += 1
        if not axs:
            rec["zero_axiom"] += 1
            zero_ax += 1
        elif not has_sorry and not custom:
            rec["standard_axiom"] += 1
            std_ax += 1

    project_modules = sorted(
        ".".join(p.relative_to(lean_dir).with_suffix("").parts)
        for p in lean_dir.rglob("*.lean")
        if ".lake" not in p.parts
        and not p.relative_to(lean_dir).parts[0] == "Tests"
    )
    import_roots = sorted(m for m in project_modules if m not in per_mod)

    return {
        "ok": sorry_cnt == 0 and custom_cnt == 0 and len(rows) == len(audit_names),
        "schema_version": "phase8-lean-audit-v1",
        "derived_from_lean_environment": True,
        "toolchain": lean_toolchain_text(lean_dir),
        "totals": {
            "total_audited_declarations": len(rows),
            "distinct_audited_declarations": len({str(r["name"]) for r in rows}),
            "lean_theorem_count": sum(r["theorem_count"] for r in per_mod.values()),
            "lean_def_count": sum(r["def_count"] for r in per_mod.values()),
            "non_theorem_declarations": non_theorems,
            "project_modules_total": len(project_modules),
            "declaration_bearing_modules": len(per_mod),
            "import_root_modules": import_roots,
            "zero_axiom_count": zero_ax,
            "standard_axiom_count": std_ax,
            "sorry_count": sorry_cnt,
            "custom_axiom_count": custom_cnt,
        },
        "per_module_theorem_counts": dict(sorted(per_mod.items())),
    }
