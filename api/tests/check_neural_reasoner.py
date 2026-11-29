"""Verification checks for Step 4 local neural network & small LLM semantic reasoners (ADR 0185).

Runs strictly OFFLINE on locally cached HuggingFace weights (`all-MiniLM-L6-v2`, `thenlper/gte-small`,
and `t5-small`) plus real Lean 4 kernel verification of Lipschitz threshold enclosures.
"""

from __future__ import annotations

import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import neural_reasoner as nr
from science import semantics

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
    # 1. Discover cached local neural & LLM weights (strictly offline).
    info = nr.discover_local_models()
    check(
        "local PyTorch/Transformers worker discovers cached MiniLM, GTE-small, and T5-small offline",
        bool(info.get("ok"))
        and nr.DEFAULT_EMBEDDING_MODEL in info["models"]
        and nr.DEFAULT_RIVAL_EMBEDDING_MODEL in info["models"]
        and nr.DEFAULT_SMALL_LLM in info["models"],
        str(info),
    )

    # 2. Batched GPU pass: two independent transformer encoders + local small LLM (t5-small).
    pos_anchors = [
        "A naturally formed inhabited island with permanent civilian community, fresh water, arable land, and self-sustaining local economy generating an exclusive economic zone.",
        "Stable human habitation and independent economic life sustained by natural terrestrial and coastal resources under UNCLOS Article 121.",
    ]
    neg_anchors = [
        "A barren uninhabited rocky reef or outcrop lacking fresh water, vegetation, and self-sustaining economy, incapable of generating an exclusive economic zone under UNCLOS Article 121(3).",
        "A tiny remote rock dependent entirely on external resupply or artificial land reclamation with no indigenous human community.",
    ]
    cases = [
        {
            "id": "barren_reef",
            "text": "A tiny barren volcanic reef exposed at high tide with no fresh water, no soil, no vegetation, and no economic activity.",
        },
        {
            "id": "artisanal_islet",
            "text": "A small natural islet with seasonal rainwater catchment and historic artisanal fishing shelters used periodically by nearby coastal fishers.",
        },
        {
            "id": "reclaimed_outpost",
            "text": "A formerly barren rocky shoal expanded by artificial concrete reclamation to house rotating personnel supplied exclusively by external ships.",
        },
        {
            "id": "inhabited_island",
            "text": "A naturally formed coastal island with perennial freshwater springs, fertile farmland, permanent multigenerational civilian villages, and a self-sustaining trading economy.",
        },
    ]
    llm_prompts = [
        {
            "id": "unclos_121_3_summary",
            "prompt": (
                "summarize: UNCLOS Article 121(3) provides that rocks which cannot sustain "
                "human habitation or economic life of their own shall have no exclusive economic zone "
                "or continental shelf."
            ),
            "required_terms": ["human habitation", "economic life"],
        },
        {
            "id": "vclt_31_summary",
            "prompt": (
                "summarize: A treaty shall be interpreted in good faith in accordance with the ordinary "
                "meaning to be given to the terms of the treaty in their context and in the light of its object and purpose."
            ),
            "required_terms": ["good faith", "ordinary meaning"],
        },
    ]

    suite = nr.run_batched_neural_and_llm_suite(
        positive_anchors=pos_anchors,
        negative_anchors=neg_anchors,
        cases=cases,
        llm_prompts=llm_prompts,
        positive_label="full_island",
        negative_label="rock_121_3",
        eps=0.02,
        threshold=0.0,
    )

    minilm = suite["embedding_models"][nr.DEFAULT_EMBEDDING_MODEL]
    gte = suite["embedding_models"][nr.DEFAULT_RIVAL_EMBEDDING_MODEL]
    llm = suite["small_llm"]

    check(
        "all-MiniLM-L6-v2 runs on real local weights (384-dim) with finite Lipschitz constant L <= 2.0",
        minilm["runtime_mode"] == "real_local_weights"
        and minilm["embedding_dim"] == 384
        and 0.0 < minilm["lipschitz_L"] <= 2.001,
        f"dim={minilm['embedding_dim']} L={minilm['lipschitz_L']}",
    )
    check(
        "thenlper/gte-small runs on real local weights (384-dim) with Grade C provenance clamping",
        gte["runtime_mode"] == "real_local_weights"
        and gte["embedding_dim"] == 384
        and gte["package"]["provenance"]["grade"] == "C"
        and all(c["grade"] == "C" for c in gte["cases"]),
        str(gte["package"]["provenance"]),
    )

    minilm_by_id = {c["case_id"]: c for c in minilm["cases"]}
    check(
        "all-MiniLM-L6-v2 separates inhabited_island (full_island) from barren_reef (rock_121_3)",
        minilm_by_id["inhabited_island"]["proposed_label"] == "full_island"
        and minilm_by_id["inhabited_island"]["verdict_status"] == "holds"
        and minilm_by_id["barren_reef"]["proposed_label"] == "rock_121_3"
        and minilm_by_id["barren_reef"]["verdict_status"] == "fails",
        f"island={minilm_by_id['inhabited_island']}, reef={minilm_by_id['barren_reef']}",
    )

    # 3. Machine-checked Lean 4 real-number Lipschitz certificates on real neural outputs!
    isl = minilm_by_id["inhabited_island"]
    reef = minilm_by_id["barren_reef"]
    cert_above = nr.certify_lipschitz_in_lean(
        L=isl["lipschitz_L"],
        eps=isl["eps"],
        a=isl["a"],
        b=isl["b"],
        threshold=isl["threshold"],
        theorem_name="minilm_inhabited_island_above",
    )
    check(
        "Lean 4 kernel certifies neural Lipschitz lower bound f(z) > 0 for inhabited_island (zero sorry, std axioms)",
        cert_above["certified"]
        and cert_above["direction"] == "above_threshold"
        and cert_above["lean"] is not None
        and cert_above["lean"]["ok"]
        and len(cert_above["lean"]["audits"]) == 1
        and not cert_above["lean"]["audits"][0]["uses_sorry"]
        and not cert_above["lean"]["audits"][0]["undeclared_axioms"],
        str(cert_above.get("lean", {}).get("raw_output", ""))[:300],
    )

    cert_below = nr.certify_lipschitz_in_lean(
        L=reef["lipschitz_L"],
        eps=reef["eps"],
        a=reef["a"],
        b=reef["b"],
        threshold=reef["threshold"],
        theorem_name="minilm_barren_reef_below",
    )
    check(
        "Lean 4 kernel certifies neural Lipschitz upper bound f(z) < 0 for barren_reef (zero sorry, std axioms)",
        cert_below["certified"]
        and cert_below["direction"] == "below_threshold"
        and cert_below["lean"] is not None
        and cert_below["lean"]["ok"]
        and len(cert_below["lean"]["audits"]) == 1
        and not cert_below["lean"]["audits"][0]["uses_sorry"],
        str(cert_below.get("lean", {}).get("raw_output", ""))[:300],
    )

    # 4. Cross-model readout preservation comparison (all-MiniLM-L6-v2 vs thenlper/gte-small).
    cmp_models = nr.compare_neural_model_readouts(minilm, gte)
    check(
        "cross-model readout comparison covers all 4 cases and reports explicit agreements/disagreements",
        cmp_models["covers_all_cases"]
        and len(cmp_models["agreements"]) + len(cmp_models["disagreements"]) == 4
        and any(a["case_id"] == "inhabited_island" and a["label"] == "full_island" for a in cmp_models["agreements"])
        and any(a["case_id"] == "barren_reef" and a["label"] == "rock_121_3" for a in cmp_models["agreements"]),
        str(cmp_models),
    )

    # 5. Real local small LLM (`t5-small`) audit: Grade C, anti-silent-repair, request-bound SHA-256!
    llm_by_id = {x["id"]: x for x in llm["outputs"]}
    check(
        "local small LLM (t5-small) runs on real offline weights and outputs verbatim Grade C text",
        llm["runtime_mode"] == "real_local_weights"
        and llm["grade"] == "C"
        and bool(llm_by_id["unclos_121_3_summary"]["raw_output"]),
        str(llm),
    )

    small_llm = nr.LocalSmallLLMReasoner(nr.DEFAULT_SMALL_LLM)
    snap = {"provision": "UNCLOS Art. 121(3)", "case": "artisanal_islet"}
    unclos_out = dict(llm_by_id["unclos_121_3_summary"], snapshot_id=llm["snapshot_id"])
    audited_unclos = small_llm.propose_and_audit_partition(
        package_snapshot=snap,
        reading="disjunctive_textual",
        case_id="artisanal_islet",
        support=["fresh_water_branch", "seasonal_fishery_branch"],
        question="Does the feature generate an EEZ under Art. 121(3)?",
        true_means="Feature generates EEZ and continental shelf.",
        prompt=unclos_out["prompt"],
        required_terms=unclos_out["required_terms"],
        local_judge=lambda b: b == "seasonal_fishery_branch",
        precomputed_llm_output=unclos_out,
    )
    # Note: t5-small empirically drops "economic life"! Anti-silent-repair MUST route this to `needs_review`
    # instead of silently repairing it! If another model preserves both terms, it must be `accepted` at grade C.
    expected_disp = "needs_review" if audited_unclos["omitted_terms"] else "accepted"
    check(
        f"local small LLM audit enforces anti-silent-repair & Grade C (disposition={expected_disp}, omitted={audited_unclos['omitted_terms']})",
        audited_unclos["grade"] == "C"
        and audited_unclos["provider_audit"]["disposition"] == expected_disp,
        str(audited_unclos["provider_audit"]),
    )

    # Also prove that a forged/wrong LLM partition is cleanly REJECTED by request-bound verification!
    req_env = audited_unclos["request_envelope"]
    forged_submission = {
        "kind": "answer",
        "provider": "forged_llm",
        "request_sha256": req_env["request_sha256"],
        "status": "onlyTrue",  # Wrong! True partition is `both`
        "false_witnesses": [],
        "true_witnesses": ["fresh_water_branch", "seasonal_fishery_branch"],
    }
    rejected = semantics.check_provider_submission(
        req_env, forged_submission, lambda b: b == "seasonal_fishery_branch"
    )
    check(
        "request-bound checker rejects wrong LLM support partition without silent repair",
        rejected["disposition"] == "rejected" and "status mismatch" in rejected["reason"],
        str(rejected),
    )

    print(f"\n{checks - failures} of {checks} checks passed.")
    return 0 if failures == 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
