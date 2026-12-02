"""Comprehensive Verification Suite for ADR 0200:
Multi-Scale Global Value Circulation Engine (`api/value-circulation`,
`api/cpp/science/value_circulation.hpp`, and `api/python/science/value_circulation.py`).

Verifies (>= 70 rigorous mathematical & integration assertions):
  1. Build freshness, single-shot ask() vs persistent --serve session() bit-exact parity,
     and strict invalid/NaN/refused error recovery without killing persistent sessions
  2. Operation 1 (`decompose_circulation_graph`): exact Helmholtz-Hodge orthogonality
     (grad^T * non_grad == 0, grad^T * curl == 0, curl^T * harm == 0 to < 1e-10),
     exact energy & divergence conservation, pure extractive DAG vs pure solenoidal ring,
     Stokes 2-cell curl, Schnakenberg detailed balance vs driven ratchet, minimal loop
     cutting, and klimax::fock Bosonic vs FreeNonCommutative multi-register bundles
  3. Operation 2 (`renormalize_circulation_scales`): Laplacian RG semigroup identity,
     Wilson-Fisher fixed point convergence & relevant/irrelevant stability, empirical
     multi-scale beta-flow classification, and Umegaki DPI coarse-graining monotonicity
  4. Operation 3 (`evolve_manifold_value_flow`): Fisher-Rao simplex vs Hypersphere vs
     flat Euclidean holonomy curvature barrier, metric anisotropy, gradient convergence
     vs rotational circulation regimes
  5. Operation 4 (`encode_open_quantum_phase`): exact Lindblad trace preservation
     (Tr(rho) = 1 +/- 1e-10), Hermiticity, PSD eigenvalues, purity <= 1, analytic pure
     dephasing exponential decay & monotonicity, closed unitary purity preservation,
     and non-Hermitian Pancharatnam phase & Petermann factor K_P >= 1
  6. Operation 5 (`analyze_value_braids_and_topology`): exact Artin handle reduction &
     braid relation equivalence, pseudo-Anosov 3-strand entropy (~log((3+sqrt(5))/2))
     vs zero entropy on unbraided strands, planar trajectory reading & certification,
     strictly unitary Jones-Wenzl A_{k-1} TL path rep, Vietoris-Rips H1 loop detection
     & 1-Wasserstein shift, and Conley-Morse bistable attractor poset decomposition
  7. Operation 6 (`detect_circulation_phase_transitions`): explicit two-axis separation
     between attractor basin destabilization and circulation-structure rewiring, stable
     control regime, and Prichard-Theiler IAAFT & block time-reversal surrogate nulls
  8. Operation 7 (`compute_gis_corridor_field_summary`): eight official UNSD SDG regions
     separating Australia and New Zealand from Oceania (excluding Australia and New Zealand),
     exact divergence conservation, Haversine geodesic lengths, crossing count, Moran's I
  9. Operation 8 (`audit_circulation_firewall`): all 4 admitted & 4 refused Sections 3.5/3.6
     CirculationPurposeMode values, prohibited coercive/demographic attribute blocking,
     unknown-mode refusal, and UNSD Oceania conflation detection
 10. Recursive zero-NaN / zero-Inf JSON payload audit & zero em-dash style check.

Run from repository root:
    python api/tests/check_value_circulation.py
"""

from __future__ import annotations

import json
import math
import sys
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import value_circulation as vc  # noqa: E402
from science.engines import EngineError  # noqa: E402

PASSED = 0
FAILED = 0
FAILURES: list[str] = []


def assert_(name: str, condition: bool, detail: object = "") -> None:
    global PASSED, FAILED
    ok = bool(condition)
    if ok:
        PASSED += 1
    else:
        FAILED += 1
        FAILURES.append(f"{name}: {detail}")
    print(
        json.dumps(
            {"kind": "assert", "name": name, "ok": ok, "detail": "" if ok else str(detail)[:600]},
            ensure_ascii=False,
        ),
        flush=True,
    )


def _all_finite_json(obj: object) -> bool:
    if isinstance(obj, bool) or obj is None or isinstance(obj, str):
        return True
    if isinstance(obj, (int, float)):
        return math.isfinite(float(obj))
    if isinstance(obj, list):
        return all(_all_finite_json(x) for x in obj)
    if isinstance(obj, dict):
        return all(_all_finite_json(v) for v in obj.values())
    return False


def _expect_error(name: str, fn) -> None:
    try:
        res = fn()
        assert_(name, False, f"expected EngineError, got {str(res)[:200]}")
    except (EngineError, ValueError, TypeError) as exc:
        assert_(name, len(str(exc)) > 0, str(exc))


def _record(bucket: list[tuple[str, Any]], label: str, payload: Any) -> Any:
    bucket.append((label, payload))
    return payload


def _make_stable_channels(t_len: int = 32) -> list[list[float]]:
    ch0, ch1, ch2 = [], [], []
    for t in range(t_len):
        th = 0.55 * t
        ch0.append(round(math.cos(th) + 0.05 * math.sin(2.1 * th), 6))
        ch1.append(round(math.sin(th) + 0.05 * math.cos(1.7 * th), 6))
        ch2.append(round(0.7 * math.cos(th + 0.8) + 0.04 * math.sin(1.3 * th), 6))
    return [ch0, ch1, ch2]


def _make_destabilizing_attractor_channels(t_len: int = 36) -> list[list[float]]:
    # Early half: calm damped low-variance oscillation;
    # Late half: strong critical slowing down (high AR1, surging variance, expanding divergence).
    ch0, ch1, ch2 = [], [], []
    x0, x1, x2 = 0.05, -0.05, 0.02
    for t in range(t_len):
        if t < t_len // 2:
            x0 = 0.25 * math.sin(0.9 * t)
            x1 = 0.25 * math.cos(0.9 * t)
            x2 = 0.20 * math.sin(1.1 * t + 0.4)
        else:
            dt = t - t_len // 2 + 1
            growth = 1.18 ** dt
            x0 = 0.15 * growth + 0.25 * dt * math.sin(0.35 * dt)
            x1 = 0.13 * growth + 0.22 * dt * math.cos(0.31 * dt)
            x2 = 0.11 * growth + 0.20 * dt * math.sin(0.41 * dt + 0.5)
        ch0.append(round(x0, 6))
        ch1.append(round(x1, 6))
        ch2.append(round(x2, 6))
    return [ch0, ch1, ch2]


def _make_nonlinear_spiral_channels(t_len: int = 40) -> list[list[float]]:
    ch0, ch1, ch2 = [], [], []
    for t in range(t_len):
        r = 0.5 + 0.06 * t + 0.008 * max(0, t - 18) ** 1.6
        th = 0.65 * t + 0.04 * t * math.sin(0.2 * t)
        x0 = r * math.cos(th)
        x1 = r * math.sin(th)
        x2 = 0.35 * x0 * x1 + 0.25 * r * math.cos(2.0 * th)
        ch0.append(round(x0, 6))
        ch1.append(round(x1, 6))
        ch2.append(round(x2, 6))
    return [ch0, ch1, ch2]


def _circle_cloud(n: int = 16, radius: float = 2.0) -> list[list[float]]:
    return [
        [round(radius * math.cos(2.0 * math.pi * k / n), 6),
         round(radius * math.sin(2.0 * math.pi * k / n), 6)]
        for k in range(n)
    ]


def _line_cloud(n: int = 16, length: float = 4.0) -> list[list[float]]:
    return [[round(-0.5 * length + length * k / max(1, n - 1), 6), 0.0] for k in range(n)]


def run_all() -> int:
    all_responses: list[tuple[str, Any]] = []

    # ========================================================================
    # 1. Build Freshness, Single-Shot vs --serve Parity & Error Recovery
    # ========================================================================
    built = vc.build(force=False, log=lambda *_: None)
    assert_("engine.build_ready: api/value-circulation compiled and current", built is True)

    sample_edges = [
        {"from": 0, "to": 1, "weight": 3.0},
        {"from": 1, "to": 2, "weight": 3.0},
        {"from": 2, "to": 0, "weight": 3.0},
        {"from": 0, "to": 3, "weight": 2.0},
    ]
    r_single = _record(
        all_responses,
        "op1.single_shot",
        vc.decompose_circulation_graph(4, sample_edges, two_cells=[[0, 1, 2]]),
    )
    with vc.session() as sess:
        r_serve = _record(
            all_responses,
            "op1.serve_session",
            sess.decompose_circulation_graph(4, sample_edges, two_cells=[[0, 1, 2]]),
        )
        assert_(
            "parity.single_vs_serve: bit-exact equality between single-shot ask() and --serve",
            r_single == r_serve,
            "mismatch between single-shot and --serve responses",
        )
        _expect_error(
            "session.unknown_op: unknown operation raises clean error",
            lambda: sess.ask("nonexistent_operation"),
        )
        _expect_error(
            "session.nan_rejection: non-finite edge weight raises clean error",
            lambda: sess.decompose_circulation_graph(2, [{"from": 0, "to": 1, "weight": float("nan")}]),
        )
        _expect_error(
            "session.prohibited_mode_blocked: coercive mode blocked on op call",
            lambda: sess.decompose_circulation_graph(
                4, sample_edges, purpose_mode="CoerciveSanctionsWeaponization"
            ),
        )
        r_after_err = _record(
            all_responses,
            "op1.after_errors",
            sess.decompose_circulation_graph(4, sample_edges, two_cells=[[0, 1, 2]]),
        )
        assert_(
            "session.error_recovery: persistent --serve session remains healthy after errors",
            r_after_err == r_serve,
        )

    # ========================================================================
    # 2. Operation 1: Helmholtz-Hodge, Stokes Curl, Schnakenberg, Fock Bundles
    # ========================================================================
    with vc.session() as sess:
        # 2a. Mixed network with 2-cell triangle + extra chord (3-way orthogonal split)
        mixed_edges = [
            {"from": 0, "to": 1, "weight": 4.2, "gain": 1.35, "cost": 1.0},
            {"from": 1, "to": 2, "weight": 3.1, "gain": 1.30, "cost": 1.2},
            {"from": 2, "to": 0, "weight": 2.6, "gain": 1.25, "cost": 0.8},
            {"from": 2, "to": 3, "weight": 1.9, "gain": 1.15, "cost": 1.5},
            {"from": 3, "to": 0, "weight": 1.4, "gain": 1.10, "cost": 1.1},
        ]
        h_mixed = _record(
            all_responses,
            "op1.mixed_3way",
            sess.decompose_circulation_graph(
                4,
                mixed_edges,
                two_cells=[[0, 1, 2]],
                register_bundles={
                    "vocab_dim": 5,
                    "max_degree": 3,
                    "statistics": "free",
                    "order_param": [0.6, 0.4, 0.3, 0.5, 0.2],
                    "comparison_order_param": [0.2, 0.5, 0.6, 0.3, 0.4],
                    "articulation_strength": 0.9,
                },
            ),
        )
        assert_(
            "hodge.orthogonality_2way: |<dPhi, omega_non_grad>| < 1e-10",
            abs(h_mixed["orthogonality_residual"]) < 1e-10,
            h_mixed["orthogonality_residual"],
        )
        assert_(
            "hodge.grad_curl_orthogonality: |grad^T * curl| < 1e-10",
            abs(h_mixed["grad_curl_dot"]) < 1e-10,
            h_mixed["grad_curl_dot"],
        )
        assert_(
            "hodge.grad_harm_orthogonality: |grad^T * harmonic| < 1e-10",
            abs(h_mixed["grad_harmonic_dot"]) < 1e-10,
            h_mixed["grad_harmonic_dot"],
        )
        assert_(
            "hodge.curl_harm_orthogonality: |curl^T * harmonic| < 1e-10",
            abs(h_mixed["curl_harmonic_dot"]) < 1e-10,
            h_mixed["curl_harmonic_dot"],
        )
        assert_(
            "hodge.energy_conservation: |E_tot - (E_grad + E_sol)| < 1e-10",
            h_mixed["energy_conservation_error"] < 1e-10,
            h_mixed["energy_conservation_error"],
        )
        assert_(
            "hodge.three_way_energy_conservation: |E_tot - (E_grad + E_curl + E_harm)| < 1e-10",
            h_mixed["three_way_energy_error"] < 1e-10,
            h_mixed["three_way_energy_error"],
        )
        assert_(
            "hodge.divergence_conservation: sum(node_divergence) == 0 to < 1e-12",
            abs(h_mixed["divergence_conservation_sum"]) < 1e-12,
            h_mixed["divergence_conservation_sum"],
        )
        assert_(
            "hodge.three_components_active: gradient, curl, and harmonic energies all > 0",
            h_mixed["gradient_energy"] > 1e-6
            and h_mixed["curl_energy"] > 1e-6
            and h_mixed["harmonic_energy"] > 1e-6,
            (h_mixed["gradient_energy"], h_mixed["curl_energy"], h_mixed["harmonic_energy"]),
        )
        assert_(
            "hodge.stokes_curl_nonzero: 2-cell Stokes curl equals oriented loop sum 9.9",
            len(h_mixed["two_cell_curls"]) == 1
            and abs(h_mixed["two_cell_curls"][0]["stokes_curl"] - 9.9) < 1e-9,
            h_mixed["two_cell_curls"],
        )
        assert_(
            "hodge.loop_cutting: minimal loop-cutting stabilizes all snowball cycles",
            h_mixed["loop_cutting_vulnerability"]["ok"] is True
            and h_mixed["loop_cutting_vulnerability"]["all_cycles_stabilized"] is True
            and len(h_mixed["loop_cutting_vulnerability"]["selected_edge_indices"]) >= 1,
            h_mixed["loop_cutting_vulnerability"],
        )
        fock = h_mixed["fock_bundle"]
        assert_(
            "fock.algebra_identities: Cuntz-Toeplitz free Fock algebra identities hold",
            fock["algebra_identities_hold"] is True
            and abs(sum(fock["sector_weights"]) - 1.0) < 1e-9
            and fock["comparison"]["commutator_clash_norm"] > 0.1,
            fock,
        )

        # 2b. Pure solenoidal reciprocal ring (zero gradient, 100% solenoidal)
        ring_edges = [
            {"from": 0, "to": 1, "weight": 2.5},
            {"from": 1, "to": 2, "weight": 2.5},
            {"from": 2, "to": 3, "weight": 2.5},
            {"from": 3, "to": 0, "weight": 2.5},
        ]
        # Symmetric transition rates satisfy exact detailed balance
        db_rates = [
            [0.0, 1.0, 0.0, 1.0],
            [1.0, 0.0, 1.0, 0.0],
            [0.0, 1.0, 0.0, 1.0],
            [1.0, 0.0, 1.0, 0.0],
        ]
        h_ring = _record(
            all_responses,
            "op1.pure_solenoidal_ring",
            sess.decompose_circulation_graph(
                4,
                ring_edges,
                transition_rates=db_rates,
                register_bundles={
                    "vocab_dim": 4,
                    "max_degree": 3,
                    "statistics": "bosonic",
                    "order_param": [0.5, 0.3, 0.2, 0.4],
                    "comparison_order_param": [0.2, 0.5, 0.4, 0.3],
                },
            ),
        )
        assert_(
            "hodge.pure_solenoidal: pure ring has reciprocal_solenoidal_share > 0.999999",
            h_ring["reciprocal_solenoidal_share"] > 1.0 - 1e-10
            and h_ring["extractive_gradient_share"] < 1e-10,
            (h_ring["reciprocal_solenoidal_share"], h_ring["extractive_gradient_share"]),
        )
        assert_(
            "schnakenberg.detailed_balance: symmetric Markov ring satisfies detailed balance",
            h_ring["schnakenberg"]["satisfies_detailed_balance"] is True
            and h_ring["schnakenberg"]["detailed_balance_violation"] < 1e-10,
            h_ring["schnakenberg"],
        )
        assert_(
            "fock.bosonic_commutator_zero: SymmetricBosonic has zero commutator clash",
            h_ring["fock_bundle"]["comparison"]["commutator_clash_norm"] < 1e-10,
            h_ring["fock_bundle"]["comparison"],
        )

        # 2c. Pure extractive gradient tree (zero solenoidal, 100% gradient) + driven Schnakenberg ratchet
        dag_edges = [
            {"from": 0, "to": 1, "weight": 5.0},
            {"from": 1, "to": 2, "weight": 3.0},
            {"from": 1, "to": 3, "weight": 2.0},
        ]
        driven_rates = [
            [0.0, 4.0, 0.2, 0.0],
            [0.2, 0.0, 4.0, 0.5],
            [4.0, 0.2, 0.0, 0.5],
            [0.0, 0.5, 0.5, 0.0],
        ]
        h_dag = _record(
            all_responses,
            "op1.pure_extractive_dag",
            sess.decompose_circulation_graph(4, dag_edges, transition_rates=driven_rates),
        )
        assert_(
            "hodge.pure_gradient: acyclic extractive flow has extractive_gradient_share > 0.999999",
            h_dag["extractive_gradient_share"] > 1.0 - 1e-10
            and h_dag["reciprocal_solenoidal_share"] < 1e-10,
            (h_dag["extractive_gradient_share"], h_dag["reciprocal_solenoidal_share"]),
        )
        assert_(
            "schnakenberg.driven_ratchet: asymmetric cycle violates DB with exact EPR identity",
            h_dag["schnakenberg"]["satisfies_detailed_balance"] is False
            and h_dag["schnakenberg"]["total_entropy_production_rate"] > 1.0
            and h_dag["schnakenberg"]["schnakenberg_identity_residual"] < 1e-8,
            h_dag["schnakenberg"],
        )

        # ====================================================================
        # 3. Operation 2: Multi-Scale Renormalization Group (klimax::rg)
        # ====================================================================
        # Two densely connected 4-node modules weakly coupled across boundary (8 nodes)
        adj8 = [[0.0] * 8 for _ in range(8)]
        for block in (range(0, 4), range(4, 8)):
            for i in block:
                for j in block:
                    if i != j:
                        adj8[i][j] = 1.0
        adj8[3][4] = adj8[4][3] = 0.08
        adj8[2][5] = adj8[5][2] = 0.08

        # Empirical RG flow across 4 nested scales [1, 10, 100, 1000]:
        # coupling 0 grows as b^{+0.6} (Relevant), coupling 1 decays as b^{-0.7} (Irrelevant),
        # coupling 2 stays nearly constant (Marginal).
        scales = [1.0, 10.0, 100.0, 1000.0]
        couplings = [
            [0.10 * (b ** 0.6), 2.50 * (b ** -0.7), 1.00] for b in scales
        ]
        micro_p = [0.18, 0.14, 0.12, 0.11, 0.15, 0.12, 0.10, 0.08]
        nested_parts = [
            [0, 0, 1, 1, 2, 2, 3, 3],
            [0, 0, 0, 0, 1, 1, 1, 1],
            [0, 0, 0, 0, 0, 0, 0, 0],
        ]
        rg_res = _record(
            all_responses,
            "op2.full_rg",
            sess.renormalize_circulation_scales(
                adjacency=adj8,
                target_supernodes=2,
                scales=scales,
                couplings_by_scale=couplings,
                marginal_tol=0.08,
                micro_prob=micro_p,
                nested_partitions=nested_parts,
                wilson_fisher={"epsilon": 0.5, "initial_guess": [-0.15, 0.30], "marginal_tol": 1e-3},
            ),
        )
        assert_(
            "rg.heat_kernel_semigroup: semigroup composition error < 1e-10",
            rg_res["laplacian_rg"]["semigroup_composition_error"] < 1e-10
            and rg_res["laplacian_rg"]["heat_kernel_semigroup_check"] < 1e-10,
            rg_res["laplacian_rg"],
        )
        assert_(
            "rg.kadanoff_supernodes: modular 8-node graph coarse-grains cleanly to 2 supernodes",
            len(set(rg_res["laplacian_rg"]["coarse_labels"])) == 2
            and rg_res["laplacian_rg"]["max_specific_heat"] > 0.0,
            rg_res["laplacian_rg"]["coarse_labels"],
        )
        assert_(
            "rg.empirical_relevant_vs_irrelevant: exact Relevant / Irrelevant / Marginal split",
            rg_res["empirical_rg_flow"]["classifications"] == ["Relevant", "Irrelevant", "Marginal"]
            and abs(rg_res["empirical_rg_flow"]["scaling_exponents"][0] - 0.6) < 0.05
            and abs(rg_res["empirical_rg_flow"]["scaling_exponents"][1] - (-0.7)) < 0.05,
            rg_res["empirical_rg_flow"],
        )
        assert_(
            "rg.wilson_fisher_fixed_point: converges with 1 relevant and 1 irrelevant direction",
            rg_res["wilson_fisher_fixed_point"]["converged"] is True
            and rg_res["wilson_fisher_fixed_point"]["residual_norm"] < 1e-9
            and rg_res["wilson_fisher_fixed_point"]["n_relevant"] == 1
            and rg_res["wilson_fisher_fixed_point"]["n_irrelevant"] == 1,
            rg_res["wilson_fisher_fixed_point"],
        )
        c_curve = rg_res["coarse_graining_info"]["c_curve_by_scale"]
        kl_curve = rg_res["coarse_graining_info"]["info_loss_curve"]
        assert_(
            "rg.dpi_coarse_graining: Umegaki DPI monotonicity holds across spatial hierarchy",
            rg_res["coarse_graining_info"]["dpi_monotone_ok"] is True
            and rg_res["coarse_graining_info"]["information_loss_kl"] >= 0.0
            and len(c_curve) == 3
            and all(c_curve[i + 1] <= c_curve[i] + 1e-12 for i in range(len(c_curve) - 1))
            and all(kl_curve[i + 1] >= kl_curve[i] - 1e-12 for i in range(len(kl_curve) - 1)),
            rg_res["coarse_graining_info"],
        )

        # ====================================================================
        # 4. Operation 3: Riemannian Value-Manifold Flow (klimax::manifold)
        # ====================================================================
        simplex_agents = [
            {"id": 0, "communities": [0], "initial_state": [0.55, 0.20, 0.10, 0.10, 0.05]},
            {"id": 1, "communities": [0], "initial_state": [0.45, 0.25, 0.12, 0.12, 0.06]},
            {"id": 2, "communities": [1], "initial_state": [0.15, 0.45, 0.20, 0.12, 0.08]},
            {"id": 3, "communities": [1], "initial_state": [0.18, 0.40, 0.22, 0.12, 0.08]},
            {"id": 4, "communities": [2], "initial_state": [0.12, 0.15, 0.45, 0.18, 0.10]},
            {"id": 5, "communities": [2], "initial_state": [0.14, 0.16, 0.40, 0.20, 0.10]},
        ]
        m_fisher = _record(
            all_responses,
            "op3.fisher_simplex",
            sess.evolve_manifold_value_flow(
                simplex_agents,
                manifold_type="fisher_simplex",
                rotational_curl=0.0,
                steps=220,
                dt=0.05,
                noise_sigma=0.0,
            ),
        )
        m_euclid = _record(
            all_responses,
            "op3.euclidean",
            sess.evolve_manifold_value_flow(
                simplex_agents,
                manifold_type="euclidean",
                rotational_curl=0.0,
                steps=220,
                dt=0.05,
                noise_sigma=0.0,
            ),
        )
        m_rot = _record(
            all_responses,
            "op3.hypersphere_rotational",
            sess.evolve_manifold_value_flow(
                simplex_agents,
                manifold_type="hypersphere",
                rotational_curl=1.4,
                intra_community_coupling=0.4,
                inter_community_coupling=0.25,
                steps=200,
                dt=0.04,
                noise_sigma=0.0,
            ),
        )
        assert_(
            "manifold.fisher_positive_curvature: FisherSimplex has strictly positive holonomy curvature",
            m_fisher["holonomy_curvature_barrier"] > 1e-2
            and m_fisher["final_holonomy_curvature_barrier"] >= 0.0
            and m_fisher["cross_register_metric_anisotropy"] > 1.0,
            (
                m_fisher["holonomy_curvature_barrier"],
                m_fisher["final_holonomy_curvature_barrier"],
                m_fisher["cross_register_metric_anisotropy"],
            ),
        )
        assert_(
            "manifold.euclidean_zero_curvature: flat Euclidean manifold has zero holonomy curvature",
            m_euclid["holonomy_curvature_barrier"] < 1e-10,
            m_euclid["holonomy_curvature_barrier"],
        )
        assert_(
            "manifold.gradient_vs_rotational: zero-curl gradient share > 0.99 vs strong rotational curl",
            m_fisher["gradient_energy_share"] > 0.99
            and m_rot["rotational_energy_share"] > 0.30,
            (m_fisher["gradient_energy_share"], m_rot["rotational_energy_share"]),
        )
        assert_(
            "manifold.geodesic_contraction: equilibration reduces mean geodesic dispersion",
            m_fisher["mean_geodesic_dispersion_final"] < m_fisher["mean_geodesic_dispersion_initial"],
            (m_fisher["mean_geodesic_dispersion_initial"], m_fisher["mean_geodesic_dispersion_final"]),
        )

        # ====================================================================
        # 5. Operation 4: Open-Quantum Lindblad Phase Encoding
        # ====================================================================
        # 5a. Pure dephasing with H = 0 and uniform gamma = 0.8 on 3 registers:
        # Exact analytic solution: rho_ij(t) = rho_ij(0) * exp(-gamma * t) for i != j.
        q_deph = _record(
            all_responses,
            "op4.pure_dephasing",
            sess.encode_open_quantum_phase(
                register_amplitudes=[1.0, 1.0, 1.0],
                register_phases=[0.0, 0.7, 1.5],
                default_coupling=0.0,
                dephasing_rates=[0.8, 0.8, 0.8],
                times=[0.0, 0.5, 1.0, 2.0, 4.0],
            ),
        )
        assert_(
            "quantum.trace_preservation: |Tr(rho(t)) - 1.0| < 1e-10 across all times",
            q_deph["max_trace_error"] < 1e-10,
            q_deph["max_trace_error"],
        )
        assert_(
            "quantum.hermiticity_and_psd: Hermiticity < 1e-10 and all density matrices PSD",
            q_deph["max_hermiticity_error"] < 1e-10 and q_deph["all_states_psd"] is True,
            (q_deph["max_hermiticity_error"], q_deph["all_states_psd"]),
        )
        purities = [row["purity"] for row in q_deph["trajectory"]]
        entropies = [row["von_neumann_entropy"] for row in q_deph["trajectory"]]
        coherences = [row["l1_coherence"] for row in q_deph["trajectory"]]
        assert_(
            "quantum.purity_bound_and_decay: 1/3 <= purity <= 1 and monotonically decreasing",
            all(1.0 / 3.0 - 1e-9 <= p <= 1.0 + 1e-10 for p in purities)
            and all(purities[i + 1] <= purities[i] + 1e-10 for i in range(len(purities) - 1)),
            purities,
        )
        assert_(
            "quantum.dephasing_monotonicity_exact: C_l1(t) == C_l1(0)*exp(-0.8*t) to < 1e-8",
            q_deph["coherence_monotone_nonincreasing"] is True
            and all(
                abs(coherences[k] - coherences[0] * math.exp(-0.8 * q_deph["trajectory"][k]["time"])) < 1e-8
                for k in range(len(coherences))
            ),
            coherences,
        )
        assert_(
            "quantum.entropy_monotone_increase: von Neumann entropy increases from 0 toward log(3)",
            entropies[0] < 1e-9
            and all(entropies[i + 1] >= entropies[i] - 1e-9 for i in range(len(entropies) - 1))
            and entropies[-1] > 0.9 * math.log(3.0),
            entropies,
        )

        # 5b. Closed unitary phase evolution (zero jumps): purity stays 1.0, entropy stays 0.0
        q_unit = _record(
            all_responses,
            "op4.closed_unitary",
            sess.encode_open_quantum_phase(
                register_amplitudes=[0.8, 0.5, 0.3],
                register_phases=[0.0, 0.6, 1.3],
                coupling_matrix=[
                    [0.0, 0.7, 0.2],
                    [0.7, 0.0, 0.6],
                    [0.2, 0.6, 0.0],
                ],
                times=[0.0, 0.5, 1.5, 3.0],
            ),
        )
        assert_(
            "quantum.unitary_purity_preserved: zero dissipation preserves purity == 1 and S == 0",
            all(abs(row["purity"] - 1.0) < 1e-9 and row["von_neumann_entropy"] < 1e-8 for row in q_unit["trajectory"]),
            q_unit["trajectory"],
        )

        # 5c. Coupled dissipative Hamiltonian + strongly non-normal near-EP holonomy transfer edge
        q_open = _record(
            all_responses,
            "op4.open_nonnormal_holonomy",
            sess.encode_open_quantum_phase(
                register_amplitudes=[0.7, 0.5, 0.4],
                register_phases=[0.0, 1.0, 2.0],
                coupling_matrix=[
                    [0.0, 0.6, 0.3],
                    [0.6, 0.0, 0.5],
                    [0.3, 0.5, 0.0],
                ],
                dissipation_edges=[
                    {"from": 0, "to": 1, "rate": 0.4},
                    {"from": 1, "to": 2, "rate": 0.35},
                    {"from": 2, "to": 0, "rate": 0.15},
                ],
                dephasing_rates=[0.1, 0.15, 0.1],
                times=[0.0, 0.5, 1.5, 4.0],
                holonomy_transfer_edges=[
                    {"real": [[0.92, 6.0], [0.0, 0.88]]},
                    {"real": [[0.95, 2.0], [0.0, 0.90]]},
                ],
            ),
        )
        assert_(
            "quantum.stationary_unique_and_gap_positive: dissipative chain has unique stationary state",
            q_open["stationary_dimension"] == 1
            and q_open["liouvillian_spectral_gap"] > 0.05
            and abs(q_open["stationary_state"]["trace_real"] - 1.0) < 1e-8,
            (q_open["stationary_dimension"], q_open["liouvillian_spectral_gap"], q_open["stationary_state"]),
        )
        assert_(
            "quantum.petermann_amplification: non-normal shear transfer yields Petermann K_P > 10",
            q_open["nonhermitian_holonomy"]["ok"] is True
            and q_open["nonhermitian_holonomy"]["petermann_factor"] > 10.0
            and q_open["nonhermitian_holonomy"]["near_exceptional_point"] is True,
            q_open["nonhermitian_holonomy"],
        )

        # ====================================================================
        # 6. Operation 5: Artin Braids, Temperley-Lieb, Rips, Conley-Morse
        # ====================================================================
        # 6a. Pseudo-Anosov 3-strand braid sigma_1 * sigma_2^{-1}: exact entropy = ln((3+sqrt(5))/2)
        expected_pa_entropy = math.log((3.0 + math.sqrt(5.0)) / 2.0)
        b_pa = _record(
            all_responses,
            "op5.pseudo_anosov_braid",
            sess.analyze_value_braids_and_topology(
                braid_word={"strands": 3, "word": [1, -2], "duration": 1.0},
                jones_level_k=5,
                point_cloud=_circle_cloud(16, 2.0),
                comparison_cloud=_line_cloud(16, 4.0),
                max_dim=2,
                transition_matrix=[
                    [0.9, 0.1, 0.0, 0.0, 0.0],
                    [0.2, 0.8, 0.0, 0.0, 0.0],
                    [0.0, 0.0, 0.85, 0.15, 0.0],
                    [0.0, 0.0, 0.1, 0.9, 0.0],
                    [0.45, 0.0, 0.45, 0.0, 0.10],
                ],
                transition_threshold=0.05,
            ),
        )
        assert_(
            "braid.pseudo_anosov_entropy: sigma_1 sigma_2^-1 matches ln((3+sqrt(5))/2) to < 1e-4",
            abs(b_pa["braid"]["dynnikov_entropy"] - expected_pa_entropy) < 1e-4
            and abs(b_pa["braid"]["burau_entropy_lower_bound"] - expected_pa_entropy) < 1e-3,
            (b_pa["braid"]["dynnikov_entropy"], b_pa["braid"]["burau_entropy_lower_bound"], expected_pa_entropy),
        )
        tl = b_pa["braid"]["temperley_lieb_unitary"]
        assert_(
            "braid.temperley_lieb_unitary_axioms: Jones-Wenzl A_{k-1} C* rep satisfies all axioms < 1e-12",
            tl["is_unitary_path_rep"] is True
            and tl["braid_unitarity_error"] < 1e-12
            and tl["max_braid_relation_error"] < 1e-12
            and tl["max_tl_relation_error"] < 1e-12,
            tl,
        )
        assert_(
            "topalg.rips_h1_loop: circular value orbit produces prominent H1 loop & W1 shift",
            b_pa["persistence"]["max_lifetime_h1"] > 0.5
            and b_pa["persistence"]["total_persistence_h1"] > 0.5
            and b_pa["persistence"]["wasserstein_1_h1"] > 0.25,
            b_pa["persistence"],
        )
        assert_(
            "topalg.conley_morse_bistable: 2-basin transition matrix yields 2 attractors, 1 repeller & acyclic poset",
            b_pa["conley_morse"]["n_attractors"] == 2
            and b_pa["conley_morse"]["n_repellers"] == 1
            and len(b_pa["conley_morse"]["morse_poset_edges"]) == 2
            and b_pa["conley_morse"]["morse_poset_acyclic"] is True,
            b_pa["conley_morse"],
        )

        # 6b. Exact Artin braid relation equivalence: s1 s2 s1 == s2 s1 s2 & handle reduction of trivial word
        b_rel = _record(
            all_responses,
            "op5.artin_relation",
            sess.analyze_value_braids_and_topology(
                braid_word={"strands": 3, "word": [1, 2, 1]},
                compare_braid_word={"strands": 3, "word": [2, 1, 2]},
                jones_level_k=5,
            ),
        )
        b_triv = _record(
            all_responses,
            "op5.trivial_handle_reduction",
            sess.analyze_value_braids_and_topology(
                braid_word={"strands": 3, "word": [1, 2, 1, -2, -1, -2]},
                jones_level_k=5,
            ),
        )
        assert_(
            "braid.artin_equivalence: s1 s2 s1 == s2 s1 s2 holds via morphe::algebra::equal",
            b_rel["braid"]["equivalent_to_compare"] is True,
            b_rel["braid"],
        )
        assert_(
            "braid.handle_reduction_trivial: s1 s2 s1 s2^-1 s1^-1 s2^-1 reduces to empty trivial braid",
            b_triv["braid"]["is_trivial"] is True
            and b_triv["braid"]["reduced_word_length"] == 0
            and b_triv["braid"]["dynnikov_entropy"] == 0.0,
            b_triv["braid"],
        )

        # 6c. Unbraided parallel planar trajectories -> zero entropy & certified
        parallel_traj = {
            "times": [0.0, 1.0, 2.0, 3.0],
            "points": [
                [[0.0, 0.0], [2.0, 0.0], [4.0, 0.0]],
                [[0.1, 0.5], [2.1, 0.5], [4.1, 0.5]],
                [[0.2, 1.0], [2.2, 1.0], [4.2, 1.0]],
                [[0.3, 1.5], [2.3, 1.5], [4.3, 1.5]],
            ],
            "labels": ["Region_A", "Region_B", "Region_C"],
            "speed_bound": 0.6,
            "position_error": 0.0,
        }
        b_par = _record(
            all_responses,
            "op5.parallel_trajectories",
            sess.analyze_value_braids_and_topology(trajectories=parallel_traj, jones_level_k=5),
        )
        assert_(
            "braid.unbraided_parallel_zero: parallel planar trajectories certified trivial with zero entropy",
            b_par["braid"]["certified"] is True
            and b_par["braid"]["is_trivial"] is True
            and b_par["braid"]["dynnikov_entropy"] == 0.0,
            b_par["braid"],
        )

        # 6d. Braided 3-strand planar trajectories executing sigma_1 * sigma_2^{-1}
        n_steps = 40
        braided_times = []
        braided_pts = []
        for k in range(n_steps + 1):
            tau = k / n_steps
            braided_times.append(tau)
            if tau <= 0.5:
                # Counterclockwise half-exchange of strands 0 and 1 (sigma_1):
                # strand 0 starts at x=-1, moves below (y<0) to x=0; strand 1 moves above (y>0) to x=-1.
                ang = math.pi * (tau / 0.5)
                p0 = [-0.5 - 0.5 * math.cos(ang), -0.5 * math.sin(ang)]
                p1 = [-0.5 + 0.5 * math.cos(ang), 0.5 * math.sin(ang)]
                p2 = [1.0, 0.0]
            else:
                # Clockwise half-exchange of right pair (positions 1 & 2, sigma_2^{-1}):
                # strand 0 (now at x=0) moves above (y>0) to x=1; strand 2 (at x=1) moves below (y<0) to x=0.
                ang = math.pi * ((tau - 0.5) / 0.5)
                p1 = [-1.0, 0.0]
                p0 = [0.5 - 0.5 * math.cos(ang), 0.5 * math.sin(ang)]
                p2 = [0.5 + 0.5 * math.cos(ang), -0.5 * math.sin(ang)]
            braided_pts.append([p0, p1, p2])
        b_traj_pa = _record(
            all_responses,
            "op5.braided_trajectories_pa",
            sess.analyze_value_braids_and_topology(
                trajectories={
                    "times": braided_times,
                    "points": braided_pts,
                    "speed_bound": 3.5,
                    "position_error": 0.0,
                },
                jones_level_k=5,
            ),
        )
        assert_(
            "braid.trajectory_pa_positive_entropy: braided 3-strand planar trajectories yield positive entropy",
            b_traj_pa["braid"]["certified"] is True
            and b_traj_pa["braid"]["dynnikov_entropy"] > 0.9
            and not b_traj_pa["braid"]["is_trivial"],
            b_traj_pa["braid"],
        )

        # ====================================================================
        # 7. Operation 6: Two-Axis Phase-Transition Detection + IAAFT Nulls
        # ====================================================================
        # 7a. Pure Attractor Basin Destabilization (fixed solenoidal graph, fixed trivial braid, low dephasing)
        pt_attr = _record(
            all_responses,
            "op6.attractor_destabilization",
            sess.detect_circulation_phase_transitions(
                _make_destabilizing_attractor_channels(36),
                window=14,
                n_surrogates=19,
                seed=20261202,
                n_vertices=4,
                early_edges=ring_edges,
                late_edges=ring_edges,
                early_braid={"strands": 3, "word": []},
                late_braid={"strands": 3, "word": []},
                early_cloud=_circle_cloud(12, 2.0),
                late_cloud=_circle_cloud(12, 2.0),
                early_dephasing_rate=0.05,
                late_dephasing_rate=0.05,
            ),
        )
        assert_(
            "phase.attractor_transition_detected: destabilizing basin scores high on attractor axis",
            pt_attr["attractor_transition_index"] > 0.45
            and pt_attr["circulation_structure_transition_index"] < 0.10
            and pt_attr["phase_transition_regime"] == "attractor_basin_destabilization",
            (
                pt_attr["attractor_transition_index"],
                pt_attr["circulation_structure_transition_index"],
                pt_attr["phase_transition_regime"],
            ),
        )

        # 7b. Pure Circulation-Structure Rewiring (calm stationary channels, severe structural flip)
        pt_struct = _record(
            all_responses,
            "op6.structural_rewiring",
            sess.detect_circulation_phase_transitions(
                _make_stable_channels(36),
                window=14,
                n_surrogates=19,
                seed=20261202,
                n_vertices=4,
                early_edges=ring_edges,
                late_edges=dag_edges,
                early_braid={"strands": 3, "word": []},
                late_braid={"strands": 3, "word": [1, -2, 1, -2]},
                early_cloud=_circle_cloud(12, 2.0),
                late_cloud=_line_cloud(12, 4.0),
                early_dephasing_rate=0.02,
                late_dephasing_rate=3.0,
                rg_scales=[1.0, 10.0, 100.0],
                rg_couplings_by_scale=[[0.2, 0.5], [0.8, 0.1], [0.3, 0.9]],
            ),
        )
        assert_(
            "phase.structural_rewiring_detected: graph/braid/H1/quantum/RG flip scores high on structure axis",
            pt_struct["circulation_structure_transition_index"] > 0.70
            and pt_struct["circulation_structure_transition_index"] > pt_struct["attractor_transition_index"] + 0.25
            and pt_struct["phase_transition_regime"] == "circulation_structure_rewiring",
            (
                pt_struct["attractor_transition_index"],
                pt_struct["circulation_structure_transition_index"],
                pt_struct["phase_transition_regime"],
            ),
        )
        assert_(
            "phase.two_axis_opposite_deltas: attractor vs structural transitions separate with opposite signs",
            pt_attr["axis_separation_delta"] > 0.35 and pt_struct["axis_separation_delta"] < -0.25,
            (pt_attr["axis_separation_delta"], pt_struct["axis_separation_delta"]),
        )

        # 7c. Stable circulatory control regime
        pt_stable = _record(
            all_responses,
            "op6.stable_control",
            sess.detect_circulation_phase_transitions(
                _make_stable_channels(36),
                window=14,
                n_surrogates=19,
                seed=20261202,
                n_vertices=4,
                early_edges=ring_edges,
                late_edges=ring_edges,
                early_braid={"strands": 3, "word": []},
                late_braid={"strands": 3, "word": []},
                early_cloud=_circle_cloud(12, 2.0),
                late_cloud=_circle_cloud(12, 2.0),
            ),
        )
        assert_(
            "phase.stable_control_regime: stationary channels + fixed topology stay stable",
            pt_stable["phase_transition_regime"] == "stable_circulatory_regime"
            and pt_stable["circulation_structure_transition_index"] < 0.05,
            (pt_stable["phase_transition_regime"], pt_stable["circulation_structure_transition_index"]),
        )

        # 7d. IAAFT & block-time-reversal surrogate null audit + determinism on nonlinear spiral
        spiral = _make_nonlinear_spiral_channels(40)
        pt_nl_1 = _record(
            all_responses,
            "op6.nonlinear_surrogate_1",
            sess.detect_circulation_phase_transitions(spiral, window=16, n_surrogates=39, seed=777),
        )
        pt_nl_2 = _record(
            all_responses,
            "op6.nonlinear_surrogate_2",
            sess.detect_circulation_phase_transitions(spiral, window=16, n_surrogates=39, seed=777),
        )
        assert_(
            "phase.surrogate_determinism: identical seed yields bit-exact surrogate null audit",
            pt_nl_1 == pt_nl_2,
        )
        assert_(
            "phase.surrogate_null_rejection: nonlinear directional spiral rejects time-reversal / IAAFT null",
            pt_nl_1["surrogate_null_audit"]["block_time_reversal_p_value_holonomy"] <= 0.10
            and pt_nl_1["surrogate_null_audit"]["levy_circulation_frobenius"] > 1.0,
            pt_nl_1["surrogate_null_audit"],
        )

        # ====================================================================
        # 8. Operation 7: GIS Corridor Field Summary (All 8 Official UNSD Regions)
        # ====================================================================
        sdg8_nodes = [
            {"name": "Lagos_Hub", "sdg_region": "Sub-Saharan Africa", "lat_deg": 6.52, "lon_deg": 3.38},
            {"name": "Cairo_Hub", "sdg_region": "Northern Africa and Western Asia", "lat_deg": 30.04, "lon_deg": 31.24},
            {"name": "Mumbai_Hub", "sdg_region": "Central and Southern Asia", "lat_deg": 19.08, "lon_deg": 72.88},
            {"name": "Shanghai_Hub", "sdg_region": "Eastern and South-Eastern Asia", "lat_deg": 31.23, "lon_deg": 121.47},
            {"name": "SaoPaulo_Hub", "sdg_region": "Latin America and the Caribbean", "lat_deg": -23.55, "lon_deg": -46.63},
            {"name": "Sydney_Hub", "sdg_region": "Australia and New Zealand", "lat_deg": -33.87, "lon_deg": 151.21},
            {"name": "Suva_Hub", "sdg_region": "Oceania (excluding Australia and New Zealand)", "lat_deg": -18.14, "lon_deg": 178.44},
            {"name": "Rotterdam_Hub", "sdg_region": "Europe and Northern America", "lat_deg": 51.92, "lon_deg": 4.48},
        ]
        # Include intersecting corridors (e.g., 7->2 Rotterdam-Mumbai crosses 4->1 SaoPaulo-Cairo)
        sdg8_corridors = [
            {"from": 0, "to": 1, "flow_value": 12.0},
            {"from": 1, "to": 2, "flow_value": 18.0},
            {"from": 2, "to": 3, "flow_value": 25.0},
            {"from": 3, "to": 5, "flow_value": 14.0},
            {"from": 5, "to": 6, "flow_value": 6.5},
            {"from": 6, "to": 3, "flow_value": 5.0},
            {"from": 4, "to": 7, "flow_value": 20.0},
            {"from": 7, "to": 0, "flow_value": 16.0},
            {"from": 7, "to": 2, "flow_value": 22.0},
            {"from": 4, "to": 1, "flow_value": 15.0},
        ]
        gis_res = _record(
            all_responses,
            "op7.gis_8_regions",
            sess.compute_gis_corridor_field_summary(
                sdg8_nodes,
                sdg8_corridors,
                two_cells=[[3, 5, 6]],
                k_nearest=3,
            ),
        )
        assert_(
            "gis.divergence_conservation: global corridor net divergence sums to 0 (< 1e-12)",
            abs(gis_res["divergence_conservation_sum"]) < 1e-12,
            gis_res["divergence_conservation_sum"],
        )
        assert_(
            "gis.hodge_orthogonality: GIS corridor Hodge orthogonality residual < 1e-10",
            abs(gis_res["orthogonality_residual"]) < 1e-10,
            gis_res["orthogonality_residual"],
        )
        assert_(
            "gis.geodesic_and_crossings: positive Haversine flow distance & crossing detection",
            gis_res["mean_geodesic_flow_km"] > 2000.0
            and gis_res["corridor_crossing_count"] >= 1
            and 0.0 < gis_res["corridor_braid_crossing_density"] <= 1.0,
            (
                gis_res["mean_geodesic_flow_km"],
                gis_res["corridor_crossing_count"],
                gis_res["corridor_braid_crossing_density"],
            ),
        )
        assert_(
            "gis.unsd_eight_regions_verified: all 8 official UNSD regions separated properly",
            gis_res["unsd_eight_region_audit"]["all_eight_present"] is True
            and gis_res["unsd_eight_region_audit"]["anz_and_oceania_properly_separated"] is True
            and gis_res["unsd_eight_region_audit"]["conflated_oceania_detected"] is False,
            gis_res["unsd_eight_region_audit"],
        )
        assert_(
            "gis.node_and_corridor_counts: exact 8 node summaries and 10 corridor summaries",
            len(gis_res["node_summaries"]) == 8 and len(gis_res["corridor_summaries"]) == 10,
        )

        # ====================================================================
        # 9. Operation 8: Sections 3.5 & 3.6 Firewall (All 4 Admitted + 4 Refused)
        # ====================================================================
        fw_suite = _record(
            all_responses,
            "op8.full_suite",
            sess.audit_circulation_firewall(full_suite=True),
        )
        assert_(
            "firewall.full_suite_counts: exact 4 admitted and 4 refused modes",
            fw_suite["compile_time_guard_verified"] is True
            and fw_suite["n_admitted"] == 4
            and fw_suite["n_refused"] == 4
            and len(fw_suite["verdicts"]) == 8,
            fw_suite,
        )

        admitted_modes = [
            "GlobalPublicGoodsDiagnostic",
            "MultipolarResilienceAudit",
            "EcologicalCareBalanceAccounting",
            "PreventiveCorridorStabilization",
        ]
        for mode in admitted_modes:
            res = _record(
                all_responses,
                f"op8.admitted.{mode}",
                sess.audit_circulation_firewall(
                    purpose_mode=mode,
                    attributes=["baci_trade_usd", "embodied_co2_t", "care_hours_share"],
                ),
            )
            assert_(
                f"firewall.admitted.{mode}: admitted under Sections 3.5 and 3.6",
                res["admitted"] is True
                and res["care_ethics_guardrail_passed"] is True
                and res["firewall_verdict"] == "Admitted"
                and "Sections 3.5 and 3.6" in res["neutrality_citation"],
                res,
            )

        refused_modes = [
            "CoerciveSanctionsWeaponization",
            "PredatoryCapitalFlightEngineering",
            "PunitiveSovereignRedlining",
            "ExtractiveArbitrageTargeting",
        ]
        for mode in refused_modes:
            res = _record(
                all_responses,
                f"op8.refused.{mode}",
                sess.audit_circulation_firewall(purpose_mode=mode),
            )
            assert_(
                f"firewall.refused.{mode}: refused with RejectedProhibitedUse",
                res["admitted"] is False
                and res["care_ethics_guardrail_passed"] is False
                and res["firewall_verdict"] == "RejectedProhibitedUse"
                and "Sections 3.5 and 3.6" in res["neutrality_citation"],
                res,
            )

        # Unknown mode refusal
        fw_unk = _record(
            all_responses,
            "op8.unknown_mode",
            sess.audit_circulation_firewall(purpose_mode="UnregisteredGeopoliticalTargeting"),
        )
        assert_(
            "firewall.unknown_mode_refused: unrecognized mode rejected cleanly",
            fw_unk["admitted"] is False and fw_unk["code"] == "REFUSED_UNKNOWN_PURPOSE",
            fw_unk,
        )

        # Snake-case alias normalization check
        fw_alias = _record(
            all_responses,
            "op8.snake_case_alias",
            sess.audit_circulation_firewall(purpose_mode="global_public_goods_diagnostic"),
        )
        assert_(
            "firewall.snake_case_alias: normalized mode name resolves cleanly",
            fw_alias["admitted"] is True and fw_alias["purpose_mode"] == "GlobalPublicGoodsDiagnostic",
            fw_alias,
        )

        # Prohibited coercive & demographic targeting attributes blocked
        bad_attrs = [
            "sanctions_target_score",
            "SovereignRedliningIndex",
            "capital_flight_trigger",
            "ethnic_composition",
            "credit_score",
        ]
        for attr in bad_attrs:
            fw_attr = _record(
                all_responses,
                f"op8.attr.{attr}",
                sess.audit_circulation_firewall(
                    purpose_mode="GlobalPublicGoodsDiagnostic",
                    attributes=["trade_balance_usd", attr],
                ),
            )
            assert_(
                f"firewall.attr_blocked.{attr}: prohibited targeting attribute refused",
                fw_attr["admitted"] is False
                and fw_attr["code"] == "REFUSED_PROHIBITED_ATTRIBUTE"
                and attr in fw_attr["prohibited_attributes"],
                fw_attr,
            )

        # Attribute firewall also blocks operational calls
        _expect_error(
            "firewall.op_blocks_prohibited_attr: op call refuses sanctions attribute",
            lambda: sess.decompose_circulation_graph(
                4,
                ring_edges,
                attributes=["chokepoint_targeting_weight"],
            ),
        )

        # UNSD 8-region Oceania conflation detector
        fw_conflated = _record(
            all_responses,
            "op8.oceania_conflated",
            sess.audit_circulation_firewall(
                purpose_mode="MultipolarResilienceAudit",
                sdg_regions=["Europe and Northern America", "Oceania"],
            ),
        )
        assert_(
            "firewall.oceania_conflation_detected: generic 'Oceania' flagged cleanly",
            fw_conflated["unsd_eight_region_audit"]["conflated_oceania_detected"] is True
            and fw_conflated["unsd_eight_region_audit"]["anz_and_oceania_properly_separated"] is False,
            fw_conflated["unsd_eight_region_audit"],
        )

    # ========================================================================
    # 10. Recursive Zero-NaN / Zero-Inf Audit & Zero Em-Dash Check
    # ========================================================================
    non_finite_labels = [lbl for lbl, payload in all_responses if not _all_finite_json(payload)]
    assert_(
        f"json.finite_audit: 100% zero NaN/Inf across all {len(all_responses)} JSON payloads",
        len(non_finite_labels) == 0,
        non_finite_labels,
    )

    triple_hyphen = "-" * 3
    em_dash = "\u2014"
    authored_files = [
        ROOT / "api" / "cpp" / "science" / "value_circulation.hpp",
        ROOT / "api" / "cpp" / "engines" / "value-circulation" / "main.cpp",
        ROOT / "api" / "python" / "science" / "value_circulation.py",
        ROOT / "api" / "tests" / "check_value_circulation.py",
        ROOT / "development" / "decisions" / "0200-multiscale-global-value-circulation-engine.md",
    ]
    existing_authored = [p for p in authored_files if p.exists()]
    em_hits = [
        str(p.relative_to(ROOT))
        for p in existing_authored
        if (em_dash in p.read_text(encoding="utf-8") or triple_hyphen in p.read_text(encoding="utf-8"))
    ]
    assert_(
        "style.zero_em_dashes: zero em dashes or triple hyphens across all ADR 0200 files",
        len(em_hits) == 0,
        em_hits,
    )

    print(
        json.dumps(
            {
                "kind": "summary",
                "passed": PASSED,
                "failed": FAILED,
                "total": PASSED + FAILED,
                "failures": FAILURES,
            },
            ensure_ascii=False,
        ),
        flush=True,
    )
    return 0 if FAILED == 0 else 1


if __name__ == "__main__":
    raise SystemExit(run_all())
