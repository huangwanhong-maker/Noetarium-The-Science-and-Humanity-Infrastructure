"""Space-agnostic semantic verification, Lean 4 certificate execution, and diagram rendering (ADR 0185).

Composes three Noetarium layers cleanly:
  1. Pure C++20 foundations (`kategoria`, `apodeixis`, `hermeneia`) via `api/cpp/engines/semantics/main.cpp`
     (built and queried through `science.engines.Engine`).
  2. Real Lean 4 + Mathlib4 kernel verification (`science.lean`) with `#print axioms` auditing.
  3. Standalone SVG/HTML categorical proof diagram emission via `visualization/js/categories/proofs.js`.
"""

from __future__ import annotations

import json
import subprocess
from pathlib import Path
from typing import Any

from . import lean
from .engines import ROOT, Engine, EngineError  # noqa: F401

ENGINE = Engine(
    "api/semantics",
    source=ROOT / "api" / "cpp" / "engines" / "semantics" / "main.cpp",
    env="NOETARIUM_SEMANTICS_ENGINE",
)


def build(log=print) -> bool:
    """Compile the C++ semantics engine if stale; returns True when ready."""
    return ENGINE.build(log=log)


def ask(op: str, **kwargs: Any) -> dict[str, Any]:
    """Send a JSON request `{op, ...}` to the C++ semantics engine and return its result dict."""
    if not ENGINE.program.exists():
        build(log=lambda *_: None)
    return ENGINE.ask(op, **kwargs)


def verify_factorization_with_lean(
    H: dict[str, Any],
    S: dict[str, Any],
    R: dict[str, Any],
    e: dict[str, Any],
    q: dict[str, Any],
    *,
    lean_namespace: str = "Noetarium.API.FactorizationCheck",
    title: str = "Feature Recoverability",
) -> dict[str, Any]:
    """Run C++ finite factorization verification AND independently verify the emitted Lean 4 proof/refutation."""
    cpp_res = ask("factorization", H=H, S=S, R=R, e=e, q=q, lean_namespace=lean_namespace, title=title)
    lean_cert = lean.check_source(
        cpp_res["lean_source"],
        filename=f"{lean_namespace.split('.')[-1]}.lean",
    )
    return {
        "cpp": cpp_res,
        "lean": lean_cert,
        "view": cpp_res["view"],
    }


def verify_update_square_with_lean(
    H: dict[str, Any],
    R: dict[str, Any],
    q: dict[str, Any],
    T: dict[str, Any],
    *,
    max_steps: int = 2,
    lean_namespace: str = "Noetarium.API.UpdateSquareCheck",
    title: str = "Update Commutation",
) -> dict[str, Any]:
    """Run C++ update commutation + Rel soundness + trajectory realisability AND verify in Lean 4."""
    cpp_res = ask(
        "update_square",
        H=H,
        R=R,
        q=q,
        T=T,
        max_steps=max_steps,
        lean_namespace=lean_namespace,
        title=title,
    )
    lean_cert = lean.check_source(
        cpp_res["lean_source"],
        filename=f"{lean_namespace.split('.')[-1]}.lean",
    )
    return {
        "cpp": cpp_res,
        "lean": lean_cert,
        "view": cpp_res["view"],
    }


def verify_package_with_lean(
    *,
    package_id: str,
    space_id: str,
    candidate_reading: str,
    interpreter_id: str,
    grade: str,
    assumptions: list[dict[str, str]],
    goal: str,
    theorem_name: str = "conclusion",
    mode: str = "hypotheses",
    proof_script: str = "by tauto",
) -> dict[str, Any]:
    """Export an InterpretationPackage from C++ hermeneia::lean_bridge, run Lean 4, and audit back in C++."""
    exported = ask(
        "export_package",
        package_id=package_id,
        space_id=space_id,
        candidate_reading=candidate_reading,
        interpreter_id=interpreter_id,
        grade=grade,
        assumptions=assumptions,
        goal=goal,
        theorem_name=theorem_name,
        mode=mode,
        proof_script=proof_script,
    )
    lean_cert = lean.check_source(
        exported["lean_source"],
        declared_axioms=exported["declared_axioms"],
        filename=f"{package_id}_{theorem_name}.lean",
    )
    cpp_audit = ask(
        "audit_lean",
        theorem_name=exported["theorem_name"],
        package_digest=exported["package_digest"],
        declared_axioms=exported["declared_axioms"],
        exit_code=lean_cert["exit_code"],
        stdout=lean_cert["raw_output"],
        stderr="",
    )
    return {
        "exported": exported,
        "lean": lean_cert,
        "audit": cpp_audit,
    }


def render_proof_svg(view: dict[str, Any]) -> str:
    """Render a `view` JSON payload from `science::semantics` to standalone SVG via `visualization/js/categories/proofs.js`."""
    js_path = (ROOT / "visualization" / "js" / "categories" / "proofs.js").resolve().as_uri()
    script = f"""
import * as proofs from {json.dumps(js_path)};
const view = JSON.parse(process.argv[1]);
const map = {{
  factorization: proofs.svgFactorizationSquare,
  update_square: proofs.svgFactorizationSquare,
  rival_functors: proofs.svgRivalFunctors,
  sheaf_gluing: proofs.svgSheafGluing,
  procedural_paths: proofs.svgProceduralPaths,
}};
const fn = map[view.type];
if (!fn) {{
  console.error('Unknown proof view type:', view.type);
  process.exit(2);
}}
process.stdout.write(fn(view));
"""
    proc = subprocess.run(
        ["node", "--input-type=module", "-e", script, json.dumps(view, ensure_ascii=False)],
        capture_output=True,
        text=True,
        encoding="utf-8",
        timeout=30,
        check=False,
    )
    if proc.returncode != 0:
        raise RuntimeError(f"render_proof_svg failed: {proc.stderr or proc.stdout}")
    return proc.stdout
