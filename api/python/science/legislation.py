"""International Law Case Study Orchestrator: UNCLOS Art. 121(3) + VCLT Arts. 31–33 (Step 5, ADR 0185).

Unites all four verification layers cleanly:
  1. Pure C++20 `domains/legislation` (`treaties` + `drafting`, bridging `domains/law` and `domains/policy`)
     via `api/cpp/engines/legislation/main.cpp`.
  2. Real offline local neural networks & small LLM (`science.neural_reasoner`: `all-MiniLM-L6-v2`,
     `thenlper/gte-small`, `t5-small`) strictly clamped to Grade C with anti-silent-repair & Lean Lipschitz certs.
  3. Real Lean 4 + Mathlib4 kernel verification (`science.lean`) auditing `CaseStudies/UNCLOS121.lean` AND
     C++-exported `InterpretationPackage` obligations.
  4. Standalone SVG categorical proof diagram generation (`science.semantics.render_proof_svg`).
"""

from __future__ import annotations

from pathlib import Path
from typing import Any

from . import lean, neural_reasoner, semantics
from .engines import ROOT, Engine

ENGINE = Engine(
    "api/legislation",
    source=ROOT / "api" / "cpp" / "engines" / "legislation" / "main.cpp",
    env="NOETARIUM_LEGISLATION_ENGINE",
)


def build(log=print) -> bool:
    """Compile the C++ legislation engine if stale; returns True when ready."""
    return ENGINE.build(log=log)


def ask(op: str, **kwargs: Any) -> dict[str, Any]:
    """Send a JSON request `{op, ...}` to the C++ legislation engine."""
    if not ENGINE.program.exists():
        build(log=lambda *_: None)
    return ENGINE.ask(op, **kwargs)


def scrutiny_strategies() -> dict[str, Any]:
    """The strategies of emergence, measures, amendments and set orders the engine knows (ADR 0211)."""
    return ask("scrutiny_strategies")


def scrutiny_example(run: bool = False) -> dict[str, Any]:
    """The invented relief on tips as a declaration (`noetarium.scrutiny/1`) to read and change, and with `run` its report.

    The act is invented: stylised after public debate, no jurisdiction's statute, every number declared.
    """
    return ask("scrutiny_example", run=run)


def scrutinise(declaration: dict[str, Any]) -> dict[str, Any]:
    """Scrutinise a declaration: a world, a law, its variants, the histories conduct may start from, criteria each in its own space,
    and a strategy for each stage of emergence. Returns `noetarium.scrutiny-report/1`: every outcome, each criterion's envelope and
    standing with the theories its space establishes, the relations between variants, the frontier, the covering relation, the
    loopholes found by counterfactual closing and the digest of what was computed (`legislation::scrutiny`, ADR 0211)."""
    body = {k: v for k, v in declaration.items() if k not in ("op", "format")}
    return ask("scrutiny", **body)


def run_unclos_end_to_end(
    *,
    include_neural: bool = True,
    svg_output_dir: Path | None = None,
) -> dict[str, Any]:
    """Execute the full cross-stack UNCLOS Art. 121(3) juridical & legislative drafting case study."""
    cpp_study = ask("full_study")

    # 1. Verify C++-exported InterpretationPackage obligation in real Lean 4 + audit back in C++!
    obl = cpp_study["juridical"]["lean_obligation"]
    lean_pkg_cert = lean.check_source(
        obl["lean_source"],
        declared_axioms=obl["declared_axioms"],
        filename="unclos_tribunal_obligation.lean",
    )
    cpp_pkg_audit = semantics.ask(
        "audit_lean",
        theorem_name=obl["theorem_name"],
        package_digest=obl["package_digest"],
        declared_axioms=obl["declared_axioms"],
        exit_code=lean_pkg_cert["exit_code"],
        stdout=lean_pkg_cert["raw_output"],
        stderr="",
    )

    # 2. Verify all 12 theorems in `formal/lean/CaseStudies/UNCLOS121.lean`!
    unclos_lean_path = ROOT / "formal" / "lean" / "CaseStudies" / "UNCLOS121.lean"
    lean_case_study_cert = lean.check_source(
        unclos_lean_path.read_text(encoding="utf-8"),
        filename="CaseStudies_UNCLOS121_audit.lean",
        sync_first=False,
    )

    # 3. Render standalone SVG categorical proof diagrams from C++ verdicts!
    svgs: dict[str, str] = {}
    for name, view in cpp_study["juridical"]["views"].items():
        svg = semantics.render_proof_svg(view)
        svgs[name] = svg
        if svg_output_dir is not None:
            svg_output_dir.mkdir(parents=True, exist_ok=True)
            (svg_output_dir / f"unclos_{name}.svg").write_text(svg, encoding="utf-8")

    # 4. Run real offline neural & small LLM Grade C probes on the 4 UNCLOS maritime features!
    neural_block: dict[str, Any] = {}
    if include_neural:
        pos_anchors = [
            "A naturally formed inhabited island with permanent civilian community, fresh water, arable land, and self-sustaining local economy generating an exclusive economic zone.",
            "Stable human habitation and independent economic life sustained by natural terrestrial and coastal resources under UNCLOS Article 121.",
        ]
        neg_anchors = [
            "A barren uninhabited rocky reef or outcrop lacking fresh water, vegetation, and self-sustaining economy, incapable of generating an exclusive economic zone under UNCLOS Article 121(3).",
            "A tiny remote rock dependent entirely on external resupply or artificial land reclamation with no indigenous human community.",
        ]
        cases = [
            {"id": "barren_reef", "text": "A tiny barren volcanic reef exposed at high tide with no fresh water, no soil, no vegetation, and no economic activity."},
            {"id": "artisanal_islet", "text": "A small natural islet with seasonal rainwater catchment and historic artisanal fishing shelters used periodically by nearby coastal fishers."},
            {"id": "reclaimed_outpost", "text": "A formerly barren rocky shoal expanded by artificial concrete reclamation to house rotating personnel supplied exclusively by external ships."},
            {"id": "inhabited_island", "text": "A naturally formed coastal island with perennial freshwater springs, fertile farmland, permanent multigenerational civilian villages, and a self-sustaining trading economy."},
        ]
        llm_prompts = [
            {
                "id": "unclos_121_3",
                "prompt": (
                    "summarize: UNCLOS Article 121(3) provides that rocks which cannot sustain "
                    "human habitation or economic life of their own shall have no exclusive economic zone "
                    "or continental shelf."
                ),
                "required_terms": ["human habitation", "economic life"],
            }
        ]
        suite = neural_reasoner.run_batched_neural_and_llm_suite(
            positive_anchors=pos_anchors,
            negative_anchors=neg_anchors,
            cases=cases,
            llm_prompts=llm_prompts,
            eps=0.02,
            threshold=0.0,
        )
        minilm = suite["embedding_models"][neural_reasoner.DEFAULT_EMBEDDING_MODEL]
        gte = suite["embedding_models"][neural_reasoner.DEFAULT_RIVAL_EMBEDDING_MODEL]
        cross_model = neural_reasoner.compare_neural_model_readouts(minilm, gte)
        isl_case = next(c for c in minilm["cases"] if c["case_id"] == "inhabited_island")
        lean_lip = neural_reasoner.certify_lipschitz_in_lean(
            L=isl_case["lipschitz_L"],
            eps=isl_case["eps"],
            a=isl_case["a"],
            b=isl_case["b"],
            threshold=isl_case["threshold"],
            theorem_name="unclos_minilm_inhabited_island_cert",
        )
        llm_out = dict(suite["small_llm"]["outputs"][0], snapshot_id=suite["small_llm"]["snapshot_id"])
        llm_audit = neural_reasoner.LocalSmallLLMReasoner().propose_and_audit_partition(
            package_snapshot={"provision": "UNCLOS Art. 121(3)", "case": "artisanal_islet"},
            reading="disjunctive_textual",
            case_id="artisanal_islet",
            support=["tribunal_functional", "disjunctive_textual"],
            question="Does artisanal_islet generate an EEZ?",
            true_means="Feature generates EEZ and continental shelf.",
            prompt=llm_out["prompt"],
            required_terms=llm_out["required_terms"],
            local_judge=lambda r: r == "disjunctive_textual",
            precomputed_llm_output=llm_out,
        )
        neural_block = {
            "minilm": minilm,
            "gte": gte,
            "cross_model_comparison": cross_model,
            "lean_lipschitz_certificate": lean_lip,
            "small_llm_audit": llm_audit,
        }

    return {
        "cpp": cpp_study,
        "lean_package_certificate": lean_pkg_cert,
        "cpp_package_audit": cpp_pkg_audit,
        "lean_case_study_certificate": lean_case_study_cert,
        "svg_diagrams": {k: {"bytes": len(v), "is_svg": v.lstrip().startswith("<svg")} for k, v in svgs.items()},
        "neural": neural_block,
    }
