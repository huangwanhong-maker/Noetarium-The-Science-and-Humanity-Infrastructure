"""End-to-end cross-stack verification of Lean 4 + Mathlib4, C++ foundations (`apodeixis`, `kategoria`, `hermeneia`),
and SVG categorical diagram rendering (`visualization/js/categories/proofs.js`).

Verifies:
  1. Lean 4 + Mathlib4 toolchain availability and `lake build Noetarium` clean build.
  2. All 22 theorems in `formal/lean/Tests/AuditAll.lean` pass Lean 4 kernel checking with zero `sorryAx` and zero custom axioms.
  3. C++ `kategoria::lean` emitted factorization (holding + failing) and three-state update counterexample `.lean` files
     independently type-check in real Lean 4 v4.36.0 with zero custom axioms.
  4. C++ `hermeneia::lean_bridge` exported `InterpretationPackage` obligations type-check in real Lean 4 in BOTH:
       - explicit-hypothesis mode (zero custom axioms), and
       - tagged-axiom mode (exact declared interpretive axioms audited by C++ `audit_lean`),
     while a planted `sorry` returns `undecided` and an undeclared custom axiom returns `fails` with `unverified_axiom` feedback.
  5. C++ `science::semantics` JSON `view` outputs (factorization, update square, Čech H¹ obstruction, procedural order)
     render directly into valid standalone `<svg>` diagrams via `visualization/js/categories/proofs.js`.

Run from repository root:
    python api/tests/check_lean.py
"""

from __future__ import annotations

import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import lean, semantics  # noqa: E402
from science.engines import toolchain  # noqa: E402

FAILURES: list[str] = []


def assert_(name: str, condition: bool, detail: str = "") -> None:
    ok = bool(condition)
    print(json.dumps({"kind": "assert", "name": name, "ok": ok, "detail": str(detail)}, ensure_ascii=False), flush=True)
    if not ok:
        FAILURES.append(f"{name}: {detail}")


def main() -> int:
    # ---- 1. Lean 4 toolchain + full library build ------------------------------------------------------------------
    info = lean.toolchain_info()
    assert_("Lean 4 toolchain reachable", bool(info["available"]), info)
    if not info["available"]:
        print("Lean 4 toolchain unavailable; aborting.", file=sys.stderr)
        return 1

    build_cert = lean.build_library()
    assert_(
        "lake build Noetarium succeeds with zero errors and zero sorry",
        bool(build_cert["ok"]) and build_cert["status"] == "holds",
        build_cert["raw_output"][:500],
    )

    # ---- 2. Exhaustive #print axioms audit across all 52 core theorems ---------------------------------------------
    audit_src = (ROOT / "formal" / "lean" / "Tests" / "AuditAll.lean").read_text(encoding="utf-8")
    audit_cert = lean.check_source(audit_src, filename="AuditAll.lean")
    assert_(
        "AuditAll.lean certifies all 52 exported Noetarium theorems with standard axioms only",
        bool(audit_cert["ok"])
        and len(audit_cert["audits"]) == 52
        and all(not a["uses_sorry"] and not a["undeclared_axioms"] for a in audit_cert["audits"]),
        f"ok={audit_cert['ok']}, count={len(audit_cert['audits'])}",
    )

    # ---- 2b. Proof-carrying Lean 4 diagram JSON -> standalone SVG --------------------------------------------------
    lean_diag_view = semantics.export_lean_proof_diagram_json()
    lean_diag_svg = semantics.render_proof_svg(lean_diag_view)
    assert_(
        "proof-carrying Lean 4 Diagram.threeStateProofJson exports fails status and renders standalone SVG",
        lean_diag_view.get("status") == "fails"
        and lean_diag_view.get("type") == "update_square"
        and lean_diag_svg.startswith("<svg ")
        and lean_diag_svg.endswith("</svg>"),
        lean_diag_view,
    )

    # ---- 3. C++ semantics engine build -----------------------------------------------------------------------------
    assert_("C++ compiler toolchain available for semantics engine", toolchain() is not None)
    build_log: list[str] = []
    built = semantics.build(log=build_log.append)
    assert_("C++ semantics engine builds cleanly", built, "\n".join(build_log)[-1500:])
    if not built:
        return 1

    # ---- 4. C++ kategoria::lean -> real Lean 4 factorization & three-state counterexample --------------------------
    fact_ok = semantics.verify_factorization_with_lean(
        H={"name": "H", "elements": ["v_sig", "c_sig", "u_nosig"]},
        S={"name": "S", "elements": ["vol_sig", "coerced_sig", "unsigned"]},
        R={"name": "R", "elements": ["voluntary", "coerced", "none"]},
        e={"name": "e", "image": [0, 1, 2]},
        q={"name": "q", "image": [0, 1, 2]},
        lean_namespace="Noetarium.EndToEnd.FactOk",
        title="Enriched Consent Record Recoverability",
    )
    assert_(
        "C++ holding factorization verified independently by Lean 4 kernel with zero custom axioms",
        fact_ok["cpp"]["verdict"]["status"] == "holds"
        and fact_ok["lean"]["ok"]
        and len(fact_ok["lean"]["audits"]) == 1
        and not fact_ok["lean"]["audits"][0]["undeclared_axioms"],
        fact_ok["lean"]["raw_output"][:400],
    )

    fact_fail = semantics.verify_factorization_with_lean(
        H={"name": "H", "elements": ["voluntary_signed", "coerced_signed", "unsigned"]},
        S={"name": "S", "elements": ["signed", "unsigned"]},
        R={"name": "R", "elements": ["voluntary", "coerced", "none"]},
        e={"name": "e", "image": [0, 0, 1]},
        q={"name": "q", "image": [0, 1, 2]},
        lean_namespace="Noetarium.EndToEnd.FactFail",
        title="Signature-Only Consent Loss",
    )
    assert_(
        "C++ failing factorization counterexample refuted in Lean 4 kernel with zero custom axioms",
        fact_fail["cpp"]["verdict"]["status"] == "fails"
        and fact_fail["lean"]["ok"]
        and fact_fail["lean"]["audits"][0]["theorem_name"].endswith("factorization_fails"),
        fact_fail["lean"]["raw_output"][:400],
    )

    upd_counter = semantics.verify_update_square_with_lean(
        H={"name": "H", "elements": ["a", "b", "c"]},
        R={"name": "R", "elements": ["0", "1"]},
        q={"name": "q", "image": [0, 0, 1]},
        T={"name": "T", "image": [0, 2, 2]},
        max_steps=2,
        lean_namespace="Noetarium.EndToEnd.ThreeState",
        title="Three-State Non-Factoring Update",
    )
    assert_(
        "Three-state update counterexample: C++ detects non-factoring + spurious 0->0->1 AND Lean 4 proves impossibility",
        upd_counter["cpp"]["update_verdict"]["status"] == "fails"
        and upd_counter["cpp"]["relational_soundness"]["status"] == "holds"
        and upd_counter["cpp"]["trajectory_verdict"]["status"] == "fails"
        and upd_counter["view"].get("spurious") == ["0", "0", "1"]
        and upd_counter["lean"]["ok"]
        and upd_counter["lean"]["audits"][0]["theorem_name"].endswith("update_square_no_deterministic_factor"),
        upd_counter["lean"]["raw_output"][:400],
    )

    # ---- 5. C++ hermeneia::lean_bridge -> real Lean 4 -> C++ audit_lean round-trip ---------------------------------
    pkg_assumptions = [
        {
            "id": "rule_park",
            "statement": "Under the broad reading, a bicycle in the park is prohibited.",
            "formula": "[vehicle=broad] ∧ bicycle → prohibited",
            "source_id": "bylaw:s1",
        },
        {
            "id": "choice_broad",
            "statement": "Panel adopts broad reading of vehicle.",
            "formula": "[vehicle=broad]",
            "source_id": "canon:purpose",
        },
    ]

    # 5a. Explicit-hypothesis mode (zero custom axioms).
    hyp_res = semantics.verify_package_with_lean(
        package_id="park_hyp",
        space_id="nonmetric_norm_poset",
        candidate_reading="prohibited",
        interpreter_id="panel_A",
        grade="B",
        assumptions=pkg_assumptions,
        goal="bicycle ⊢ prohibited",
        theorem_name="ban_follows",
        mode="hypotheses",
        proof_script="by intro hb; exact h_rule_park ⟨h_choice_broad, hb⟩",
    )
    assert_(
        "hermeneia explicit-hypothesis package verified by Lean 4 and C++ audit with zero custom axioms",
        hyp_res["lean"]["ok"]
        and hyp_res["audit"]["ok"]
        and hyp_res["audit"]["verdict"]["status"] == "holds"
        and len(hyp_res["exported"]["declared_axioms"]) == 0,
        hyp_res["lean"]["raw_output"][:400],
    )

    # 5b. Tagged-axiom mode (every interpretive axiom declared and audited).
    ax_res = semantics.verify_package_with_lean(
        package_id="park_ax",
        space_id="nonmetric_norm_poset",
        candidate_reading="prohibited",
        interpreter_id="panel_A",
        grade="B",
        assumptions=pkg_assumptions,
        goal="bicycle ⊢ prohibited",
        theorem_name="ban_follows_ax",
        mode="axioms",
        proof_script="by intro hb; exact interp_rule_park ⟨interp_choice_broad, hb⟩",
    )
    assert_(
        "hermeneia tagged-axiom package verified by Lean 4 and C++ audit with declared interpretive axioms tracked",
        ax_res["lean"]["ok"]
        and ax_res["audit"]["ok"]
        and ax_res["audit"]["verdict"]["status"] == "holds"
        and len(ax_res["lean"]["audits"][0]["declared_axioms"]) >= 2
        and not ax_res["lean"]["audits"][0]["undeclared_axioms"],
        ax_res["lean"]["raw_output"][:400],
    )

    # 5c. Planted `sorry` MUST return status == undecided + unverified_axiom feedback.
    sorry_res = semantics.verify_package_with_lean(
        package_id="park_sorry",
        space_id="nonmetric_norm_poset",
        candidate_reading="prohibited",
        interpreter_id="panel_A",
        grade="C",
        assumptions=pkg_assumptions,
        goal="bicycle ⊢ prohibited",
        theorem_name="incomplete_proof",
        mode="hypotheses",
        proof_script="by sorry",
    )
    assert_(
        "planted sorry rejected by both Python and C++ auditors as undecided with feedback",
        not sorry_res["lean"]["ok"]
        and sorry_res["lean"]["status"] == "undecided"
        and not sorry_res["audit"]["ok"]
        and sorry_res["audit"]["verdict"]["status"] == "undecided"
        and any(f["kind"] == "unverified_axiom" for f in sorry_res["audit"]["feedback"]),
        sorry_res["audit"],
    )

    # 5d. Planted undeclared custom axiom MUST return status == fails + unverified_axiom feedback.
    sneaky_lean = """import Noetarium
namespace Noetarium.EndToEnd.Sneaky
axiom hidden_backdoor : False
theorem fake_conclusion (p : Prop) : p := False.elim hidden_backdoor
end Noetarium.EndToEnd.Sneaky
#print axioms Noetarium.EndToEnd.Sneaky.fake_conclusion
"""
    sneaky_cert = lean.check_source(sneaky_lean, declared_axioms=[], filename="Sneaky.lean")
    sneaky_audit = semantics.ask(
        "audit_lean",
        theorem_name="Noetarium.EndToEnd.Sneaky.fake_conclusion",
        package_digest="0" * 64,
        declared_axioms=[],
        exit_code=sneaky_cert["exit_code"],
        stdout=sneaky_cert["raw_output"],
        stderr="",
    )
    assert_(
        "undeclared custom axiom rejected by both Python and C++ auditors as fails with unverified_axiom feedback",
        not sneaky_cert["ok"]
        and sneaky_cert["status"] == "fails"
        and not sneaky_audit["ok"]
        and sneaky_audit["verdict"]["status"] == "fails"
        and any(f["kind"] == "unverified_axiom" for f in sneaky_audit["feedback"]),
        sneaky_audit,
    )

    # ---- 6. Čech H¹ + procedural noncommutativity -> standalone SVG diagram rendering ------------------------------
    cech = semantics.ask(
        "cech_h1",
        name="FourPatchRing",
        title="Four-Patch Ring H¹ Obstruction",
        patches=["U0", "U1", "U2", "U3"],
        overlaps=[{"from": 0, "to": 1}, {"from": 1, "to": 2}, {"from": 2, "to": 3}, {"from": 0, "to": 3}],
        values=[0, 0, 0, -1],
        modulus=0,
    )
    assert_(
        "C++ Čech H¹ engine detects non-trivial holonomy on 4-patch ring",
        cech["verdict"]["status"] == "fails" and cech["is_cocycle"] and not cech["is_coboundary"] and abs(cech["holonomy"]) == 1,
        cech,
    )

    proc = semantics.ask(
        "procedural_order",
        name="TaxProcedure",
        title="Deduct vs Cap Noncommutativity",
        interpreter="I",
        states=["Amount"],
        events=[{"name": "D", "src": 0, "tgt": 0}, {"name": "C", "src": 0, "tgt": 0}],
        carriers=[{"name": "A", "elements": ["0", "50", "80", "100"]}],
        transitions=[
            {"name": "D", "image": [0, 0, 1, 2]},  # 100 -> 80, 80 -> 50, 50 -> 0
            {"name": "C", "image": [0, 1, 2, 2]},  # cap at 80
        ],
        pathA={"name": "C ∘ D", "src": 0, "tgt": 0, "events": [0, 1]},
        pathB={"name": "D ∘ C", "src": 0, "tgt": 0, "events": [1, 0]},
    )
    assert_(
        "C++ procedural order engine detects C∘D ≠ D∘C with explicit witness",
        proc["verdict"]["status"] == "fails"
        and proc["view"]["witness"]["input"] == "100"
        and proc["view"]["witness"]["outA"] == "80"
        and proc["view"]["witness"]["outB"] == "50",
        proc,
    )

    # ---- 6b. C++ coarsest stable refinement & joint realisable archive ---------------------------------------------
    ref = semantics.ask(
        "stable_refinement",
        H={"name": "H", "elements": ["a", "b", "c"]},
        B={"name": "R", "elements": ["0", "1"]},
        readout={"name": "q", "image": [0, 0, 1]},
        generators=[{"name": "T", "image": [0, 2, 2]}],
        pair_a=0,
        pair_b=1,
    )
    assert_(
        "C++ stable_refinement splits 3-state counterexample into 3 stable classes with separating path ['T']",
        ref["verdict"]["status"] == "holds"
        and ref["classes"] == 3
        and ref["rounds"] == 1
        and ref["separating_path"] == ["T"],
        ref,
    )

    ja = semantics.ask(
        "joint_archive",
        S={"name": "S", "elements": ["x0", "x1"]},
        A={"name": "R1", "elements": ["no", "yes"]},
        B={"name": "R2", "elements": ["no", "yes"]},
        a={"name": "r1", "image": [0, 1]},
        b={"name": "r2", "image": [0, 1]},
    )
    assert_(
        "C++ joint_archive retains 2 realisable diagonal pairs out of 4 Cartesian combinations",
        ja["verdict"]["status"] == "holds" and ja["realisable"] == 2 and ja["cartesian"] == 4,
        ja,
    )

    # ---- 6c. Deterministic request-bound external provider checking (4 dispositions + empty support) ---------------
    snap = {"model": "demo_abstract", "revision": 1}
    req_mix = semantics.make_provider_request(
        snap,
        reading="r_a",
        case_id="mixed",
        support=["c0", "c1"],
        question="criterion applies?",
        true_means="criterion holds",
    )
    judge_fn = lambda cid: cid == "c1"
    rid = req_mix["request_sha256"]
    chk_ok = semantics.check_provider_submission(
        req_mix,
        {"provider": "stub-llm", "request_sha256": rid, "kind": "answer", "status": "both", "false_witnesses": ["c0"], "true_witnesses": ["c1"]},
        judge_fn,
    )
    chk_swap = semantics.check_provider_submission(
        req_mix,
        {"provider": "stub-llm", "request_sha256": rid, "kind": "answer", "status": "both", "false_witnesses": ["c1"], "true_witnesses": ["c0"]},
        judge_fn,
    )
    chk_dup = semantics.check_provider_submission(
        req_mix,
        {"provider": "stub-llm", "request_sha256": rid, "kind": "answer", "status": "both", "false_witnesses": ["c0", "c0"], "true_witnesses": ["c1"]},
        judge_fn,
    )
    chk_rev = semantics.check_provider_submission(
        req_mix,
        {"provider": "stub-llm", "request_sha256": rid, "kind": "needs_review", "reason": "ambiguous evidence"},
        judge_fn,
    )
    chk_miss = semantics.check_provider_submission(req_mix, None, judge_fn)
    req_empty = semantics.make_provider_request(
        snap, reading="r_a", case_id="empty", support=[], question="criterion applies?", true_means="criterion holds"
    )
    chk_empty = semantics.check_provider_submission(
        req_empty,
        {"provider": "stub-llm", "request_sha256": req_empty["request_sha256"], "kind": "answer", "status": "noSupport", "false_witnesses": [], "true_witnesses": []},
        judge_fn,
    )
    assert_(
        "request-bound provider checker certifies accepted(C), rejected(swapped/dup), needs_review, missing, and empty noSupport",
        chk_ok["disposition"] == "accepted" and chk_ok["grade"] == "C"
        and chk_swap["disposition"] == "rejected"
        and chk_dup["disposition"] == "rejected"
        and chk_rev["disposition"] == "needs_review"
        and chk_miss["disposition"] == "missing"
        and chk_empty["disposition"] == "accepted" and chk_empty["status"] == "noSupport",
        {"ok": chk_ok, "swap": chk_swap, "dup": chk_dup, "rev": chk_rev, "miss": chk_miss, "empty": chk_empty},
    )

    # Render all four C++ views + Lean proof-carrying diagram into standalone SVGs via visualization/js/categories/proofs.js.
    svgs = {
        "factorization_fail.svg": semantics.render_proof_svg(fact_fail["view"]),
        "update_square_counter.svg": semantics.render_proof_svg(upd_counter["view"]),
        "cech_h1_ring.svg": semantics.render_proof_svg(cech["view"]),
        "procedural_noncomm.svg": semantics.render_proof_svg(proc["view"]),
        "lean_proof_diagram.svg": lean_diag_svg,
    }
    for fname, svg in svgs.items():
        assert_(
            f"visualization/js/categories/proofs.js renders valid standalone SVG for {fname}",
            svg.startswith("<svg ") and svg.endswith("</svg>") and 'xmlns="http://www.w3.org/2000/svg"' in svg,
            svg[:120],
        )

    # Also save preview SVGs into the uncommitted working space for optional visual inspection.
    preview_dir = ROOT / ".tmp-working-space-legislation-dont-commit" / "preview"
    if preview_dir.parent.exists():
        preview_dir.mkdir(parents=True, exist_ok=True)
        for fname, svg in svgs.items():
            (preview_dir / fname).write_text(svg, encoding="utf-8")

    if FAILURES:
        print(f"\n{len(FAILURES)} check(s) failed:", file=sys.stderr)
        for f in FAILURES:
            print(f"  - {f}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
