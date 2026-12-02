"""GR Manifestational IR, Representation Theory, Compilation, Markers, Generativity,
Urban Field Theory, and Plural Attractor-Metric Policy Evaluation (ADR 0188).

Drives the pure C++20 `foundations/phainein` engine (`api/cpp/engines/manifest/main.cpp`
wrapping `api/cpp/science/manifest.hpp`) through `science.engines.Engine`, and provides
an active perturbation-tomography harness (`probe_external_oracle`) for probing any
external Python callable (simulation callback or LLM wrapper) under Humanist Condition H1
(`epistemic_grade = "C"`) and sealing its measured `[T_A, T_B]` commutator loop through
the compiled C++20 U(1) lattice gauge engine.
"""

from __future__ import annotations

import math
import random
from typing import Any, Callable, Mapping, Sequence

from .engines import ROOT, Engine, EngineError  # noqa: F401

ENGINE = Engine(
    "api/manifest",
    source=ROOT / "api" / "cpp" / "engines" / "manifest" / "main.cpp",
    env="NOETARIUM_MANIFEST_ENGINE",
)


def build(force: bool = False, log=print) -> bool:
    """Compile the C++20 `api/manifest` engine if stale; returns True when ready."""
    return ENGINE.build(force=force, log=log)


def ask(op: str, **kwargs: Any) -> dict[str, Any]:
    """Send one JSON request `{op, ...}` to the compiled C++20 manifest engine."""
    if not ENGINE.program.exists() or not ENGINE.status().get("current", False):
        if not build(log=lambda *_: None):
            raise EngineError("the engine api/manifest could not be built")
    return ENGINE.ask(op, **kwargs)


def diagnose_complex(complex_data: Mapping[str, Any]) -> dict[str, Any]:
    """Validate a `ManifestComplex` and return `{diagnostics, boundary}`."""
    return ask("diagnose_complex", complex=dict(complex_data))


def evaluate_representations(
    complex_data: Mapping[str, Any],
    *,
    beta: float = 1.0,
    order: int | None = None,
    chart_kind: str = "Euclidean",
    ilr_pseudocount: float = 0.5,
    cochain_source: str = "EdgeWeight",
    cochain: Sequence[float] | None = None,
) -> dict[str, Any]:
    """Evaluate all `phainein::rep` functors (Z2, U1, optional ZN, Epistemic, Hodge, Chart, Registry)."""
    payload: dict[str, Any] = {
        "complex": dict(complex_data),
        "beta": float(beta),
        "chart_kind": str(chart_kind),
        "ilr_pseudocount": float(ilr_pseudocount),
        "cochain_source": str(cochain_source),
    }
    if order is not None:
        payload["order"] = int(order)
    if cochain is not None:
        payload["cochain"] = [float(v) for v in cochain]
    return ask("evaluate_representations", **payload)


def compile_evidence_snowflake(
    spec: Mapping[str, Any],
    *,
    beta: float = 1.0,
    cochain_source: str = "EdgeWeight",
) -> dict[str, Any]:
    """Compile an `EvidenceEventSpec` into a 3-primitive GRT snowflake and evaluate Z2, Epistemic, and Hodge reps."""
    return ask(
        "compile_evidence_snowflake",
        spec=dict(spec),
        beta=float(beta),
        cochain_source=str(cochain_source),
    )


def compile_perturbation_loop(
    x0: Sequence[float],
    xa: Sequence[float],
    xb: Sequence[float],
    xab: Sequence[float],
    xba: Sequence[float],
    *,
    name: str = "perturbation_loop",
    op_a_name: str = "A",
    op_b_name: str = "B",
    hysteresis_gap: float | None = None,
    scale: float = 1.0,
    grade: str = "B",
    beta: float = 1.0,
) -> dict[str, Any]:
    """Compile a perturbation quartet into a `ManifestComplex` and evaluate its U(1) gauge holonomy."""
    payload: dict[str, Any] = {
        "name": str(name),
        "op_a_name": str(op_a_name),
        "op_b_name": str(op_b_name),
        "x0": [float(v) for v in x0],
        "xa": [float(v) for v in xa],
        "xb": [float(v) for v in xb],
        "xab": [float(v) for v in xab],
        "xba": [float(v) for v in xba],
        "scale": float(scale),
        "grade": str(grade),
        "beta": float(beta),
    }
    if hysteresis_gap is not None:
        payload["hysteresis_gap"] = float(hysteresis_gap)
    return ask("compile_perturbation_loop", **payload)


def foam_move(move: str, **kwargs: Any) -> dict[str, Any]:
    """Apply an evolutionary local foam move (`'flip'`, `'split'`, or `'glue'`) on `ManifestComplex`(es)."""
    return ask("foam_move", move=str(move), **kwargs)


def analyze_markers(
    stream: Mapping[str, Any] | None = None,
    *,
    readings: Sequence[Mapping[str, Any]] | None = None,
    objective: Mapping[str, Any] | None = None,
    shock_sigma: float = 3.0,
    horizon: int = 8,
    min_jump_floor: float = 0.25,
    num_bins: int = 24,
    smoothing_eps: float = 1e-6,
    invariance_threshold: float = 0.70,
) -> dict[str, Any]:
    """Run model-free markers (shock recovery, landscape/flux I1/I2, cross-context invariance, I3 union, §3.6 guard)."""
    payload: dict[str, Any] = {
        "shock_sigma": float(shock_sigma),
        "horizon": int(horizon),
        "min_jump_floor": float(min_jump_floor),
        "num_bins": int(num_bins),
        "smoothing_eps": float(smoothing_eps),
        "invariance_threshold": float(invariance_threshold),
    }
    if stream is not None:
        payload["stream"] = dict(stream)
    if readings is not None:
        payload["readings"] = [dict(r) for r in readings]
    if objective is not None:
        payload["objective"] = dict(objective)
    return ask("analyze_markers", **payload)


def reconstruct_generativity(
    stream: Mapping[str, Any],
    *,
    equivalence_tol: float = 0.10,
    abs_tol: float = 0.02,
    max_explainable_rmse: float = 5.0,
) -> dict[str, Any]:
    """Fit 5 competing generator families, construct `G_cons` (I5), and synthesize off-orbit discriminating probes."""
    return ask(
        "reconstruct_generativity",
        stream=dict(stream),
        equivalence_tol=float(equivalence_tol),
        abs_tol=float(abs_tol),
        max_explainable_rmse=float(max_explainable_rmse),
    )


def probe_builtin_oracle(kind: str = "deep_well", **kwargs: Any) -> dict[str, Any]:
    """Run active perturbation tomography on a built-in C++ dynamical test oracle and compile its U(1) commutator loop."""
    return ask("probe_builtin_oracle", kind=str(kind), **kwargs)


def field_diagnose(
    complex_data: Mapping[str, Any],
    state: Mapping[str, Any],
    params: Mapping[str, Any] | None = None,
) -> dict[str, Any]:
    """Evaluate coupled Ginzburg–Landau + Wilson gauge field energy, domain walls, plaquette frustration,
    spatial correlation length, Hodge-decomposed Noether relational-wealth flux, and local SO(2)/Z2
    gauge-invariance self-verification on a `ManifestComplex`.

    Parameters
    ----------
    complex_data : Mapping[str, Any]
        Valid `ManifestComplex` JSON dictionary (`occasions`, `edges`, `faces`).
    state : Mapping[str, Any]
        Field state `{"phi": [[...], ...], "theta": [...]}` (`theta` optional; defaults to edge `transport_phase`).
    params : Mapping[str, Any] | None
        Optional `UrbanFieldParams` overrides (`field_dim`, `r`/`default_r`/`vertex_r`, `u`/`default_u`/`vertex_u`,
        `h`/`external_field_h`, `edge_coupling`/`default_J`/`edge_J`, `beta`, `use_edge_weights`,
        `use_face_weights`, `face_w`, `frozen_edges`, `seed`/`gauge_check_seed`).
    """
    payload: dict[str, Any] = {
        "complex": dict(complex_data),
        "state": dict(state),
    }
    if params is not None:
        payload["params"] = dict(params)
    return ask("field_diagnose", **payload)


def field_evolve(
    complex_data: Mapping[str, Any],
    state: Mapping[str, Any],
    params: Mapping[str, Any] | None = None,
    config: Mapping[str, Any] | None = None,
) -> dict[str, Any]:
    """Integrate overdamped Langevin (`temperature > 0`) or exact `T = 0` gradient-flow dynamics for the
    coupled scalar–gauge urban field on a `ManifestComplex`, strictly preserving `frozen_edges`.

    Parameters
    ----------
    complex_data : Mapping[str, Any]
        Valid `ManifestComplex` JSON dictionary (`occasions`, `edges`, `faces`).
    state : Mapping[str, Any]
        Initial field state `{"phi": [[...], ...], "theta": [...]}` (`theta` optional).
    params : Mapping[str, Any] | None
        Optional `UrbanFieldParams` overrides (`r`, `u`, `h`, `edge_coupling`, `beta`, `frozen_edges`, etc.).
    config : Mapping[str, Any] | None
        Optional `FieldEvolutionConfig` (`steps`, `dt`, `temperature`, `matter_mobility`,
        `gauge_mobility`/`link_mobility`, `evolve_gauge`/`evolve_links`, `frozen_edges`,
        `burn_in_fraction`/`burn_in`, `adaptive_backtracking_at_zero_t`, `seed`).
    """
    payload: dict[str, Any] = {
        "complex": dict(complex_data),
        "state": dict(state),
    }
    if params is not None:
        payload["params"] = dict(params)
    if config is not None:
        payload["config"] = dict(config)
    return ask("field_evolve", **payload)


def evaluate_attractor_metrics(
    attractors: Sequence[Mapping[str, Any]],
    options: Sequence[Mapping[str, Any]],
    config: Mapping[str, Any] | None = None,
    *,
    coverage_threshold: str | None = None,
    minority_persistence_floor: float | None = None,
) -> dict[str, Any]:
    """Evaluate candidate policy options across plural value attractors without scalar collapse (§§3.4–3.6).

    Enforces §3.6 anti-manipulation refusal (`targets_population_value_shift`), computes the exact
    product-order Pareto undominated set, ranks bridging options (`>= Arguable` everywhere) by leximin
    order, pairs mass-weighted `threshold_coverage` with explicit `untenable_persistent_minorities`
    naming regardless of population mass, and builds a Quality-Diversity archive keyed by exact
    `Clear`-attractor `value_kind_signature`.
    """
    cfg: dict[str, Any] = dict(config) if config is not None else {}
    if coverage_threshold is not None:
        cfg["coverage_threshold"] = str(coverage_threshold)
    if minority_persistence_floor is not None:
        cfg["minority_persistence_floor"] = float(minority_persistence_floor)
    payload: dict[str, Any] = {
        "attractors": [dict(a) for a in attractors],
        "options": [dict(o) for o in options],
    }
    if cfg:
        payload["config"] = cfg
    return ask("evaluate_attractor_metrics", **payload)


# -----------------------------------------------------------------------------
# External Python Oracle Active Tomography Harness (Humanist Condition H1: Grade C)
# -----------------------------------------------------------------------------

def _vec_norm(v: Sequence[float]) -> float:
    return math.sqrt(sum(x * x for x in v))


def _vec_dist(a: Sequence[float], b: Sequence[float]) -> float:
    return math.sqrt(sum((x - y) * (x - y) for x, y in zip(a, b)))


def _all_finite(v: Sequence[float]) -> bool:
    return all(math.isfinite(x) for x in v)


def _sample_unit_direction(rng: random.Random, dim: int, trial_index: int) -> list[float]:
    if dim == 1:
        return [1.0 if (trial_index % 2 == 0) else -1.0]
    for _ in range(32):
        vec = [rng.gauss(0.0, 1.0) for _ in range(dim)]
        nrm = _vec_norm(vec)
        if nrm > 1e-12:
            return [x / nrm for x in vec]
    out = [0.0] * dim
    out[0] = 1.0
    return out


def probe_external_oracle(
    step_fn: Callable[[list[float], list[float], float], Sequence[float]],
    baseline_state: Sequence[float],
    probe_a: Sequence[float] | None = None,
    probe_b: Sequence[float] | None = None,
    *,
    name: str = "external_oracle",
    op_a_name: str = "T_A",
    op_b_name: str = "T_B",
    return_tolerance: float = 0.20,
    max_radius: float = 2.0,
    radii_steps: int = 8,
    trials_per_radius: int = 12,
    settle_steps: int = 12,
    hysteresis_max_force: float = 1.5,
    hysteresis_steps: int = 10,
    scale: float = 1.0,
    beta: float = 1.0,
    seed: int = 20261129,
) -> dict[str, Any]:
    """Active perturbation tomography over any external Python `step_fn(state, perturbation, scaffolding_strength)`.

    Per Humanist Condition H1, external black-box oracle evaluations (e.g. LLM wrappers or external
    simulators) are explicitly clamped to `epistemic_grade = "C"`. Measures basin stability, critical
    escape radius, contraction rate, quasi-static hysteresis area & latching, `[T_A, T_B]` commutator
    norm, and Fading-Test retention (`s = 1.0 -> 0.0`), classifies the attractor, and compiles the
    measured perturbation loop through the C++20 `phainein` engine to seal its U(1) gauge holonomy
    and SHA-256 content & boundary digests.
    """
    if not callable(step_fn):
        raise TypeError("probe_external_oracle: step_fn must be callable")

    x0 = [float(v) for v in baseline_state]
    if not x0 or not _all_finite(x0):
        raise ValueError("probe_external_oracle: baseline_state must be non-empty and finite")
    dim = len(x0)

    if return_tolerance <= 0.0 or not math.isfinite(return_tolerance):
        raise ValueError("probe_external_oracle: return_tolerance must be positive and finite")
    if max_radius <= 0.0 or not math.isfinite(max_radius):
        raise ValueError("probe_external_oracle: max_radius must be positive and finite")
    if hysteresis_max_force < 0.0 or not math.isfinite(hysteresis_max_force):
        raise ValueError("probe_external_oracle: hysteresis_max_force must be non-negative and finite")
    if scale <= 0.0 or not math.isfinite(scale):
        raise ValueError("probe_external_oracle: scale must be positive and finite")
    if radii_steps <= 0 or trials_per_radius <= 0 or settle_steps <= 0 or hysteresis_steps <= 0:
        raise ValueError("probe_external_oracle: step and trial counts must be positive")

    if probe_a is None:
        pa = [0.0] * dim
        pa[0] = 1.0
    else:
        pa = [float(v) for v in probe_a]
        if len(pa) != dim or not _all_finite(pa):
            raise ValueError("probe_external_oracle: probe_a dimension mismatch or non-finite")

    if probe_b is None:
        pb = [0.0] * dim
        if dim >= 2:
            pb[1] = 1.0
        else:
            pb[0] = -1.0
    else:
        pb = [float(v) for v in probe_b]
        if len(pb) != dim or not _all_finite(pb):
            raise ValueError("probe_external_oracle: probe_b dimension mismatch or non-finite")

    zero = [0.0] * dim

    def safe_step(state: list[float], pert: list[float], scaffolding: float, ok_flag: list[bool]) -> list[float]:
        if not ok_flag[0]:
            return state
        nxt_raw = step_fn(list(state), list(pert), float(scaffolding))
        nxt = [float(v) for v in nxt_raw]
        if len(nxt) != dim or not _all_finite(nxt) or any(abs(v) > 1e150 for v in nxt):
            ok_flag[0] = False
            return state
        return nxt

    # 1. Spherical Basin-Stability Sweep & Critical Escape Radius (s = 1.0).
    rng_basin = random.Random((int(seed) ^ 0x62617369) & 0xFFFFFFFFFFFFFFFF)
    total_returned = 0
    total_trials = radii_steps * trials_per_radius
    escape_found = False
    critical_escape_radius = float(max_radius)

    for m in range(1, radii_steps + 1):
        radius = max_radius * float(m) / float(radii_steps)
        returned_at_r = 0
        for t in range(trials_per_radius):
            direction = _sample_unit_direction(rng_basin, dim, t)
            x = [x0[d] + radius * direction[d] for d in range(dim)]
            ok = [True]
            for _ in range(settle_steps):
                x = safe_step(x, zero, 1.0, ok)
                if not ok[0]:
                    break
            if ok[0] and _vec_dist(x, x0) <= return_tolerance:
                returned_at_r += 1
        total_returned += returned_at_r
        rate = float(returned_at_r) / float(trials_per_radius)
        if not escape_found and rate <= 0.50 + 1e-12:
            critical_escape_radius = radius
            escape_found = True

    basin_stability_fraction = float(total_returned) / float(total_trials)

    # 2. Small-Perturbation Exponential Contraction Rate.
    rng_contract = random.Random((int(seed) ^ 0x636F6E74) & 0xFFFFFFFFFFFFFFFF)
    r_small = min(max_radius, max(0.15 * max_radius, 1.5 * return_tolerance))
    k_eval = min(settle_steps, 6)
    rate_sum = 0.0
    rate_count = 0
    for t in range(trials_per_radius):
        direction = _sample_unit_direction(rng_contract, dim, t)
        x = [x0[d] + r_small * direction[d] for d in range(dim)]
        ok = [True]
        last_dist = r_small
        used_steps = 0
        for step_idx in range(1, k_eval + 1):
            x = safe_step(x, zero, 1.0, ok)
            if not ok[0]:
                break
            dk = _vec_dist(x, x0)
            last_dist = dk
            used_steps = step_idx
            if dk < 1e-9 * r_small:
                break
        if ok[0] and used_steps > 0:
            rate_sum += math.log(r_small / max(last_dist, 1e-12 * r_small)) / float(used_steps)
            rate_count += 1
    contraction_rate = (rate_sum / float(rate_count)) if rate_count > 0 else 0.0

    # 3. Quasi-Static Hysteresis Loop along probe_a (0 -> +F_max -> 0) & Permanent Latch.
    norm_a = _vec_norm(pa)
    if norm_a > 1e-12:
        dir_a = [v / norm_a for v in pa]
    else:
        dir_a = [0.0] * dim
        dir_a[0] = 1.0

    df = hysteresis_max_force / float(hysteresis_steps)
    ramp_substeps = max(4, settle_steps // 2)
    up_states: list[list[float]] = [list(x0) for _ in range(hysteresis_steps + 1)]
    down_states: list[list[float]] = [list(x0) for _ in range(hysteresis_steps + 1)]

    x_hyst = list(x0)
    hyst_ok = [True]
    for k in range(hysteresis_steps + 1):
        force = df * float(k)
        pert = [force * dir_a[d] for d in range(dim)]
        for _ in range(ramp_substeps):
            x_hyst = safe_step(x_hyst, pert, 1.0, hyst_ok)
        up_states[k] = list(x_hyst)

    down_states[hysteresis_steps] = list(up_states[hysteresis_steps])
    for k in range(hysteresis_steps - 1, -1, -1):
        force = df * float(k)
        pert = [force * dir_a[d] for d in range(dim)]
        for _ in range(ramp_substeps):
            x_hyst = safe_step(x_hyst, pert, 1.0, hyst_ok)
        down_states[k] = list(x_hyst)

    for _ in range(settle_steps):
        x_hyst = safe_step(x_hyst, zero, 1.0, hyst_ok)

    hysteresis_area = 0.0
    if hyst_ok[0]:
        for k in range(hysteresis_steps):
            d0 = _vec_dist(down_states[k], up_states[k])
            d1 = _vec_dist(down_states[k + 1], up_states[k + 1])
            hysteresis_area += 0.5 * (d0 + d1) * df
    permanent_latch = hyst_ok[0] and (_vec_dist(x_hyst, x0) > return_tolerance)

    # 4. Non-Commutative Commutator [T_A, T_B]: probe_a then probe_b vs probe_b then probe_a.
    brief_relax = 2
    ok_ab = [True]
    x_a = safe_step(list(x0), pa, 1.0, ok_ab)
    for _ in range(brief_relax):
        x_a = safe_step(x_a, zero, 1.0, ok_ab)
    x_ab = safe_step(list(x_a), pb, 1.0, ok_ab)
    for _ in range(brief_relax):
        x_ab = safe_step(x_ab, zero, 1.0, ok_ab)

    ok_ba = [True]
    x_b = safe_step(list(x0), pb, 1.0, ok_ba)
    for _ in range(brief_relax):
        x_b = safe_step(x_b, zero, 1.0, ok_ba)
    x_ba = safe_step(list(x_b), pa, 1.0, ok_ba)
    for _ in range(brief_relax):
        x_ba = safe_step(x_ba, zero, 1.0, ok_ba)

    comm_ok = ok_ab[0] and ok_ba[0]
    commutator_norm = _vec_dist(x_ab, x_ba) if comm_ok else 0.0
    if not math.isfinite(commutator_norm):
        commutator_norm = 0.0

    # 5. Fading Test (scaffolding_strength: 1.0 -> 0.0).
    rng_fade = random.Random((int(seed) ^ 0x66616465) & 0xFFFFFFFFFFFFFFFF)
    r_fade = min(max_radius, max(0.35 * max_radius, 2.0 * return_tolerance))
    retained_full = 0
    retained_zero = 0
    for t in range(trials_per_radius):
        direction = _sample_unit_direction(rng_fade, dim, t)
        start = [x0[d] + r_fade * direction[d] for d in range(dim)]

        x_full = list(start)
        ok_f = [True]
        for _ in range(settle_steps):
            x_full = safe_step(x_full, zero, 1.0, ok_f)
            if not ok_f[0]:
                break
        if ok_f[0] and _vec_dist(x_full, x0) <= return_tolerance:
            retained_full += 1

        x_zero = list(start)
        ok_z = [True]
        for _ in range(settle_steps):
            x_zero = safe_step(x_zero, zero, 0.0, ok_z)
            if not ok_z[0]:
                break
        if ok_z[0] and _vec_dist(x_zero, x0) <= return_tolerance:
            retained_zero += 1

    full_scaffolding_retention = float(retained_full) / float(trials_per_radius)
    zero_scaffolding_retention = float(retained_zero) / float(trials_per_radius)
    if full_scaffolding_retention <= 1e-9:
        fading_test_ratio = 0.0 if zero_scaffolding_retention <= 1e-9 else 1.0
    else:
        fading_test_ratio = min(1.0, zero_scaffolding_retention / full_scaffolding_retention)

    # Classification matching C++ phainein::generativity::probe_attractor_oracle.
    if not hyst_ok[0] or not comm_ok:
        classification = "UnstableOrDrift"
    elif full_scaffolding_retention < 0.40 and basin_stability_fraction < 0.20 and contraction_rate <= 0.02:
        classification = "UnstableOrDrift"
    elif full_scaffolding_retention >= 0.50 and fading_test_ratio < 0.50:
        classification = "ThinComplianceAttractor"
    elif hysteresis_area > 0.25 or permanent_latch:
        classification = "MetastableBistableAttractor"
    elif contraction_rate > 0.05 and basin_stability_fraction >= 0.40 and fading_test_ratio >= 0.70:
        classification = "DeepGenerativeAttractor"
    elif full_scaffolding_retention >= 0.50 and fading_test_ratio < 0.70:
        classification = "ThinComplianceAttractor"
    else:
        classification = "UnstableOrDrift"

    # Seal the measured [T_A, T_B] perturbation loop through the compiled C++20 U(1) gauge engine (Grade C).
    compiled_loop = compile_perturbation_loop(
        x0=x0,
        xa=x_a,
        xb=x_b,
        xab=x_ab,
        xba=x_ba,
        name=str(name),
        op_a_name=str(op_a_name),
        op_b_name=str(op_b_name),
        scale=scale,
        grade="C",
        beta=beta,
    )

    report = {
        "classification": classification,
        "epistemic_grade": "C",
        "basin_stability_fraction": basin_stability_fraction,
        "critical_escape_radius": critical_escape_radius,
        "contraction_rate": contraction_rate,
        "hysteresis_area": hysteresis_area,
        "permanent_latch": permanent_latch,
        "commutator_norm": commutator_norm,
        "state_a": x_a,
        "state_b": x_b,
        "state_ab": x_ab,
        "state_ba": x_ba,
        "full_scaffolding_retention": full_scaffolding_retention,
        "zero_scaffolding_retention": zero_scaffolding_retention,
        "fading_test_ratio": fading_test_ratio,
    }

    return {
        "name": str(name),
        "epistemic_grade": "C",
        "humanist_condition": "H1: external oracle tomography is unconditionally clamped to EpistemicGrade C",
        "report": report,
        "commutator_loop": compiled_loop,
        "gauge_u1": compiled_loop["gauge_u1"],
        "digest_hex": compiled_loop["complex"]["digest_hex"],
        "boundary_digest_hex": compiled_loop["boundary"]["digest_hex"],
    }
