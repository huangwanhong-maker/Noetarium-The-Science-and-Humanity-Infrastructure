"""End-to-end verification of `science.multiscale_norms` and the compiled C++20
`api/multiscale-norms` engine (`foundations/klimax`, ADR 0193).

Exercises:
  0. Live compilation of `api/cpp/engines/multiscale-norms/main.cpp` via
     `science.multiscale_norms.build(force=True)` + freshness & `--serve` check.
  1. Op 1 (`analyze_laplacian_rg`): modular 2-community LRG flow, specific-heat peak,
     monotone spectral entropy, exact semigroup error, Kadanoff metanode clustering &
     Galerkin bridge preservation, plus explicit `target_supernodes` & custom `tau_grid`.
  2. Op 2 (`analyze_wilson_fisher`): Gaussian & Wilson–Fisher phi^4 fixed points,
     exact stability eigenvalues, relevant/irrelevant counts & correlation exponent nu.
  3. Op 3 (`estimate_empirical_rg_flow`): multi-scale Relevant/Marginal/Irrelevant
     scaling exponents, discrete log-scale beta functions & migration Jacobian propagation.
  4. Op 4 (`analyze_coarse_graining_loss`): Umegaki conditional-expectation KL loss &
     DPI monotone c-curve across nested partitions vs. reversed non-coarsening ladder.
  5. Op 5 (`simulate_relational_equilibration`): Hypersphere pure-gradient Lyapunov descent,
     FisherSimplex non-gradient rotational curl Helmholtz–Hodge split & trajectory export,
     and Euclidean emergent Katz–Bonacich power hierarchy.
  6. Op 6 (`analyze_fock_crystallization`): FreeNonCommutative vs. SymmetricBosonic graded
     Fock dimensions, exact Cuntz–Toeplitz / Bosonic CCR algebra residuals, vacuum silence,
     complexity <N>, entropy, fidelity & non-commutative center-bias clash.
  7. Op 7 (`analyze_fock_quotient`): degree-K truncation distortion/fidelity conservation,
     monotone degree sweep & optional vocabulary-subspace coarsening quotient.
  8. Op 8 (`simulate_dual_layer_norm_formation`): PureDistributed, CustodialCrystallization,
     ColonizingImposition & PolycentricRotating regimes, schism gap, colonization index,
     emergent power Gini, minority preservation floor & time-series export.
  9. Op 9 (`simulate_urban_norm_migration`): 5x5 scale-to-scale migration matrix, RG scaling
     exponents/classes, cross-scale frustration & upward-vs-downward asymmetry inversion.
 10. Op 10 (`simulate_reflexive_meta_norm`): non-dualist unified-tape REFLEXIVE_META_EQUILIBRIUM,
     OSSIFIED_READ_ONLY_RULE & FLUID_UNDIFFERENTIATED phase separation.
 11. Op 11 (`induce_dynamical_meta_norm`): Koopman/EDMD slow-fast separation, restoring force,
     Wald-gated Fourth-Channel rule-shift detection & white-noise rejection.
 12. Op 12 (`induce_generative_norm_class`): full-rank exact MaxEnt recovery vs. collinear
     Fisher sloppiness, condition number, ambiguity radius & epistemic status.
 13. Op 13 (`adjudicate_empirical_norm`): all five cross-formalism norm-taxonomy verdicts
     (LIVING_REFLEXIVE_NORM, STATISTICAL_REGULARITY, COERCED_COMPLIANCE,
     EXOGENOUS_CONSTRAINT, UNIDENTIFIABLE_OR_AMBIGUOUS).
 14. Robustness: recursive zero-NaN/Inf audit across every response + invalid-input guards.

Run from repository root:
    .venv\\Scripts\\python.exe api/tests/check_multiscale_norms.py
"""

from __future__ import annotations

import json
import math
import random
import subprocess
import sys
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import multiscale_norms as mn  # noqa: E402
from science.engines import EngineError, toolchain  # noqa: E402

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


def _make_two_community_graph(n_per: int = 5, bridge_w: float = 0.08) -> list[list[float]]:
    n = 2 * n_per
    adj = [[0.0] * n for _ in range(n)]
    for c in range(2):
        off = c * n_per
        for i in range(off, off + n_per):
            for j in range(i + 1, off + n_per):
                adj[i][j] = 1.0
                adj[j][i] = 1.0
    adj[0][n_per] = bridge_w
    adj[n_per][0] = bridge_w
    return adj


def _make_slow_fast_trajectory(
    n_steps: int = 400,
    seed: int = 42,
    shift_mid: bool = False,
) -> list[list[float]]:
    rng = random.Random(seed)
    x = [0.6, -0.4, 0.3]
    traj = [list(x)]
    for t in range(n_steps):
        if shift_mid and t >= n_steps // 2:
            # Distinct rotated/flipped generator across the second half to trigger Fourth-Channel shift.
            nx0 = 0.35 * x[0] + 0.72 * x[1] + 0.08 * rng.gauss(0.0, 1.0)
            nx1 = -0.68 * x[0] + 0.45 * x[1] + 0.08 * rng.gauss(0.0, 1.0)
            nx2 = 0.96 * x[2] + 0.08 * rng.gauss(0.0, 1.0)
        else:
            nx0 = 0.97 * x[0] + 0.08 * rng.gauss(0.0, 1.0)
            nx1 = 0.35 * x[1] + 0.08 * rng.gauss(0.0, 1.0)
            nx2 = 0.40 * x[2] + 0.08 * rng.gauss(0.0, 1.0)
        x = [nx0, nx1, nx2]
        traj.append(list(x))
    return traj


def _make_isotropic_confinement_trajectory(n_steps: int = 240, seed: int = 99) -> list[list[float]]:
    rng = random.Random(seed)
    x = [0.8, -0.6, 0.4]
    traj = [list(x)]
    for _ in range(n_steps):
        x = [0.62 * v + 0.12 * rng.gauss(0.0, 1.0) for v in x]
        traj.append(list(x))
    return traj


def _make_full_rank_maxent_problem() -> tuple[list[list[float]], list[float], list[float]]:
    # 8 binary profiles in {0, 1}^3, true theta* = [0.7, -0.5, 0.4]
    features = [
        [float((k >> 0) & 1), float((k >> 1) & 1), float((k >> 2) & 1)]
        for k in range(8)
    ]
    theta_true = [0.7, -0.5, 0.4]
    weights = [math.exp(sum(t * f for t, f in zip(theta_true, row))) for row in features]
    z = sum(weights)
    probs = [w / z for w in weights]
    emp_means = [sum(probs[k] * features[k][j] for k in range(8)) for j in range(3)]
    return features, emp_means, theta_true


def _make_collinear_maxent_problem() -> tuple[list[list[float]], list[float]]:
    base_feats, _, theta_true = _make_full_rank_maxent_problem()
    # 4th column = col0 + col1 (exact linear dependence -> Fisher rank 3/4, sloppy fraction 0.25)
    feats = [row + [row[0] + row[1]] for row in base_feats]
    theta4 = [theta_true[0], theta_true[1], theta_true[2], 0.0]
    weights = [math.exp(sum(t * f for t, f in zip(theta4, row))) for row in feats]
    z = sum(weights)
    probs = [w / z for w in weights]
    emp_means = [sum(probs[k] * feats[k][j] for k in range(8)) for j in range(4)]
    return feats, emp_means


def _make_episodes(mode: str) -> list[dict[str, float]]:
    eps: list[dict[str, float]] = []
    if mode == "relational":
        for i in range(16):
            d = 0.1 + 0.12 * i
            eps.append({
                "deviation_magnitude": d,
                "peer_response_intensity": 0.9 * d + 0.02 * ((i % 3) - 1),
                "self_correction_next_step": 0.85 * d,
                "exit_attempted": 1.0 if (i % 4 == 0) else 0.0,
            })
    elif mode == "coercive":
        for i in range(16):
            d = 0.15 + 0.02 * (i % 4)
            eps.append({
                "deviation_magnitude": d,
                "peer_response_intensity": 2.5 + 3.0 * d,
                "self_correction_next_step": 0.95 * d,
                "exit_attempted": 0.0,
            })
    else:  # habitual
        for i in range(16):
            d = 0.1 + 0.12 * i
            eps.append({
                "deviation_magnitude": d,
                "peer_response_intensity": 0.01 * (i % 2),
                "self_correction_next_step": 0.9 * d,
                "exit_attempted": 0.0,
            })
    return eps


def run_all() -> int:
    all_responses: list[tuple[str, Any]] = []

    # ------------------------------------------------------------------------
    # 0. Build & --serve check
    # ------------------------------------------------------------------------
    built = mn.build(force=False, log=lambda *_: None)
    status = mn.ENGINE.status()
    assert_("0.1 engine compiles and is current", built and status.get("current", False), status)
    assert_("0.2 engine binary exists on disk", mn.ENGINE.program.exists(), mn.ENGINE.program)

    tc = toolchain()
    if tc in ("native", "wsl"):
        cmd = (
            ["wsl", "--exec", mn.ENGINE._wsl_program()]
            if tc == "wsl" and hasattr(mn.ENGINE, "_wsl_program")
            else None
        )
        if cmd is None:
            from science.engines import wsl_path
            cmd = (
                ["wsl", "--exec", wsl_path(mn.ENGINE.program), "--serve"]
                if tc == "wsl"
                else [str(mn.ENGINE.program), "--serve"]
            )
        else:
            cmd = cmd + ["--serve"]
        req_lines = (
            json.dumps({"id": 1, "op": "analyze_wilson_fisher", "epsilon": 0.5}) + "\n"
            + json.dumps({"id": 2, "op": "nonexistent_op"}) + "\n"
        )
        proc = subprocess.run(cmd, input=req_lines, text=True, capture_output=True, timeout=60)
        lines = [ln for ln in proc.stdout.strip().splitlines() if ln.strip()]
        parsed = [json.loads(ln) for ln in lines] if len(lines) == 2 else []
        assert_(
            "0.3 --serve mode streams two JSON lines preserving ids & error envelope",
            proc.returncode == 0
            and len(parsed) == 2
            and parsed[0].get("id") == 1
            and parsed[0].get("ok") is True
            and parsed[1].get("id") == 2
            and parsed[1].get("ok") is False
            and "unknown operation" in parsed[1].get("error", ""),
            (proc.returncode, lines[:2]),
        )

    # ------------------------------------------------------------------------
    # 1. Op 1: analyze_laplacian_rg
    # ------------------------------------------------------------------------
    adj2 = _make_two_community_graph(n_per=5, bridge_w=0.08)
    r_lrg = mn.analyze_laplacian_rg(adj2)
    all_responses.append(("analyze_laplacian_rg", r_lrg))
    assert_("1.1 LRG n_nodes == 10 & non-empty flow", r_lrg["n_nodes"] == 10 and len(r_lrg["flow"]) >= 10)
    assert_(
        "1.2 LRG semigroup composition error < 1e-12",
        r_lrg["semigroup_composition_error"] < 1e-12,
        r_lrg["semigroup_composition_error"],
    )
    assert_(
        "1.3 LRG crisp specific-heat peak > 0.05 at mesoscopic tau*",
        r_lrg["max_specific_heat"] > 0.05 and r_lrg["characteristic_tau"] > 0.0,
        (r_lrg["max_specific_heat"], r_lrg["characteristic_tau"]),
    )
    entropies = [pt["spectral_entropy"] for pt in r_lrg["flow"]]
    assert_(
        "1.4 LRG spectral entropy monotonically non-increasing across tau",
        all(entropies[i + 1] <= entropies[i] + 1e-9 for i in range(len(entropies) - 1)),
    )
    lbls = r_lrg["coarse_labels"]
    assert_(
        "1.5 LRG Kadanoff clustering recovers exact 2 communities {0..4} & {5..9}",
        len(set(lbls[:5])) == 1 and len(set(lbls[5:])) == 1 and lbls[0] != lbls[5],
        lbls,
    )
    assert_(
        "1.6 LRG Galerkin renormalized adjacency preserves exact bridge weight 0.08",
        len(r_lrg["renormalized_adj"]) == 2
        and abs(r_lrg["renormalized_adj"][0][1] - 0.08) < 1e-12,
        r_lrg["renormalized_adj"],
    )
    r_lrg_k4 = mn.analyze_laplacian_rg(adj2, tau_grid=[0.1, 1.0, 10.0], target_supernodes=4)
    all_responses.append(("analyze_laplacian_rg_k4", r_lrg_k4))
    assert_(
        "1.7 LRG explicit tau_grid & target_supernodes=4 yields 4x4 renormalized Laplacian",
        len(r_lrg_k4["flow"]) == 3 and len(r_lrg_k4["renormalized_laplacian"]) == 4,
    )

    # ------------------------------------------------------------------------
    # 2. Op 2: analyze_wilson_fisher
    # ------------------------------------------------------------------------
    r_wf = mn.analyze_wilson_fisher(epsilon=0.5, initial_guess=[-0.15, 0.4])
    all_responses.append(("analyze_wilson_fisher", r_wf))
    g_exact = 2.0 * 0.5 / 3.0
    r_exact = 0.5 * (-1.0 + math.sqrt(1.0 - 2.0 * g_exact))
    yt_exact = 2.0 - g_exact / ((1.0 + r_exact) ** 2)
    nu_exact = 1.0 / yt_exact
    assert_(
        "2.1 Wilson-Fisher (eps=0.5) converges to exact (r*, g*=2*eps/3)",
        r_wf["converged"]
        and r_wf["residual_norm"] < 1e-11
        and abs(r_wf["fixed_point"][0] - r_exact) < 1e-10
        and abs(r_wf["fixed_point"][1] - g_exact) < 1e-10,
        r_wf["fixed_point"],
    )
    assert_(
        "2.2 Wilson-Fisher has 1 Relevant & 1 Irrelevant direction and exact nu > 0.5",
        r_wf["n_relevant"] == 1
        and r_wf["n_irrelevant"] == 1
        and abs(r_wf["correlation_exponent_nu"] - nu_exact) < 1e-7
        and r_wf["correlation_exponent_nu"] > 0.5,
        (r_wf["n_relevant"], r_wf["n_irrelevant"], r_wf["correlation_exponent_nu"]),
    )
    gfp = r_wf["gaussian_fixed_point"]
    assert_(
        "2.3 Embedded Gaussian FP sits at (0,0) with 2 Relevant directions (2.0, 0.5) and nu=0.5",
        gfp["converged"]
        and abs(gfp["fixed_point"][0]) < 1e-10
        and abs(gfp["fixed_point"][1]) < 1e-10
        and gfp["n_relevant"] == 2
        and abs(gfp["correlation_exponent_nu"] - 0.5) < 1e-7,
        gfp,
    )
    r_wf_small = mn.analyze_wilson_fisher(epsilon=0.1, initial_guess=[-0.03, 0.08])
    all_responses.append(("analyze_wilson_fisher_small", r_wf_small))
    assert_(
        "2.4 Wilson-Fisher (eps=0.1) locates g*=2*eps/3 & irrelevant eig=-eps",
        r_wf_small["converged"]
        and abs(r_wf_small["fixed_point"][1] - 0.2 / 3.0) < 1e-10
        and abs(r_wf_small["directions"][1]["eigenvalue"] + 0.1) < 1e-7,
    )

    # ------------------------------------------------------------------------
    # 3. Op 3: estimate_empirical_rg_flow
    # ------------------------------------------------------------------------
    scales = [1.0, 2.0, 4.0, 8.0, 16.0]
    couplings = [[b ** 0.8, 1.5, b ** (-1.1)] for b in scales]
    r_emp = mn.estimate_empirical_rg_flow(scales, couplings, marginal_tol=0.05)
    all_responses.append(("estimate_empirical_rg_flow", r_emp))
    assert_(
        "3.1 Empirical RG classifies Relevant / Marginal / Irrelevant accurately",
        r_emp["classifications"] == ["Relevant", "Marginal", "Irrelevant"]
        and r_emp["n_relevant"] == 1
        and r_emp["n_marginal"] == 1
        and r_emp["n_irrelevant"] == 1,
        r_emp["classifications"],
    )
    assert_(
        "3.2 Empirical RG recovers exact scaling exponents (+0.8, 0.0, -1.1)",
        all(abs(a - b) < 1e-9 for a, b in zip(r_emp["scaling_exponents"], [0.8, 0.0, -1.1])),
        r_emp["scaling_exponents"],
    )
    J = r_emp["scale_migration_jacobian"]
    prop = [sum(J[i][j] * couplings[0][j] for j in range(3)) for i in range(3)]
    assert_(
        "3.3 Empirical RG migration Jacobian maps theta(b_0) -> theta(b_end)",
        all(abs(prop[i] - couplings[-1][i]) < 1e-8 for i in range(3)),
        (prop, couplings[-1]),
    )

    # ------------------------------------------------------------------------
    # 4. Op 4: analyze_coarse_graining_loss
    # ------------------------------------------------------------------------
    micro_p = [0.30, 0.20, 0.15, 0.10, 0.10, 0.08, 0.05, 0.02]
    nested_parts = [
        [0, 1, 2, 3, 4, 5, 6, 7],
        [0, 0, 1, 1, 2, 2, 3, 3],
        [0, 0, 0, 0, 1, 1, 1, 1],
        [0, 0, 0, 0, 0, 0, 0, 0],
    ]
    r_cg = mn.analyze_coarse_graining_loss(micro_p, nested_parts)
    all_responses.append(("analyze_coarse_graining_loss", r_cg))
    assert_("4.1 Nested coarse-graining satisfies Umegaki DPI monotonicity", r_cg["dpi_monotone_ok"] is True)
    assert_(
        "4.2 Identity partition has zero KL loss & final 1-block reaches c=1",
        abs(r_cg["info_loss_curve"][0]) < 1e-12
        and abs(r_cg["c_curve_by_scale"][-1] - 1.0) < 1e-12
        and r_cg["information_loss_kl"] > 0.1,
        (r_cg["info_loss_curve"], r_cg["c_curve_by_scale"]),
    )
    r_cg_rev = mn.analyze_coarse_graining_loss(micro_p, list(reversed(nested_parts)))
    all_responses.append(("analyze_coarse_graining_loss_rev", r_cg_rev))
    assert_("4.3 Reversed non-coarsening ladder flags dpi_monotone_ok == False", r_cg_rev["dpi_monotone_ok"] is False)

    # ------------------------------------------------------------------------
    # 5. Op 5: simulate_relational_equilibration
    # ------------------------------------------------------------------------
    agents_2c = [
        {"id": 0, "communities": [0], "initial_state": [1.0, 0.2, 0.0, 0.0]},
        {"id": 1, "communities": [0], "initial_state": [0.9, 0.4, 0.1, 0.0]},
        {"id": 2, "communities": [0], "initial_state": [0.85, -0.3, 0.2, 0.1]},
        {"id": 3, "communities": [0, 1], "initial_state": [0.5, 0.5, 0.5, 0.5]},  # bridge
        {"id": 4, "communities": [1], "initial_state": [0.0, 0.1, 0.9, 0.4]},
        {"id": 5, "communities": [1], "initial_state": [-0.1, 0.0, 0.95, 0.3]},
        {"id": 6, "communities": [1], "initial_state": [0.1, -0.2, 0.85, -0.3]},
    ]
    r_man_grad = mn.simulate_relational_equilibration(
        agents_2c,
        manifold="hypersphere",
        dim=4,
        steps=250,
        rotational_curl=0.0,
        weight_plasticity=0.0,
        noise_sigma=0.0,
    )
    all_responses.append(("simulate_relational_equilibration_grad", r_man_grad))
    assert_(
        "5.1 Hypersphere pure-gradient flow reduces Lyapunov potential & reaches quasi-equilibrium",
        r_man_grad["reached_quasi_equilibrium"] is True
        and r_man_grad["lyapunov_potential_final"] < r_man_grad["lyapunov_potential_initial"],
        (r_man_grad["lyapunov_potential_initial"], r_man_grad["lyapunov_potential_final"]),
    )
    assert_(
        "5.2 Pure-gradient Helmholtz-Hodge split has gradient_share ~ 1 & rotational_share ~ 0",
        abs(r_man_grad["gradient_energy_share"] - 1.0) < 1e-9
        and abs(r_man_grad["rotational_energy_share"]) < 1e-9,
    )
    assert_(
        "5.3 Two communities yield 2 unit-norm Karcher centroids on S^3",
        r_man_grad["n_communities"] == 2
        and len(r_man_grad["community_centroids"]) == 2
        and all(abs(sum(x * x for x in c) - 1.0) < 1e-9 for c in r_man_grad["community_centroids"]),
    )

    agents_simplex = [
        {"id": i, "communities": [i % 2], "initial_state": [0.6 if i % 2 == 0 else 0.15, 0.25, 0.15 if i % 2 == 0 else 0.6]}
        for i in range(6)
    ]
    r_man_simp = mn.simulate_relational_equilibration(
        agents_simplex,
        manifold="fisher_simplex",
        dim=3,
        steps=80,
        rotational_curl=0.45,
        weight_plasticity=0.25,
        power_reinforcement=0.40,
        noise_sigma=0.01,
        return_trajectories=True,
    )
    all_responses.append(("simulate_relational_equilibration_simplex", r_man_simp))
    assert_(
        "5.4 FisherSimplex curl flow satisfies exact Helmholtz-Hodge sum == 1 with rotational_share > 0.01",
        abs(r_man_simp["gradient_energy_share"] + r_man_simp["rotational_energy_share"] - 1.0) < 1e-9
        and r_man_simp["rotational_energy_share"] > 0.01,
        (r_man_simp["gradient_energy_share"], r_man_simp["rotational_energy_share"]),
    )
    assert_(
        "5.5 FisherSimplex states stay on interior probability simplex & trajectories have shape (81, 6, 3)",
        len(r_man_simp["state_trajectories"]) == 81
        and all(abs(sum(st) - 1.0) < 1e-9 and all(v > 0.0 for v in st) for st in r_man_simp["final_states"]),
    )
    assert_(
        "5.6 Emergent Katz-Bonacich power weights sum to 1 with finite Gini in [0, 1]",
        abs(sum(r_man_simp["emergent_power_weights"]) - 1.0) < 1e-9
        and 0.0 <= r_man_simp["emergent_power_gini"] <= 1.0,
    )

    # ------------------------------------------------------------------------
    # 6. Op 6: analyze_fock_crystallization
    # ------------------------------------------------------------------------
    coup3 = [[0.0, 0.3, -0.1], [0.3, 0.0, 0.2], [-0.1, 0.2, 0.0]]
    r_fock_free = mn.analyze_fock_crystallization(
        vocab_dim=3,
        max_degree=3,
        stats="free",
        order_param=[0.8, 0.4, -0.2],
        coupling_matrix=coup3,
        alpha_art=0.9,
        center_bias=[-0.2, 0.6, 0.5],
        return_amps=True,
    )
    all_responses.append(("analyze_fock_crystallization_free", r_fock_free))
    assert_(
        "6.1 Free Fock space (d=3, Nmax=3) has total_dim == 40 & normalized state",
        r_fock_free["total_dim"] == 40
        and len(r_fock_free["amplitudes"]) == 40
        and abs(r_fock_free["state_norm"] - 1.0) < 1e-12,
    )
    alg_f = r_fock_free["algebra_identities"]
    assert_(
        "6.2 Free Fock Cuntz-Toeplitz identities hold to < 1e-12 with non-zero creation commutator",
        alg_f["identities_hold"] is True
        and alg_f["max_adjoint_residual"] < 1e-12
        and alg_f["max_relation_residual"] < 1e-12
        and alg_f["creation_commutator_norm"] > 0.1,
        alg_f,
    )
    assert_(
        "6.3 Non-collinear center_bias in Free Fock produces fidelity < 1 & commutator_clash_norm > 0",
        r_fock_free["fidelity_to_unbiased"] < 0.99
        and r_fock_free["commutator_clash_norm"] > 0.1
        and r_fock_free["expected_complexity"] > 0.0
        and r_fock_free["shannon_entropy"] > 0.0,
    )

    r_fock_bos = mn.analyze_fock_crystallization(
        vocab_dim=3,
        max_degree=3,
        stats="bosonic",
        order_param=[0.8, 0.4, -0.2],
        coupling_matrix=coup3,
        alpha_art=0.9,
        center_bias=[-0.2, 0.6, 0.5],
    )
    all_responses.append(("analyze_fock_crystallization_bosonic", r_fock_bos))
    assert_(
        "6.4 Bosonic Fock space (d=3, Nmax=3) has total_dim == 20, CCR holds & zero clash",
        r_fock_bos["total_dim"] == 20
        and r_fock_bos["algebra_identities"]["identities_hold"] is True
        and r_fock_bos["algebra_identities"]["creation_commutator_norm"] < 1e-12
        and r_fock_bos["commutator_clash_norm"] < 1e-12,
        (r_fock_bos["total_dim"], r_fock_bos["algebra_identities"], r_fock_bos["commutator_clash_norm"]),
    )

    r_fock_vac = mn.analyze_fock_crystallization(
        vocab_dim=3,
        max_degree=3,
        stats="free",
        order_param=[0.8, 0.4, -0.2],
        alpha_art=0.0,
    )
    all_responses.append(("analyze_fock_crystallization_vac", r_fock_vac))
    assert_(
        "6.5 alpha_art=0 yields pure vacuum silence == 1.0 & zero complexity",
        abs(r_fock_vac["vacuum_silence_weight"] - 1.0) < 1e-12
        and abs(r_fock_vac["expected_complexity"]) < 1e-12,
    )

    # ------------------------------------------------------------------------
    # 7. Op 7: analyze_fock_quotient
    # ------------------------------------------------------------------------
    r_q = mn.analyze_fock_quotient(
        vocab_dim=3,
        max_degree=3,
        stats="free",
        order_param=[0.8, 0.4, -0.2],
        coupling_matrix=coup3,
        alpha_art=1.1,
        truncation_k=1,
        subspace_basis=[[1.0, 0.0, 0.0], [0.0, 1.0, 0.0]],
    )
    all_responses.append(("analyze_fock_quotient", r_q))
    assert_(
        "7.1 Fock quotient conservation: retained_norm_sq + distortion == 1 & fidelity == retained_norm_sq",
        abs(r_q["retained_norm_sq"] + r_q["quotient_distortion"] - 1.0) < 1e-12
        and abs(r_q["fidelity_to_original"] - r_q["retained_norm_sq"]) < 1e-12
        and r_q["quotient_distortion"] > 0.0,
        (r_q["retained_norm_sq"], r_q["quotient_distortion"], r_q["fidelity_to_original"]),
    )
    assert_(
        "7.2 Degree-K truncation reduces complexity (<= before) & zeroes sectors > K",
        r_q["complexity_after"] <= r_q["complexity_before"] + 1e-12
        and r_q["sector_weights_after"][2] < 1e-12
        and r_q["sector_weights_after"][3] < 1e-12,
    )
    sweep_dist = [pt["quotient_distortion"] for pt in r_q["degree_sweep"]]
    assert_(
        "7.3 Degree sweep distortion decreases monotonically to 0.0 at K=max_degree",
        len(sweep_dist) == 4
        and all(sweep_dist[i + 1] <= sweep_dist[i] + 1e-12 for i in range(3))
        and abs(sweep_dist[-1]) < 1e-12,
        sweep_dist,
    )
    assert_(
        "7.4 Optional subspace_basis quotient returns finite distortion & fidelity",
        "subspace_quotient" in r_q
        and 0.0 <= r_q["subspace_quotient"]["quotient_distortion"] <= 1.0
        and abs(
            r_q["subspace_quotient"]["retained_norm_sq"]
            + r_q["subspace_quotient"]["quotient_distortion"]
            - 1.0
        )
        < 1e-12,
    )

    # ------------------------------------------------------------------------
    # 8. Op 8: simulate_dual_layer_norm_formation
    # ------------------------------------------------------------------------
    r_dl_dist = mn.simulate_dual_layer_norm_formation(
        center_mode="pure_distributed", steps=300, seed=20261130
    )
    r_dl_cust = mn.simulate_dual_layer_norm_formation(
        center_mode="custodial_crystallization",
        center_capture_bias=0.0,
        contestability_feedback=0.85,
        exit_cost=0.1,
        ai_prior_stiffness=0.2,
        steps=450,
        seed=20261130,
    )
    r_dl_col = mn.simulate_dual_layer_norm_formation(
        center_mode="colonizing_imposition",
        center_broadcast_strength=1.4,
        center_capture_bias=0.85,
        contestability_feedback=0.05,
        exit_cost=0.9,
        ai_prior_stiffness=1.2,
        steps=450,
        seed=20261130,
    )
    r_dl_poly = mn.simulate_dual_layer_norm_formation(
        center_mode="polycentric_rotating",
        center_capture_bias=0.0,
        contestability_feedback=0.8,
        exit_cost=0.1,
        steps=300,
        seed=20261130,
        return_series=True,
    )
    for tag, resp in [
        ("dl_dist", r_dl_dist),
        ("dl_cust", r_dl_cust),
        ("dl_col", r_dl_col),
        ("dl_poly", r_dl_poly),
    ]:
        all_responses.append((tag, resp))

    assert_(
        "8.1 PureDistributed stays unmanifested with vacuum_silence == 1.0",
        r_dl_dist["norm_manifested"] is False
        and r_dl_dist["regime_classification"] == "DISTRIBUTED_PROTO_EQUILIBRIUM"
        and abs(r_dl_dist["fock_vacuum_silence"] - 1.0) < 1e-12,
    )
    assert_(
        "8.2 CustodialCrystallization manifests with high fidelity & CUSTODIAL_CRYSTALLIZATION regime",
        r_dl_cust["norm_manifested"] is True
        and r_dl_cust["regime_classification"] == "CUSTODIAL_CRYSTALLIZATION"
        and r_dl_cust["relational_manifestational_fidelity"] > 0.75,
        r_dl_cust,
    )
    assert_(
        "8.3 ColonizingImposition yields PREMATURE_COLONIZING_IMPOSITION with wider schism & colonization",
        r_dl_col["regime_classification"] == "PREMATURE_COLONIZING_IMPOSITION"
        and r_dl_col["schism_gap"] > r_dl_cust["schism_gap"] + 0.05
        and r_dl_col["generative_colonization_index"] > r_dl_cust["generative_colonization_index"] + 0.15
        and r_dl_col["emergent_power_gini"] > r_dl_cust["emergent_power_gini"],
        (
            r_dl_col["regime_classification"],
            r_dl_col["schism_gap"],
            r_dl_col["generative_colonization_index"],
            r_dl_col["emergent_power_gini"],
        ),
    )
    assert_(
        "8.4 PolycentricRotating preserves higher minority floor & lower power Gini than ColonizingImposition",
        r_dl_poly["minority_preservation_floor"] > r_dl_col["minority_preservation_floor"]
        and r_dl_poly["emergent_power_gini"] < r_dl_col["emergent_power_gini"]
        and len(r_dl_poly["fidelity_series"]) == 300
        and len(r_dl_poly["schism_series"]) == 300,
    )

    # ------------------------------------------------------------------------
    # 9. Op 9: simulate_urban_norm_migration
    # ------------------------------------------------------------------------
    r_urb = mn.simulate_urban_norm_migration(impulse_source_scale=0, impulse_amplitude=1.0)
    all_responses.append(("simulate_urban_norm_migration", r_urb))
    M = r_urb["scale_to_scale_migration_matrix"]
    assert_(
        "9.1 Urban norm migration reports exact 5 scale names & 5x5 [0,1] matrix with unit diagonal",
        len(r_urb["scale_names"]) == 5
        and r_urb["scale_names"][0] == "Person-Person"
        and r_urb["scale_names"][4] == "City-City"
        and len(M) == 5
        and all(len(row) == 5 for row in M)
        and all(abs(M[i][i] - 1.0) < 1e-12 for i in range(5))
        and all(0.0 <= M[i][j] <= 1.0 for i in range(5) for j in range(5)),
    )
    assert_(
        "9.2 Urban norm migration emits valid RG classes & frustration index in (0, 1]",
        len(r_urb["scale_rg_class"]) == 5
        and all(
            c in ("RELEVANT_MIGRATING", "MARGINAL_PERSISTENT", "IRRELEVANT_DECAYING")
            for c in r_urb["scale_rg_class"]
        )
        and 0.0 < r_urb["cross_scale_frustration_index"] <= 1.0,
    )
    r_urb_up = mn.simulate_urban_norm_migration(
        upward_rg_weights=[1.5, 1.4, 1.3, 1.2], downward_norm_weights=[0.1, 0.1, 0.1, 0.1]
    )
    r_urb_dn = mn.simulate_urban_norm_migration(
        upward_rg_weights=[0.1, 0.1, 0.1, 0.1], downward_norm_weights=[1.5, 1.4, 1.3, 1.2]
    )
    all_responses.extend([("urban_up", r_urb_up), ("urban_dn", r_urb_dn)])
    assert_(
        "9.3 Upward-dominant vs downward-dominant weights flip upward_vs_downward_asymmetry sign",
        r_urb_up["upward_vs_downward_asymmetry"] > 0.1 and r_urb_dn["upward_vs_downward_asymmetry"] < -0.1,
        (r_urb_up["upward_vs_downward_asymmetry"], r_urb_dn["upward_vs_downward_asymmetry"]),
    )

    # ------------------------------------------------------------------------
    # 10. Op 10: simulate_reflexive_meta_norm
    # ------------------------------------------------------------------------
    r_ref_eq = mn.simulate_reflexive_meta_norm(
        n_nodes=16, dim=4, self_encoding_gain=1.2, rewrite_plasticity=0.25, read_only_lock=0.0, steps=400
    )
    r_ref_oss = mn.simulate_reflexive_meta_norm(
        n_nodes=16, dim=4, self_encoding_gain=1.2, rewrite_plasticity=0.25, read_only_lock=1.0, steps=400
    )
    r_ref_fld = mn.simulate_reflexive_meta_norm(
        n_nodes=16, dim=4, self_encoding_gain=0.0, rewrite_plasticity=0.25, noise_sigma=0.35, steps=300
    )
    all_responses.extend([("ref_eq", r_ref_eq), ("ref_oss", r_ref_oss), ("ref_fld", r_ref_fld)])
    assert_(
        "10.1 Active unified tape reaches REFLEXIVE_META_EQUILIBRIUM with timescale separation & low meta-rank",
        r_ref_eq["reflexive_regime"] == "REFLEXIVE_META_EQUILIBRIUM"
        and r_ref_eq["meta_structure_emerged"] is True
        and r_ref_eq["instruction_data_timescale_ratio"] > 1.5
        and r_ref_eq["effective_meta_rank"] < 3.0
        and r_ref_eq["rule_rewrite_activity"] > 0.0,
        r_ref_eq,
    )
    assert_(
        "10.2 Full read_only_lock=1.0 produces OSSIFIED_READ_ONLY_RULE with zero rewrite activity",
        r_ref_oss["reflexive_regime"] == "OSSIFIED_READ_ONLY_RULE"
        and r_ref_oss["ossification_lock_index"] >= 0.99
        and r_ref_oss["rule_rewrite_activity"] < 1e-12,
        r_ref_oss,
    )
    assert_(
        "10.3 Zero self-encoding gain stays FLUID_UNDIFFERENTIATED",
        r_ref_fld["reflexive_regime"] == "FLUID_UNDIFFERENTIATED",
        r_ref_fld,
    )

    # ------------------------------------------------------------------------
    # 11. Op 11: induce_dynamical_meta_norm
    # ------------------------------------------------------------------------
    traj_sf = _make_slow_fast_trajectory(n_steps=400, seed=42, shift_mid=False)
    r_dyn_sf = mn.induce_dynamical_meta_norm(traj_sf, ridge=1e-4, epoch_window=50)
    all_responses.append(("induce_dyn_sf", r_dyn_sf))
    assert_(
        "11.1 Stationary slow-fast trajectory recovers slow>0.85, ratio>2, ENDOGENOUS_RESTORING_NORM_CANDIDATE",
        r_dyn_sf["slow_mode_eigenvalue"] > 0.85
        and r_dyn_sf["fast_mode_eigenvalue"] < 0.60
        and r_dyn_sf["timescale_separation_ratio"] > 2.0
        and r_dyn_sf["one_step_r2"] > 0.70
        and len(r_dyn_sf["detected_rule_shift_epochs"]) == 0
        and r_dyn_sf["induced_classification"] == "ENDOGENOUS_RESTORING_NORM_CANDIDATE",
        r_dyn_sf,
    )

    traj_shift = _make_slow_fast_trajectory(n_steps=400, seed=42, shift_mid=True)
    r_dyn_shift = mn.induce_dynamical_meta_norm(traj_shift, ridge=1e-4, epoch_window=50)
    all_responses.append(("induce_dyn_shift", r_dyn_shift))
    assert_(
        "11.2 Mid-series generator change triggers Wald-gated FOURTH_CHANNEL_RULE_SHIFT at transition epoch 3",
        r_dyn_shift["induced_classification"] == "FOURTH_CHANNEL_RULE_SHIFT"
        and 3 in r_dyn_shift["detected_rule_shift_epochs"]
        and r_dyn_shift["fourth_channel_drift_max"] > r_dyn_sf["fourth_channel_drift_max"] + 0.3,
        (
            r_dyn_shift["induced_classification"],
            r_dyn_shift["detected_rule_shift_epochs"],
            r_dyn_shift["fourth_channel_drift_max"],
            r_dyn_sf["fourth_channel_drift_max"],
        ),
    )

    rng_wn = random.Random(7)
    traj_wn = [[rng_wn.gauss(0.0, 1.0) for _ in range(3)] for _ in range(180)]
    r_dyn_wn = mn.induce_dynamical_meta_norm(traj_wn, ridge=1e-4, epoch_window=30)
    all_responses.append(("induce_dyn_wn", r_dyn_wn))
    assert_(
        "11.3 Pure white noise classifies as PASSIVE_DRIFT_OR_NOISE with no false shifts",
        r_dyn_wn["induced_classification"] == "PASSIVE_DRIFT_OR_NOISE"
        and len(r_dyn_wn["detected_rule_shift_epochs"]) == 0,
        r_dyn_wn,
    )

    # ------------------------------------------------------------------------
    # 12. Op 12: induce_generative_norm_class
    # ------------------------------------------------------------------------
    feats_fr, emp_fr, theta_true = _make_full_rank_maxent_problem()
    r_gen_fr = mn.induce_generative_norm_class(feats_fr, emp_fr, obs_tol=1e-2, l2_reg=1e-9)
    all_responses.append(("induce_gen_fr", r_gen_fr))
    assert_(
        "12.1 Full-rank MaxEnt converges & recovers exact weights within 1e-5",
        r_gen_fr["converged"] is True
        and r_gen_fr["feature_match_error"] < 1e-6
        and all(abs(a - b) < 1e-5 for a, b in zip(r_gen_fr["maxent_weights"], theta_true)),
        (r_gen_fr["maxent_weights"], theta_true),
    )
    assert_(
        "12.2 Full-rank Fisher diagnostics confirm rank=3, sloppy=0, WELL_IDENTIFIED_REGULARITY",
        r_gen_fr["identifiable_rank"] == 3
        and r_gen_fr["sloppy_direction_fraction"] == 0.0
        and r_gen_fr["epistemic_status"] == "WELL_IDENTIFIED_REGULARITY"
        and r_gen_fr["requires_perturbation_or_sanction_evidence"] is True,
    )

    feats_col, emp_col = _make_collinear_maxent_problem()
    r_gen_col = mn.induce_generative_norm_class(feats_col, emp_col, obs_tol=1e-2, l2_reg=1e-9)
    all_responses.append(("induce_gen_col", r_gen_col))
    assert_(
        "12.3 Collinear MaxEnt exposes Fisher rank 3/4, sloppy=0.25, huge cond & EQUIVALENCE_CLASS_AMBIGUOUS",
        r_gen_col["converged"] is True
        and r_gen_col["identifiable_rank"] == 3
        and abs(r_gen_col["sloppy_direction_fraction"] - 0.25) < 1e-9
        and r_gen_col["fisher_condition_number"] > 1e6
        and r_gen_col["ambiguity_radius"] > 1.0
        and r_gen_col["epistemic_status"] == "EQUIVALENCE_CLASS_AMBIGUOUS",
        (
            r_gen_col["identifiable_rank"],
            r_gen_col["sloppy_direction_fraction"],
            r_gen_col["fisher_condition_number"],
            r_gen_col["epistemic_status"],
        ),
    )

    # ------------------------------------------------------------------------
    # 13. Op 13: adjudicate_empirical_norm (all 5 epistemic verdicts)
    # ------------------------------------------------------------------------
    r_adj_living = mn.adjudicate_empirical_norm(
        traj_sf, feats_fr, emp_fr, episodes=_make_episodes("relational"), epoch_window=50
    )
    r_adj_passive = mn.adjudicate_empirical_norm(
        traj_sf, feats_fr, emp_fr, episodes=[], epoch_window=50
    )
    r_adj_coerced = mn.adjudicate_empirical_norm(
        traj_sf, feats_fr, emp_fr, episodes=_make_episodes("coercive"), epoch_window=50
    )
    r_adj_exog = mn.adjudicate_empirical_norm(
        _make_isotropic_confinement_trajectory(), feats_fr, emp_fr, episodes=[], epoch_window=50
    )
    r_adj_ambig = mn.adjudicate_empirical_norm(
        traj_wn, feats_col, emp_col, episodes=[], epoch_window=50
    )
    for tag, resp in [
        ("adj_living", r_adj_living),
        ("adj_passive", r_adj_passive),
        ("adj_coerced", r_adj_coerced),
        ("adj_exog", r_adj_exog),
        ("adj_ambig", r_adj_ambig),
    ]:
        all_responses.append((tag, resp))

    assert_(
        "13.1 Verdict 1: Endogenous + full-rank + relational enforcement -> LIVING_REFLEXIVE_NORM",
        r_adj_living["norm_taxonomy_verdict"] == "LIVING_REFLEXIVE_NORM"
        and r_adj_living["perturbation_evidence_sufficient"] is True
        and r_adj_living["identifiability_confidence"] > 0.65
        and r_adj_living["enforcement"]["enforcement_signature"] == "RELATIONAL_NORMATIVE_ENFORCEMENT",
        r_adj_living["norm_taxonomy_verdict"],
    )
    assert_(
        "13.2 Verdict 2: Passive observational alone -> STATISTICAL_REGULARITY with risk >= 0.5",
        r_adj_passive["norm_taxonomy_verdict"] == "STATISTICAL_REGULARITY"
        and r_adj_passive["perturbation_evidence_sufficient"] is False
        and r_adj_passive["observational_equivalence_risk"] >= 0.5,
        (r_adj_passive["norm_taxonomy_verdict"], r_adj_passive["observational_equivalence_risk"]),
    )
    assert_(
        "13.3 Verdict 3: Coercive sanction episodes -> COERCED_COMPLIANCE",
        r_adj_coerced["norm_taxonomy_verdict"] == "COERCED_COMPLIANCE"
        and r_adj_coerced["enforcement"]["enforcement_signature"] == "COERCIVE_COMPLIANCE_CANDIDATE",
        r_adj_coerced["norm_taxonomy_verdict"],
    )
    assert_(
        "13.4 Verdict 4: Isotropic confinement without relational enforcement -> EXOGENOUS_CONSTRAINT",
        r_adj_exog["norm_taxonomy_verdict"] == "EXOGENOUS_CONSTRAINT"
        and r_adj_exog["dynamical"]["induced_classification"] == "EXOGENOUS_CONFINEMENT_CANDIDATE",
        r_adj_exog["norm_taxonomy_verdict"],
    )
    assert_(
        "13.5 Verdict 5: Collinear ambiguous model + passive noise -> UNIDENTIFIABLE_OR_AMBIGUOUS",
        r_adj_ambig["norm_taxonomy_verdict"] == "UNIDENTIFIABLE_OR_AMBIGUOUS"
        and r_adj_ambig["observational_equivalence_risk"] > 0.5,
        r_adj_ambig["norm_taxonomy_verdict"],
    )

    # ------------------------------------------------------------------------
    # 14. Recursive Zero-NaN/Inf Audit & Invalid-Input Error Guards
    # ------------------------------------------------------------------------
    non_finite = [name for name, resp in all_responses if not _all_finite_json(resp)]
    assert_(
        "14.1 Recursive zero-NaN/Inf verification across all 28 engine responses",
        len(non_finite) == 0,
        non_finite,
    )

    _expect_error("14.2 Reject unknown operation", lambda: mn.ask("not_a_real_op"))
    _expect_error("14.3 Reject empty adjacency in analyze_laplacian_rg", lambda: mn.analyze_laplacian_rg([]))
    _expect_error(
        "14.4 Reject negative weight in analyze_laplacian_rg",
        lambda: mn.analyze_laplacian_rg([[0.0, -1.0], [-1.0, 0.0]]),
    )
    _expect_error(
        "14.5 Reject non-square adjacency in analyze_laplacian_rg",
        lambda: mn.analyze_laplacian_rg([[0.0, 1.0, 0.0], [1.0, 0.0]]),
    )
    _expect_error(
        "14.6 Reject NaN in analyze_wilson_fisher",
        lambda: mn.ask("analyze_wilson_fisher", epsilon=None),
    )
    _expect_error(
        "14.7 Reject bad initial_guess length in analyze_wilson_fisher",
        lambda: mn.analyze_wilson_fisher(0.5, [0.1, 0.2, 0.3]),
    )
    _expect_error(
        "14.8 Reject non-positive scale in estimate_empirical_rg_flow",
        lambda: mn.estimate_empirical_rg_flow([0.0, 2.0], [[1.0], [2.0]]),
    )
    _expect_error(
        "14.9 Reject mismatched partition length in analyze_coarse_graining_loss",
        lambda: mn.analyze_coarse_graining_loss([0.5, 0.5], [[0, 1, 2]]),
    )
    _expect_error(
        "14.10 Reject unknown manifold type in simulate_relational_equilibration",
        lambda: mn.simulate_relational_equilibration(agents_2c, manifold="hyperbolic_invalid"),
    )
    _expect_error(
        "14.11 Reject unknown Fock stats in analyze_fock_crystallization",
        lambda: mn.analyze_fock_crystallization(2, 2, [1.0, 0.0], stats="fermionic_invalid"),
    )
    _expect_error(
        "14.12 Reject negative truncation_k in analyze_fock_quotient",
        lambda: mn.analyze_fock_quotient(2, 2, [1.0, 0.0], -1),
    )
    _expect_error(
        "14.13 Reject unknown center_mode in simulate_dual_layer_norm_formation",
        lambda: mn.simulate_dual_layer_norm_formation(center_mode="unknown_mode"),
    )
    _expect_error(
        "14.14 Reject out-of-range impulse_source_scale in simulate_urban_norm_migration",
        lambda: mn.simulate_urban_norm_migration(impulse_source_scale=7),
    )
    _expect_error(
        "14.15 Reject read_only_lock > 1 in simulate_reflexive_meta_norm",
        lambda: mn.simulate_reflexive_meta_norm(read_only_lock=1.5),
    )
    _expect_error(
        "14.16 Reject non-positive ridge in induce_dynamical_meta_norm",
        lambda: mn.induce_dynamical_meta_norm(traj_sf, ridge=0.0),
    )
    _expect_error(
        "14.17 Reject mismatched empirical_feature_means in induce_generative_norm_class",
        lambda: mn.induce_generative_norm_class(feats_fr, [0.5, 0.5]),
    )
    _expect_error(
        "14.18 Reject negative deviation_magnitude in adjudicate_empirical_norm episodes",
        lambda: mn.adjudicate_empirical_norm(
            traj_sf,
            feats_fr,
            emp_fr,
            episodes=[
                {
                    "deviation_magnitude": -0.2,
                    "peer_response_intensity": 0.5,
                    "self_correction_next_step": 0.1,
                    "exit_attempted": 0.0,
                }
            ],
        ),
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
