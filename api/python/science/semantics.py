"""Space-agnostic semantic verification, Lean 4 certificate execution, and diagram rendering (ADR 0185).

Composes three Noetarium layers cleanly:
  1. Pure C++20 foundations (`kategoria`, `apodeixis`, `hermeneia`) via `api/cpp/engines/semantics/main.cpp`
     (built and queried through `science.engines.Engine`).
  2. Real Lean 4 + Mathlib4 kernel verification (`science.lean`) with `#print axioms` auditing.
  3. Standalone SVG/HTML categorical proof diagram emission via `visualization/js/categories/proofs.js`.
"""

from __future__ import annotations

import hashlib
import json
import subprocess
from pathlib import Path
from typing import Any, Callable, Mapping, Sequence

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


# ---- Deterministic Request-Bound External Provider Checking (ADR 0185 / Prop. exact-witness) -----------------------


def canonical_sha256(value: Any) -> str:
    """Deterministic SHA-256 over canonical ASCII JSON (rejecting NaN/Infinity)."""
    raw = json.dumps(value, ensure_ascii=True, sort_keys=True, separators=(",", ":"), allow_nan=False).encode("ascii")
    return hashlib.sha256(raw).hexdigest()


def make_provider_request(
    package_snapshot: Mapping[str, Any],
    *,
    reading: str,
    case_id: str,
    support: Sequence[str],
    question: str,
    true_means: str,
    source_reference: str = "",
) -> dict[str, Any]:
    """Bind an external/LLM provider query to exact local inputs and SHA-256 digests."""
    body = {
        "protocol": "noetarium-provider/1",
        "operation": "partition",
        "snapshot_sha256": canonical_sha256(package_snapshot),
        "reading": reading,
        "case": case_id,
        "question": question,
        "true_means": true_means,
        "source_reference": source_reference,
        "support": list(support),
    }
    return {"request_sha256": canonical_sha256(body), "request": body}


def evaluate_support_partition(
    support: Sequence[str],
    judge: Callable[[str], bool],
) -> dict[str, Any]:
    """Compute exact 4-valued SupportStatus (`noSupport`, `onlyFalse`, `onlyTrue`, `both`) and witness sets."""
    false_w: set[str] = set()
    true_w: set[str] = set()
    for branch in support:
        if judge(branch):
            true_w.add(branch)
        else:
            false_w.add(branch)
    if not false_w and not true_w:
        status = "noSupport"
    elif false_w and not true_w:
        status = "onlyFalse"
    elif true_w and not false_w:
        status = "onlyTrue"
    else:
        status = "both"
    return {
        "status": status,
        "false_witnesses": sorted(false_w),
        "true_witnesses": sorted(true_w),
    }


def check_provider_submission(
    request_envelope: Mapping[str, Any],
    submission: Mapping[str, Any] | None,
    judge: Callable[[str], bool],
) -> dict[str, Any]:
    """Independently verify a recorded external/LLM provider answer against local evaluation.

    Distinguishes four dispositions cleanly:
      - `missing`:      no submission provided;
      - `needs_review`: provider explicitly referred the case for human review;
      - `accepted`:     exact request_sha256 match, duplicate-free witnesses, exact status & witness-set match;
      - `rejected`:     digest mismatch, malformed payload, duplicate witness, status mismatch, or misplaced witness.
    """
    request_id = str(request_envelope["request_sha256"])
    support = list(request_envelope["request"]["support"])
    record: dict[str, Any] = {"request_sha256": request_id}
    if submission is None:
        return {**record, "disposition": "missing"}
    if not isinstance(submission, Mapping):
        return {**record, "disposition": "rejected", "reason": "submission must be a JSON object"}

    kind = submission.get("kind")
    provider = submission.get("provider")
    if not isinstance(provider, str) or not provider.strip():
        return {**record, "disposition": "rejected", "reason": "provider name must be a non-empty string"}
    record["provider"] = provider
    if submission.get("request_sha256") != request_id:
        return {**record, "disposition": "rejected", "reason": "request_sha256 does not match locally constructed request"}

    if kind == "needs_review":
        reason = submission.get("reason")
        if not isinstance(reason, str) or not reason.strip():
            return {**record, "disposition": "rejected", "reason": "needs_review submission requires a non-empty reason"}
        return {**record, "disposition": "needs_review", "reason": reason}

    if kind != "answer":
        return {**record, "disposition": "rejected", "reason": "submission kind must be 'answer' or 'needs_review'"}

    expected = evaluate_support_partition(support, judge)
    if submission.get("status") != expected["status"]:
        return {
            **record,
            "disposition": "rejected",
            "reason": f"status mismatch: got {submission.get('status')!r}, expected {expected['status']!r}",
        }

    for side in ("false_witnesses", "true_witnesses"):
        raw_list = submission.get(side)
        if not isinstance(raw_list, list) or not all(isinstance(x, str) for x in raw_list):
            return {**record, "disposition": "rejected", "reason": f"{side} must be a list of strings"}
        received = set(raw_list)
        if len(received) != len(raw_list):
            return {**record, "disposition": "rejected", "reason": f"duplicate branch in {side}"}
        correct = set(expected[side])
        if received != correct:
            return {
                **record,
                "disposition": "rejected",
                "reason": f"{side} mismatch: missing {sorted(correct - received)!r}, unexpected {sorted(received - correct)!r}",
            }

    return {
        **record,
        "disposition": "accepted",
        "grade": "C",
        "status": expected["status"],
        "false_witnesses": expected["false_witnesses"],
        "true_witnesses": expected["true_witnesses"],
    }


def export_lean_proof_diagram_json(lean_expr: str = "Noetarium.Category.Diagram.threeStateProofJson") -> dict[str, Any]:
    """Evaluate a proof-carrying Lean 4 diagram JSON string in `Noetarium.Category.Diagram` and parse it."""
    src = f"import Noetarium.Category.Diagram\n#eval IO.println {lean_expr}\n"
    res = lean.check_source(src, filename="_DiagramExport.lean")
    if not res["ok"]:
        raise RuntimeError(f"Lean diagram export failed: {res['raw_output']}")
    for line in res["raw_output"].splitlines():
        line = line.strip()
        if line.startswith("{") and line.endswith("}"):
            return json.loads(line)
    raise RuntimeError(f"No JSON diagram line found in Lean output: {res['raw_output']}")

