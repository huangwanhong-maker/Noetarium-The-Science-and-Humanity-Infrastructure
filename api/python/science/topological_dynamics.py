"""Topological Dynamics, Operator-Algebraic Systems, Statistical Criticality &
Multilayer Relational Topology (ADR 0191, ADR 0192).

Drives the pure C++20 `foundations/ploke` engine
(`api/cpp/engines/topological-dynamics/main.cpp` wrapping
`api/cpp/science/topological_dynamics.hpp`) through `science.engines.Engine`.

Exposes all 18 compiled operations across `ploke::opalg`, `ploke::topalg`,
`ploke::topologize`, `ploke::triangulate`, `ploke::criticality`, and
`ploke::multilayer`:
  1. `opalg_diagnose`                      — C*-norm/identity, exact GNS, Von Neumann center, Tomita–Takesaki KMS, Lindblad W*
  2. `lift_markov_wstar`                   — Classical-to-W* Koopman–Perron–Frobenius CPTP lift & center structure
  3. `rips_persistence`                    — Takens / Euclidean / metric Vietoris–Rips Z/2 persistence & diagram distances
  4. `conley_morse`                        — Discrete Conley index & Morse poset decomposition
  5. `analyze_braid`                       — Planar trajectory / Artin braid analysis + U_q(sl_2) & unitary A_{k-1} Temperley–Lieb
  6. `chern_and_bott`                      — Momentum-space FHS Chern number & real-space disordered Loring–Hastings Bott index
  7. `topologicalize_classical`            — End-to-end classical topologicalization functor
  8. `topologicalize_quantum`              — End-to-end quantum topologicalization functor
  9. `verify_invariance`                   — Paired classical topologicalization & topological invariance verification
 10. `triangulate_classical`               — 2D Delaunay/alpha ManifestComplex + Forman Morse + Hodge + U(1) gauge
 11. `triangulate_quantum`                 — QWZ/band torus T^2 or open quantum state-cloud MDS ManifestComplex triangulation
 12. `fit_tail_models`                     — CSN (2009) tail-scaling MLE, KS bootstrap, Exp/LN/TPL competitors & Vuong (1989) tests
 13. `estimate_mr_branching`               — Wilting–Priesemann (2018) MR branching ratio & Huang Triple Bind diagnostic
 14. `simulate_counter_perturbation`       — Coupled asymmetric counter-perturbation network SDE phase analysis
 15. `analyze_supra_laplacian`             — Radicchi–Arenas multilayer supra-Laplacian spectral transition & coupling regime
 16. `analyze_multilayer_percolation`      — Buldyrev–Baxter GMCC percolation & inclusion barrier-removal bridge ranking
 17. `analyze_relational_diversity_inclusion` — Hill/Rao functional diversity, exposure/isolation & Augmented Forman–Ricci curvature
 18. `analyze_spatial_gis_field`           — Cliff–Ord Moran's I, LISA, Ord–Getis Gi* geodesic GIS & spatial-relational divergence
"""

from __future__ import annotations

import math
from typing import Any, Mapping, Sequence

from .engines import ROOT, Engine, EngineError  # noqa: F401

ENGINE = Engine(
    "api/topological-dynamics",
    source=ROOT / "api" / "cpp" / "engines" / "topological-dynamics" / "main.cpp",
    env="NOETARIUM_TOPOLOGICAL_DYNAMICS_ENGINE",
)


def build(force: bool = False, log=print) -> bool:
    """Compile the C++20 `api/topological-dynamics` engine if stale; returns True when ready."""
    return ENGINE.build(force=force, log=log)


def ask(op: str, **kwargs: Any) -> dict[str, Any]:
    """Send one JSON request `{op, ...}` to the compiled C++20 topological-dynamics engine."""
    if not ENGINE.program.exists() or not ENGINE.status().get("current", False):
        if not build(log=lambda *_: None):
            raise EngineError("the engine api/topological-dynamics could not be built")
    return ENGINE.ask(op, **kwargs)


def encode_complex_matrix(matrix: Any) -> dict[str, Any]:
    """Normalize a complex/real 2D matrix (list, numpy array, or `{re, im}` dict) into `{re, im}`."""
    if isinstance(matrix, Mapping):
        return dict(matrix)
    raw = matrix.tolist() if hasattr(matrix, "tolist") else matrix
    if not isinstance(raw, (list, tuple)):
        return raw  # Let C++ reject invalid types cleanly
    re_rows: list[list[Any]] = []
    im_rows: list[list[Any]] = []
    for row in raw:
        if not isinstance(row, (list, tuple)):
            return raw
        re_row: list[Any] = []
        im_row: list[Any] = []
        for entry in row:
            if isinstance(entry, complex):
                re_row.append(float(entry.real))
                im_row.append(float(entry.imag))
            elif isinstance(entry, (int, float)):
                re_row.append(float(entry))
                im_row.append(0.0)
            else:
                re_row.append(entry)
                im_row.append(0.0)
        re_rows.append(re_row)
        im_rows.append(im_row)
    return {"re": re_rows, "im": im_rows}


def encode_complex_vector(vec: Any) -> Any:
    """Normalize a complex/real 1D vector into `{re, im}` (preserving mappings and `[re, im]` pairs)."""
    if isinstance(vec, Mapping):
        return dict(vec)
    raw = vec.tolist() if hasattr(vec, "tolist") else vec
    if not isinstance(raw, (list, tuple)):
        return raw
    if not raw:
        return {"re": [], "im": []}
    if isinstance(raw[0], (list, tuple, Mapping)):
        return [list(el) if isinstance(el, tuple) else el for el in raw]
    re_vals: list[Any] = []
    im_vals: list[Any] = []
    for entry in raw:
        if isinstance(entry, complex):
            re_vals.append(float(entry.real))
            im_vals.append(float(entry.imag))
        elif isinstance(entry, (int, float)):
            re_vals.append(float(entry))
            im_vals.append(0.0)
        else:
            re_vals.append(entry)
            im_vals.append(0.0)
    return {"re": re_vals, "im": im_vals}


def _encode_band_torus(bt: Mapping[str, Any]) -> dict[str, Any]:
    out = dict(bt)
    if "hamiltonians" in out and out["hamiltonians"] is not None:
        out["hamiltonians"] = [encode_complex_matrix(h) for h in out["hamiltonians"]]
    if "projectors" in out and out["projectors"] is not None:
        out["projectors"] = [encode_complex_matrix(p) for p in out["projectors"]]
    if "occupied_frames" in out and out["occupied_frames"] is not None:
        out["occupied_frames"] = [
            [encode_complex_vector(st) for st in frame] for frame in out["occupied_frames"]
        ]
    return out


def _encode_bott_lattice(bl: Mapping[str, Any]) -> dict[str, Any]:
    out = dict(bl)
    if "occupied_projector" in out and out["occupied_projector"] is not None:
        out["occupied_projector"] = encode_complex_matrix(out["occupied_projector"])
    if "occupied_basis" in out and out["occupied_basis"] is not None:
        out["occupied_basis"] = [encode_complex_vector(st) for st in out["occupied_basis"]]
    return out


# ============================================================================
# 1. opalg_diagnose
# ============================================================================

def opalg_diagnose(
    rho: Any,
    H: Any,
    *,
    generators: Sequence[Any] | None = None,
    observables: Sequence[Any] | None = None,
    jumps: Sequence[Any] | None = None,
    beta: float = 1.0,
    t: float = 1.0,
    A: Any | None = None,
    B: Any | None = None,
    tolerance: float = 1e-9,
    faithfulness_tol: float = 1e-12,
) -> dict[str, Any]:
    """Run C*-norm/identity, exact GNS, Von Neumann center, Tomita–Takesaki KMS, and optional Lindblad W* diagnostics."""
    payload: dict[str, Any] = {
        "rho": encode_complex_matrix(rho),
        "H": encode_complex_matrix(H),
        "beta": float(beta),
        "t": float(t),
        "tolerance": float(tolerance),
        "faithfulness_tol": float(faithfulness_tol),
    }
    if generators is not None:
        payload["generators"] = [encode_complex_matrix(g) for g in generators]
    if observables is not None:
        payload["observables"] = [encode_complex_matrix(o) for o in observables]
    if jumps is not None:
        payload["jumps"] = [encode_complex_matrix(j) for j in jumps]
    if A is not None:
        payload["A"] = encode_complex_matrix(A)
    if B is not None:
        payload["B"] = encode_complex_matrix(B)
    return ask("opalg_diagnose", **payload)


# ============================================================================
# 2. lift_markov_wstar
# ============================================================================

def lift_markov_wstar(
    P: Sequence[Sequence[float]],
    *,
    gamma: float = 0.0,
    beta: float = 1.0,
    H_mix: Any | None = None,
    tolerance: float = 1e-10,
) -> dict[str, Any]:
    """Lift a row-stochastic Markov transition matrix `P` into a CPTP W* channel with coherence mixing `gamma`."""
    payload: dict[str, Any] = {
        "P": P,
        "gamma": float(gamma),
        "beta": float(beta),
        "tolerance": float(tolerance),
    }
    if H_mix is not None:
        payload["H_mix"] = encode_complex_matrix(H_mix)
    return ask("lift_markov_wstar", **payload)


# ============================================================================
# 3. rips_persistence
# ============================================================================

def rips_persistence(
    *,
    points: Sequence[Sequence[float]] | None = None,
    series: Sequence[Any] | None = None,
    distance_matrix: Sequence[Sequence[float]] | None = None,
    embed_dim: int | None = None,
    embed_delay: int = 1,
    max_radius: float = 0.0,
    max_dim: int = 2,
    compare_points: Sequence[Sequence[float]] | None = None,
    compare_distance_matrix: Sequence[Sequence[float]] | None = None,
) -> dict[str, Any]:
    """Compute Z/2 Vietoris–Rips persistent homology (plus optional bottleneck & 1-Wasserstein distances)."""
    payload: dict[str, Any] = {
        "embed_delay": int(embed_delay),
        "max_radius": float(max_radius),
        "max_dim": int(max_dim),
    }
    if embed_dim is not None:
        payload["embed_dim"] = int(embed_dim)
    if points is not None:
        payload["points"] = points
    if series is not None:
        payload["series"] = series
    if distance_matrix is not None:
        payload["distance_matrix"] = distance_matrix
    if compare_points is not None:
        payload["compare_points"] = compare_points
    if compare_distance_matrix is not None:
        payload["compare_distance_matrix"] = compare_distance_matrix
    return ask("rips_persistence", **payload)


# ============================================================================
# 4. conley_morse
# ============================================================================

def conley_morse(
    *,
    T: Sequence[Sequence[float]] | None = None,
    transition_matrix: Sequence[Sequence[float]] | None = None,
    threshold: float = 0.0,
    edges: Sequence[Any] | None = None,
    adjacency: Sequence[Sequence[int]] | None = None,
    n_cells: int | None = None,
) -> dict[str, Any]:
    """Compute Tarjan SCC Morse sets, relative Conley homology `(beta0, beta1, euler_chi)`, and Hasse poset."""
    payload: dict[str, Any] = {"threshold": float(threshold)}
    if T is not None:
        payload["T"] = T
    elif transition_matrix is not None:
        payload["transition_matrix"] = transition_matrix
    if edges is not None:
        payload["edges"] = edges
    if adjacency is not None:
        payload["adjacency"] = adjacency
    if n_cells is not None:
        payload["n_cells"] = int(n_cells)
    return ask("conley_morse", **payload)


# ============================================================================
# 5. analyze_braid
# ============================================================================

def analyze_braid(
    *,
    planar_strands: Sequence[Sequence[Sequence[float]]] | None = None,
    times: Sequence[float] | None = None,
    planar_strands_time_major: bool = False,
    assumptions: Mapping[str, Any] | None = None,
    n_strands: int | None = None,
    artin_word: Sequence[int] | None = None,
    duration: float = 1.0,
    tl_level_k: int = 5,
    tl_phi: float = math.pi / 5.0,
    entropy_tolerance: float = 1e-10,
    max_entropy_steps: int = 400,
    burau_grid: int = 180,
) -> dict[str, Any]:
    """Analyze planar trajectory or Artin word braids with Dehornoy, Burau/Dynnikov, Alexander, and TL invariants."""
    payload: dict[str, Any] = {
        "planar_strands_time_major": bool(planar_strands_time_major),
        "duration": float(duration),
        "tl_level_k": int(tl_level_k),
        "tl_phi": float(tl_phi),
        "entropy_tolerance": float(entropy_tolerance),
        "max_entropy_steps": int(max_entropy_steps),
        "burau_grid": int(burau_grid),
    }
    if planar_strands is not None:
        payload["planar_strands"] = planar_strands
    if times is not None:
        payload["times"] = times
    if assumptions is not None:
        payload["assumptions"] = dict(assumptions)
    if n_strands is not None:
        payload["n_strands"] = int(n_strands)
    if artin_word is not None:
        payload["artin_word"] = [int(w) for w in artin_word]
    return ask("analyze_braid", **payload)


# ============================================================================
# 6. chern_and_bott
# ============================================================================

def chern_and_bott(
    *,
    qwz_mass: float | None = None,
    nk: int = 16,
    nk1: int | None = None,
    nk2: int | None = None,
    hamiltonians: Sequence[Any] | None = None,
    projectors: Sequence[Any] | None = None,
    occupied_frames: Sequence[Sequence[Any]] | None = None,
    n_occupied_bands: int = 1,
    real_space_size: int | None = None,
    lx: int | None = None,
    ly: int | None = None,
    disorder_strength: float = 0.0,
    seed: int = 42,
    site_disorder: Sequence[float] | None = None,
    bott_lattice: Mapping[str, Any] | None = None,
    tolerance: float = 1e-9,
) -> dict[str, Any]:
    """Compute momentum-space FHS Chern number and optional real-space Loring–Hastings Bott index."""
    payload: dict[str, Any] = {
        "nk": int(nk),
        "n_occupied_bands": int(n_occupied_bands),
        "disorder_strength": float(disorder_strength),
        "seed": int(seed),
        "tolerance": float(tolerance),
    }
    if qwz_mass is not None:
        payload["qwz_mass"] = float(qwz_mass)
    if nk1 is not None:
        payload["nk1"] = int(nk1)
    if nk2 is not None:
        payload["nk2"] = int(nk2)
    if hamiltonians is not None:
        payload["hamiltonians"] = [encode_complex_matrix(h) for h in hamiltonians]
    if projectors is not None:
        payload["projectors"] = [encode_complex_matrix(p) for p in projectors]
    if occupied_frames is not None:
        payload["occupied_frames"] = [
            [encode_complex_vector(st) for st in frame] for frame in occupied_frames
        ]
    if real_space_size is not None:
        payload["real_space_size"] = int(real_space_size)
    if lx is not None:
        payload["lx"] = int(lx)
    if ly is not None:
        payload["ly"] = int(ly)
    if site_disorder is not None:
        payload["site_disorder"] = site_disorder
    if bott_lattice is not None:
        payload["bott_lattice"] = _encode_bott_lattice(bott_lattice)
    return ask("chern_and_bott", **payload)


# ============================================================================
# 7. topologicalize_classical
# ============================================================================

def topologicalize_classical(
    *,
    trajectory_points: Sequence[Sequence[float]] | None = None,
    series: Sequence[Any] | None = None,
    trajectory_segment_lengths: Sequence[int] | None = None,
    embed_dim: int = 1,
    embed_delay: int = 1,
    planar_strands: Sequence[Sequence[Sequence[float]]] | None = None,
    times: Sequence[float] | None = None,
    planar_strands_time_major: bool = False,
    assumptions: Mapping[str, Any] | None = None,
    transition_matrix: Sequence[Sequence[float]] | None = None,
    ulam_bins: int = 8,
    ulam_lag: int = 1,
    ulam_strategy: str = "AutoPrincipalGrid",
    rips_max_radius: float = 0.0,
    max_homology_dim: int = 2,
    max_rips_points: int = 36,
    h1_dominance_ratio: float = 0.15,
    conley_threshold: float = 0.0,
    tl_level_k: int = 5,
    wstar_coherence_gamma: float = 0.0,
    kms_beta: float = 1.0,
    tolerance: float = 1e-9,
) -> dict[str, Any]:
    """Run full `ploke::topologize::topologicalize_classical_dynamics` functor."""
    payload: dict[str, Any] = {
        "embed_dim": int(embed_dim),
        "embed_delay": int(embed_delay),
        "planar_strands_time_major": bool(planar_strands_time_major),
        "ulam_bins": int(ulam_bins),
        "ulam_lag": int(ulam_lag),
        "ulam_strategy": str(ulam_strategy),
        "rips_max_radius": float(rips_max_radius),
        "max_homology_dim": int(max_homology_dim),
        "max_rips_points": int(max_rips_points),
        "h1_dominance_ratio": float(h1_dominance_ratio),
        "conley_threshold": float(conley_threshold),
        "tl_level_k": int(tl_level_k),
        "wstar_coherence_gamma": float(wstar_coherence_gamma),
        "kms_beta": float(kms_beta),
        "tolerance": float(tolerance),
    }
    if trajectory_points is not None:
        payload["trajectory_points"] = trajectory_points
    if series is not None:
        payload["series"] = series
    if trajectory_segment_lengths is not None:
        payload["trajectory_segment_lengths"] = [int(x) for x in trajectory_segment_lengths]
    if planar_strands is not None:
        payload["planar_strands"] = planar_strands
    if times is not None:
        payload["times"] = times
    if assumptions is not None:
        payload["assumptions"] = dict(assumptions)
    if transition_matrix is not None:
        payload["transition_matrix"] = transition_matrix
    return ask("topologicalize_classical", **payload)


# ============================================================================
# 8. topologicalize_quantum
# ============================================================================

def topologicalize_quantum(
    H: Any,
    rho0: Any,
    *,
    jumps: Sequence[Any] | None = None,
    duration: float = 1.0,
    n_steps: int = 24,
    beta: float = 1.0,
    gns_observables: Sequence[Any] | None = None,
    rips_max_radius: float = 0.0,
    max_homology_dim: int = 2,
    max_rips_points: int = 36,
    h1_dominance_ratio: float = 0.15,
    band_torus: Mapping[str, Any] | None = None,
    qwz_mass: float | None = None,
    nk: int = 16,
    real_space_size: int | None = None,
    disorder_strength: float | None = None,
    seed: int = 42,
    bott_lattice: Mapping[str, Any] | None = None,
    pure_state_loop: Sequence[Any] | None = None,
    exchange_braid: Mapping[str, Any] | None = None,
    tl_level_k: int = 5,
    tolerance: float = 1e-9,
    faithfulness_tol: float = 1e-12,
) -> dict[str, Any]:
    """Run full `ploke::topologize::topologicalize_quantum_dynamics` functor."""
    payload: dict[str, Any] = {
        "H": encode_complex_matrix(H),
        "rho0": encode_complex_matrix(rho0),
        "duration": float(duration),
        "n_steps": int(n_steps),
        "beta": float(beta),
        "rips_max_radius": float(rips_max_radius),
        "max_homology_dim": int(max_homology_dim),
        "max_rips_points": int(max_rips_points),
        "h1_dominance_ratio": float(h1_dominance_ratio),
        "nk": int(nk),
        "seed": int(seed),
        "tl_level_k": int(tl_level_k),
        "tolerance": float(tolerance),
        "faithfulness_tol": float(faithfulness_tol),
    }
    if jumps is not None:
        payload["jumps"] = [encode_complex_matrix(j) for j in jumps]
    if gns_observables is not None:
        payload["gns_observables"] = [encode_complex_matrix(o) for o in gns_observables]
    if band_torus is not None:
        payload["band_torus"] = _encode_band_torus(band_torus)
    if qwz_mass is not None:
        payload["qwz_mass"] = float(qwz_mass)
    if real_space_size is not None:
        payload["real_space_size"] = int(real_space_size)
    if disorder_strength is not None:
        payload["disorder_strength"] = float(disorder_strength)
    if bott_lattice is not None:
        payload["bott_lattice"] = _encode_bott_lattice(bott_lattice)
    if pure_state_loop is not None:
        payload["pure_state_loop"] = [encode_complex_vector(st) for st in pure_state_loop]
    if exchange_braid is not None:
        payload["exchange_braid"] = dict(exchange_braid)
    return ask("topologicalize_quantum", **payload)


# ============================================================================
# 9. verify_invariance
# ============================================================================

def verify_invariance(
    system_a: Mapping[str, Any],
    system_b: Mapping[str, Any],
    *,
    tolerances: Mapping[str, Any] | None = None,
    braid_entropy_tol: float | None = None,
    max_normalized_h1_bottleneck: float | None = None,
) -> dict[str, Any]:
    """Compare two classical dynamical system specifications under `verify_topological_invariance`."""
    payload: dict[str, Any] = {
        "system_a": dict(system_a),
        "system_b": dict(system_b),
    }
    tols: dict[str, Any] = dict(tolerances) if tolerances is not None else {}
    if braid_entropy_tol is not None:
        tols["braid_entropy_tol"] = float(braid_entropy_tol)
    if max_normalized_h1_bottleneck is not None:
        tols["max_normalized_h1_bottleneck"] = float(max_normalized_h1_bottleneck)
    if tols:
        payload["tolerances"] = tols
    return ask("verify_invariance", **payload)


# ============================================================================
# 10. triangulate_classical
# ============================================================================

def triangulate_classical(
    points: Sequence[Sequence[float]],
    *,
    velocities: Sequence[Sequence[float]] | None = None,
    ordered_trajectory: bool = False,
    alpha_radius: float = 0.0,
    disable_alpha_pruning: bool = False,
    phase_scale: float = 1.0,
    gauge_beta: float = 1.0,
    hodge_tolerance: float = 1e-9,
    name: str = "classical_dynamics",
) -> dict[str, Any]:
    """Compile a 2D classical point cloud / flow into a validated `ManifestComplex` with Morse, Hodge, and U(1) gauge."""
    payload: dict[str, Any] = {
        "points": points,
        "ordered_trajectory": bool(ordered_trajectory),
        "alpha_radius": float(alpha_radius),
        "disable_alpha_pruning": bool(disable_alpha_pruning),
        "phase_scale": float(phase_scale),
        "gauge_beta": float(gauge_beta),
        "hodge_tolerance": float(hodge_tolerance),
        "name": str(name),
    }
    if velocities is not None:
        payload["velocities"] = velocities
    return ask("triangulate_classical", **payload)


# ============================================================================
# 11. triangulate_quantum
# ============================================================================

def triangulate_quantum(
    *,
    mode: str = "qwz_torus",
    nk: int = 8,
    nk1: int | None = None,
    nk2: int | None = None,
    mass_m: float | None = None,
    random_gauge_seed: int | None = None,
    states_grid: Sequence[Any] | None = None,
    density_matrices: Sequence[Any] | None = None,
    H: Any | None = None,
    rho0: Any | None = None,
    jumps: Sequence[Any] | None = None,
    duration: float = 2.0,
    n_steps: int = 16,
    alpha_radius: float = 0.0,
    gauge_beta: float = 1.0,
    hodge_tolerance: float = 1e-9,
    tolerance: float = 1e-8,
) -> dict[str, Any]:
    """Triangulate a QWZ/band Brillouin torus T^2 or open quantum state-cloud into a validated `ManifestComplex`."""
    payload: dict[str, Any] = {
        "mode": str(mode),
        "nk": int(nk),
        "duration": float(duration),
        "n_steps": int(n_steps),
        "alpha_radius": float(alpha_radius),
        "gauge_beta": float(gauge_beta),
        "hodge_tolerance": float(hodge_tolerance),
        "tolerance": float(tolerance),
    }
    if nk1 is not None:
        payload["nk1"] = int(nk1)
    if nk2 is not None:
        payload["nk2"] = int(nk2)
    if mass_m is not None:
        payload["mass_m"] = float(mass_m)
    if random_gauge_seed is not None:
        payload["random_gauge_seed"] = int(random_gauge_seed)
    if states_grid is not None:
        payload["states_grid"] = [encode_complex_vector(st) for st in states_grid]
    if density_matrices is not None:
        payload["density_matrices"] = [encode_complex_matrix(rho) for rho in density_matrices]
    if H is not None:
        payload["H"] = encode_complex_matrix(H)
    if rho0 is not None:
        payload["rho0"] = encode_complex_matrix(rho0)
    if jumps is not None:
        payload["jumps"] = [encode_complex_matrix(j) for j in jumps]
    return ask("triangulate_quantum", **payload)


# ============================================================================
# 12. fit_tail_models (ploke::criticality, ADR 0192)
# ============================================================================

def fit_tail_models(
    samples: Sequence[float],
    *,
    min_tail_n: int = 20,
    bootstrap_reps: int = 200,
    seed: int = 20261130,
    fixed_xmin: float = 0.0,
) -> dict[str, Any]:
    """Run CSN (2009) tail MLE, KS bootstrap, Exp/LN/TPL competitors & Vuong (1989) LR tests."""
    payload: dict[str, Any] = {
        "samples": samples,
        "min_tail_n": int(min_tail_n),
        "bootstrap_reps": int(bootstrap_reps),
        "seed": int(seed),
        "fixed_xmin": float(fixed_xmin),
    }
    return ask("fit_tail_models", **payload)


# ============================================================================
# 13. estimate_mr_branching (ploke::criticality, ADR 0192)
# ============================================================================

def estimate_mr_branching(
    series: Sequence[float],
    *,
    k_min: int = 1,
    k_max: int = 12,
) -> dict[str, Any]:
    """Estimate Wilting–Priesemann (2018) MR branching ratio & Huang Triple Bind bias diagnostic."""
    payload: dict[str, Any] = {
        "series": series,
        "k_min": int(k_min),
        "k_max": int(k_max),
    }
    return ask("estimate_mr_branching", **payload)


# ============================================================================
# 14. simulate_counter_perturbation (ploke::criticality, ADR 0192)
# ============================================================================

def simulate_counter_perturbation(
    *,
    n_actors: int = 24,
    power_asymmetry: float = 1.0,
    coupling: float = 1.0,
    counter_perturbation: float = 0.25,
    damping: float = 0.35,
    dt: float = 0.05,
    steps: int = 800,
    burn_in: int = 200,
    seed: int = 20261130,
    return_series: bool = False,
) -> dict[str, Any]:
    """Simulate the coupled asymmetric counter-perturbation network SDE & classify its phase regime."""
    payload: dict[str, Any] = {
        "n_actors": int(n_actors),
        "power_asymmetry": float(power_asymmetry),
        "coupling": float(coupling),
        "counter_perturbation": float(counter_perturbation),
        "damping": float(damping),
        "dt": float(dt),
        "steps": int(steps),
        "burn_in": int(burn_in),
        "seed": int(seed),
        "return_series": bool(return_series),
    }
    return ask("simulate_counter_perturbation", **payload)


# ============================================================================
# 15. analyze_supra_laplacian (ploke::multilayer, ADR 0192)
# ============================================================================

def analyze_supra_laplacian(
    n_nodes: int,
    layer_adj: Sequence[Sequence[Sequence[float]]],
    *,
    layer_names: Sequence[str] | None = None,
    interlayer_coupling: float = 1.0,
    coupling_sweep: Sequence[float] | None = None,
) -> dict[str, Any]:
    """Compute Radicchi–Arenas multilayer supra-Laplacian Fiedler transition, susceptibility & regime."""
    payload: dict[str, Any] = {
        "n_nodes": int(n_nodes),
        "layer_adj": layer_adj,
        "interlayer_coupling": float(interlayer_coupling),
    }
    if layer_names is not None:
        payload["layer_names"] = [str(name) for name in layer_names]
    if coupling_sweep is not None:
        payload["coupling_sweep"] = coupling_sweep
    return ask("analyze_supra_laplacian", **payload)


# ============================================================================
# 16. analyze_multilayer_percolation (ploke::multilayer, ADR 0192)
# ============================================================================

def analyze_multilayer_percolation(
    n_nodes: int,
    layer_adj: Sequence[Sequence[Sequence[float]]],
    *,
    layer_names: Sequence[str] | None = None,
    interlayer_coupling: float = 1.0,
    n_thresholds: int = 25,
    max_bridge_candidates: int = 10,
) -> dict[str, Any]:
    """Compute Buldyrev–Baxter GMCC multilayer percolation & inclusion barrier-removal bridge ranking."""
    payload: dict[str, Any] = {
        "n_nodes": int(n_nodes),
        "layer_adj": layer_adj,
        "interlayer_coupling": float(interlayer_coupling),
        "n_thresholds": int(n_thresholds),
        "max_bridge_candidates": int(max_bridge_candidates),
    }
    if layer_names is not None:
        payload["layer_names"] = [str(name) for name in layer_names]
    return ask("analyze_multilayer_percolation", **payload)


# ============================================================================
# 17. analyze_relational_diversity_inclusion (ploke::multilayer, ADR 0192)
# ============================================================================

def analyze_relational_diversity_inclusion(
    adj: Sequence[Sequence[float]],
    group_labels: Sequence[int],
    *,
    functional_dissimilarity: Sequence[Sequence[float]] | None = None,
) -> dict[str, Any]:
    """Compute Hill numbers, Rao quadratic entropy, exposure/isolation & Augmented Forman–Ricci curvature."""
    payload: dict[str, Any] = {
        "adj": adj,
        "group_labels": group_labels,
    }
    if functional_dissimilarity is not None:
        payload["functional_dissimilarity"] = functional_dissimilarity
    return ask("analyze_relational_diversity_inclusion", **payload)


# ============================================================================
# 18. analyze_spatial_gis_field (ploke::multilayer, ADR 0192)
# ============================================================================

def analyze_spatial_gis_field(
    units: Sequence[Mapping[str, Any]],
    *,
    k_nearest: int = 6,
    idw_power: float = 1.0,
    relational_adj: Sequence[Sequence[float]] | None = None,
) -> dict[str, Any]:
    """Compute Cliff–Ord Moran's I, LISA, Ord–Getis Gi* geodesic GIS hotspots & spatial-relational divergence."""
    payload: dict[str, Any] = {
        "units": [dict(u) for u in units],
        "k_nearest": int(k_nearest),
        "idw_power": float(idw_power),
    }
    if relational_adj is not None:
        payload["relational_adj"] = relational_adj
    return ask("analyze_spatial_gis_field", **payload)
