"""End-to-end verification of `science.topological_dynamics` and the compiled C++20
`api/topological-dynamics` engine (`foundations/ploke`, ADR 0191 & ADR 0192).

Exercises:
  0. Live compilation of `api/cpp/engines/topological-dynamics/main.cpp` via
     `science.topological_dynamics.build()` + binary freshness & `--serve` check.
  1. Op 1 (`opalg_diagnose`): C*-norm/identity, exact GNS (faithful & pure), Von Neumann
     commutant/bicommutant/center & noncommutativity_index, Tomita-Takesaki KMS equilibrium,
     and GKSL Lindblad bath (equilibrium vs driven non-equilibrium).
  2. Op 2 (`lift_markov_wstar`): classical gamma=0 vs coherent gamma>0 CPTP channel lifts,
     Abelian center preservation vs breaking, stationary entropy, and custom H_mix.
  3. Op 3 (`rips_persistence`): Euclidean circle, Takens delay embedding of scalar series,
     explicit distance matrix, and exact bottleneck / 1-Wasserstein stability distances.
  4. Op 4 (`conley_morse`): bistable transition matrix, directed edge-list limit cycle,
     saddle index pair, and threshold pruning.
  5. Op 5 (`analyze_braid`): pseudo-Anosov Artin braid, braid-relation invariance, trivial
     handle reduction, certified vs uncertified planar trajectories, U_q(sl_2) & unitary A_{k-1} TL.
  6. Op 6 (`chern_and_bott`): QWZ Chern (+1, -1, 0), real-space clean & disordered Bott index,
     and custom 2D Bloch Hamiltonians.
  7. Op 7 (`topologicalize_classical`): limit cycle, Takens scalar series, multistable coherent
     W* basin complex, and braided mixing flow.
  8. Op 8 (`topologicalize_quantum`): coherent unitary loop + Berry phase, thermal KMS equilibrium,
     topological Chern+Bott+anyonic braid phase, and pure-state sink.
  9. Op 9 (`verify_invariance`): isometric/rescaled invariance, smooth deformation invariance,
     and non-equivalence separation across distinct dynamical regimes.
 10. Op 10 (`triangulate_classical`): annular ring, contracting sink (Stabilization faces &
     gradient Hodge share), vortex curl field, and ordered trajectory flux.
 11. Op 11 (`triangulate_quantum`): QWZ torus topology & optimal Forman Morse (1,2,1), exact
     local U(1) random-gauge invariance, trivial insulator, pure Bloch-sphere state cloud, and
     open Lindblad orbit state cloud.
 12. Op 12 (`fit_tail_models`): CSN (2009) tail MLE, KS bootstrap, Exp/LN/TPL competitors,
     Vuong (1989) normalized LR tests, nested Wilks deviance test & calibrated 4-tier verdict.
 13. Op 13 (`estimate_mr_branching`): Wilting-Priesemann (2018) MR branching ratio, subsampling
     invariance, Kendall/Marriott-Pope bias & Huang Near-Unit-Root Triple Bind safety overstatement.
 14. Op 14 (`simulate_counter_perturbation`): asymmetric counter-perturbation SDE phase sweep
     (SUBCRITICAL_LOCKED_IN / NEAR_CRITICAL_RECONFIGURABLE / SUPERCRITICAL_TURBULENT) & compactness.
 15. Op 15 (`analyze_supra_laplacian`): Radicchi-Arenas supra-Laplacian transition, Fiedler curve,
     layer participation entropy, diffusion susceptibility & coupling regime classification.
 16. Op 16 (`analyze_multilayer_percolation`): Buldyrev-Baxter GMCC percolation, interdependent
     shattering, threshold sweep & barrier-removal bridge ranking.
 17. Op 17 (`analyze_relational_diversity_inclusion`): Hill numbers, Rao quadratic entropy,
     exposure/isolation, weighted Augmented Forman-Ricci curvature & inclusion-diversity balance.
 18. Op 18 (`analyze_spatial_gis_field`): Cliff-Ord Moran's I, LISA, Ord-Getis Gi* geodesic GIS
     hotspots/coldspots & spatial-relational divergence.
 19. Robustness: unknown ops, malformed JSON, NaN/Inf, invalid args across all 18 ops.

Run from repository root:
    .venv\\Scripts\\python.exe api/tests/check_topological_dynamics.py
"""

from __future__ import annotations

import json
import math
import random
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import topological_dynamics as td  # noqa: E402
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


def _is_sha256(s: object) -> bool:
    return isinstance(s, str) and len(s) == 64 and all(ch in "0123456789abcdef" for ch in s)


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


def _complete_adj(n: int, w: float = 1.0) -> list[list[float]]:
    return [[0.0 if i == j else float(w) for j in range(n)] for i in range(n)]


def _cycle_adj(n: int, w: float = 1.0) -> list[list[float]]:
    mat = [[0.0] * n for _ in range(n)]
    for i in range(n):
        j = (i + 1) % n
        mat[i][j] = float(w)
        mat[j][i] = float(w)
    return mat


def _has_loss_manifest(obj: object) -> bool:
    if not isinstance(obj, dict):
        return False
    return (
        isinstance(obj.get("representation_name"), str)
        and len(obj["representation_name"]) > 0
        and isinstance(obj.get("preserved"), list)
        and len(obj["preserved"]) > 0
        and isinstance(obj.get("lost"), list)
        and isinstance(obj.get("reversible"), bool)
    )


def _pauli_x() -> list[list[complex]]:
    return [[0.0 + 0j, 1.0 + 0j], [1.0 + 0j, 0.0 + 0j]]


def _pauli_y() -> list[list[complex]]:
    return [[0.0 + 0j, -1.0j], [1.0j, 0.0 + 0j]]


def _pauli_z() -> list[list[complex]]:
    return [[1.0 + 0j, 0.0 + 0j], [0.0 + 0j, -1.0 + 0j]]


def _gibbs_qubit_sz(beta: float) -> list[list[complex]]:
    e_up = math.exp(-beta)
    e_dn = math.exp(beta)
    z = e_up + e_dn
    return [[e_up / z + 0j, 0.0 + 0j], [0.0 + 0j, e_dn / z + 0j]]


def _sigma_minus(rate: float = 1.0) -> list[list[complex]]:
    s = math.sqrt(rate)
    return [[0.0 + 0j, 0.0 + 0j], [s + 0j, 0.0 + 0j]]


def _sigma_plus(rate: float = 1.0) -> list[list[complex]]:
    s = math.sqrt(rate)
    return [[0.0 + 0j, s + 0j], [0.0 + 0j, 0.0 + 0j]]


def _circle_points(n: int = 20, radius: float = 1.0, phase: float = 0.0, center: tuple[float, float] = (0.0, 0.0)) -> list[list[float]]:
    cx, cy = center
    return [
        [cx + radius * math.cos(2.0 * math.pi * k / n + phase), cy + radius * math.sin(2.0 * math.pi * k / n + phase)]
        for k in range(n)
    ]


def _make_braid_strands_sigma1_sigma2inv(samples_per_half: int = 32) -> tuple[list[list[list[float]]], list[float]]:
    """Construct smooth 3-strand planar trajectories realizing the pseudo-Anosov braid sigma_1 * sigma_2^{-1}.

    Convention from kinesis/braids: positive sigma_i = left strand passes below (y < 0) right strand
    (CCW half-exchange); negative sigma_i^{-1} = left strand passes above (y > 0) (CW half-exchange).
    Initial x positions: strand 0 at x=-1, strand 1 at x=0, strand 2 at x=+1.
    Phase 1 (t in [0, 1]): strands 0 and 1 execute CCW half-exchange (+sigma_1):
      strand 0 moves (-1 -> 0) along y < 0; strand 1 moves (0 -> -1) along y > 0; strand 2 stays at (+1, 0).
      End of phase 1: strand 1 at -1, strand 0 at 0, strand 2 at +1.
    Phase 2 (t in [1, 2]): strands 0 (now middle, x=0) and 2 (right, x=+1) execute CW half-exchange (-sigma_2):
      strand 0 moves (0 -> +1) along y > 0; strand 2 moves (+1 -> 0) along y < 0; strand 1 stays at (-1, 0).
    """
    n1 = samples_per_half
    n2 = samples_per_half
    times: list[float] = []
    s0: list[list[float]] = []
    s1: list[list[float]] = []
    s2: list[list[float]] = []

    for k in range(n1):
        u = k / n1
        theta = math.pi * u
        times.append(u)
        # Center (-0.5, 0), radius 0.5
        s0.append([-0.5 - 0.5 * math.cos(theta), -0.5 * math.sin(theta)])
        s1.append([-0.5 + 0.5 * math.cos(theta), 0.5 * math.sin(theta)])
        s2.append([1.0, 0.0])

    for k in range(n2 + 1):
        u = k / n2
        theta = math.pi * u
        times.append(1.0 + u)
        # Strand 1 rests at (-1, 0); strands 0 (from 0) and 2 (from +1) swap CW around (+0.5, 0)
        s1.append([-1.0, 0.0])
        s0.append([0.5 - 0.5 * math.cos(theta), 0.5 * math.sin(theta)])
        s2.append([0.5 + 0.5 * math.cos(theta), -0.5 * math.sin(theta)])

    return [s0, s1, s2], times


def _bloch_pure_density(theta: float, phi: float) -> list[list[complex]]:
    c = math.cos(0.5 * theta)
    s = math.sin(0.5 * theta)
    e_ip = complex(math.cos(phi), math.sin(phi))
    psi = [complex(c, 0.0), s * e_ip]
    return [[psi[i] * psi[j].conjugate() for j in range(2)] for i in range(2)]


def main() -> int:
    # ---- 0. Build the live C++20 api/topological-dynamics engine -----------------------------------
    assert_("C++ compiler toolchain available for api/topological-dynamics", toolchain() is not None)
    build_logs: list[str] = []
    built = td.build(log=build_logs.append)
    assert_(
        "C++20 api/topological-dynamics engine builds cleanly",
        built and td.ENGINE.program.exists(),
        "\n".join(build_logs)[-1500:],
    )
    if not built:
        print(json.dumps({"kind": "summary", "passed": PASSED, "failed": FAILED, "total": PASSED + FAILED}))
        return 1

    st = td.ENGINE.status()
    assert_(
        "api/topological-dynamics engine status is built and current",
        bool(st.get("built")) and bool(st.get("current")) and "topological-dynamics" in str(td.ENGINE.program),
        st,
    )

    # ---- 1. Op 1: opalg_diagnose -------------------------------------------------------------------
    H_z = _pauli_z()
    H_x = _pauli_x()
    H_y = _pauli_y()
    beta = 0.7
    rho_gibbs = _gibbs_qubit_sz(beta)

    r1_kms = td.opalg_diagnose(rho_gibbs, H_z, generators=[H_x, H_z], beta=beta, t=1.2)
    assert_(
        "opalg_diagnose: C*-norm & C*-identity residual exact for sigma_z",
        abs(r1_kms["cstar_norm"] - 1.0) < 1e-12 and r1_kms["cstar_identity_residual"] < 1e-12,
        r1_kms,
    )
    assert_(
        "opalg_diagnose: faithful Gibbs state GNS hilbert_dim=4 & exact expectation fidelity",
        r1_kms["gns"]["is_faithful"]
        and r1_kms["gns"]["hilbert_dim"] == 4
        and r1_kms["gns"]["max_fidelity_error"] < 1e-12
        and r1_kms["gns"]["star_homomorphism_error"] < 1e-12,
        r1_kms["gns"],
    )
    assert_(
        "opalg_diagnose: non-commuting {sigma_x, sigma_z} forms full M_2 factor with noncommutativity=0.75",
        r1_kms["von_neumann"]["dim_commutant_complex"] == 1
        and r1_kms["von_neumann"]["dim_bicommutant_complex"] == 4
        and r1_kms["von_neumann"]["dim_center_complex"] == 1
        and r1_kms["von_neumann"]["is_factor"]
        and abs(r1_kms["von_neumann"]["noncommutativity_index"] - 0.75) < 1e-12,
        r1_kms["von_neumann"],
    )
    assert_(
        "opalg_diagnose: Gibbs state satisfies exact Tomita-Takesaki KMS equilibrium",
        r1_kms["has_kms"]
        and r1_kms["kms"]["is_kms_equilibrium"]
        and r1_kms["kms"]["kms_basis_max_residual"] < 1e-10
        and r1_kms["kms"]["relative_entropy"] < 1e-10
        and r1_kms["kms"]["modular_invariance_error"] < 1e-12
        and _has_loss_manifest(r1_kms["loss_manifest"]),
        r1_kms["kms"],
    )

    rho_plus = [[0.5 + 0j, 0.5 + 0j], [0.5 + 0j, 0.5 + 0j]]
    r1_pure = td.opalg_diagnose(rho_plus, H_z, generators=[H_z], beta=1.0)
    assert_(
        "opalg_diagnose: pure state has rank-1 GNS (dim=2, kernel=2), Abelian center=2, zero entropy",
        r1_pure["gns"]["is_pure"]
        and r1_pure["gns"]["hilbert_dim"] == 2
        and r1_pure["gns"]["kernel_dim"] == 2
        and r1_pure["von_neumann"]["is_abelian"]
        and r1_pure["von_neumann"]["dim_center_complex"] == 2
        and abs(r1_pure["von_neumann"]["noncommutativity_index"]) < 1e-12
        and r1_pure["von_neumann_entropy"] < 1e-12
        and abs(r1_pure["purity"] - 1.0) < 1e-12
        and r1_pure["coherence_ratio"] > 0.7
        and not r1_pure["has_kms"]
        and r1_pure["relative_entropy"] > 0.1,
        r1_pure,
    )

    # Detailed-balance Lindblad bath for H = sigma_z (eigenvalues -1 on |1>, +1 on |0>):
    # |0> has energy +1, |1> has energy -1 => decay |0>->|1> (sigma_-) has rate 1.0,
    # excitation |1>->|0> (sigma_+) has rate exp(-2*beta).
    gamma_dn = 1.0
    gamma_up = math.exp(-2.0 * beta)
    r1_lind_eq = td.opalg_diagnose(
        rho_plus,
        H_z,
        jumps=[_sigma_minus(gamma_dn), _sigma_plus(gamma_up)],
        beta=beta,
        t=2.0,
    )
    assert_(
        "opalg_diagnose: detailed-balance Lindblad bath converges to KMS equilibrium with spectral gap > 0",
        r1_lind_eq["has_lindblad"]
        and r1_lind_eq["lindblad"]["spectral_gap"] > 0.5
        and r1_lind_eq["lindblad"]["stationary_dimension"] == 1
        and r1_lind_eq["lindblad"]["is_kms_equilibrium"]
        and r1_lind_eq["lindblad"]["kms_max_residual_stationary"] < 1e-8
        and r1_lind_eq["lindblad"]["relative_entropy_to_gibbs"] < 1e-8,
        r1_lind_eq["lindblad"],
    )

    # Driven non-equilibrium bath (coherent sigma_x drive + pure sigma_- decay breaks KMS)
    r1_lind_ness = td.opalg_diagnose(
        rho_gibbs,
        H_x,
        jumps=[_sigma_minus(1.0)],
        beta=1.0,
        t=1.5,
    )
    assert_(
        "opalg_diagnose: coherently driven dissipative qubit breaks KMS with nonzero stationary coherence",
        r1_lind_ness["has_lindblad"]
        and r1_lind_ness["lindblad"]["spectral_gap"] > 0.1
        and not r1_lind_ness["lindblad"]["is_kms_equilibrium"]
        and r1_lind_ness["lindblad"]["relative_entropy_to_gibbs"] > 0.05
        and r1_lind_ness["lindblad"]["coherence_ratio_stationary"] > 0.05,
        r1_lind_ness["lindblad"],
    )

    # Complex imaginary Hermitian matrix sigma_y
    r1_y = td.opalg_diagnose(rho_plus, H_y, beta=0.5)
    assert_(
        "opalg_diagnose: complex Hermitian sigma_y diagonalizes to [-1, +1] with exact C*-norm=1",
        abs(r1_y["hamiltonian_eigenvalues"][0] + 1.0) < 1e-12
        and abs(r1_y["hamiltonian_eigenvalues"][1] - 1.0) < 1e-12
        and r1_y["hamiltonian_reconstruction_error"] < 1e-12
        and abs(r1_y["cstar_norm"] - 1.0) < 1e-12,
        r1_y,
    )

    # ---- 2. Op 2: lift_markov_wstar ----------------------------------------------------------------
    P3 = [
        [0.7, 0.2, 0.1],
        [0.15, 0.65, 0.2],
        [0.1, 0.3, 0.6],
    ]
    r2_cl = td.lift_markov_wstar(P3, gamma=0.0, beta=1.0)
    assert_(
        "lift_markov_wstar(gamma=0): exact CPTP, diagonal fidelity=1, decoherence=1, Abelian center=3",
        r2_cl["cptp_residual"] < 1e-12
        and abs(r2_cl["classical_diagonal_fidelity"] - 1.0) < 1e-12
        and abs(r2_cl["decoherence_rate"] - 1.0) < 1e-12
        and r2_cl["dim_center_complex"] == 3
        and r2_cl["is_abelian"]
        and abs(r2_cl["noncommutativity_index"]) < 1e-12
        and r2_cl["preserves_abelian_center"]
        and r2_cl["stationary_entropy"] > 0.5
        and _has_loss_manifest(r2_cl["loss_manifest"]),
        r2_cl,
    )

    r2_q = td.lift_markov_wstar(P3, gamma=0.65, beta=1.0)
    assert_(
        "lift_markov_wstar(gamma=0.65): CPTP preserved, coherence generated, Abelian center broken",
        r2_q["cptp_residual"] < 1e-12
        and r2_q["classical_diagonal_fidelity"] < 0.999
        and r2_q["classical_diagonal_error"] > 0.05
        and r2_q["decoherence_rate"] < 1.0
        and r2_q["coherence_generated"] > 0.05
        and not r2_q["is_abelian"]
        and r2_q["noncommutativity_index"] > 0.5
        and r2_q["dim_center_complex"] < r2_q["dim_bicommutant_complex"]
        and _has_loss_manifest(r2_q["loss_manifest"]),
        r2_q,
    )

    P4_doubly = [
        [0.4, 0.3, 0.2, 0.1],
        [0.3, 0.4, 0.1, 0.2],
        [0.2, 0.1, 0.4, 0.3],
        [0.1, 0.2, 0.3, 0.4],
    ]
    r2_ds = td.lift_markov_wstar(P4_doubly, gamma=0.0, beta=0.8)
    assert_(
        "lift_markov_wstar: doubly stochastic 4-state chain yields exact stationary entropy log(4)",
        abs(r2_ds["stationary_entropy"] - math.log(4.0)) < 1e-8
        and r2_ds["stationary_residual"] < 1e-10
        and r2_ds["has_kms"],
        r2_ds,
    )

    # Custom mixing Hamiltonian H_mix
    H_mix_2 = [[0.0, 0.5j], [-0.5j, 0.0]]
    r2_hmix = td.lift_markov_wstar([[0.8, 0.2], [0.2, 0.8]], gamma=0.5, H_mix=H_mix_2)
    assert_(
        "lift_markov_wstar: custom complex H_mix yields exact CPTP & non-Abelian W* algebra",
        r2_hmix["cptp_residual"] < 1e-12 and not r2_hmix["is_abelian"] and r2_hmix["noncommutativity_index"] > 0.5,
        r2_hmix,
    )

    # ---- 3. Op 3: rips_persistence -----------------------------------------------------------------
    circle20 = _circle_points(20, radius=1.0)
    r3_circ = td.rips_persistence(points=circle20, max_radius=0.0, max_dim=2)
    assert_(
        "rips_persistence(circle, auto radius): detects dominant H1 loop & exact 2-skeleton Betti=(1,0,C(19,3))",
        r3_circ["max_lifetime_h1"] > 1.0
        and r3_circ["total_persistence_h1"] > 1.0
        and r3_circ["peak_betti"][1] >= 1
        and r3_circ["betti_at_max_radius"] == [1, 0, 969]
        and len(r3_circ["barcodes"]["H1"]) >= 1
        and r3_circ["persistence_entropy_h0"] > 0.0
        and _has_loss_manifest(r3_circ["loss_manifest"]),
        {k: r3_circ[k] for k in ("max_lifetime_h1", "peak_betti", "betti_at_max_radius", "total_persistence_h1")},
    )

    sine_series = [math.sin(2.0 * math.pi * k / 24.0) for k in range(30)]
    r3_takens = td.rips_persistence(series=sine_series, embed_dim=2, embed_delay=6, max_radius=0.0, max_dim=2)
    assert_(
        "rips_persistence(1D sine series + Takens): recovers prominent H1 cycle",
        r3_takens["n_points"] == 24 and r3_takens["max_lifetime_h1"] > 0.8 and r3_takens["peak_betti"][1] >= 1,
        {k: r3_takens[k] for k in ("n_points", "max_lifetime_h1", "peak_betti")},
    )

    # Two clusters separated by distance 5.0 (intra-cluster distance 0.5)
    D_clusters = [
        [0.0, 0.5, 5.0, 5.1],
        [0.5, 0.0, 5.1, 5.0],
        [5.0, 5.1, 0.0, 0.5],
        [5.1, 5.0, 0.5, 0.0],
    ]
    r3_dist = td.rips_persistence(distance_matrix=D_clusters, max_radius=6.0, max_dim=1)
    h0_finite = sorted(b["lifetime"] for b in r3_dist["barcodes"]["H0"] if not b["is_essential"])
    assert_(
        "rips_persistence(distance_matrix): exact H0 merge lifetimes [0.5, 0.5, 5.0]",
        len(h0_finite) == 3
        and abs(h0_finite[0] - 0.5) < 1e-12
        and abs(h0_finite[1] - 0.5) < 1e-12
        and abs(h0_finite[2] - 5.0) < 1e-12,
        h0_finite,
    )

    # Bottleneck / Wasserstein stability against small perturbation
    perturbed = [[p[0] + 0.025 * math.cos(3 * i), p[1] + 0.025 * math.sin(5 * i)] for i, p in enumerate(circle20)]
    r3_cmp = td.rips_persistence(points=circle20, compare_points=perturbed, max_radius=0.0, max_dim=2)
    assert_(
        "rips_persistence(compare_points): bottleneck stability bound holds (d_B <= 2*eps)",
        r3_cmp["has_comparison"]
        and r3_cmp["bottleneck_h1"] <= 0.10
        and r3_cmp["bottleneck_h0"] <= 0.10
        and r3_cmp["wasserstein1_h1"] >= r3_cmp["bottleneck_h1"] >= 0.0,
        {k: r3_cmp[k] for k in ("bottleneck_h0", "bottleneck_h1", "wasserstein1_h0", "wasserstein1_h1")},
    )

    r3_self = td.rips_persistence(points=circle20, compare_points=circle20, max_radius=0.0, max_dim=2)
    assert_(
        "rips_persistence(self-comparison): exact zero bottleneck and 1-Wasserstein distances",
        r3_self["bottleneck_h0"] == 0.0
        and r3_self["bottleneck_h1"] == 0.0
        and r3_self["wasserstein1_h0"] == 0.0
        and r3_self["wasserstein1_h1"] == 0.0,
        {k: r3_self[k] for k in ("bottleneck_h0", "bottleneck_h1", "wasserstein1_h0", "wasserstein1_h1")},
    )

    # ---- 4. Op 4: conley_morse ---------------------------------------------------------------------
    # 5-cell bistable system: cell 2 = repeller -> transients 1, 3 -> attractors 0, 4
    T_bistable = [
        [1.0, 0.0, 0.0, 0.0, 0.0],
        [1.0, 0.0, 0.0, 0.0, 0.0],
        [0.0, 0.4, 0.2, 0.4, 0.0],
        [0.0, 0.0, 0.0, 0.0, 1.0],
        [0.0, 0.0, 0.0, 0.0, 1.0],
    ]
    r4_bi = td.conley_morse(T=T_bistable, threshold=0.0)
    assert_(
        "conley_morse(bistable T): 2 Attractors, 1 Repeller, 2 transients, acyclic Hasse poset",
        r4_bi["n_attractors"] == 2
        and r4_bi["n_repellers"] == 1
        and abs(r4_bi["transient_fraction"] - 0.4) < 1e-12
        and r4_bi["morse_poset_acyclic"]
        and len(r4_bi["morse_poset_edges"]) == 2
        and _has_loss_manifest(r4_bi["loss_manifest"]),
        r4_bi,
    )

    # Directed edge list: transient cell 0 -> 4-cycle (1->2->3->4->1)
    r4_cyc = td.conley_morse(edges=[[0, 1], [1, 2], [2, 3], [3, 4], [4, 1]], n_cells=5)
    assert_(
        "conley_morse(edge list limit cycle): Attractor Morse set with Conley beta=(1,1), chi=0",
        r4_cyc["n_attractors"] == 1
        and len(r4_cyc["morse_sets"]) == 1
        and r4_cyc["morse_sets"][0]["classification"] == "Attractor"
        and r4_cyc["morse_sets"][0]["beta0"] == 1
        and r4_cyc["morse_sets"][0]["beta1"] == 1
        and r4_cyc["morse_sets"][0]["euler_chi"] == 0,
        r4_cyc,
    )

    # Saddle Morse set: repeller 0 -> saddle 1 (self-loop) -> attractor 2
    r4_sad = td.conley_morse(edges=[[0, 0], [0, 1], [1, 1], [1, 2], [2, 2]], n_cells=3)
    kinds = {ms["cells"][0]: ms for ms in r4_sad["morse_sets"]}
    assert_(
        "conley_morse(repeller->saddle->attractor): classifies Saddle with relative beta0=0 & Hasse chain",
        r4_sad["n_repellers"] == 1
        and r4_sad["n_saddles"] == 1
        and r4_sad["n_attractors"] == 1
        and kinds[1]["classification"] == "Saddle"
        and kinds[1]["beta0"] == 0
        and len(r4_sad["morse_poset_edges"]) == 2,
        r4_sad,
    )

    # Threshold pruning decouples weak bridge
    T_weak_bridge = [
        [0.95, 0.05],
        [0.05, 0.95],
    ]
    r4_low = td.conley_morse(T=T_weak_bridge, threshold=0.0)
    r4_hi = td.conley_morse(T=T_weak_bridge, threshold=0.1)
    assert_(
        "conley_morse(threshold): pruning weak links splits single SCC into two isolated Morse sets",
        len(r4_low["morse_sets"]) == 1 and len(r4_hi["morse_sets"]) == 2,
        {"low": len(r4_low["morse_sets"]), "hi": len(r4_hi["morse_sets"])},
    )

    # ---- 5. Op 5: analyze_braid --------------------------------------------------------------------
    # Pseudo-Anosov 3-strand braid sigma_1 * sigma_2^{-1} -> entropy = log((3 + sqrt(5))/2);
    # its closure is the unknot (Alexander degree 0), while [1,-2,1,-2] closes to figure-eight 4_1 (deg 2).
    gold_entropy = math.log(0.5 * (3.0 + math.sqrt(5.0)))
    r5_pa = td.analyze_braid(n_strands=3, artin_word=[1, -2], tl_level_k=5, tl_phi=math.pi / 5.0)
    assert_(
        "analyze_braid(pseudo-Anosov [1,-2]): exact Dynnikov entropy log((3+sqrt(5))/2) & Burau bound",
        r5_pa["writhe"] == 0
        and r5_pa["reduced_word_length"] == 2
        and abs(r5_pa["dynnikov_entropy"] - gold_entropy) < 1e-4
        and abs(r5_pa["burau_lower_bound"] - gold_entropy) < 1e-4
        and r5_pa["alexander_computed"]
        and r5_pa["alexander_degree"] == 0
        and _has_loss_manifest(r5_pa["loss_manifest"]),
        {k: r5_pa[k] for k in ("writhe", "dynnikov_entropy", "burau_lower_bound", "alexander_degree")},
    )

    r5_fig8 = td.analyze_braid(n_strands=3, artin_word=[1, -2, 1, -2], tl_level_k=5, tl_phi=math.pi / 5.0)
    assert_(
        "analyze_braid(figure-eight [1,-2,1,-2]): exact Alexander degree=2 & doubled Dynnikov entropy",
        r5_fig8["writhe"] == 0
        and r5_fig8["alexander_computed"]
        and r5_fig8["alexander_degree"] == 2
        and abs(r5_fig8["dynnikov_entropy"] - 2.0 * gold_entropy) < 1e-4,
        {k: r5_fig8[k] for k in ("alexander_polynomial", "alexander_degree", "dynnikov_entropy")},
    )
    assert_(
        "analyze_braid(pseudo-Anosov): BOTH U_q(sl_2) (Artin residual<1e-12) & unitary A_4 TL (unitarity<1e-12)",
        r5_pa["has_temperley_lieb"]
        and r5_pa["tl_uq_sl2"]["artin_residual"] < 1e-12
        and r5_pa["tl_uq_sl2"]["tl_relation_error"] < 1e-12
        and r5_pa["tl_uq_sl2"]["kauffman_trace"]["abs"] > 0.0
        and r5_pa["tl_unitary_path"]["unitarity_residual"] < 1e-12
        and r5_pa["tl_unitary_path"]["artin_residual"] < 1e-12
        and r5_pa["tl_unitary_path"]["markov_trace_abs"] > 0.0
        and r5_pa["tl_unitary_path"]["spectral_phase_spread"] > 0.1,
        {"uq": r5_pa["tl_uq_sl2"], "unitary": r5_pa["tl_unitary_path"]},
    )

    # Artin braid relation invariance: [1, 2, 1] == [2, 1, 2]
    r5_b1 = td.analyze_braid(n_strands=3, artin_word=[1, 2, 1], tl_level_k=5)
    r5_b2 = td.analyze_braid(n_strands=3, artin_word=[2, 1, 2], tl_level_k=5)
    assert_(
        "analyze_braid: Artin relation sigma1*sigma2*sigma1 == sigma2*sigma1*sigma2 preserves all invariants",
        r5_b1["writhe"] == r5_b2["writhe"] == 3
        and r5_b1["alexander_polynomial"] == r5_b2["alexander_polynomial"]
        and abs(r5_b1["tl_uq_sl2"]["jones_bracket"]["re"] - r5_b2["tl_uq_sl2"]["jones_bracket"]["re"]) < 1e-11
        and abs(r5_b1["tl_uq_sl2"]["jones_bracket"]["im"] - r5_b2["tl_uq_sl2"]["jones_bracket"]["im"]) < 1e-11
        and abs(r5_b1["tl_unitary_path"]["markov_trace_abs"] - r5_b2["tl_unitary_path"]["markov_trace_abs"]) < 1e-11,
        {"b1": r5_b1["tl_uq_sl2"]["jones_bracket"], "b2": r5_b2["tl_uq_sl2"]["jones_bracket"]},
    )

    # Trivial handle-reducible braid
    r5_triv = td.analyze_braid(n_strands=3, artin_word=[1, 2, -2, -1], tl_level_k=5)
    assert_(
        "analyze_braid(trivial [1,2,-2,-1]): Dehornoy reduces to empty word & unitary Markov trace=1",
        r5_triv["is_trivial"]
        and r5_triv["reduced_word_length"] == 0
        and r5_triv["writhe"] == 0
        and r5_triv["dynnikov_entropy"] < 1e-12
        and abs(r5_triv["tl_unitary_path"]["markov_trace_abs"] - 1.0) < 1e-12,
        r5_triv,
    )

    # Certified vs uncertified planar trajectories
    strands_pa, times_pa = _make_braid_strands_sigma1_sigma2inv(samples_per_half=32)
    # Max strand speed along half-circle radius 0.5 in dt=1 is pi/2 ~= 1.571; use speed=2.0 -> certified
    r5_cert = td.analyze_braid(
        planar_strands=strands_pa,
        times=times_pa,
        assumptions={"speed": 2.0, "error": 0.0, "separation": 0.2, "angle": 0.0},
        tl_level_k=5,
    )
    assert_(
        "analyze_braid(planar_strands certified): reads pseudo-Anosov braid, certified=True, margin>0",
        r5_cert["has_certificate"]
        and r5_cert["certified"]
        and r5_cert["artin_word"] == [1, -2]
        and r5_cert["certificate_margin"] > 0.0
        and abs(r5_cert["dynnikov_entropy"] - gold_entropy) < 1e-4
        and r5_cert["braiding_exponent"] > 0.1,
        {k: r5_cert[k] for k in ("artin_word", "certified", "certificate_margin", "dynnikov_entropy", "braiding_exponent")},
    )

    r5_uncert = td.analyze_braid(
        planar_strands=strands_pa,
        times=times_pa,
        assumptions={"speed": 50.0, "error": 0.0, "separation": 0.0, "angle": 0.0},
    )
    assert_(
        "analyze_braid(planar_strands excessive speed bound): certified=False, margin<=0",
        r5_uncert["has_certificate"] and not r5_uncert["certified"] and r5_uncert["certificate_margin"] <= 0.0,
        {k: r5_uncert[k] for k in ("certified", "certificate_margin", "certificate_reason")},
    )

    # ---- 6. Op 6: chern_and_bott -------------------------------------------------------------------
    r6_pos = td.chern_and_bott(qwz_mass=-1.0, nk=12, real_space_size=6, disorder_strength=0.0)
    assert_(
        "chern_and_bott(QWZ m=-1.0, clean): exact Chern=+1 & Bott=+1 with quantization error < 1e-8",
        r6_pos["has_chern"]
        and r6_pos["has_bott"]
        and r6_pos["chern_integer"] == 1
        and r6_pos["quantization_error"] < 1e-10
        and r6_pos["bott_integer"] == 1
        and r6_pos["bott_quantization_error"] < 1e-8
        and r6_pos["commutator_norm"] > 0.0
        and _has_loss_manifest(r6_pos["loss_manifest"]),
        {k: r6_pos[k] for k in ("chern_raw", "chern_integer", "bott_raw", "bott_integer", "commutator_norm")},
    )

    r6_neg = td.chern_and_bott(qwz_mass=1.0, nk=12, real_space_size=6, disorder_strength=0.0)
    assert_(
        "chern_and_bott(QWZ m=+1.0, clean): exact Chern=-1 & Bott=-1",
        r6_neg["chern_integer"] == -1
        and r6_neg["quantization_error"] < 1e-10
        and r6_neg["bott_integer"] == -1
        and r6_neg["bott_quantization_error"] < 1e-8,
        {k: r6_neg[k] for k in ("chern_raw", "chern_integer", "bott_raw", "bott_integer")},
    )

    r6_triv = td.chern_and_bott(qwz_mass=3.0, nk=10, real_space_size=4, disorder_strength=0.0)
    assert_(
        "chern_and_bott(QWZ m=3.0, trivial): exact Chern=0 & Bott=0",
        r6_triv["chern_integer"] == 0
        and r6_triv["quantization_error"] < 1e-10
        and r6_triv["bott_integer"] == 0
        and r6_triv["bott_quantization_error"] < 1e-8,
        {k: r6_triv[k] for k in ("chern_raw", "chern_integer", "bott_raw", "bott_integer")},
    )

    r6_dis = td.chern_and_bott(qwz_mass=-1.0, nk=10, real_space_size=6, disorder_strength=0.4, seed=12345)
    assert_(
        "chern_and_bott(QWZ m=-1.0, disordered W=0.4): real-space Bott=+1 robust under translational disorder",
        r6_dis["bott_integer"] == 1
        and r6_dis["bott_quantization_error"] < 1e-6
        and r6_dis["bott_gap_open"]
        and r6_dis["bott_spectral_gap"] > 0.1,
        r6_dis["bott"],
    )

    # Custom 2D Bloch Hamiltonians mode (8x8 grid of QWZ H(k) passed directly from Python)
    nk_custom = 8
    custom_hams = []
    for ix in range(nk_custom):
        kx = 2.0 * math.pi * ix / nk_custom
        sx, cx = math.sin(kx), math.cos(kx)
        for iy in range(nk_custom):
            ky = 2.0 * math.pi * iy / nk_custom
            sy, cy = math.sin(ky), math.cos(ky)
            dz = -1.0 + cx + cy
            custom_hams.append([
                [complex(dz, 0.0), complex(sx, -sy)],
                [complex(sx, sy), complex(-dz, 0.0)],
            ])
    r6_custom = td.chern_and_bott(hamiltonians=custom_hams, nk1=nk_custom, nk2=nk_custom, n_occupied_bands=1)
    assert_(
        "chern_and_bott(custom Bloch Hamiltonians): exact Chern=+1, gap>0",
        r6_custom["has_chern"]
        and not r6_custom["has_bott"]
        and r6_custom["chern_integer"] == 1
        and r6_custom["quantization_error"] < 1e-10
        and r6_custom["min_band_gap"] > 1.0,
        {k: r6_custom[k] for k in ("chern_raw", "chern_integer", "quantization_error", "min_band_gap")},
    )

    # ---- 7. Op 7: topologicalize_classical ---------------------------------------------------------
    orbit_circle = _circle_points(48, radius=1.5)
    r7_lc = td.topologicalize_classical(trajectory_points=orbit_circle, ulam_bins=8, wstar_coherence_gamma=0.0)
    assert_(
        "topologicalize_classical(limit cycle): classifies LimitCycleOscillator with H1 loop & Abelian W* center",
        r7_lc["regime"] == "LimitCycleOscillator"
        and r7_lc["has_rips"]
        and r7_lc["has_dominant_h1_loop"]
        and r7_lc["has_conley_morse"]
        and r7_lc["has_wstar"]
        and r7_lc["wstar"]["is_abelian"]
        and abs(r7_lc["wstar"]["noncommutativity_index"]) < 1e-12
        and _has_loss_manifest(r7_lc["loss_manifest"]),
        {k: r7_lc[k] for k in ("regime", "has_dominant_h1_loop", "dominant_h1_persistence")},
    )

    r7_ser = td.topologicalize_classical(
        series=[math.cos(2.0 * math.pi * k / 24.0) for k in range(40)],
        embed_dim=2,
        embed_delay=6,
        ulam_bins=8,
    )
    assert_(
        "topologicalize_classical(scalar series + Takens): takens_applied=True & LimitCycleOscillator",
        r7_ser["takens_applied"]
        and r7_ser["embedded_dimension"] == 2
        and r7_ser["regime"] == "LimitCycleOscillator"
        and r7_ser["has_dominant_h1_loop"],
        {k: r7_ser[k] for k in ("takens_applied", "embedded_dimension", "regime", "has_dominant_h1_loop")},
    )

    r7_bi = td.topologicalize_classical(
        transition_matrix=T_bistable,
        wstar_coherence_gamma=0.45,
        kms_beta=1.0,
    )
    assert_(
        "topologicalize_classical(bistable transition_matrix + coherent W*): MultistableBasinComplex & non-Abelian",
        r7_bi["regime"] == "MultistableBasinComplex"
        and r7_bi["used_explicit_transition_matrix"]
        and r7_bi["conley_morse"]["n_attractors"] == 2
        and not r7_bi["wstar"]["is_abelian"]
        and r7_bi["wstar"]["noncommutativity_index"] > 0.5,
        {k: r7_bi[k] for k in ("regime", "used_explicit_transition_matrix")},
    )

    r7_braid = td.topologicalize_classical(
        planar_strands=strands_pa,
        times=times_pa,
        assumptions={"speed": 2.0, "error": 0.0, "separation": 0.2, "angle": 0.0},
        tl_level_k=5,
    )
    assert_(
        "topologicalize_classical(planar mixing strands): BraidedMixingFlow with Dynnikov entropy & unitary TL",
        r7_braid["regime"] == "BraidedMixingFlow"
        and r7_braid["has_braid"]
        and r7_braid["braid"]["certified"]
        and abs(r7_braid["braid"]["dynnikov_entropy"] - gold_entropy) < 1e-4
        and r7_braid["has_temperley_lieb"]
        and r7_braid["temperley_lieb"]["unitarity_residual"] < 1e-12,
        {k: r7_braid[k] for k in ("regime", "has_braid", "has_temperley_lieb")},
    )

    # ---- 8. Op 8: topologicalize_quantum -----------------------------------------------------------
    r8_unitary = td.topologicalize_quantum(
        H=H_z,
        rho0=rho_plus,
        jumps=[],
        duration=math.pi,
        n_steps=24,
        beta=1.0,
    )
    assert_(
        "topologicalize_quantum(unitary qubit precession): CoherentUnitaryLoop, purity=1, H1 loop & Berry phase",
        r8_unitary["regime"] == "CoherentUnitaryLoop"
        and r8_unitary["min_purity"] > 0.999
        and r8_unitary["has_dominant_h1_loop"]
        and r8_unitary["has_berry_phase"]
        and r8_unitary["berry_phase"]["is_well_defined"]
        and _has_loss_manifest(r8_unitary["loss_manifest"]),
        {k: r8_unitary[k] for k in ("regime", "min_purity", "has_dominant_h1_loop", "has_berry_phase")},
    )

    r8_kms = td.topologicalize_quantum(
        H=H_z,
        rho0=rho_plus,
        jumps=[_sigma_minus(gamma_dn), _sigma_plus(gamma_up)],
        duration=4.0,
        n_steps=20,
        beta=beta,
    )
    assert_(
        "topologicalize_quantum(thermal bath): ThermalKmsEquilibrium, faithful GNS, KMS residual < 1e-8",
        r8_kms["regime"] == "ThermalKmsEquilibrium"
        and r8_kms["has_gns"]
        and r8_kms["gns"]["is_faithful"]
        and r8_kms["has_kms"]
        and r8_kms["kms"]["is_kms_equilibrium"]
        and r8_kms["kms"]["kms_basis_max_residual"] < 1e-8,
        {k: r8_kms[k] for k in ("regime", "has_gns", "has_kms")},
    )

    r8_topo = td.topologicalize_quantum(
        H=H_z,
        rho0=rho_plus,
        jumps=[_sigma_minus(gamma_dn), _sigma_plus(gamma_up)],
        duration=2.0,
        n_steps=16,
        beta=beta,
        qwz_mass=-1.0,
        nk=10,
        real_space_size=6,
        disorder_strength=0.25,
        seed=77,
        exchange_braid={"strands": 3, "word": [1, -2]},
        tl_level_k=5,
    )
    assert_(
        "topologicalize_quantum(QWZ+disorder+anyonic braid): TopologicalChernOrBottPhase, Chern=1, Bott=1, unitary TL",
        r8_topo["regime"] == "TopologicalChernOrBottPhase"
        and r8_topo["has_chern"]
        and r8_topo["chern"]["chern_integer"] == 1
        and r8_topo["has_bott"]
        and r8_topo["bott"]["bott_integer"] == 1
        and r8_topo["has_exchange_braid"]
        and abs(r8_topo["exchange_braid"]["dynnikov_entropy"] - gold_entropy) < 1e-4
        and r8_topo["has_temperley_lieb"]
        and r8_topo["temperley_lieb"]["unitarity_residual"] < 1e-12,
        {k: r8_topo[k] for k in ("regime", "has_chern", "has_bott", "has_exchange_braid", "has_temperley_lieb")},
    )

    r8_sink = td.topologicalize_quantum(
        H=H_z,
        rho0=rho_plus,
        jumps=[_sigma_minus(1.5)],
        duration=3.0,
        n_steps=16,
        beta=1.0,
    )
    assert_(
        "topologicalize_quantum(pure amplitude damping): PureStateSink with rank-1 GNS (dim=2) & non-faithful stationary",
        r8_sink["regime"] == "PureStateSink"
        and r8_sink["has_gns"]
        and r8_sink["gns"]["is_pure"]
        and r8_sink["gns"]["hilbert_dim"] == 2
        and not r8_sink["has_kms"],
        {k: r8_sink[k] for k in ("regime", "has_gns", "has_kms")},
    )

    # ---- 9. Op 9: verify_invariance ----------------------------------------------------------------
    circ_a = _circle_points(36, radius=1.0, phase=0.0, center=(0.0, 0.0))
    circ_b = _circle_points(36, radius=2.5, phase=0.73, center=(3.0, -4.0))
    r9_iso = td.verify_invariance(
        {"trajectory_points": circ_a, "ulam_bins": 8},
        {"trajectory_points": circ_b, "ulam_bins": 8},
    )
    assert_(
        "verify_invariance(rotated & scaled circle): topologically_equivalent=True & normalized H1 bottleneck ~ 0",
        r9_iso["topologically_equivalent"]
        and r9_iso["regime_match"]
        and r9_iso["compared_rips"]
        and r9_iso["normalized_h1_bottleneck"] < 1e-6
        and r9_iso["dominant_h1_loop_match"]
        and r9_iso["conley_attractor_count_match"]
        and r9_iso["wstar_abelian_match"],
        r9_iso,
    )

    ellipse_b = [[1.25 * math.cos(2.0 * math.pi * k / 36.0), 0.85 * math.sin(2.0 * math.pi * k / 36.0)] for k in range(36)]
    r9_def = td.verify_invariance(
        {"trajectory_points": circ_a, "ulam_bins": 8},
        {"trajectory_points": ellipse_b, "ulam_bins": 8},
    )
    assert_(
        "verify_invariance(smooth ellipse deformation): topologically_equivalent=True",
        r9_def["topologically_equivalent"]
        and r9_def["regime_match"]
        and r9_def["normalized_h1_bottleneck"] < 0.35,
        {k: r9_def[k] for k in ("topologically_equivalent", "regime_match", "normalized_h1_bottleneck")},
    )

    spiral_fp = [
        [math.exp(-0.14 * k) * math.cos(0.45 * k), math.exp(-0.14 * k) * math.sin(0.45 * k)]
        for k in range(48)
    ]
    r9_diff = td.verify_invariance(
        {"trajectory_points": circ_a, "ulam_bins": 8},
        {"trajectory_points": spiral_fp, "ulam_bins": 8},
    )
    assert_(
        "verify_invariance(limit cycle vs fixed-point spiral): topologically_equivalent=False",
        not r9_diff["topologically_equivalent"]
        and not r9_diff["regime_match"]
        and not r9_diff["dominant_h1_loop_match"],
        {k: r9_diff[k] for k in ("topologically_equivalent", "regime_a", "regime_b", "dominant_h1_loop_match")},
    )

    # ---- 10. Op 10: triangulate_classical ----------------------------------------------------------
    # Annular point cloud (2 concentric rings) with rotational vortex field
    annulus_pts = []
    annulus_vel = []
    for r_ring in (1.0, 1.35):
        for k in range(18):
            th = 2.0 * math.pi * k / 18.0 + (0.17 if r_ring > 1.1 else 0.0)
            x, y = r_ring * math.cos(th), r_ring * math.sin(th)
            annulus_pts.append([x, y])
            annulus_vel.append([-y, x])
    r10_ann = td.triangulate_classical(annulus_pts, velocities=annulus_vel, alpha_radius=0.55, phase_scale=0.5)
    hodge_sum = (
        r10_ann["hodge"]["gradient_share"]
        + r10_ann["hodge"]["curl_share"]
        + r10_ann["hodge"]["harmonic_share"]
    )
    assert_(
        "triangulate_classical(annulus): valid ManifestComplex, beta=(1,1,0), chi=0, SHA-256 digest & geometry",
        r10_ann["complex"]["valid"]
        and r10_ann["complex"]["betti"] == [1, 1, 0]
        and r10_ann["complex"]["chi"] == 0
        and _is_sha256(r10_ann["complex"]["digest_hex"])
        and len(r10_ann["mesh"]["vertices"]) == r10_ann["complex"]["V"]
        and len(r10_ann["mesh"]["edges"]) == r10_ann["complex"]["E"]
        and len(r10_ann["mesh"]["triangles"]) == r10_ann["complex"]["F"]
        and _has_loss_manifest(r10_ann["loss_manifest"]),
        r10_ann["complex"],
    )
    assert_(
        "triangulate_classical(annulus): acyclic Forman Morse, orthogonal Hodge shares sum=1, U(1) gauge invariant",
        r10_ann["forman_morse"]["acyclic"]
        and r10_ann["forman_morse"]["inequalities_hold"]
        and r10_ann["hodge"]["orthogonality_error"] < 1e-10
        and abs(hodge_sum - 1.0) < 1e-9
        and r10_ann["hodge"]["harmonic_share"] > 0.1
        and r10_ann["gauge"]["gauge_invariance_error"] < 1e-10,
        {"morse": r10_ann["forman_morse"], "hodge": r10_ann["hodge"], "gauge": r10_ann["gauge"]},
    )

    # Contracting sink grid -> Stabilization faces & dominant gradient Hodge share
    grid_pts = [[float(ix), float(iy)] for ix in range(-2, 3) for iy in range(-2, 3)]
    sink_vels = [[-p[0], -p[1]] for p in grid_pts]
    r10_sink = td.triangulate_classical(grid_pts, velocities=sink_vels, disable_alpha_pruning=True, phase_scale=0.1)
    assert_(
        "triangulate_classical(contracting sink): disk beta=(1,0,0), Stabilization faces > 0, gradient Hodge > 0.9",
        r10_sink["complex"]["valid"]
        and r10_sink["complex"]["betti"] == [1, 0, 0]
        and r10_sink["complex"]["chi"] == 1
        and r10_sink["complex"]["stabilization_face_count"] == r10_sink["complex"]["F"]
        and r10_sink["hodge"]["gradient_share"] > 0.9
        and r10_sink["forman_morse"]["inequalities_hold"],
        {"complex": r10_sink["complex"], "hodge": r10_sink["hodge"]},
    )

    # Pure rotational vortex field on filled disk -> Coupling faces, dominant curl Hodge share, nonzero Wilson action
    vortex_vels = [[-p[1], p[0]] for p in grid_pts]
    r10_vort = td.triangulate_classical(grid_pts, velocities=vortex_vels, disable_alpha_pruning=True, phase_scale=0.15)
    assert_(
        "triangulate_classical(vortex disk): Coupling faces, curl Hodge > 0.8, nonzero U(1) Wilson action",
        r10_vort["complex"]["valid"]
        and r10_vort["complex"]["coupling_face_count"] == r10_vort["complex"]["F"]
        and r10_vort["hodge"]["curl_share"] > 0.8
        and r10_vort["gauge"]["wilson_action"] > 0.1
        and r10_vort["gauge"]["gauge_invariance_error"] < 1e-10,
        {"hodge": r10_vort["hodge"], "gauge": r10_vort["gauge"]},
    )

    # Ordered trajectory mode (no explicit velocities)
    r10_ord = td.triangulate_classical(orbit_circle[:24], ordered_trajectory=True, phase_scale=0.5)
    assert_(
        "triangulate_classical(ordered_trajectory): builds valid ManifestComplex with nonzero empirical flow",
        r10_ord["complex"]["valid"]
        and sum(abs(x) for x in r10_ord["flow_cochain"]) > 1.0
        and r10_ord["forman_morse"]["inequalities_hold"],
        r10_ord["complex"],
    )

    # ---- 11. Op 11: triangulate_quantum ------------------------------------------------------------
    r11_qwz = td.triangulate_quantum(mode="qwz_torus", nk=8, mass_m=-1.0)
    assert_(
        "triangulate_quantum(qwz_torus 8x8, m=-1): exact torus (V=64,E=192,F=128,chi=0,beta=(1,2,1)) & Morse (1,2,1)",
        r11_qwz["complex"]["valid"]
        and r11_qwz["complex"]["V"] == 64
        and r11_qwz["complex"]["E"] == 192
        and r11_qwz["complex"]["F"] == 128
        and r11_qwz["complex"]["chi"] == 0
        and r11_qwz["complex"]["betti"] == [1, 2, 1]
        and _is_sha256(r11_qwz["complex"]["digest_hex"])
        and (r11_qwz["forman_morse"]["c0"], r11_qwz["forman_morse"]["c1"], r11_qwz["forman_morse"]["c2"]) == (1, 2, 1)
        and r11_qwz["forman_morse"]["acyclic"]
        and r11_qwz["forman_morse"]["inequalities_hold"]
        and _has_loss_manifest(r11_qwz["loss_manifest"]),
        {"complex": r11_qwz["complex"], "morse": r11_qwz["forman_morse"]},
    )
    assert_(
        "triangulate_quantum(qwz_torus m=-1): triangulated Berry-Chern=+1, quantization<1e-10, Hodge H1=2",
        r11_qwz["chern_integer"] == 1
        and r11_qwz["quantization_error"] < 1e-10
        and r11_qwz["gauge_invariance_error"] < 1e-10
        and r11_qwz["wilson_action"] > 0.0
        and r11_qwz["hodge"]["harmonic_dim_h1"] == 2
        and r11_qwz["hodge"]["orthogonality_error"] < 1e-10,
        {k: r11_qwz[k] for k in ("chern_raw", "chern_integer", "quantization_error", "wilson_action")},
    )

    # Exact local U(1) random gauge invariance
    r11_gauge = td.triangulate_quantum(mode="qwz_torus", nk=8, mass_m=-1.0, random_gauge_seed=987654)
    max_curv_diff = max(
        abs(a - b)
        for a, b in zip(r11_qwz["triangle_berry_curvatures"], r11_gauge["triangle_berry_curvatures"])
    )
    assert_(
        "triangulate_quantum(qwz_torus random U(1) gauge): exact invariance of Chern, Wilson action & Berry curvatures",
        r11_gauge["random_gauge_applied"]
        and r11_gauge["chern_integer"] == r11_qwz["chern_integer"] == 1
        and abs(r11_gauge["chern_raw"] - r11_qwz["chern_raw"]) < 1e-10
        and abs(r11_gauge["wilson_action"] - r11_qwz["wilson_action"]) < 1e-10
        and max_curv_diff < 1e-10,
        {"max_curv_diff": max_curv_diff, "d_wilson": abs(r11_gauge["wilson_action"] - r11_qwz["wilson_action"])},
    )

    r11_triv = td.triangulate_quantum(mode="qwz_torus", nk=6, mass_m=3.0)
    assert_(
        "triangulate_quantum(qwz_torus trivial m=3.0): exact Chern=0 & quantization<1e-10",
        r11_triv["chern_integer"] == 0 and r11_triv["quantization_error"] < 1e-10,
        {k: r11_triv[k] for k in ("chern_raw", "chern_integer", "quantization_error")},
    )

    # Mode state_cloud: Bloch-sphere spherical octant pure density matrices
    # 3 octant corners: north pole (0,0), +x (pi/2, 0), +y (pi/2, pi/2) -> solid angle = pi/2 -> Berry phase = pi/4
    octant_rhos = [
        _bloch_pure_density(0.0, 0.0),
        _bloch_pure_density(math.pi / 2.0, 0.0),
        _bloch_pure_density(math.pi / 2.0, math.pi / 2.0),
    ]
    r11_oct = td.triangulate_quantum(mode="state_cloud", density_matrices=octant_rhos)
    assert_(
        "triangulate_quantum(state_cloud Bloch octant): pure triangle holonomy matches |Omega/2| = pi/4",
        r11_oct["complex"]["valid"]
        and r11_oct["complex"]["V"] == 3
        and r11_oct["complex"]["F"] == 1
        and abs(r11_oct["mean_purity"] - 1.0) < 1e-12
        and abs(abs(r11_oct["total_geometric_phase"]) - math.pi / 4.0) < 1e-6
        and r11_oct["forman_morse"]["inequalities_hold"]
        and r11_oct["gauge_invariance_error"] < 1e-10,
        {k: r11_oct[k] for k in ("total_geometric_phase", "mean_purity", "complex")},
    )

    # Mode state_cloud from Lindblad generator (open dissipative orbit)
    r11_lind = td.triangulate_quantum(
        mode="state_cloud",
        H=H_x,
        rho0=rho_plus,
        jumps=[_sigma_minus(0.5)],
        duration=3.0,
        n_steps=14,
    )
    assert_(
        "triangulate_quantum(state_cloud Lindblad orbit): valid MDS ManifestComplex, mixed purity, Forman Morse holds",
        r11_lind["complex"]["valid"]
        and r11_lind["n_input_states"] == 15
        and r11_lind["complex"]["V"] >= 4
        and r11_lind["mean_purity"] < 0.99
        and r11_lind["mean_von_neumann_entropy"] > 0.05
        and r11_lind["forman_morse"]["inequalities_hold"]
        and r11_lind["gauge_invariance_error"] < 1e-10
        and _has_loss_manifest(r11_lind["loss_manifest"]),
        {k: r11_lind[k] for k in ("complex", "mean_purity", "mean_von_neumann_entropy", "mds_variance_explained")},
    )

    # ---- 12. Op 12: fit_tail_models (ploke::criticality, ADR 0192) ---------------------------------
    rng_pl = random.Random(20261130)
    pl_samples = [1.0 * (1.0 - rng_pl.random()) ** (-1.0 / (2.2 - 1.0)) for _ in range(500)]
    r12_pl = td.fit_tail_models(pl_samples, min_tail_n=20, bootstrap_reps=60, seed=101, fixed_xmin=1.0)
    assert_(
        "fit_tail_models(Pareto alpha=2.2): recovers alpha, beats Exp via Vuong, verdict=POWER_LAW_CANDIDATE",
        _all_finite_json(r12_pl)
        and r12_pl["n_total"] == 500
        and r12_pl["n_tail"] == 500
        and abs(r12_pl["alpha"] - 2.2) < 0.25
        and r12_pl["alpha_se"] > 0.0
        and r12_pl["gof_p_value"] >= 0.10
        and r12_pl["vuong_pl_vs_exp"]["preferred"] == "power_law"
        and r12_pl["vuong_pl_vs_exp"]["R"] > 2.0
        and r12_pl["vuong_pl_vs_exp"]["p_value"] < 0.05
        and r12_pl["verdict"] == "POWER_LAW_CANDIDATE",
        {k: r12_pl[k] for k in ("alpha", "gof_p_value", "vuong_pl_vs_exp", "vuong_pl_vs_ln", "verdict")},
    )

    rng_exp = random.Random(20261131)
    exp_samples = [1.0 - math.log(max(1.0 - rng_exp.random(), 1e-12)) / 0.8 for _ in range(400)]
    r12_exp = td.fit_tail_models(exp_samples, min_tail_n=20, bootstrap_reps=50, seed=102, fixed_xmin=1.0)
    assert_(
        "fit_tail_models(shifted Exponential lambda=0.8): Exp beats PL via Vuong, verdict=NULL_PREFERRED",
        _all_finite_json(r12_exp)
        and abs(r12_exp["exp_lambda"] - 0.8) < 0.2
        and r12_exp["vuong_pl_vs_exp"]["preferred"] == "exponential"
        and r12_exp["vuong_pl_vs_exp"]["R"] < -2.0
        and r12_exp["vuong_pl_vs_exp"]["p_value"] < 0.05
        and r12_exp["verdict"] == "NULL_PREFERRED",
        {k: r12_exp[k] for k in ("exp_lambda", "vuong_pl_vs_exp", "verdict")},
    )

    rng_ln = random.Random(20261132)
    ln_samples = []
    while len(ln_samples) < 500:
        x = math.exp(2.0 + 0.6 * rng_ln.gauss(0.0, 1.0))
        if x >= 1.0:
            ln_samples.append(x)
    r12_ln = td.fit_tail_models(ln_samples, min_tail_n=20, bootstrap_reps=40, seed=103, fixed_xmin=1.0)
    assert_(
        "fit_tail_models(Lognormal null): LN beats PL via Vuong (R < -2, p < 0.05) & verdict=NULL_PREFERRED",
        _all_finite_json(r12_ln)
        and r12_ln["ln_ll"] > r12_ln["pl_ll"]
        and r12_ln["vuong_pl_vs_ln"]["preferred"] == "lognormal"
        and r12_ln["vuong_pl_vs_ln"]["R"] < -2.0
        and r12_ln["verdict"] == "NULL_PREFERRED",
        {k: r12_ln[k] for k in ("ln_mu", "ln_sigma", "vuong_pl_vs_ln", "vuong_tpl_vs_ln", "verdict")},
    )

    rng_tpl = random.Random(20261133)
    tpl_samples = []
    while len(tpl_samples) < 500:
        x = 1.0 * (1.0 - rng_tpl.random()) ** (-1.0 / (1.5 - 1.0))
        if rng_tpl.random() < math.exp(-0.05 * (x - 1.0)):
            tpl_samples.append(x)
    r12_tpl = td.fit_tail_models(tpl_samples, min_tail_n=20, bootstrap_reps=40, seed=104, fixed_xmin=1.0)
    assert_(
        "fit_tail_models(Truncated Power Law): Wilks deviance prefers TPL over PL, TPL beats Exp, verdict=TRUNCATED_CRITICAL_CANDIDATE",
        _all_finite_json(r12_tpl)
        and r12_tpl["tpl_ll"] > r12_tpl["pl_ll"]
        and r12_tpl["tpl_vs_pl_lr"] > 3.84
        and r12_tpl["tpl_vs_pl_p"] < 0.05
        and r12_tpl["tpl_lambda"] > 0.01
        and r12_tpl["vuong_tpl_vs_exp"]["preferred"] == "truncated_power_law"
        and r12_tpl["verdict"] == "TRUNCATED_CRITICAL_CANDIDATE",
        {k: r12_tpl[k] for k in ("tpl_alpha", "tpl_lambda", "tpl_vs_pl_lr", "tpl_vs_pl_p", "vuong_tpl_vs_exp", "vuong_tpl_vs_ln", "verdict")},
    )

    rng_mix = random.Random(20261134)
    mix_samples = [0.1 + 0.9 * rng_mix.random() for _ in range(100)] + [
        1.0 * (1.0 - rng_mix.random()) ** (-1.0 / (2.3 - 1.0)) for _ in range(300)
    ]
    r12_auto_a = td.fit_tail_models(mix_samples, min_tail_n=25, bootstrap_reps=30, seed=777)
    r12_auto_b = td.fit_tail_models(mix_samples, min_tail_n=25, bootstrap_reps=30, seed=777)
    assert_(
        "fit_tail_models(auto-xmin CSN): deterministic, selects valid tail & recovers alpha ~ 2.3",
        _all_finite_json(r12_auto_a)
        and r12_auto_a == r12_auto_b
        and r12_auto_a["xmin"] > 0.5
        and r12_auto_a["n_tail"] >= 25
        and abs(r12_auto_a["alpha"] - 2.3) < 0.45
        and all(
            k in r12_auto_a
            for k in (
                "vuong_pl_vs_exp",
                "vuong_pl_vs_ln",
                "vuong_tpl_vs_ln",
                "vuong_tpl_vs_exp",
                "tpl_vs_pl_lr",
                "tpl_vs_pl_p",
                "verdict",
            )
        ),
        {k: r12_auto_a[k] for k in ("xmin", "n_tail", "alpha", "gof_p_value", "verdict")},
    )

    # ---- 13. Op 13: estimate_mr_branching (ploke::criticality, ADR 0192) ---------------------------
    rng_mr1 = random.Random(3031)
    ar_sub = [0.0]
    for _ in range(3999):
        ar_sub.append(0.70 * ar_sub[-1] + rng_mr1.gauss(0.0, 1.0))
    r13_sub = td.estimate_mr_branching(ar_sub, k_min=1, k_max=12)
    assert_(
        "estimate_mr_branching(subcritical AR(1) m=0.70): recovers m_mr, R2>0.9, regime=subcritical",
        _all_finite_json(r13_sub)
        and abs(r13_sub["m_mr"] - 0.70) < 0.08
        and r13_sub["r2_fit"] > 0.90
        and r13_sub["regime_hint"] == "subcritical"
        and r13_sub["lags_used"] == 12
        and len(r13_sub["lag_slopes"]) == 12
        and r13_sub["ar1_kendall_bias"] < 0.0
        and r13_sub["safety_overstatement_ratio"] >= 1.0,
        {k: r13_sub[k] for k in ("m_mr", "r2_fit", "regime_hint", "ar1_kendall_bias", "safety_overstatement_ratio")},
    )

    rng_mr2 = random.Random(3032)
    ar_near = [0.0]
    for _ in range(249):
        ar_near.append(0.97 * ar_near[-1] + rng_mr2.gauss(0.0, 1.0))
    r13_near = td.estimate_mr_branching(ar_near, k_min=1, k_max=10)
    assert_(
        "estimate_mr_branching(short near-unit-root): exposes Huang Triple Bind safety_overstatement_ratio > 1.18",
        _all_finite_json(r13_near)
        and r13_near["m_mr"] > 0.88
        and r13_near["ar1_kendall_bias"] < -0.012
        and r13_near["biased_recovery_rate"] > r13_near["true_recovery_rate_est"]
        and r13_near["safety_overstatement_ratio"] > 1.18
        and r13_near["safety_overstatement_ratio"] > r13_sub["safety_overstatement_ratio"],
        {k: r13_near[k] for k in ("m_mr", "ar1_kendall_bias", "true_recovery_rate_est", "biased_recovery_rate", "safety_overstatement_ratio", "regime_hint")},
    )

    rng_mr3 = random.Random(3033)
    latent = [0.0]
    for _ in range(4999):
        latent.append(0.92 * latent[-1] + rng_mr3.gauss(0.0, 1.0))
    # Heavy additive observation noise (subsampling proxy) attenuates naive r_1 while leaving m_mr invariant
    obs_noisy = [v + rng_mr3.gauss(0.0, 3.0) for v in latent]
    r13_obs = td.estimate_mr_branching(obs_noisy, k_min=1, k_max=12)
    assert_(
        "estimate_mr_branching(noisy/subsampled m=0.92): m_mr stays near 0.92 while naive AR(1) collapses",
        _all_finite_json(r13_obs)
        and abs(r13_obs["m_mr"] - 0.92) < 0.08
        and r13_obs["m_naive_ar1"] < 0.65
        and r13_obs["m_mr"] > r13_obs["m_naive_ar1"] + 0.20
        and r13_obs["intercept_b"] < 0.70
        and r13_obs["regime_hint"] == "near_critical_candidate",
        {k: r13_obs[k] for k in ("m_mr", "m_naive_ar1", "intercept_b", "r2_fit", "regime_hint")},
    )

    rng_wn = random.Random(3034)
    white_noise = [rng_wn.gauss(0.0, 1.0) for _ in range(300)]
    r13_wn = td.estimate_mr_branching(white_noise, k_min=1, k_max=8)
    assert_(
        "estimate_mr_branching(white noise, k_max=8): finite report with regime_hint=indeterminate",
        _all_finite_json(r13_wn)
        and r13_wn["lags_used"] == 8
        and r13_wn["regime_hint"] == "indeterminate",
        {k: r13_wn[k] for k in ("m_mr", "intercept_b", "r2_fit", "regime_hint")},
    )

    # ---- 14. Op 14: simulate_counter_perturbation (ploke::criticality, ADR 0192) -------------------
    r14_locked = td.simulate_counter_perturbation(
        n_actors=24,
        power_asymmetry=2.0,
        coupling=1.0,
        counter_perturbation=0.10,
        damping=0.35,
        dt=0.05,
        steps=1000,
        burn_in=250,
        seed=20261130,
        return_series=False,
    )
    assert_(
        "simulate_counter_perturbation(high asymmetry, low eta): SUBCRITICAL_LOCKED_IN & compact default series",
        _all_finite_json(r14_locked)
        and r14_locked["regime_classification"] == "SUBCRITICAL_LOCKED_IN"
        and r14_locked["lock_in_fraction"] >= 0.85
        and r14_locked["mean_abs_order"] >= 0.65
        and r14_locked["basin_escape_rate"] < 0.02
        and r14_locked["effective_participation"] < 0.35
        and r14_locked["series_length"] == 1000
        and r14_locked["order_series"] == [],
        r14_locked,
    )

    r14_crit = td.simulate_counter_perturbation(
        n_actors=24,
        power_asymmetry=2.0,
        coupling=1.0,
        counter_perturbation=0.95,
        damping=0.35,
        dt=0.05,
        steps=1000,
        burn_in=250,
        seed=20261130,
        return_series=True,
    )
    assert_(
        "simulate_counter_perturbation(intermediate eta, return_series=True): NEAR_CRITICAL_RECONFIGURABLE & full series",
        _all_finite_json(r14_crit)
        and r14_crit["regime_classification"] == "NEAR_CRITICAL_RECONFIGURABLE"
        and r14_crit["susceptibility_fd"] > 2.0 * r14_locked["susceptibility_fd"]
        and r14_crit["repertoire_entropy"] > r14_locked["repertoire_entropy"] + 0.5
        and len(r14_crit["order_series"]) == 1000
        and r14_crit["series_length"] == 1000,
        {k: r14_crit[k] for k in ("regime_classification", "susceptibility_fd", "repertoire_entropy", "mean_abs_order", "series_length")},
    )

    r14_turb = td.simulate_counter_perturbation(
        n_actors=24,
        power_asymmetry=2.0,
        coupling=1.0,
        counter_perturbation=3.00,
        damping=0.35,
        dt=0.05,
        steps=1000,
        burn_in=250,
        seed=20261130,
        return_series=False,
    )
    assert_(
        "simulate_counter_perturbation(high eta=3.0): SUPERCRITICAL_TURBULENT & low lock-in",
        _all_finite_json(r14_turb)
        and r14_turb["regime_classification"] == "SUPERCRITICAL_TURBULENT"
        and r14_turb["mean_abs_order"] < 0.28
        and r14_turb["lock_in_fraction"] < 0.10
        and r14_turb["order_series"] == [],
        r14_turb,
    )

    r14_sym = td.simulate_counter_perturbation(
        n_actors=24,
        power_asymmetry=0.0,
        counter_perturbation=0.10,
        steps=300,
        burn_in=100,
        seed=99,
    )
    r14_sym2 = td.simulate_counter_perturbation(
        n_actors=24,
        power_asymmetry=0.0,
        counter_perturbation=0.10,
        steps=300,
        burn_in=100,
        seed=99,
    )
    assert_(
        "simulate_counter_perturbation(alpha=0): exact effective_participation=1.0 & bitwise determinism",
        _all_finite_json(r14_sym)
        and r14_sym == r14_sym2
        and abs(r14_sym["effective_participation"] - 1.0) < 1e-12
        and r14_sym["effective_participation"] > r14_locked["effective_participation"],
        {"sym_ep": r14_sym["effective_participation"], "asym_ep": r14_locked["effective_participation"]},
    )

    # ---- 15. Op 15: analyze_supra_laplacian (ploke::multilayer, ADR 0192) --------------------------
    K8 = _complete_adj(8, 1.0)
    C8 = _cycle_adj(8, 1.0)
    r15_low = td.analyze_supra_laplacian(
        8,
        [K8, C8],
        layer_names=["person-person", "community-person"],
        interlayer_coupling=0.05,
    )
    assert_(
        "analyze_supra_laplacian(2-layer K8+C8, p=0.05): exact Radicchi-Arenas lambda2=2p, DECOUPLED_FRAGMENTED",
        _all_finite_json(r15_low)
        and abs(r15_low["fiedler_lambda2"] - 0.10) < 1e-9
        and r15_low["regime"] == "DECOUPLED_FRAGMENTED"
        and r15_low["layer_participation_entropy"] > 0.95
        and r15_low["p_critical_est"] > 0.5
        and abs(r15_low["max_dlambda2_dp"] - 2.0) < 0.05
        and len(r15_low["coupling_grid"]) == len(r15_low["fiedler_curve"]) > 10,
        {k: r15_low[k] for k in ("fiedler_lambda2", "regime", "layer_participation_entropy", "p_critical_est", "max_dlambda2_dp")},
    )

    r15_hi = td.analyze_supra_laplacian(8, [K8, C8], interlayer_coupling=100.0)
    # Mean aggregate Laplacian L_bar = 0.5*(L(K8) + L(C8)); lambda2(K8)=8, lambda2(C8)=2-sqrt(2) => lambda2(L_bar)=5-sqrt(2)/2 ~= 4.2929
    # Exact 2nd-order correction at p=100 is O((8 - 0.586)^2 / (8*100)) ~= 0.069
    expected_agg_l2 = 0.5 * (8.0 + (2.0 - math.sqrt(2.0)))
    assert_(
        "analyze_supra_laplacian(2-layer K8+C8, p=100): RIGIDLY_SYNCHRONIZED & converges from below to lambda2(L_bar)",
        _all_finite_json(r15_hi)
        and r15_hi["regime"] == "RIGIDLY_SYNCHRONIZED"
        and r15_hi["fiedler_lambda2"] <= expected_agg_l2 + 1e-9
        and abs(r15_hi["fiedler_lambda2"] - expected_agg_l2) < 0.10
        and r15_hi["fiedler_lambda2"] > r15_low["fiedler_lambda2"]
        and r15_hi["diffusion_susceptibility"] < r15_low["diffusion_susceptibility"],
        {k: r15_hi[k] for k in ("fiedler_lambda2", "regime", "diffusion_susceptibility")},
    )

    custom_sweep = [0.0, 0.2, 0.5, 1.0, 2.0, 5.0, 10.0]
    r15_sw = td.analyze_supra_laplacian(
        8,
        [K8, C8],
        interlayer_coupling=r15_low["p_critical_est"],
        coupling_sweep=custom_sweep,
    )
    monotone_l2 = all(
        r15_sw["fiedler_curve"][i + 1] >= r15_sw["fiedler_curve"][i] - 1e-12
        for i in range(len(custom_sweep) - 1)
    )
    assert_(
        "analyze_supra_laplacian(custom sweep at p*): exact grid length, monotone Fiedler curve & NEAR_CRITICAL_COUPLED",
        _all_finite_json(r15_sw)
        and r15_sw["coupling_grid"] == custom_sweep
        and len(r15_sw["fiedler_curve"]) == len(custom_sweep)
        and r15_sw["fiedler_curve"][0] < 1e-12
        and monotone_l2
        and r15_sw["eigenvalues_low"][0] < 1e-10
        and r15_sw["regime"] == "NEAR_CRITICAL_COUPLED",
        {k: r15_sw[k] for k in ("regime", "fiedler_curve", "eigenvalues_low")},
    )

    r15_3l = td.analyze_supra_laplacian(6, [_complete_adj(6), _cycle_adj(6), _cycle_adj(6)], interlayer_coupling=0.05)
    assert_(
        "analyze_supra_laplacian(3-layer multiplex): exact interlayer slope L/(L-1)=1.5 & valid spectral gap ratio",
        _all_finite_json(r15_3l)
        and abs(r15_3l["max_dlambda2_dp"] - 1.5) < 0.05
        and 0.0 < r15_3l["spectral_gap_ratio"] <= 1.0
        and r15_3l["diffusion_susceptibility"] > 0.0,
        {k: r15_3l[k] for k in ("max_dlambda2_dp", "spectral_gap_ratio", "diffusion_susceptibility", "p_critical_est")},
    )

    # ---- 16. Op 16: analyze_multilayer_percolation (ploke::multilayer, ADR 0192) -------------------
    r16_full = td.analyze_multilayer_percolation(
        6,
        [_complete_adj(6), _complete_adj(6)],
        layer_names=["L0", "L1"],
        n_thresholds=11,
        max_bridge_candidates=5,
    )
    assert_(
        "analyze_multilayer_percolation(connected K6+K6): GMCC=1, 1 MCC, inclusion=1, no missing bridges",
        _all_finite_json(r16_full)
        and abs(r16_full["gmcc_fraction"] - 1.0) < 1e-12
        and abs(r16_full["mean_layer_gcc_fraction"] - 1.0) < 1e-12
        and r16_full["n_mutually_connected_components"] == 1
        and abs(r16_full["inclusion_accessibility_index"] - 1.0) < 1e-12
        and r16_full["top_bridges"] == []
        and len(r16_full["threshold_grid"]) == 11
        and abs(r16_full["gmcc_curve"][0] - 1.0) < 1e-12
        and abs(r16_full["gmcc_curve"][-1] - (1.0 / 6.0)) < 1e-12,
        r16_full,
    )

    # Layer 0 split into two K4 cliques {0..3} and {4..7}; Layer 1 is full K8 -> Buldyrev shattering
    split_l0 = [[0.0] * 8 for _ in range(8)]
    for clique in (range(0, 4), range(4, 8)):
        for u in clique:
            for v in clique:
                if u != v:
                    split_l0[u][v] = 1.0
    r16_split = td.analyze_multilayer_percolation(8, [split_l0, K8], n_thresholds=15, max_bridge_candidates=5)
    assert_(
        "analyze_multilayer_percolation(interdependent split): GMCC=0.5, 2 MCCs, top bridge in layer 0 restores +0.5 GMCC",
        _all_finite_json(r16_split)
        and abs(r16_split["gmcc_fraction"] - 0.5) < 1e-12
        and abs(r16_split["mean_layer_gcc_fraction"] - 0.75) < 1e-12
        and r16_split["n_mutually_connected_components"] == 2
        and abs(r16_split["percolation_susceptibility"] - 4.0) < 1e-12
        and len(r16_split["top_bridges"]) == 1
        and r16_split["top_bridges"][0]["layer"] == 0
        and abs(r16_split["top_bridges"][0]["delta_gmcc"] - 0.5) < 1e-12
        and r16_split["top_bridges"][0]["delta_inclusion_index"] > 0.3,
        r16_split,
    )

    # Weighted bridge at w=0.5 between two K4 cliques in both layers -> threshold drop at theta=0.5
    weighted_layer = [row[:] for row in split_l0]
    weighted_layer[3][4] = 0.5
    weighted_layer[4][3] = 0.5
    r16_w = td.analyze_multilayer_percolation(8, [weighted_layer, weighted_layer], n_thresholds=21, max_bridge_candidates=5)
    assert_(
        "analyze_multilayer_percolation(weighted bridge w=0.5): critical_threshold_est ~ 0.5 & GMCC drops 1.0 -> 0.5",
        _all_finite_json(r16_w)
        and abs(r16_w["gmcc_fraction"] - 1.0) < 1e-12
        and len(r16_w["threshold_grid"]) == 21
        and len(r16_w["gmcc_curve"]) == 21
        and len(r16_w["susceptibility_curve"]) == 21
        and abs(r16_w["critical_threshold_est"] - 0.5) <= 0.06
        and abs(r16_w["gmcc_curve"][0] - 1.0) < 1e-12
        and abs(r16_w["gmcc_curve"][10] - 0.5) < 1e-12,
        {k: r16_w[k] for k in ("critical_threshold_est", "gmcc_curve")},
    )

    # Three disjoint pairs in Layer 0, full K6 in Layer 1 -> multiple candidate bridges capped by max_bridge_candidates=2
    pairs_l0 = [[0.0] * 6 for _ in range(6)]
    for u, v in ((0, 1), (2, 3), (4, 5)):
        pairs_l0[u][v] = pairs_l0[v][u] = 1.0
    r16_cap = td.analyze_multilayer_percolation(6, [pairs_l0, _complete_adj(6)], n_thresholds=9, max_bridge_candidates=2)
    assert_(
        "analyze_multilayer_percolation(max_bridge_candidates=2): respects cap & sorts bridges descending",
        _all_finite_json(r16_cap)
        and r16_cap["n_mutually_connected_components"] == 3
        and len(r16_cap["top_bridges"]) == 2
        and r16_cap["top_bridges"][0]["delta_gmcc"] >= r16_cap["top_bridges"][1]["delta_gmcc"]
        and r16_cap["top_bridges"][0]["delta_gmcc"] > 0.3,
        r16_cap["top_bridges"],
    )

    # ---- 17. Op 17: analyze_relational_diversity_inclusion (ploke::multilayer, ADR 0192) -----------
    r17_k6 = td.analyze_relational_diversity_inclusion(_complete_adj(6, 1.0), [0, 0, 1, 1, 2, 2])
    assert_(
        "analyze_relational_diversity_inclusion(balanced 3-group K6): exact Hill=3, Rao=2/3, Forman=+6",
        _all_finite_json(r17_k6)
        and abs(r17_k6["hill_d0_richness"] - 3.0) < 1e-12
        and abs(r17_k6["hill_d1_shannon"] - 3.0) < 1e-12
        and abs(r17_k6["hill_d2_simpson"] - 3.0) < 1e-12
        and abs(r17_k6["rao_quadratic_entropy"] - (2.0 / 3.0)) < 1e-12
        and abs(r17_k6["mean_forman_ricci"] - 6.0) < 1e-12
        and abs(r17_k6["min_forman_ricci"] - 6.0) < 1e-12
        and r17_k6["negative_curvature_fraction"] == 0.0
        and abs(r17_k6["exposure_index"] + r17_k6["isolation_index"] - 1.0) < 1e-12
        and r17_k6["inclusion_diversity_balance"] > 0.75,
        r17_k6,
    )

    # Segregated barbell: two K4 cliques with single bridge (3,4) -> F(3,4) = 4 - 4 - 4 + 0 = -4.0
    barbell = [row[:] for row in split_l0]
    barbell[3][4] = barbell[4][3] = 1.0
    r17_bar = td.analyze_relational_diversity_inclusion(barbell, [0, 0, 0, 0, 1, 1, 1, 1])
    assert_(
        "analyze_relational_diversity_inclusion(segregated barbell): exact bridge Forman=-4, high isolation, low balance",
        _all_finite_json(r17_bar)
        and abs(r17_bar["min_forman_ricci"] + 4.0) < 1e-12
        and r17_bar["negative_curvature_fraction"] > 0.0
        and r17_bar["isolation_index"] > 0.85
        and r17_bar["cross_group_bridging_ratio"] < 0.15
        and r17_bar["inclusion_diversity_balance"] < 0.45,
        r17_bar,
    )

    r17_dissim = td.analyze_relational_diversity_inclusion(
        barbell,
        [0, 0, 0, 0, 1, 1, 1, 1],
        functional_dissimilarity=[[0.0, 0.5], [0.5, 0.0]],
    )
    assert_(
        "analyze_relational_diversity_inclusion(custom functional_dissimilarity): scales Rao Q exactly by 0.5",
        _all_finite_json(r17_dissim)
        and abs(r17_dissim["rao_quadratic_entropy"] - 0.5 * r17_bar["rao_quadratic_entropy"]) < 1e-12,
        {"default_rao": r17_bar["rao_quadratic_entropy"], "scaled_rao": r17_dissim["rao_quadratic_entropy"]},
    )

    weak_barbell = [row[:] for row in split_l0]
    weak_barbell[3][4] = weak_barbell[4][3] = 0.2
    r17_weak = td.analyze_relational_diversity_inclusion(weak_barbell, [0, 0, 0, 0, 1, 1, 1, 1])
    assert_(
        "analyze_relational_diversity_inclusion(weakened bridge): deeper negative Forman-Ricci bottleneck & lower bridging",
        _all_finite_json(r17_weak)
        and r17_weak["min_forman_ricci"] < r17_bar["min_forman_ricci"]
        and r17_weak["cross_group_bridging_ratio"] < r17_bar["cross_group_bridging_ratio"],
        {"weak_min_f": r17_weak["min_forman_ricci"], "unit_min_f": r17_bar["min_forman_ricci"]},
    )

    # ---- 18. Op 18: analyze_spatial_gis_field (ploke::multilayer, ADR 0192) ------------------------
    # 4x4 geodesic grid over Tokyo (35.6..35.9 N, 139.6..139.9 E)
    gis_clustered = []
    gis_checker = []
    gis_const = []
    for r_idx in range(4):
        for c_idx in range(4):
            lat = 35.6 + 0.1 * r_idx
            lon = 139.6 + 0.1 * c_idx
            gis_clustered.append({"lat_deg": lat, "lon_deg": lon, "value": 10.0 if r_idx >= 2 else 0.0})
            gis_checker.append({"lat_deg": lat, "lon_deg": lon, "value": 10.0 if (r_idx + c_idx) % 2 == 0 else 0.0})
            gis_const.append({"lat_deg": lat, "lon_deg": lon, "value": 5.0})

    r18_cl = td.analyze_spatial_gis_field(gis_clustered, k_nearest=4, idw_power=1.0)
    assert_(
        "analyze_spatial_gis_field(clustered North-South grid): strong Moran's I>0.5, z>2.5, p<0.02 & Gi* hotspots/coldspots",
        _all_finite_json(r18_cl)
        and r18_cl["n_units"] == 16
        and r18_cl["morans_i"] > 0.5
        and abs(r18_cl["morans_i_expected"] + (1.0 / 15.0)) < 1e-12
        and r18_cl["morans_i_variance"] > 0.0
        and r18_cl["morans_i_z"] > 2.5
        and r18_cl["morans_i_p_two_sided"] < 0.02
        and r18_cl["n_hotspots_p05"] >= 2
        and r18_cl["n_coldspots_p05"] >= 2
        and len(r18_cl["getis_ord_gi_star_z"]) == 16
        and len(r18_cl["local_moran_i"]) == 16,
        {k: r18_cl[k] for k in ("morans_i", "morans_i_z", "morans_i_p_two_sided", "n_hotspots_p05", "n_coldspots_p05")},
    )

    r18_chk = td.analyze_spatial_gis_field(gis_checker, k_nearest=4, idw_power=1.0)
    assert_(
        "analyze_spatial_gis_field(checkerboard): negative spatial autocorrelation (Moran's I < E[I], z < -1.5)",
        _all_finite_json(r18_chk)
        and r18_chk["morans_i"] < r18_chk["morans_i_expected"]
        and r18_chk["morans_i_z"] < -1.5,
        {k: r18_chk[k] for k in ("morans_i", "morans_i_expected", "morans_i_z", "morans_i_p_two_sided")},
    )

    # Spatial-relational divergence: local rook adjacency vs opposite-corner inverted adjacency
    local_rel = [[0.0] * 16 for _ in range(16)]
    nonlocal_rel = [[0.0] * 16 for _ in range(16)]
    for i in range(16):
        ri, ci = divmod(i, 4)
        for j in range(16):
            rj, cj = divmod(j, 4)
            if abs(ri - rj) + abs(ci - cj) == 1:
                local_rel[i][j] = 1.0
        opp = (3 - ri) * 4 + (3 - ci)
        if opp != i:
            nonlocal_rel[i][opp] = 1.0
    r18_loc = td.analyze_spatial_gis_field(gis_clustered, k_nearest=4, idw_power=1.0, relational_adj=local_rel)
    r18_nonloc = td.analyze_spatial_gis_field(gis_clustered, k_nearest=4, idw_power=1.0, relational_adj=nonlocal_rel)
    assert_(
        "analyze_spatial_gis_field(relational_adj): non-local relational ties yield much larger spatial-relational divergence",
        _all_finite_json(r18_loc)
        and _all_finite_json(r18_nonloc)
        and r18_nonloc["spatial_relational_divergence"] > r18_loc["spatial_relational_divergence"] + 0.4,
        {"local_div": r18_loc["spatial_relational_divergence"], "nonlocal_div": r18_nonloc["spatial_relational_divergence"]},
    )

    r18_zero = td.analyze_spatial_gis_field(gis_const, k_nearest=4, idw_power=1.0)
    assert_(
        "analyze_spatial_gis_field(zero-variance constant field): finite NaN-free null inference (I=0, z=0, p=1)",
        _all_finite_json(r18_zero)
        and r18_zero["morans_i"] == 0.0
        and r18_zero["morans_i_z"] == 0.0
        and r18_zero["morans_i_p_two_sided"] == 1.0
        and r18_zero["n_hotspots_p05"] == 0
        and r18_zero["n_coldspots_p05"] == 0,
        r18_zero,
    )

    # ---- 19. Error Handling & Robustness Checks ----------------------------------------------------
    def _refuses(fn) -> bool:
        try:
            fn()
            return False
        except EngineError:
            return True

    assert_(
        "engine refuses unknown operation cleanly with EngineError",
        _refuses(lambda: td.ask("nonexistent_operation_xyz")),
    )

    # Raw malformed JSON check directly against engine binary
    args, _ = td.ENGINE._args()
    bad_raw = subprocess.run(args, input=b"{not valid json!!", capture_output=True, timeout=60)
    bad_parsed = json.loads(bad_raw.stdout.decode("utf-8", errors="replace"))
    assert_(
        "engine binary returns ok=False on malformed raw JSON without crashing",
        bad_raw.returncode == 0 and bad_parsed.get("ok") is False and isinstance(bad_parsed.get("error"), str),
        bad_parsed,
    )

    # --serve multi-request line protocol check
    serve_input = (
        json.dumps({"id": "req-1", "op": "conley_morse", "edges": [[0, 0]], "n_cells": 1}) + "\n"
        + json.dumps({"id": "req-2", "op": "bad_op"}) + "\n"
    ).encode("utf-8")
    serve_raw = subprocess.run([*args, "--serve"], input=serve_input, capture_output=True, timeout=60)
    serve_lines = [json.loads(line) for line in serve_raw.stdout.decode("utf-8").splitlines() if line.strip()]
    assert_(
        "engine --serve handles consecutive valid + error JSON requests preserving request id",
        serve_raw.returncode == 0
        and len(serve_lines) == 2
        and serve_lines[0].get("id") == "req-1"
        and serve_lines[0].get("ok") is True
        and serve_lines[1].get("id") == "req-2"
        and serve_lines[1].get("ok") is False,
        serve_lines,
    )

    refused_nan_H = _refuses(lambda: td.opalg_diagnose(rho_gibbs, [[float("nan"), 0.0], [0.0, 1.0]]))
    refused_non_herm = _refuses(lambda: td.opalg_diagnose(rho_gibbs, [[1.0, 2.0], [0.0, -1.0]]))
    refused_bad_trace = _refuses(lambda: td.opalg_diagnose([[0.9, 0.0], [0.0, 0.9]], H_z))
    refused_bad_markov = _refuses(lambda: td.lift_markov_wstar([[0.8, 0.5], [0.5, 0.5]], gamma=0.0))
    refused_bad_gamma = _refuses(lambda: td.lift_markov_wstar([[0.5, 0.5], [0.5, 0.5]], gamma=1.5))
    assert_(
        "opalg_diagnose & lift_markov_wstar refuse NaN, non-Hermitian H, bad trace, non-stochastic P, gamma>1",
        refused_nan_H and refused_non_herm and refused_bad_trace and refused_bad_markov and refused_bad_gamma,
        {
            "nan_H": refused_nan_H,
            "non_herm": refused_non_herm,
            "bad_trace": refused_bad_trace,
            "bad_markov": refused_bad_markov,
            "bad_gamma": refused_bad_gamma,
        },
    )

    refused_nan_rips = _refuses(lambda: td.rips_persistence(points=[[0.0, float("nan")], [1.0, 0.0]]))
    refused_bad_braid = _refuses(lambda: td.analyze_braid(n_strands=3, artin_word=[5]))
    refused_nan_tri = _refuses(lambda: td.triangulate_classical([[0.0, 0.0], [float("inf"), 1.0], [0.0, 1.0]]))
    refused_bad_mode = _refuses(lambda: td.triangulate_quantum(mode="invalid_mode"))
    assert_(
        "rips_persistence, analyze_braid, triangulate_classical & triangulate_quantum refuse NaN/Inf/bad args",
        refused_nan_rips and refused_bad_braid and refused_nan_tri and refused_bad_mode,
        {
            "nan_rips": refused_nan_rips,
            "bad_braid": refused_bad_braid,
            "nan_tri": refused_nan_tri,
            "bad_mode": refused_bad_mode,
        },
    )

    refused_nan_tail = _refuses(lambda: td.fit_tail_models([1.0, float("nan"), 2.0], bootstrap_reps=0))
    refused_bad_mintail = _refuses(lambda: td.fit_tail_models([1.0, 2.0, 3.0], min_tail_n=1, bootstrap_reps=0))
    refused_nan_mr = _refuses(lambda: td.estimate_mr_branching([1.0, float("inf"), 2.0, 3.0, 4.0, 5.0]))
    refused_bad_lags = _refuses(lambda: td.estimate_mr_branching([1.0] * 10, k_min=5, k_max=2))
    refused_bad_cp = _refuses(lambda: td.simulate_counter_perturbation(n_actors=1, dt=0.05))
    refused_bad_dt = _refuses(lambda: td.simulate_counter_perturbation(n_actors=8, dt=0.0))
    assert_(
        "ploke::criticality ops refuse NaN/Inf, min_tail_n<2, k_max<k_min, n_actors<2 & dt<=0",
        refused_nan_tail
        and refused_bad_mintail
        and refused_nan_mr
        and refused_bad_lags
        and refused_bad_cp
        and refused_bad_dt,
        {
            "nan_tail": refused_nan_tail,
            "bad_mintail": refused_bad_mintail,
            "nan_mr": refused_nan_mr,
            "bad_lags": refused_bad_lags,
            "bad_cp": refused_bad_cp,
            "bad_dt": refused_bad_dt,
        },
    )

    refused_bad_supra_shape = _refuses(lambda: td.analyze_supra_laplacian(3, [[[0.0, 1.0], [1.0, 0.0]]]))
    refused_neg_coupling = _refuses(lambda: td.analyze_supra_laplacian(2, [_complete_adj(2)], interlayer_coupling=-0.5))
    refused_nan_perc = _refuses(lambda: td.analyze_multilayer_percolation(2, [[[0.0, float("nan")], [1.0, 0.0]]]))
    refused_bad_thr = _refuses(lambda: td.analyze_multilayer_percolation(2, [_complete_adj(2)], n_thresholds=1))
    assert_(
        "analyze_supra_laplacian & analyze_multilayer_percolation refuse shape mismatch, negative coupling, NaN & n_thresholds<2",
        refused_bad_supra_shape and refused_neg_coupling and refused_nan_perc and refused_bad_thr,
        {
            "bad_shape": refused_bad_supra_shape,
            "neg_coupling": refused_neg_coupling,
            "nan_perc": refused_nan_perc,
            "bad_thr": refused_bad_thr,
        },
    )

    refused_div_len = _refuses(lambda: td.analyze_relational_diversity_inclusion(_complete_adj(3), [0, 1]))
    refused_div_nonsq = _refuses(lambda: td.analyze_relational_diversity_inclusion([[0.0, 1.0]], [0]))
    refused_gis_nan = _refuses(lambda: td.analyze_spatial_gis_field([{"lat_deg": 35.6, "lon_deg": float("nan"), "value": 1.0}]))
    refused_gis_k = _refuses(lambda: td.analyze_spatial_gis_field(gis_const[:4], k_nearest=0))
    refused_gis_rel = _refuses(lambda: td.analyze_spatial_gis_field(gis_const[:4], relational_adj=_complete_adj(2)))
    assert_(
        "analyze_relational_diversity_inclusion & analyze_spatial_gis_field refuse mismatched shapes, NaN & k_nearest<1",
        refused_div_len and refused_div_nonsq and refused_gis_nan and refused_gis_k and refused_gis_rel,
        {
            "div_len": refused_div_len,
            "div_nonsq": refused_div_nonsq,
            "gis_nan": refused_gis_nan,
            "gis_k": refused_gis_k,
            "gis_rel": refused_gis_rel,
        },
    )

    print(
        json.dumps(
            {
                "kind": "summary",
                "passed": PASSED,
                "failed": FAILED,
                "total": PASSED + FAILED,
                "binary": str(td.ENGINE.program),
            },
            ensure_ascii=False,
        ),
        flush=True,
    )
    if FAILURES:
        for item in FAILURES:
            print(f"FAILURE: {item}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
