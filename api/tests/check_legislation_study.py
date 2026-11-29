"""End-to-end cross-stack verification of the Step 5 International Law Case Study (UNCLOS Art. 121(3) & VCLT Arts. 31-33).

Exercises every layer together in one reproducible run:
  1. Pure C++20 `domains/legislation` (`treaties` + `drafting`, bridging `domains/law` + `domains/policy`) via `science.legislation`
  2. Real Lean 4 + Mathlib4 kernel proofs (`formal/lean/CaseStudies/UNCLOS121.lean` + C++-exported InterpretationPackage obligation)
  3. Real offline local neural & small LLM Grade C reasoners (`all-MiniLM-L6-v2`, `thenlper/gte-small`, `t5-small`) + Lean Lipschitz cert
  4. Standalone SVG categorical proof diagrams rendered via `visualization/js/categories/proofs.js`
"""

from __future__ import annotations

import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import legislation

checks = 0
failures = 0


def check(name: str, condition: bool, detail: str = "") -> None:
    global checks, failures
    checks += 1
    if condition:
        print(f"ok    {name}")
    else:
        failures += 1
        print(f"FAIL  {name}" + (f" -- {detail}" if detail else ""))


def main() -> int:
    # Preview SVGs go to scratch workspace (never committed) if present; else None.
    scratch_preview = ROOT / ".tmp-working-space-legislation-dont-commit" / "preview"
    svg_dir = scratch_preview if scratch_preview.parent.exists() else None

    study = legislation.run_unclos_end_to_end(include_neural=True, svg_output_dir=svg_dir)
    jur = study["cpp"]["juridical"]
    draft = study["cpp"]["drafting"]

    # 1. C++ UNCLOS Art. 121(3) + VCLT Arts. 31-33 juridical verification
    feat = {f["feature_id"]: f for f in jur["features"]}
    check(
        "C++ legislation engine certifies UNCLOS Art. 121(3) normative standings across all 4 maritime features",
        jur["treaty_binding"]["status"] == "holds"
        and feat["barren_reef"]["eez_standing"] == "untenable"
        and feat["inhabited_island"]["eez_standing"] == "clear"
        and feat["artisanal_islet"]["eez_standing"] == "arguable"
        and feat["artisanal_islet"]["support_status"] == "both"
        and feat["reclaimed_outpost"]["eez_standing"] == "arguable",
        str(feat),
    )
    check(
        "C++ legislation engine certifies multilingual gluing obstruction, 4-forum Čech H¹ holonomy, noncommutativity, H/~ (3 classes), and joint archive (3/4)",
        jur["alignment_classification"] == "incommensurable"
        and jur["gluing_inhabited_island"] == "glued"
        and jur["gluing_artisanal_islet"] == "overlap_mismatch"
        and jur["cech_h1_holonomy"] != 0
        and not jur["procedural"]["paths_commute"]
        and not jur["procedural"]["update_commutes"]
        and jur["procedural"]["coarsest_stable_classes"] == 3
        and jur["procedural"]["joint_archive_realisable"] == 3,
        str(jur["procedural"]),
    )
    check(
        "C++ legislation engine detects epistemic voice silencing even when terminal ruling (rock_no_eez) matches",
        jur["epistemic_procedural_justice"]["arrival_order_bifurcated"]
        and jur["epistemic_procedural_justice"]["voice_silencing_same_terminal_ruling"]
        and jur["epistemic_procedural_justice"]["voice_silencing_verdict"]["status"] == "undecided"
        and "input:voice_artisanal_fishers" in jur["epistemic_procedural_justice"]["silenced_voices"],
        str(jur["epistemic_procedural_justice"]),
    )

    # 2. C++ Legislative / Treaty Protocol Drafting Impact Analysis (P1 vs P2 vs P3)
    protos = {p["proposal_id"]: p for p in draft["protocols"]}
    p1 = protos["UNCLOS_Protocol_P1_DisjunctiveClarity"]
    p2 = protos["UNCLOS_Protocol_P2_NaturalCapacity"]
    p3 = protos["UNCLOS_Protocol_P3_JointStewardship"]
    check(
        "C++ drafting engine distinguishes P1 (legacy registry upgrade needed), P2 (policy evidence gap + voices blocked), and P3 (stewardship + voices gained)",
        p1["arguable_after"] == 0
        and not p1["legacy_registry_sufficient"]
        and p1["required_stable_classes"] == 3
        and p2["legacy_registry_sufficient"]
        and p2["policy_necessary_gaps"] == 1
        and len(p2["voices_blocked_after"]) == 2
        and p3["policy_verdict"]["status"] == "holds"
        and p3["policy_necessary_gaps"] == 0
        and len(p3["voices_gained_vs_baseline"]) == 2
        and len(p3["voices_blocked_after"]) == 0,
        f"p1={p1['summary_verdict']}, p2={p2['summary_verdict']}, p3={p3['summary_verdict']}",
    )

    # 3. Real Lean 4 + Mathlib4 kernel verification (both C++-exported Tribunal obligation AND CaseStudies/UNCLOS121.lean)
    check(
        "Lean 4 kernel verifies C++-exported Tribunal package obligation and C++ audit_lean confirms holds (zero sorry)",
        study["lean_package_certificate"]["ok"]
        and study["cpp_package_audit"]["ok"]
        and study["cpp_package_audit"]["verdict"]["status"] == "holds",
        str(study["lean_package_certificate"].get("raw_output", ""))[:300],
    )
    lean_cs = study["lean_case_study_certificate"]
    check(
        "Lean 4 kernel verifies all 12 theorems of CaseStudies/UNCLOS121.lean with zero sorry and standard axioms only",
        lean_cs["ok"]
        and len(lean_cs["audits"]) == 12
        and not any(a["uses_sorry"] for a in lean_cs["audits"])
        and not any(a["undeclared_axioms"] for a in lean_cs["audits"]),
        str(lean_cs.get("raw_output", ""))[:300],
    )

    # 4. Standalone SVG categorical proof diagrams generated from verified C++ verdicts
    svgs = study["svg_diagrams"]
    check(
        "all 4 UNCLOS categorical proof SVG diagrams render cleanly via visualization/js/categories/proofs.js",
        len(svgs) == 4 and all(v["is_svg"] and v["bytes"] > 500 for v in svgs.values()),
        str(svgs),
    )

    # 5. Real offline Step 4 neural & small LLM integration on UNCLOS Art. 121(3)
    neural = study["neural"]
    check(
        "offline local neural encoders (MiniLM + GTE-small) and Lean 4 Lipschitz cert verify inhabited_island at Grade C",
        neural["minilm"]["runtime_mode"] == "real_local_weights"
        and neural["gte"]["runtime_mode"] == "real_local_weights"
        and neural["minilm"]["package"]["provenance"]["grade"] == "C"
        and neural["lean_lipschitz_certificate"]["certified"]
        and neural["cross_model_comparison"]["covers_all_cases"],
        str(neural.get("lean_lipschitz_certificate")),
    )
    check(
        "offline local small LLM (t5-small) audit enforces Grade C and anti-silent-repair on UNCLOS Art. 121(3)",
        neural["small_llm_audit"]["grade"] == "C"
        and neural["small_llm_audit"]["provider_audit"]["disposition"] in ("needs_review", "accepted"),
        str(neural["small_llm_audit"]["provider_audit"]),
    )

    print(f"\n{checks - failures} of {checks} checks passed.")
    return 0 if failures == 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
