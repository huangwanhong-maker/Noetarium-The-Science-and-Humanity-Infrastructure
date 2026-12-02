"""Humanitarian-Law, Epistemic-Bias, Compound-Harm 2-Complex, Regional-Historical
Meta-Legislation, and Civic Urban Empathy Field API (ADR 0196).

Drives the pure C++20 `domains/legislation/humanitarian` engine
(`api/cpp/engines/humanitarian/main.cpp` wrapping `api/cpp/science/humanitarian.hpp`)
as compiled engine `api/humanitarian-law` through `science.engines.Engine`.

Exposes six validated JSON operations (single-shot and `--serve`, zero NaN/Inf):
  1. `evaluate_survival_margin_profile`       -- context-dependent survival margin & §3.6 firewall
  2. `analyze_epistemic_bias_observer`        -- Register R -> M projection & 5-component decomposition
  3. `analyze_compound_harm_complex`          -- causal 2-complex Forman-Ricci, cascade, holonomy & min-cut
  4. `evaluate_meta_legislative_transposition` -- VCLT Art. 33 Cech H^1 holonomy & 6-gate process audit
  5. `evaluate_urban_empathy_field`           -- Paper 4E civic empathy field & Allport contact boundary
  6. `audit_humanitarian_firewall_suite`      -- comprehensive §3.6 refusal, survival-floor & debiasing audit
"""

from __future__ import annotations

from typing import Any, Mapping, Sequence

from .engines import ROOT, Engine, EngineError  # noqa: F401

ENGINE = Engine(
    "api/humanitarian-law",
    source=ROOT / "api" / "cpp" / "engines" / "humanitarian" / "main.cpp",
    env="NOETARIUM_HUMANITARIAN_ENGINE",
)


def build(force: bool = False, log=print) -> bool:
    """Compile the C++20 `api/humanitarian-law` engine if stale; returns True when ready."""
    return ENGINE.build(force=force, log=log)


def ask(op: str, **kwargs: Any) -> dict[str, Any]:
    """Send one JSON request `{op, ...}` to the compiled C++20 `api/humanitarian-law` engine."""
    if not ENGINE.program.exists() or not ENGINE.status().get("current", False):
        if not build(log=lambda *_: None):
            raise EngineError("the engine api/humanitarian-law could not be built")
    return ENGINE.ask(op, **kwargs)


def _to_plain(x: Any) -> Any:
    return x.tolist() if hasattr(x, "tolist") else x


def evaluate_survival_margin_profile(
    *,
    purpose_mode: str = "ProtectSurvivalFloor",
    capacity: Sequence[float] | None = None,
    survival_floor: Sequence[float] | None = None,
    deprivation: Sequence[float] | None = None,
    relational_dependency_multiplier: float = 1.0,
    historical_stress_depletion: float = 0.0,
    spacetime_urgency_factor: float = 0.0,
) -> dict[str, Any]:
    """Evaluate multi-dimensional survival margins under the §3.6 Care-Ethics Firewall."""
    payload: dict[str, Any] = {
        "purpose_mode": str(purpose_mode),
        "relational_dependency_multiplier": float(relational_dependency_multiplier),
        "historical_stress_depletion": float(historical_stress_depletion),
        "spacetime_urgency_factor": float(spacetime_urgency_factor),
    }
    if capacity is not None:
        payload["capacity"] = _to_plain(capacity)
    if survival_floor is not None:
        payload["survival_floor"] = _to_plain(survival_floor)
    if deprivation is not None:
        payload["deprivation"] = _to_plain(deprivation)
    return ask("evaluate_survival_margin_profile", **payload)


def analyze_epistemic_bias_observer(
    *,
    purpose_mode: str = "AuditEpistemicBias",
    lived_suffering_best: Sequence[float] | None = None,
    lived_suffering_low: Sequence[float] | None = None,
    lived_suffering_high: Sequence[float] | None = None,
    default_interval_half_width: float = 0.12,
    observer_spacetime_distance: float = 1.5,
    observer_relational_distance: float = 1.5,
    data_access_coverage: float = 0.70,
    institutional_bandwidth: float = 0.65,
    affected_population: float = 1000.0,
    psychic_numbing_alpha: float = 0.22,
    chronic_baseline_exposure: float = 0.60,
    observer_habituation: float = 0.55,
    testimonial_credibility_discount: float = 0.30,
    readability_gap_discount: float = 0.25,
    scalar_averaging_reliance: float = 0.75,
    population_tail_to_mean_ratio: float = 2.5,
    intervention: Mapping[str, float] | None = None,
) -> dict[str, Any]:
    """Compute Register R -> M observer projection, 5-component bias decomposition, intervals & debiasing gain."""
    payload: dict[str, Any] = {
        "purpose_mode": str(purpose_mode),
        "default_interval_half_width": float(default_interval_half_width),
        "observer_spacetime_distance": float(observer_spacetime_distance),
        "observer_relational_distance": float(observer_relational_distance),
        "data_access_coverage": float(data_access_coverage),
        "institutional_bandwidth": float(institutional_bandwidth),
        "affected_population": float(affected_population),
        "psychic_numbing_alpha": float(psychic_numbing_alpha),
        "chronic_baseline_exposure": float(chronic_baseline_exposure),
        "observer_habituation": float(observer_habituation),
        "testimonial_credibility_discount": float(testimonial_credibility_discount),
        "readability_gap_discount": float(readability_gap_discount),
        "scalar_averaging_reliance": float(scalar_averaging_reliance),
        "population_tail_to_mean_ratio": float(population_tail_to_mean_ratio),
    }
    if lived_suffering_best is not None:
        payload["lived_suffering_best"] = _to_plain(lived_suffering_best)
    if lived_suffering_low is not None:
        payload["lived_suffering_low"] = _to_plain(lived_suffering_low)
    if lived_suffering_high is not None:
        payload["lived_suffering_high"] = _to_plain(lived_suffering_high)
    if intervention is not None:
        payload["intervention"] = {str(k): float(v) for k, v in intervention.items()}
    return ask("analyze_epistemic_bias_observer", **payload)


def analyze_compound_harm_complex(
    *,
    purpose_mode: str = "ProtectSurvivalFloor",
    nodes: Sequence[Mapping[str, Any]] | None = None,
    edges: Sequence[Mapping[str, Any]] | None = None,
    faces: Sequence[Mapping[str, Any]] | None = None,
    source_node: int | None = None,
    sink_node: int | None = None,
    cascade_steps: int = 8,
    evacuation_protection_fraction: float = 0.65,
    acute_irreversible_mortality_rate: float = 0.30,
) -> dict[str, Any]:
    """Analyze a civilian lifeline causal 2-complex (Forman-Ricci, cascade, holonomy & min-cut protection)."""
    payload: dict[str, Any] = {
        "purpose_mode": str(purpose_mode),
        "cascade_steps": int(cascade_steps),
        "evacuation_protection_fraction": float(evacuation_protection_fraction),
        "acute_irreversible_mortality_rate": float(acute_irreversible_mortality_rate),
    }
    if nodes is not None:
        payload["nodes"] = [dict(n) for n in nodes]
    if edges is not None:
        payload["edges"] = [dict(e) for e in edges]
    if faces is not None:
        payload["faces"] = [dict(f) for f in faces]
    if source_node is not None:
        payload["source_node"] = int(source_node)
    if sink_node is not None:
        payload["sink_node"] = int(sink_node)
    return ask("analyze_compound_harm_complex", **payload)


def evaluate_meta_legislative_transposition(
    *,
    purpose_mode: str = "EvidentiaryContextAnnex",
    forums: Sequence[Mapping[str, Any]] | None = None,
    overlaps: Sequence[Mapping[str, Any]] | None = None,
    universal_floor_invariant_target: float = 0.95,
    meta_quotient_reconciliation_strength: float = 1.0,
    process_gates: Mapping[str, bool] | None = None,
) -> dict[str, Any]:
    """Compare naive uniform statutory transplantation against second-order quotient meta-legislation."""
    payload: dict[str, Any] = {
        "purpose_mode": str(purpose_mode),
        "universal_floor_invariant_target": float(universal_floor_invariant_target),
        "meta_quotient_reconciliation_strength": float(meta_quotient_reconciliation_strength),
    }
    if forums is not None:
        payload["forums"] = [dict(f) for f in forums]
    if overlaps is not None:
        payload["overlaps"] = [dict(o) for o in overlaps]
    if process_gates is not None:
        payload["process_gates"] = {str(k): bool(v) for k, v in process_gates.items()}
    return ask("evaluate_meta_legislative_transposition", **payload)


def evaluate_urban_empathy_field(
    *,
    purpose_mode: str = "AuditEpistemicBias",
    typology: str = "empathetic_micro_publics_quiet_passage",
    spatial_distance: float | None = None,
    relational_distance: float | None = None,
    cross_group_exposure: float | None = None,
    equal_status_index: float | None = None,
    voluntary_agency_index: float | None = None,
    quiet_passage_sanctuary_index: float | None = None,
    surveillance_intrusion_index: float | None = None,
    spectacle_exposure_index: float | None = None,
) -> dict[str, Any]:
    """Evaluate Paper 4E civic/urban pain-recognition field, Allport contact boundary & Quiet Passage buffers."""
    payload: dict[str, Any] = {
        "purpose_mode": str(purpose_mode),
        "typology": str(typology),
    }
    for name, val in (
        ("spatial_distance", spatial_distance),
        ("relational_distance", relational_distance),
        ("cross_group_exposure", cross_group_exposure),
        ("equal_status_index", equal_status_index),
        ("voluntary_agency_index", voluntary_agency_index),
        ("quiet_passage_sanctuary_index", quiet_passage_sanctuary_index),
        ("surveillance_intrusion_index", surveillance_intrusion_index),
        ("spectacle_exposure_index", spectacle_exposure_index),
    ):
        if val is not None:
            payload[name] = float(val)
    return ask("evaluate_urban_empathy_field", **payload)


def audit_humanitarian_firewall_suite() -> dict[str, Any]:
    """Run the comprehensive §3.6 Care-Ethics Firewall, survival-floor, debiasing & Allport audit suite."""
    return ask("audit_humanitarian_firewall_suite")
