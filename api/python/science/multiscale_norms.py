"""Multi-Scale Renormalization, Smooth-Manifold Relational Equilibration, Graded Symbolic
Fock Spaces, Coupled Dual-Layer & Reflexive Norm Flows, and Empirical Norm Induction
(ADR 0193).

Drives the pure C++20 `foundations/klimax` engine
(`api/cpp/engines/multiscale-norms/main.cpp` wrapping
`api/cpp/science/multiscale_norms.hpp`) through `science.engines.Engine`.

Exposes all 13 compiled operations across `klimax::rg`, `klimax::manifold`,
`klimax::fock`, `klimax::normflow`, and `klimax::induce`:
  1. `analyze_laplacian_rg`              — LRG heat-kernel flow, specific heat, semigroup error & supernodes
  2. `analyze_wilson_fisher`             — Gaussian & Wilson–Fisher phi^4 fixed points, eigenvalues & nu
  3. `estimate_empirical_rg_flow`        — Empirical multi-scale beta functions, exponents & migration Jacobian
  4. `analyze_coarse_graining_loss`      — Umegaki DPI c-curve & conditional-expectation KL loss
  5. `simulate_relational_equilibration` — Riemannian RK2 multi-community equilibration & Helmholtz–Hodge split
  6. `analyze_fock_crystallization`      — Graded Fock crystallization, vacuum silence, <N>, clash & algebra residuals
  7. `analyze_fock_quotient`             — Degree-K truncation & optional subspace quotient distortion/fidelity
  8. `simulate_dual_layer_norm_formation` — Dual-layer human–AI norm formation, schism, colonization & minority floor
  9. `simulate_urban_norm_migration`     — 5-scale urban norm migration matrix, RG scaling & frustration index
 10. `simulate_reflexive_meta_norm`      — Non-dualist unified-tape reflexive meta-structure & ossification
 11. `induce_dynamical_meta_norm`        — Koopman/EDMD slow/fast modes, restoring force & Fourth-Channel drift
 12. `induce_generative_norm_class`      — Inverse MaxEnt weights, Fisher spectrum, sloppiness & ambiguity radius
 13. `adjudicate_empirical_norm`         — Unified 3-engine induction + 5-way cross-formalism norm-taxonomy verdict
"""

from __future__ import annotations

from typing import Any, Mapping, Sequence

from .engines import ROOT, Engine, EngineError  # noqa: F401

ENGINE = Engine(
    "api/multiscale-norms",
    source=ROOT / "api" / "cpp" / "engines" / "multiscale-norms" / "main.cpp",
    env="NOETARIUM_MULTISCALE_NORMS_ENGINE",
)


def build(force: bool = False, log=print) -> bool:
    """Compile the C++20 `api/multiscale-norms` engine if stale; returns True when ready."""
    return ENGINE.build(force=force, log=log)


def ask(op: str, **kwargs: Any) -> dict[str, Any]:
    """Send one JSON request `{op, ...}` to the compiled C++20 multiscale-norms engine."""
    if not ENGINE.program.exists() or not ENGINE.status().get("current", False):
        if not build(log=lambda *_: None):
            raise EngineError("the engine api/multiscale-norms could not be built")
    return ENGINE.ask(op, **kwargs)


def _to_plain(x: Any) -> Any:
    return x.tolist() if hasattr(x, "tolist") else x


def _plain_deep(x: Any) -> Any:
    if hasattr(x, "tolist"):
        return x.tolist()
    if isinstance(x, Mapping):
        return {str(k): _plain_deep(v) for k, v in x.items()}
    if isinstance(x, (list, tuple)):
        return [_plain_deep(v) for v in x]
    return x


# ============================================================================
# 1. analyze_laplacian_rg (klimax::rg)
# ============================================================================

def analyze_laplacian_rg(
    adj: Sequence[Sequence[float]],
    *,
    tau_grid: Sequence[float] | None = None,
    cluster_quantile: float = 0.5,
    target_supernodes: int = 0,
) -> dict[str, Any]:
    """Run Laplacian Renormalization Group (LRG) flow, specific-heat peak detection & Kadanoff supernodes."""
    payload: dict[str, Any] = {
        "adj": _to_plain(adj),
        "cluster_quantile": float(cluster_quantile),
        "target_supernodes": int(target_supernodes),
    }
    if tau_grid is not None:
        payload["tau_grid"] = _to_plain(tau_grid)
    return ask("analyze_laplacian_rg", **payload)


# ============================================================================
# 2. analyze_wilson_fisher (klimax::rg)
# ============================================================================

def analyze_wilson_fisher(
    epsilon: float = 0.5,
    initial_guess: Sequence[float] | None = None,
    *,
    marginal_tol: float = 1e-3,
) -> dict[str, Any]:
    """Analyze Gaussian & Wilson–Fisher phi^4 one-loop fixed points, stability eigenvalues & exponent nu."""
    payload: dict[str, Any] = {
        "epsilon": float(epsilon),
        "marginal_tol": float(marginal_tol),
    }
    if initial_guess is not None:
        payload["initial_guess"] = _to_plain(initial_guess)
    return ask("analyze_wilson_fisher", **payload)


# ============================================================================
# 3. estimate_empirical_rg_flow (klimax::rg)
# ============================================================================

def estimate_empirical_rg_flow(
    scales: Sequence[float],
    couplings_by_scale: Sequence[Sequence[float]],
    *,
    marginal_tol: float = 0.05,
) -> dict[str, Any]:
    """Estimate empirical multi-scale beta functions, scaling exponents, classifications & migration Jacobian."""
    return ask(
        "estimate_empirical_rg_flow",
        scales=_to_plain(scales),
        couplings_by_scale=_to_plain(couplings_by_scale),
        marginal_tol=float(marginal_tol),
    )


# ============================================================================
# 4. analyze_coarse_graining_loss (klimax::rg)
# ============================================================================

def analyze_coarse_graining_loss(
    micro_prob: Sequence[float],
    nested_partitions: Sequence[Sequence[int]],
) -> dict[str, Any]:
    """Compute Umegaki conditional-expectation KL loss & Data Processing Inequality c-curve across scales."""
    return ask(
        "analyze_coarse_graining_loss",
        micro_prob=_to_plain(micro_prob),
        nested_partitions=_to_plain(nested_partitions),
    )


# ============================================================================
# 5. simulate_relational_equilibration (klimax::manifold)
# ============================================================================

def simulate_relational_equilibration(
    agents: Sequence[Mapping[str, Any]],
    *,
    manifold: str = "hypersphere",
    dim: int = 4,
    dt: float = 0.04,
    steps: int = 400,
    intra_community_coupling: float = 1.0,
    inter_community_coupling: float = 0.35,
    rotational_curl: float = 0.15,
    weight_plasticity: float = 0.12,
    power_reinforcement: float = 0.20,
    noise_sigma: float = 0.02,
    seed: int = 20261130,
    return_trajectories: bool = False,
) -> dict[str, Any]:
    """Simulate intrinsic Riemannian multi-community relational equilibration, power Gini & Helmholtz–Hodge split."""
    clean_agents = []
    for ag in agents:
        d = dict(ag)
        if "initial_state" in d and d["initial_state"] is not None:
            d["initial_state"] = _to_plain(d["initial_state"])
        if "prior_state" in d and d["prior_state"] is not None:
            d["prior_state"] = _to_plain(d["prior_state"])
        if "communities" in d and d["communities"] is not None:
            d["communities"] = _to_plain(d["communities"])
        clean_agents.append(d)
    return ask(
        "simulate_relational_equilibration",
        agents=clean_agents,
        manifold=str(manifold),
        dim=int(dim),
        dt=float(dt),
        steps=int(steps),
        intra_community_coupling=float(intra_community_coupling),
        inter_community_coupling=float(inter_community_coupling),
        rotational_curl=float(rotational_curl),
        weight_plasticity=float(weight_plasticity),
        power_reinforcement=float(power_reinforcement),
        noise_sigma=float(noise_sigma),
        seed=int(seed),
        return_trajectories=bool(return_trajectories),
    )


# ============================================================================
# 6. analyze_fock_crystallization (klimax::fock)
# ============================================================================

def analyze_fock_crystallization(
    vocab_dim: int,
    max_degree: int,
    order_param: Sequence[float],
    *,
    stats: str = "free",
    coupling_matrix: Sequence[Sequence[float]] | None = None,
    alpha_art: float = 1.0,
    center_bias: Sequence[float] | None = None,
    fidelity_threshold: float = 0.85,
    clash_tolerance: float = 0.25,
    return_amps: bool = False,
) -> dict[str, Any]:
    """Crystallize a relational signature into a graded symbolic Fock state with clash & algebra diagnostics."""
    payload: dict[str, Any] = {
        "vocab_dim": int(vocab_dim),
        "max_degree": int(max_degree),
        "stats": str(stats),
        "order_param": _to_plain(order_param),
        "alpha_art": float(alpha_art),
        "fidelity_threshold": float(fidelity_threshold),
        "clash_tolerance": float(clash_tolerance),
        "return_amps": bool(return_amps),
    }
    if coupling_matrix is not None:
        payload["coupling_matrix"] = _to_plain(coupling_matrix)
    if center_bias is not None:
        payload["center_bias"] = _to_plain(center_bias)
    return ask("analyze_fock_crystallization", **payload)


# ============================================================================
# 7. analyze_fock_quotient (klimax::fock)
# ============================================================================

def analyze_fock_quotient(
    vocab_dim: int,
    max_degree: int,
    order_param: Sequence[float],
    truncation_k: int,
    *,
    stats: str = "free",
    coupling_matrix: Sequence[Sequence[float]] | None = None,
    alpha_art: float = 1.0,
    center_bias: Sequence[float] | None = None,
    subspace_basis: Sequence[Sequence[float]] | None = None,
) -> dict[str, Any]:
    """Measure symbolic quotient distortion & fidelity across truncation degree K and optional vocabulary subspace."""
    payload: dict[str, Any] = {
        "vocab_dim": int(vocab_dim),
        "max_degree": int(max_degree),
        "stats": str(stats),
        "order_param": _to_plain(order_param),
        "alpha_art": float(alpha_art),
        "truncation_k": int(truncation_k),
    }
    if coupling_matrix is not None:
        payload["coupling_matrix"] = _to_plain(coupling_matrix)
    if center_bias is not None:
        payload["center_bias"] = _to_plain(center_bias)
    if subspace_basis is not None:
        payload["subspace_basis"] = _to_plain(subspace_basis)
    return ask("analyze_fock_quotient", **payload)


# ============================================================================
# 8. simulate_dual_layer_norm_formation (klimax::normflow)
# ============================================================================

def simulate_dual_layer_norm_formation(
    *,
    n_human: int = 18,
    n_ai: int = 6,
    n_communities: int = 3,
    dim: int = 4,
    center_mode: str = "custodial_crystallization",
    relational_coupling: float = 1.0,
    center_broadcast_strength: float = 0.6,
    center_capture_bias: float = 0.0,
    ai_prior_stiffness: float = 0.5,
    contestability_feedback: float = 0.5,
    exit_cost: float = 0.2,
    quotient_compression: float = 0.25,
    articulation_threshold: float = 0.45,
    noise_sigma: float = 0.03,
    dt: float = 0.04,
    steps: int = 500,
    seed: int = 20261130,
    return_series: bool = False,
) -> dict[str, Any]:
    """Simulate coupled dual-layer human–AI norm formation across distributed, custodial, colonizing & polycentric modes."""
    return ask(
        "simulate_dual_layer_norm_formation",
        n_human=int(n_human),
        n_ai=int(n_ai),
        n_communities=int(n_communities),
        dim=int(dim),
        center_mode=str(center_mode),
        relational_coupling=float(relational_coupling),
        center_broadcast_strength=float(center_broadcast_strength),
        center_capture_bias=float(center_capture_bias),
        ai_prior_stiffness=float(ai_prior_stiffness),
        contestability_feedback=float(contestability_feedback),
        exit_cost=float(exit_cost),
        quotient_compression=float(quotient_compression),
        articulation_threshold=float(articulation_threshold),
        noise_sigma=float(noise_sigma),
        dt=float(dt),
        steps=int(steps),
        seed=int(seed),
        return_series=bool(return_series),
    )


# ============================================================================
# 9. simulate_urban_norm_migration (klimax::normflow)
# ============================================================================

def simulate_urban_norm_migration(
    *,
    scale_couplings: Sequence[float] | None = None,
    upward_rg_weights: Sequence[float] | None = None,
    downward_norm_weights: Sequence[float] | None = None,
    scale_friction: Sequence[float] | None = None,
    impulse_source_scale: int = 0,
    impulse_amplitude: float = 1.0,
    steps: int = 300,
    dt: float = 0.05,
) -> dict[str, Any]:
    """Simulate 5-scale urban norm migration (Person-Person to City-City), RG scaling exponents & frustration."""
    payload: dict[str, Any] = {
        "impulse_source_scale": int(impulse_source_scale),
        "impulse_amplitude": float(impulse_amplitude),
        "steps": int(steps),
        "dt": float(dt),
    }
    if scale_couplings is not None:
        payload["scale_couplings"] = _to_plain(scale_couplings)
    if upward_rg_weights is not None:
        payload["upward_rg_weights"] = _to_plain(upward_rg_weights)
    if downward_norm_weights is not None:
        payload["downward_norm_weights"] = _to_plain(downward_norm_weights)
    if scale_friction is not None:
        payload["scale_friction"] = _to_plain(scale_friction)
    return ask("simulate_urban_norm_migration", **payload)


# ============================================================================
# 10. simulate_reflexive_meta_norm (klimax::normflow)
# ============================================================================

def simulate_reflexive_meta_norm(
    *,
    n_nodes: int = 16,
    dim: int = 4,
    self_encoding_gain: float = 0.8,
    rewrite_plasticity: float = 0.25,
    read_only_lock: float = 0.0,
    noise_sigma: float = 0.02,
    dt: float = 0.04,
    steps: int = 400,
    seed: int = 20261130,
) -> dict[str, Any]:
    """Simulate non-dualist universal-machine reflexive meta-norm emergence & read-only ossification."""
    return ask(
        "simulate_reflexive_meta_norm",
        n_nodes=int(n_nodes),
        dim=int(dim),
        self_encoding_gain=float(self_encoding_gain),
        rewrite_plasticity=float(rewrite_plasticity),
        read_only_lock=float(read_only_lock),
        noise_sigma=float(noise_sigma),
        dt=float(dt),
        steps=int(steps),
        seed=int(seed),
    )


# ============================================================================
# 11. induce_dynamical_meta_norm (klimax::induce)
# ============================================================================

def induce_dynamical_meta_norm(
    trajectories: Sequence[Sequence[float]],
    *,
    ridge: float = 1e-4,
    epoch_window: int = 0,
) -> dict[str, Any]:
    """Induce Koopman/EDMD slow/fast modes, restoring force & Wald-gated Fourth-Channel rule drift."""
    return ask(
        "induce_dynamical_meta_norm",
        trajectories=_to_plain(trajectories),
        ridge=float(ridge),
        epoch_window=int(epoch_window),
    )


# ============================================================================
# 12. induce_generative_norm_class (klimax::induce)
# ============================================================================

def induce_generative_norm_class(
    feature_matrix: Sequence[Sequence[float]],
    empirical_feature_means: Sequence[float],
    *,
    obs_tol: float = 1e-2,
    l2_reg: float = 1e-9,
    baseline_prior: Sequence[float] | None = None,
    has_perturbation_or_sanction_evidence: bool = False,
    max_iterations: int = 200,
    grad_tol: float = 1e-10,
) -> dict[str, Any]:
    """Induce MaxEnt weights, Fisher spectrum, sloppiness & equivalence-class ambiguity diagnostics."""
    payload: dict[str, Any] = {
        "feature_matrix": _to_plain(feature_matrix),
        "empirical_feature_means": _to_plain(empirical_feature_means),
        "obs_tol": float(obs_tol),
        "l2_reg": float(l2_reg),
        "has_perturbation_or_sanction_evidence": bool(has_perturbation_or_sanction_evidence),
        "max_iterations": int(max_iterations),
        "grad_tol": float(grad_tol),
    }
    if baseline_prior is not None:
        payload["baseline_prior"] = _to_plain(baseline_prior)
    return ask("induce_generative_norm_class", **payload)


# ============================================================================
# 13. adjudicate_empirical_norm (klimax::induce)
# ============================================================================

def adjudicate_empirical_norm(
    trajectories: Sequence[Sequence[float]],
    feature_matrix: Sequence[Sequence[float]],
    empirical_feature_means: Sequence[float],
    *,
    episodes: Sequence[Mapping[str, Any]] | None = None,
    ridge: float = 1e-4,
    epoch_window: int = 0,
    obs_tol: float = 1e-2,
    l2_reg: float = 1e-9,
    baseline_prior: Sequence[float] | None = None,
    has_enforcement_or_perturbation_data: bool | None = None,
) -> dict[str, Any]:
    """Run all three induction engines + 5-way cross-formalism epistemic norm-taxonomy adjudication."""
    payload: dict[str, Any] = {
        "trajectories": _to_plain(trajectories),
        "feature_matrix": _to_plain(feature_matrix),
        "empirical_feature_means": _to_plain(empirical_feature_means),
        "ridge": float(ridge),
        "epoch_window": int(epoch_window),
        "obs_tol": float(obs_tol),
        "l2_reg": float(l2_reg),
    }
    if episodes is not None:
        payload["episodes"] = [dict(ep) for ep in episodes]
    if baseline_prior is not None:
        payload["baseline_prior"] = _to_plain(baseline_prior)
    if has_enforcement_or_perturbation_data is not None:
        payload["has_enforcement_or_perturbation_data"] = bool(has_enforcement_or_perturbation_data)
    return ask("adjudicate_empirical_norm", **payload)


# ============================================================================
# 14. analyze_three_register_complex (klimax::registers, ADR 0194)
# ============================================================================

def analyze_three_register_complex(
    *,
    situated_initiality: Mapping[str, Any] | None = None,
    procedural_holonomy: Mapping[str, Any] | None = None,
    sheaf_frustration: Mapping[str, Any] | None = None,
    interpreter_commutator: Mapping[str, Any] | None = None,
    principal_recognition: Mapping[str, Any] | None = None,
) -> dict[str, Any]:
    """Evaluate causal-complex situated initiality, 2-cell procedural holonomy, cellular sheaf
    frustration, cross-interpreter commutator, and replication-invariant principal-weighted recognition.
    When all sub-objects are omitted, evaluates all five canonical witnesses."""
    payload: dict[str, Any] = {}
    if situated_initiality is not None:
        si = dict(situated_initiality)
        if "causal_edges" in si and si["causal_edges"] is not None:
            si["causal_edges"] = _to_plain(si["causal_edges"])
        if "certified_occasions" in si and si["certified_occasions"] is not None:
            si["certified_occasions"] = _to_plain(si["certified_occasions"])
        payload["situated_initiality"] = si
    if procedural_holonomy is not None:
        ph = dict(procedural_holonomy)
        if "x0" in ph and ph["x0"] is not None:
            ph["x0"] = _to_plain(ph["x0"])
        if "path1_steps" in ph and ph["path1_steps"] is not None:
            ph["path1_steps"] = list(ph["path1_steps"])
        if "path2_steps" in ph and ph["path2_steps"] is not None:
            ph["path2_steps"] = list(ph["path2_steps"])
        payload["procedural_holonomy"] = ph
    if sheaf_frustration is not None:
        sf = dict(sheaf_frustration)
        if "edges" in sf and sf["edges"] is not None:
            sf["edges"] = _to_plain(sf["edges"])
        if "section_rho" in sf and sf["section_rho"] is not None:
            sf["section_rho"] = _to_plain(sf["section_rho"])
        if "restriction_mats" in sf and sf["restriction_mats"] is not None:
            sf["restriction_mats"] = [
                {
                    k: _to_plain(v) if v is not None else None
                    for k, v in dict(item).items()
                }
                if item is not None
                else None
                for item in sf["restriction_mats"]
            ]
        payload["sheaf_frustration"] = sf
    if interpreter_commutator is not None:
        ic = dict(interpreter_commutator)
        if "rho0" in ic and ic["rho0"] is not None:
            ic["rho0"] = _to_plain(ic["rho0"])
        payload["interpreter_commutator"] = ic
    if principal_recognition is not None:
        pr = dict(principal_recognition)
        if "principal_ids" in pr and pr["principal_ids"] is not None:
            pr["principal_ids"] = _to_plain(pr["principal_ids"])
        if "principal_weights" in pr and pr["principal_weights"] is not None:
            pr["principal_weights"] = _to_plain(pr["principal_weights"])
        if "signals" in pr and pr["signals"] is not None:
            pr["signals"] = _to_plain(pr["signals"])
        payload["principal_recognition"] = pr
    return ask("analyze_three_register_complex", **payload)


# ============================================================================
# 15. simulate_relation_seeded_coformation (klimax::registers, Theorem 1)
# ============================================================================

def simulate_relation_seeded_coformation(
    *,
    beta_n: float = 1.6,
    beta_c: float = 1.5,
    delta_n: float = 1.0,
    delta_c: float = 1.0,
    sigma: float = 0.0,
    eta_0: float = 0.18,
    seed_duration: float = -1.0,
    u0: float = 0.0,
    v0: float = 0.0,
    t_end: float = 30.0,
    n_eval: int = 1501,
    return_series: bool = False,
) -> dict[str, Any]:
    """Simulate relation-seeded norm-center coformation, closed-symbolic vacuum trap,
    Bendixson-Dulac divergence, and center-free distributed peer maintenance (Theorem 1)."""
    return ask(
        "simulate_relation_seeded_coformation",
        beta_n=float(beta_n),
        beta_c=float(beta_c),
        delta_n=float(delta_n),
        delta_c=float(delta_c),
        sigma=float(sigma),
        eta_0=float(eta_0),
        seed_duration=float(seed_duration),
        u0=float(u0),
        v0=float(v0),
        t_end=float(t_end),
        n_eval=int(n_eval),
        return_series=bool(return_series),
    )


# ============================================================================
# 16. analyze_separated_rm_regimes (klimax::registers, Theorems 4 & 5)
# ============================================================================

def analyze_separated_rm_regimes(
    *,
    mu_r: float = 1.0,
    b_r: float = 1.0,
    kappa_m: float = 0.60,
    c_m: float = 2.20,
    b_m: float = 1.00,
    tau_r: float = 1.5,
    tau_m: float = 1.0,
    gamma_rm: float = 0.35,
    gamma_mr: float = 0.15,
    h_m: float = 0.0,
    r0: float = 1.0,
    m0: float = 0.0,
    t_end: float = 40.0,
    enable_collapse: bool = False,
    t_collapse: float = 10.0,
    mu_r_post: float = -1.2,
    n_eval: int = 2001,
    return_series: bool = False,
) -> dict[str, Any]:
    """Analyze separated relational/manifesture dynamical regimes (tacit equilibrium, bottom-up
    crystallization, dead-letter norm, directive capture, decoupled zombie hysteresis; Thms 4 & 5)."""
    return ask(
        "analyze_separated_rm_regimes",
        mu_r=float(mu_r),
        b_r=float(b_r),
        kappa_m=float(kappa_m),
        c_m=float(c_m),
        b_m=float(b_m),
        tau_r=float(tau_r),
        tau_m=float(tau_m),
        gamma_rm=float(gamma_rm),
        gamma_mr=float(gamma_mr),
        h_m=float(h_m),
        r0=float(r0),
        m0=float(m0),
        t_end=float(t_end),
        enable_collapse=bool(enable_collapse),
        t_collapse=float(t_collapse),
        mu_r_post=float(mu_r_post),
        n_eval=int(n_eval),
        return_series=bool(return_series),
    )


# ============================================================================
# 17. analyze_hopf_contestation (klimax::registers, Theorem 6)
# ============================================================================

def analyze_hopf_contestation(
    *,
    mu_r: float = 1.35,
    b_r: float = 1.0,
    kappa_m: float = 0.8,
    c_m: float = 0.0,
    b_m: float = 0.25,
    gamma: float = 2.0,
    beta: float = 1.5,
    tau_r: float = 1.0,
    tau_m: float = 1.0,
    r0: float = 0.05,
    m0: float = 0.0,
    t_end: float = 120.0,
    n_eval: int = 6001,
    tail_fraction: float = 0.25,
    return_series: bool = False,
) -> dict[str, Any]:
    """Analyze non-gradient antagonistic contestation, supercritical Hopf threshold, first
    Lyapunov coefficient, Poincare-Bendixson unique-equilibrium bound & limit-cycle period (Thm 6)."""
    return ask(
        "analyze_hopf_contestation",
        mu_r=float(mu_r),
        b_r=float(b_r),
        kappa_m=float(kappa_m),
        c_m=float(c_m),
        b_m=float(b_m),
        gamma=float(gamma),
        beta=float(beta),
        tau_r=float(tau_r),
        tau_m=float(tau_m),
        r0=float(r0),
        m0=float(m0),
        t_end=float(t_end),
        n_eval=int(n_eval),
        tail_fraction=float(tail_fraction),
        return_series=bool(return_series),
    )


# ============================================================================
# 18. simulate_endogenous_operator_dynamics (klimax::registers, Thms 7 & 8)
# ============================================================================

def simulate_endogenous_operator_dynamics(
    *,
    mode: str = "horizon_shift",
    mu_r: float = 1.0,
    b_r: float = 1.0,
    lambda_q: float = 0.5,
    kappa_m: float = 0.60,
    c_m: float = 2.20,
    b_m: float = 1.00,
    tau_r: float = 1.5,
    tau_m: float = 1.0,
    tau_alpha: float = 4.0,
    gamma_rm: float = 0.40,
    gamma_mr: float = 0.0,
    h_m: float = 0.0,
    lambda_r: float = 1.0,
    lambda_m: float = 0.0,
    theta_m: float = 0.0,
    r_const: float = 1.0,
    r1_0: float = 1.0,
    r2_0: float = 0.0,
    m0: float = 0.0,
    theta0: float = 1.4507963267948965,
    t_end: float = 25.0,
    n_eval: int = 1251,
    return_series: bool = False,
) -> dict[str, Any]:
    """Simulate endogenous manifestation operator dynamics across horizon_shift (Theorem 7),
    interpretive_capture (Theorem 8), and full_coupled_4d (Eq. reduced-4d) modes."""
    return ask(
        "simulate_endogenous_operator_dynamics",
        mode=str(mode),
        mu_r=float(mu_r),
        b_r=float(b_r),
        lambda_q=float(lambda_q),
        kappa_m=float(kappa_m),
        c_m=float(c_m),
        b_m=float(b_m),
        tau_r=float(tau_r),
        tau_m=float(tau_m),
        tau_alpha=float(tau_alpha),
        gamma_rm=float(gamma_rm),
        gamma_mr=float(gamma_mr),
        h_m=float(h_m),
        lambda_r=float(lambda_r),
        lambda_m=float(lambda_m),
        theta_m=float(theta_m),
        r_const=float(r_const),
        r1_0=float(r1_0),
        r2_0=float(r2_0),
        m0=float(m0),
        theta0=float(theta0),
        t_end=float(t_end),
        n_eval=int(n_eval),
        return_series=bool(return_series),
    )


# ============================================================================
# 19. evaluate_recognition_equivalence_gate (klimax::registers, Prop 9)
# ============================================================================

def evaluate_recognition_equivalence_gate(
    *,
    mu_r: float = 1.0,
    b_r: float = 1.0,
    kappa_m: float = 0.60,
    c_m: float = 2.20,
    b_m: float = 1.00,
    gamma_rm: float = 0.35,
    gamma_mr: float = 0.15,
    tau_r: float = 1.5,
    tau_m: float = 1.0,
    r1_0: float = 1.0,
    m0: float = 0.0,
    r2_0_a: float = 0.90,
    lambda_q_a: float = 0.25,
    r2_0_b: float = -0.75,
    lambda_q_b: float = 2.40,
    role_lags: Sequence[float] | None = None,
    y0: Sequence[float] | None = None,
    polarity: float = 1.0,
    theta_gate: float = 0.85,
    quorum: int = 2,
    dwell: float = 3.0,
    t_end: float = 28.0,
    n_eval: int = 1401,
    max_step: float = 0.05,
    run_transient_audit: bool = True,
    transient_kappa_m: float = 0.16,
    transient_b_m: float = 0.005,
    transient_m0: float = 1.85,
    transient_y0: float = 1.5,
    return_series: bool = False,
) -> dict[str, Any]:
    """Evaluate hidden-mode observational equivalence, directional passive-filter quorum &
    continuous dwell certification gate, and non-retentive transient false-certification audit (Prop 9)."""
    payload: dict[str, Any] = {
        "mu_r": float(mu_r),
        "b_r": float(b_r),
        "kappa_m": float(kappa_m),
        "c_m": float(c_m),
        "b_m": float(b_m),
        "gamma_rm": float(gamma_rm),
        "gamma_mr": float(gamma_mr),
        "tau_r": float(tau_r),
        "tau_m": float(tau_m),
        "r1_0": float(r1_0),
        "m0": float(m0),
        "r2_0_a": float(r2_0_a),
        "lambda_q_a": float(lambda_q_a),
        "r2_0_b": float(r2_0_b),
        "lambda_q_b": float(lambda_q_b),
        "polarity": float(polarity),
        "theta_gate": float(theta_gate),
        "quorum": int(quorum),
        "dwell": float(dwell),
        "t_end": float(t_end),
        "n_eval": int(n_eval),
        "max_step": float(max_step),
        "run_transient_audit": bool(run_transient_audit),
        "transient_kappa_m": float(transient_kappa_m),
        "transient_b_m": float(transient_b_m),
        "transient_m0": float(transient_m0),
        "transient_y0": float(transient_y0),
        "return_series": bool(return_series),
    }
    if role_lags is not None:
        payload["role_lags"] = _to_plain(role_lags)
    if y0 is not None:
        payload["y0"] = _to_plain(y0)
    return ask("evaluate_recognition_equivalence_gate", **payload)


# ============================================================================
# 20. detect_snowball_cycles (klimax::cycles, ADR 0197)
# ============================================================================

def detect_snowball_cycles(
    *,
    mode: str | None = None,
    circulation: Mapping[str, Any] | None = None,
    holonomy: Mapping[str, Any] | None = None,
    schnakenberg: Mapping[str, Any] | None = None,
    intervention: Mapping[str, Any] | None = None,
    **params: Any,
) -> dict[str, Any]:
    """Detect directed snowball cycles, discrete Helmholtz-Hodge circulation, non-Hermitian
    loop holonomy (Petermann/Pancharatnam/transient surge), Schnakenberg stochastic cycle
    affinities, and minimal-cost early-intervention edge-cutting schedules."""
    payload: dict[str, Any] = {k: _plain_deep(v) for k, v in params.items()}
    if mode is not None:
        payload["mode"] = str(mode)
    if circulation is not None:
        payload["circulation"] = _plain_deep(circulation)
    if holonomy is not None:
        payload["holonomy"] = _plain_deep(holonomy)
    if schnakenberg is not None:
        payload["schnakenberg"] = _plain_deep(schnakenberg)
    if intervention is not None:
        payload["intervention"] = _plain_deep(intervention)
    return ask("detect_snowball_cycles", **payload)


# ============================================================================
# 21. analyze_trajectory_snowball (klimax::cycles, ADR 0197)
# ============================================================================

def analyze_trajectory_snowball(
    X: Sequence[Sequence[float]],
    D: Sequence[float],
    *,
    dt: float = 1.0,
    recurrence_radius: float = 0.0,
    recurrence_percentile: float = 0.08,
    min_loop_length: int = 8,
    max_loop_length: int = 0,
    n_surrogates: int = 200,
    seed: int | None = None,
    damage_threshold: float | None = None,
    significance_alpha: float = 0.05,
    transient_ratio_threshold: float = 1.25,
) -> dict[str, Any]:
    """Detect empirical multivariate trajectory snowball loops, Signed Levy Area circulation
    tensor, loop-conditioned secular damage drift, surrogate null p-values, and T_crit lead time."""
    payload: dict[str, Any] = {
        "X": _to_plain(X),
        "D": _to_plain(D),
        "dt": float(dt),
        "recurrence_radius": float(recurrence_radius),
        "recurrence_percentile": float(recurrence_percentile),
        "min_loop_length": int(min_loop_length),
        "max_loop_length": int(max_loop_length),
        "n_surrogates": int(n_surrogates),
        "significance_alpha": float(significance_alpha),
        "transient_ratio_threshold": float(transient_ratio_threshold),
    }
    if seed is not None:
        payload["seed"] = int(seed)
    if damage_threshold is not None:
        payload["damage_threshold"] = float(damage_threshold)
    return ask("analyze_trajectory_snowball", **payload)
