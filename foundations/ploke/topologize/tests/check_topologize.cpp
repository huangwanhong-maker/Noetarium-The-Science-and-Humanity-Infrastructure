// Comprehensive pure C++20 verification suite for ploke::topologize (ADR 0191):
//   1. Classical limit-cycle persistence, Takens 1D scalar delay reconstruction, smooth nonlinear
//      monotonic diffeomorphism invariance vs. pitchfork collapse, rigid isometry exactness,
//      and farthest-point landmark subsampling.
//   2. Empirical 1D/2D PCA Ulam partitions on double-well flows -> discrete Conley-Morse
//      decomposition (2 attractors + repeller/saddle, exact Conley indices, acyclic Morse poset)
//      + Koopman-Perron-Frobenius W* CPTP lift (Abelian center at gamma=0 vs. non-commutative
//      coherence breaking at gamma=0.5), explicit Markov override, and quantile warp invariance.
//   3. Certified 3-strand planar braided pseudo-Anosov flow -> exact Dehornoy reduction, golden-ratio
//      Dynnikov entropy, unitary Fibonacci A_4 Temperley-Lieb C* path rep, and braid invariance.
//   4. Open quantum GKSL Lindblad trajectories -> exact trace-distance persistent homology,
//      Pancharatnam-Berry geometric holonomy & U(1) gauge invariance, von Neumann superselection
//      centers (Abelian vs. factor vs. block-diagonal qutrit), GNS expectation fidelity < 1e-12,
//      exact (beta, H)-KMS equilibrium vs. driven non-equilibrium KMS breaking, and pure sink.
//   5. Topological band & anyonic invariants -> QWZ Chern insulator phases (m = -1, +1, +3),
//      exact local U(1) Bloch gauge invariance, real-space disordered Loring-Hastings Bott index,
//      unitary Temperley-Lieb C* anyonic exchange braiding, strict validation, and LossManifests.

#include <ploke/topologize/topologize.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace ploke::topologize;

namespace {

template <class Fn>
bool throws_invalid(Fn&& fn) {
  try {
    fn();
    return false;
  } catch (const std::invalid_argument&) {
    return true;
  } catch (...) {
    return false;
  }
}

// Generate a clean 2D circular limit cycle of n_pts samples on radius R.
std::vector<std::vector<double>> make_circle_trajectory(std::size_t n_pts, double radius = 1.0) {
  std::vector<std::vector<double>> pts;
  pts.reserve(n_pts);
  const double two_pi = 2.0 * std::numbers::pi;
  for (std::size_t k = 0; k < n_pts; ++k) {
    const double th = two_pi * static_cast<double>(k) / static_cast<double>(n_pts);
    pts.push_back({radius * std::cos(th), radius * std::sin(th)});
  }
  return pts;
}

// Smooth nonlinear monotonic diffeomorphic warp y = phi(x) preserving S^1 topology while
// distorting Euclidean distances and curvature.
std::vector<std::vector<double>> warp_diffeo(const std::vector<std::vector<double>>& pts) {
  std::vector<std::vector<double>> out;
  out.reserve(pts.size());
  for (const auto& p : pts) {
    const double x = p[0];
    const double y = p[1];
    out.push_back({1.2 * x + 0.25 * x * x * x, 0.9 * y + 0.15 * y * y * y + 0.12 * std::sin(x)});
  }
  return out;
}

// Integrate 1D double-well dx/dt = x - x^3 via RK4 for steps of dt from x0.
std::vector<std::vector<double>> integrate_double_well_1d(double x0, double dt, std::size_t steps) {
  auto f = [](double x) { return x - x * x * x; };
  std::vector<std::vector<double>> traj;
  traj.reserve(steps + 1);
  double x = x0;
  traj.push_back({x});
  for (std::size_t s = 0; s < steps; ++s) {
    const double k1 = f(x);
    const double k2 = f(x + 0.5 * dt * k1);
    const double k3 = f(x + 0.5 * dt * k2);
    const double k4 = f(x + dt * k3);
    x += (dt / 6.0) * (k1 + 2.0 * k2 + 2.0 * k3 + k4);
    traj.push_back({x});
  }
  return traj;
}

// Integrate 2D saddle double-well dx/dt = x - x^3, dy/dt = -1.5 y via RK4.
std::vector<std::vector<double>> integrate_double_well_2d(double x0, double y0, double dt, std::size_t steps) {
  auto fx = [](double x) { return x - x * x * x; };
  auto fy = [](double y) { return -1.5 * y; };
  std::vector<std::vector<double>> traj;
  traj.reserve(steps + 1);
  double x = x0;
  double y = y0;
  traj.push_back({x, y});
  for (std::size_t s = 0; s < steps; ++s) {
    const double kx1 = fx(x), ky1 = fy(y);
    const double kx2 = fx(x + 0.5 * dt * kx1), ky2 = fy(y + 0.5 * dt * ky1);
    const double kx3 = fx(x + 0.5 * dt * kx2), ky3 = fy(y + 0.5 * dt * ky2);
    const double kx4 = fx(x + dt * kx3), ky4 = fy(y + dt * ky3);
    x += (dt / 6.0) * (kx1 + 2.0 * kx2 + 2.0 * kx3 + kx4);
    y += (dt / 6.0) * (ky1 + 2.0 * ky2 + 2.0 * ky3 + ky4);
    traj.push_back({x, y});
  }
  return traj;
}

// Build smooth, collision-free 3-strand planar trajectories executing the pseudo-Anosov braid
// sigma_1 * sigma_2^{-1} (returned in strand-major layout [strand][time]).
std::pair<std::vector<std::vector<std::pair<double, double>>>, std::vector<double>>
make_pseudo_anosov_strands(std::size_t steps_per_half = 40) {
  const double pi = std::numbers::pi;
  const std::size_t total_steps = 2 * steps_per_half;
  const double dt = 1.0 / static_cast<double>(steps_per_half);
  std::vector<std::vector<std::pair<double, double>>> strands(3);
  std::vector<double> times;
  times.reserve(total_steps + 1);
  for (auto& st : strands) st.reserve(total_steps + 1);

  for (std::size_t k = 0; k <= total_steps; ++k) {
    times.push_back(static_cast<double>(k) * dt);
    if (k <= steps_per_half) {
      const double theta = pi * static_cast<double>(k) / static_cast<double>(steps_per_half);
      const double c = std::cos(theta), sn = std::sin(theta);
      strands[0].emplace_back(-0.5 - 0.5 * c, -0.5 * sn);
      strands[1].emplace_back(-0.5 + 0.5 * c, +0.5 * sn);
      strands[2].emplace_back(1.0, 0.0);
    } else {
      const double theta = pi * static_cast<double>(k - steps_per_half) / static_cast<double>(steps_per_half);
      const double c = std::cos(theta), sn = std::sin(theta);
      strands[0].emplace_back(0.5 - 0.5 * c, +0.5 * sn);
      strands[1].emplace_back(-1.0, 0.0);
      strands[2].emplace_back(0.5 + 0.5 * c, -0.5 * sn);
    }
  }
  return {strands, times};
}

// Thermal detailed-balance jump operators for qubit H = (omega / 2) * sigma_z at inverse temperature beta.
std::vector<Op> thermal_qubit_jumps(double omega, double beta, double gamma_down = 0.6) {
  const Op sm = physis::quantum::lowering();
  const Op sp = physis::quantum::dagger(sm);
  const double gamma_up = gamma_down * std::exp(-beta * omega);
  return {
      Complex(std::sqrt(gamma_down), 0.0) * sm,
      Complex(std::sqrt(gamma_up), 0.0) * sp,
  };
}

}  // namespace

int main() {
  calx::verification::Suite s;
  const double pi = std::numbers::pi;

  // =========================================================================
  // Part I: Classical Limit Cycle, Takens Embedding & Diffeomorphism Invariance
  // =========================================================================

  ClassicalTopologicalReport rep_circle;
  // 1. Clean 2D limit cycle -> automatic Rips scale detects H_1 loop & LimitCycleOscillator.
  {
    ClassicalDynamicsSpec spec;
    spec.trajectory_points = make_circle_trajectory(28, 1.0);
    spec.rips_max_radius = 0.0;  // auto scale selection
    spec.ulam_bins = 8;
    rep_circle = topologicalize_classical_dynamics(spec);
    s.require("Limit cycle auto-Rips detects dominant H_1 loop and LimitCycleOscillator regime",
              rep_circle.has_rips && rep_circle.has_ulam && rep_circle.has_conley_morse && rep_circle.has_wstar &&
                  !rep_circle.takens_applied && rep_circle.peak_betti[1] == 1 &&
                  rep_circle.dominant_h1_persistence > 1.2 && rep_circle.rips.max_lifetime_h1 > 1.2 &&
                  rep_circle.has_dominant_h1_loop && rep_circle.regime == ClassicalRegime::LimitCycleOscillator &&
                  rep_circle.wstar.cptp_residual < 1e-13 && rep_circle.wstar.is_abelian &&
                  !rep_circle.loss_manifest.preserved.empty() && !rep_circle.loss_manifest.lost.empty());
  }

  // 2. Scalar 1D sinusoidal time series auto-embedded via Takens delay coordinates -> recovers S^1 loop.
  {
    ClassicalDynamicsSpec spec;
    const std::size_t T = 44;
    for (std::size_t k = 0; k < T; ++k) {
      const double th = 2.0 * pi * static_cast<double>(k) / 28.0;
      spec.trajectory_points.push_back({std::sin(th)});
    }
    spec.embed_dim = 3;
    spec.embed_delay = 5;
    spec.max_rips_points = 32;
    const auto rep = topologicalize_classical_dynamics(spec);
    s.require("Scalar 1D series auto-embeds via Takens (d=3, tau=5) and recovers H_1 limit cycle",
              rep.takens_applied && rep.embedded_dimension == 3 &&
                  rep.embedded_trajectory_length == T - (spec.embed_dim - 1) * spec.embed_delay &&
                  rep.has_rips && rep.has_dominant_h1_loop && rep.peak_betti[1] == 1 &&
                  rep.dominant_h1_persistence > 0.8 && rep.regime == ClassicalRegime::LimitCycleOscillator);
  }

  // 3. Nonlinear smooth monotonic diffeomorphism warp preserves S^1 topology & passes invariance check.
  {
    ClassicalDynamicsSpec spec_warp;
    spec_warp.trajectory_points = warp_diffeo(make_circle_trajectory(28, 1.0));
    spec_warp.ulam_bins = 8;
    const auto rep_warped = topologicalize_classical_dynamics(spec_warp);
    const auto inv = verify_topological_invariance(rep_circle, rep_warped);
    s.require("Smooth nonlinear monotonic diffeomorphism warp preserves H_1 loop and invariance certification",
              rep_warped.has_dominant_h1_loop && rep_warped.peak_betti[1] == 1 &&
                  rep_warped.regime == ClassicalRegime::LimitCycleOscillator &&
                  inv.compared_rips && inv.dominant_h1_loop_match && inv.peak_betti_h1_match &&
                  inv.conley_attractor_count_match && inv.regime_match &&
                  inv.normalized_h1_bottleneck < 0.25 && inv.topologically_equivalent);
  }

  // 4. Rigid Euclidean isometry (rotation + translation) yields exact zero bottleneck & Wasserstein distance.
  {
    const auto base = make_circle_trajectory(24, 1.3);
    const double ang = 0.73;
    const double cs = std::cos(ang), sn = std::sin(ang);
    std::vector<std::vector<double>> moved;
    moved.reserve(base.size());
    for (const auto& p : base) {
      moved.push_back({cs * p[0] - sn * p[1] + 5.2, sn * p[0] + cs * p[1] - 3.7});
    }
    ClassicalDynamicsSpec s1, s2;
    s1.trajectory_points = base;
    s2.trajectory_points = moved;
    const auto r1 = topologicalize_classical_dynamics(s1);
    const auto r2 = topologicalize_classical_dynamics(s2);
    const auto inv = verify_topological_invariance(r1, r2);
    s.require("Rigid Euclidean isometry yields zero H_0/H_1 bottleneck and 1-Wasserstein distances",
              inv.topologically_equivalent && inv.h0_bottleneck < 1e-12 && inv.h1_bottleneck < 1e-12 &&
                  inv.h0_wasserstein_1 < 1e-12 && inv.h1_wasserstein_1 < 1e-12 &&
                  inv.betti_at_max_radius_match && inv.peak_betti_match);
  }

  // 5. Pitchfork / Hopf collapse to fixed point destroys H_1 loop and fails invariance against limit cycle.
  {
    ClassicalDynamicsSpec spec_fp;
    // Rapid radial contraction onto fixed point (0, 0) settling firmly at origin.
    for (std::size_t k = 0; k < 30; ++k) {
      const double t = 0.35 * static_cast<double>(k);
      const double r = std::exp(-1.2 * t);
      spec_fp.trajectory_points.push_back({r, 0.1 * r});
    }
    spec_fp.ulam_bins = 6;
    const auto rep_fp = topologicalize_classical_dynamics(spec_fp);
    const auto inv = verify_topological_invariance(rep_circle, rep_fp);
    s.require("Pitchfork collapse to fixed point destroys H_1 loop and breaks invariance vs. limit cycle",
              !rep_fp.has_dominant_h1_loop && rep_fp.dominant_h1_persistence < 1e-9 &&
                  rep_fp.conley_morse.n_attractors == 1 && rep_fp.regime == ClassicalRegime::FixedPointAttractor &&
                  !inv.dominant_h1_loop_match && !inv.regime_match && !inv.topologically_equivalent &&
                  inv.normalized_h1_bottleneck > 0.25);
  }

  // 6. Deterministic FPS landmark subsampling on dense 120-point limit cycle preserves topology & logs loss.
  {
    ClassicalDynamicsSpec spec;
    spec.trajectory_points = make_circle_trajectory(120, 1.0);
    spec.max_rips_points = 28;
    const auto rep = topologicalize_classical_dynamics(spec);
    bool logged_subsampling = false;
    for (const auto& entry : rep.loss_manifest.lost) {
      if (entry.find("landmarks") != std::string::npos) logged_subsampling = true;
    }
    s.require("Farthest-point subsampling preserves dense limit-cycle H_1 and records loss in LossManifest",
              rep.rips_subsampled && rep.rips_landmark_count == 28 && rep.has_dominant_h1_loop &&
                  rep.peak_betti[1] == 1 && rep.regime == ClassicalRegime::LimitCycleOscillator &&
                  logged_subsampling);
  }

  // =========================================================================
  // Part II: Double-Well Ulam Partition, Conley-Morse & Koopman-PF W* Lift
  // =========================================================================

  ClassicalDynamicsSpec double_well_spec;
  {
    // Multi-orbit 1D double-well time-0.8 flow map for dx/dt = x - x^3:
    //   orbit A: starts at x = -0.08 -> -0.175 (bin 2) -> -0.365 (transient bin 1) -> -0.685..-1 (attractor bin 0)
    //   orbit B: starts at x = +0.08 -> +0.175 (bin 2) -> +0.365 (transient bin 3) -> +0.685..+1 (attractor bin 4)
    const auto orb_l = integrate_double_well_1d(-0.08, 0.8, 12);
    const auto orb_r = integrate_double_well_1d(+0.08, 0.8, 12);
    for (const auto& p : orb_l) double_well_spec.trajectory_points.push_back(p);
    for (const auto& p : orb_r) double_well_spec.trajectory_points.push_back(p);
    double_well_spec.trajectory_segment_lengths = {orb_l.size(), orb_r.size()};
    double_well_spec.ulam_bins = 5;
    double_well_spec.ulam_lag = 1;
    double_well_spec.wstar_coherence_gamma = 0.0;
  }

  ClassicalTopologicalReport rep_dw_classical;
  // 7. 1D Double-well empirical Ulam -> 2 attractors + 1 repeller, exact Conley indices & acyclic DAG.
  {
    rep_dw_classical = topologicalize_classical_dynamics(double_well_spec);
    bool attractors_have_chi_1 = true;
    bool repeller_has_chi_neg1 = false;
    for (const auto& ms : rep_dw_classical.conley_morse.morse_sets) {
      if (ms.kind == ploke::topalg::MorseSetKind::Attractor) {
        if (ms.conley_betti_0 != 1 || ms.conley_betti_1 != 0 || ms.conley_euler_characteristic != 1) {
          attractors_have_chi_1 = false;
        }
      } else if (ms.kind == ploke::topalg::MorseSetKind::Repeller) {
        if (ms.conley_betti_0 == 0 && ms.conley_betti_1 == 1 && ms.conley_euler_characteristic == -1) {
          repeller_has_chi_neg1 = true;
        }
      }
    }
    s.require("1D Double-well empirical Ulam Conley-Morse identifies 2 attractors + 1 repeller & Conley indices",
              rep_dw_classical.has_ulam && !rep_dw_classical.used_explicit_transition_matrix &&
                  rep_dw_classical.ulam.n_cells == 5 && rep_dw_classical.ulam.n_cells <= kMaxEmpiricalUlamBins &&
                  rep_dw_classical.ulam.row_stochastic_error < 1e-14 &&
                  rep_dw_classical.conley_morse.n_attractors == 2 &&
                  rep_dw_classical.conley_morse.n_repellers == 1 &&
                  rep_dw_classical.conley_morse.morse_poset_acyclic &&
                  rep_dw_classical.conley_morse.morse_poset_edges.size() == 2 &&
                  attractors_have_chi_1 && repeller_has_chi_neg1 &&
                  rep_dw_classical.regime == ClassicalRegime::MultistableBasinComplex);
  }

  // 8. 2D Saddle Double-well (dx = x - x^3, dy = -1.5 y) -> 2D PCA Ulam identifies 2 attractors + 1 saddle.
  {
    ClassicalDynamicsSpec spec_2d;
    const auto o1 = integrate_double_well_2d(0.0, 0.9, 0.15, 25);    // enters saddle from +y
    const auto o2 = integrate_double_well_2d(0.0, -0.9, 0.15, 25);   // enters saddle from -y
    const auto o3 = integrate_double_well_2d(-0.04, 0.0, 0.15, 45);  // exits saddle to (-1, 0)
    const auto o4 = integrate_double_well_2d(+0.04, 0.0, 0.15, 45);  // exits saddle to (+1, 0)
    for (const auto& p : o1) spec_2d.trajectory_points.push_back(p);
    for (const auto& p : o2) spec_2d.trajectory_points.push_back(p);
    for (const auto& p : o3) spec_2d.trajectory_points.push_back(p);
    for (const auto& p : o4) spec_2d.trajectory_points.push_back(p);
    spec_2d.trajectory_segment_lengths = {o1.size(), o2.size(), o3.size(), o4.size()};
    spec_2d.ulam_bins = 9;
    spec_2d.ulam_lag = 8;
    spec_2d.ulam_strategy = UlamBinningStrategy::Principal2DUniform;
    const auto rep_2d = topologicalize_classical_dynamics(spec_2d);
    s.require("2D Saddle double-well PCA Ulam Conley-Morse identifies 2 attractors + 1 hyperbolic saddle",
              rep_2d.ulam.grid_dim == 2 && rep_2d.ulam.n_cells <= 9 &&
                  rep_2d.ulam.row_stochastic_error < 1e-14 &&
                  rep_2d.conley_morse.n_attractors == 2 && rep_2d.conley_morse.n_saddles == 1 &&
                  rep_2d.conley_morse.morse_poset_acyclic &&
                  rep_2d.conley_morse.morse_poset_edges.size() == 2 &&
                  rep_2d.regime == ClassicalRegime::MultistableBasinComplex);
  }

  // 9. Double-well classical W* lift at gamma = 0 -> strictly classical Abelian center (noncommutativity == 0).
  {
    const auto& ws = rep_dw_classical.wstar;
    s.require("Double-well W* lift at gamma=0 preserves classical Abelian center (noncommutativity_index == 0)",
              rep_dw_classical.has_wstar && ws.cptp_residual < 1e-13 &&
                  std::fabs(ws.classical_diagonal_fidelity - 1.0) < 1e-12 &&
                  ws.dim_center_complex == rep_dw_classical.transition_matrix.n &&
                  ws.is_abelian && ws.noncommutativity_index == 0.0 &&
                  ws.stationary_residual < 1e-11 && std::fabs(ws.stationary_entropy - std::log(2.0)) < 1e-3);
  }

  // 10. Double-well coherent W* lift at gamma = 0.5 -> strictly CPTP with non-commutative center breaking.
  {
    ClassicalDynamicsSpec spec_coh = double_well_spec;
    spec_coh.wstar_coherence_gamma = 0.5;
    const auto rep_coh = topologicalize_classical_dynamics(spec_coh);
    const auto& ws = rep_coh.wstar;
    s.require("Double-well W* lift at gamma=0.5 breaks Abelian center (noncommutativity_index > 0) while CPTP",
              rep_coh.has_wstar && ws.cptp_residual < 1e-13 &&
                  ws.classical_diagonal_fidelity < 0.99 && ws.lift.coherence_generated > 0.05 &&
                  !ws.is_abelian && ws.dim_center_complex == 1 && ws.noncommutativity_index > 0.8 &&
                  ws.stationary_residual < 1e-11);
  }

  // 11. Explicit transition matrix override (4-state reversible ring) -> faithful stationary KMS & ln(4) entropy.
  {
    ClassicalDynamicsSpec spec_exp;
    spec_exp.explicit_transition_matrix = {
        {0.5, 0.25, 0.0, 0.25},
        {0.25, 0.5, 0.25, 0.0},
        {0.0, 0.25, 0.5, 0.25},
        {0.25, 0.0, 0.25, 0.5},
    };
    spec_exp.kms_beta = 1.2;
    const auto rep_exp = topologicalize_classical_dynamics(spec_exp);
    s.require("Explicit 4-state Markov kernel override runs Conley-Morse, W* lift, and faithful modular KMS",
              !rep_exp.has_rips && rep_exp.has_ulam && rep_exp.used_explicit_transition_matrix &&
                  rep_exp.has_conley_morse && rep_exp.conley_morse.morse_sets.size() == 1 &&
                  rep_exp.wstar.cptp_residual < 1e-13 && rep_exp.wstar.is_abelian &&
                  rep_exp.wstar.has_kms && rep_exp.wstar.kms.modular_invariance_error < 1e-12 &&
                  std::fabs(rep_exp.wstar.stationary_entropy - std::log(4.0)) < 1e-10);
  }

  // 12. Principal1DQuantile Ulam invariance under strictly increasing nonlinear coordinate warp x -> sinh(1.5 x).
  {
    std::vector<std::vector<double>> raw, warped;
    for (std::size_t k = 0; k < 40; ++k) {
      const double x = std::sin(0.25 * static_cast<double>(k)) + 0.1 * std::cos(0.7 * static_cast<double>(k));
      raw.push_back({x});
      warped.push_back({std::sinh(1.5 * x)});
    }
    const auto u1 = build_ulam_partition(raw, 6, UlamBinningStrategy::Principal1DQuantile);
    const auto u2 = build_ulam_partition(warped, 6, UlamBinningStrategy::Principal1DQuantile);
    double max_diff = 0.0;
    if (u1.n_cells == u2.n_cells) {
      for (std::size_t i = 0; i < u1.n_cells; ++i) {
        for (std::size_t j = 0; j < u1.n_cells; ++j) {
          max_diff = std::max(max_diff, std::fabs(u1.transition_matrix(i, j) - u2.transition_matrix(i, j)));
        }
      }
    }
    s.require("Principal1DQuantile Ulam transition matrix is strictly invariant under monotonic warp x -> sinh(1.5x)",
              u1.n_cells == u2.n_cells && u1.n_cells == 6 && max_diff < 1e-14);
  }

  // =========================================================================
  // Part III: 3-Strand Braided Flow & Unitary Fibonacci A_4 Temperley-Lieb C*
  // =========================================================================

  const auto [pa_strands, pa_times] = make_pseudo_anosov_strands(40);
  ClassicalTopologicalReport rep_braid;

  // 13. Certified 3-strand pseudo-Anosov braided flow -> exact word, golden-ratio entropy, BraidedMixingFlow.
  {
    ClassicalDynamicsSpec spec;
    spec.planar_strands = pa_strands;
    spec.strand_times = pa_times;
    spec.braid_assumptions.speed = {2.0};  // true speed is pi/2 ~= 1.5708 < 2.0
    spec.braid_assumptions.error = 0.0;
    spec.tl_level_k = 5;
    rep_braid = topologicalize_classical_dynamics(spec);
    const double phi_gold = 0.5 * (1.0 + std::sqrt(5.0));
    const double expected_h = 2.0 * std::log(phi_gold);
    s.require("3-strand braided flow certifies sigma_1*sigma_2^{-1} with exact golden-ratio Dynnikov entropy",
              rep_braid.has_braid && rep_braid.braid.has_certificate && rep_braid.braid.certified &&
                  rep_braid.braid.certificate_margin > 0.0 &&
                  rep_braid.braid.reduced_word == std::vector<int>({1, -2}) &&
                  rep_braid.braid.writhe == 0 && rep_braid.braid.burau_entropy_lower_bound > 0.9 &&
                  std::fabs(rep_braid.braid.dynnikov_entropy - expected_h) < 1e-4 &&
                  rep_braid.regime == ClassicalRegime::BraidedMixingFlow);
  }

  // 14. Unitary Fibonacci A_4 Temperley-Lieb C* representation on 3-strand braided flow.
  {
    const auto& tl = rep_braid.temperley_lieb;
    const double phi_gold = 0.5 * (1.0 + std::sqrt(5.0));
    s.require("Unitary Fibonacci A_4 (k=5) Temperley-Lieb C* rep satisfies all C*/Artin/unitary axioms",
              rep_braid.has_temperley_lieb && tl.is_unitary_path_rep && tl.jones_level_k == 5 &&
                  std::fabs(tl.loop_parameter_d - phi_gold) < 1e-13 &&
                  tl.max_hermiticity_error < 1e-13 && tl.max_idempotence_error < 1e-13 &&
                  tl.max_tl_relation_error < 1e-13 && tl.max_braid_relation_error < 1e-13 &&
                  tl.max_unitarity_error < 1e-13 && tl.braid_unitarity_error < 1e-13 &&
                  tl.jones_modulus > 0.0 && tl.spectral_phase_spread > 0.1);
  }

  // 15. Braid invariance under planar affine scaling & time-major layout equivalence.
  {
    ClassicalDynamicsSpec spec_tm;
    spec_tm.planar_strands_time_major = true;
    const std::size_t n_times = pa_times.size();
    spec_tm.planar_strands.resize(n_times, std::vector<std::pair<double, double>>(3));
    for (std::size_t k = 0; k < n_times; ++k) {
      for (std::size_t st = 0; st < 3; ++st) {
        spec_tm.planar_strands[k][st] = {1.5 * pa_strands[st][k].first + 2.0, 1.3 * pa_strands[st][k].second - 1.0};
      }
    }
    spec_tm.strand_times = pa_times;
    spec_tm.braid_assumptions.speed = {3.5};
    spec_tm.tl_level_k = 5;
    const auto rep_tm = topologicalize_classical_dynamics(spec_tm);
    const auto inv = verify_topological_invariance(rep_braid, rep_tm);
    s.require("Braided flow invariants and Fibonacci TL trace are invariant under planar affine stretch",
              inv.compared_braid && inv.braid_isotopy_match && inv.braid_entropy_match &&
                  inv.braid_entropy_diff < 1e-12 && inv.topologically_equivalent &&
                  std::fabs(rep_tm.temperley_lieb.jones_modulus - rep_braid.temperley_lieb.jones_modulus) < 1e-13);
  }

  // =========================================================================
  // Part IV: Open Quantum GKSL Trajectories, Trace-Distance Rips, GNS, W* & KMS
  // =========================================================================

  // 16. Coherent unitary qubit Larmor precession -> trace-distance S^1 H_1 loop & CoherentUnitaryLoop.
  QuantumTopologicalReport rep_q_unitary;
  {
    QuantumDynamicsSpec qspec;
    qspec.H = Complex(0.5, 0.0) * physis::quantum::pauli_z();  // Larmor frequency omega = 1
    qspec.jumps = {};
    qspec.rho0 = physis::quantum::pure_state({Complex(1.0, 0.0), Complex(1.0, 0.0)});
    qspec.duration = 2.0 * pi;
    qspec.n_steps = 24;
    qspec.beta = 1.0;
    rep_q_unitary = topologicalize_quantum_dynamics(qspec);

    // Check exact trace distance D_tr(rho(0), rho(pi)) = 1.0 (antipodal states |+> and |->).
    const double d_antipodal = rep_q_unitary.trace_distance_matrix(0, 12);
    s.require("Unitary qubit Bloch-equator loop yields exact trace-distance metric and H_1 loop",
              rep_q_unitary.trajectory_states.size() == 25 &&
                  std::fabs(d_antipodal - 1.0) < 1e-10 &&
                  rep_q_unitary.min_purity > 1.0 - 1e-11 &&
                  rep_q_unitary.peak_betti[1] == 1 && rep_q_unitary.dominant_h1_persistence > 0.65 &&
                  rep_q_unitary.has_dominant_h1_loop &&
                  rep_q_unitary.regime == QuantumRegime::CoherentUnitaryLoop);
  }

  // 17. Pancharatnam-Berry geometric phase: automatic equator holonomy (-1, 0) & latitude theta=pi/3 + U(1) gauge invariance.
  {
    const bool equator_ok = rep_q_unitary.has_berry_phase && rep_q_unitary.berry_phase.from_dominant_eigenstates &&
                            rep_q_unitary.berry_phase.is_well_defined &&
                            std::abs(rep_q_unitary.berry_phase.holonomy - Complex(-1.0, 0.0)) < 1e-8;

    // Explicit Bloch latitude circle theta = pi/3 (solid angle Omega = 2*pi*(1 - cos(pi/3)) = pi -> Phi_B = pi/2).
    const std::size_t M = 64;
    const double theta0 = pi / 3.0;
    std::vector<std::vector<Complex>> lat_loop, lat_gauged;
    lat_loop.reserve(M);
    lat_gauged.reserve(M);
    for (std::size_t m = 0; m < M; ++m) {
      const double phi = 2.0 * pi * static_cast<double>(m) / static_cast<double>(M);
      const Complex c0(std::cos(0.5 * theta0), 0.0);
      const Complex c1 = std::polar(std::sin(0.5 * theta0), phi);
      lat_loop.push_back({c0, c1});
      const Complex gauge = std::polar(1.0, 0.37 * static_cast<double>(m * m + 3 * m + 1));
      lat_gauged.push_back({gauge * c0, gauge * c1});
    }
    const auto b1 = pancharatnam_berry_phase(lat_loop);
    const auto b2 = pancharatnam_berry_phase(lat_gauged);
    const double expected_phase = 0.5 * pi;  // Omega / 2 = pi / 2
    s.require("Pancharatnam-Berry geometric phase matches exact Bloch solid angle and local U(1) gauge invariance",
              equator_ok && b1.is_well_defined && b2.is_well_defined &&
                  std::fabs(b1.phase - expected_phase) < 1e-2 &&
                  std::abs(b1.holonomy - b2.holonomy) < 1e-13 &&
                  std::fabs(b1.phase - b2.phase) < 1e-13);
  }

  // 18. Strong dissipative decoherence collapses trace-distance H_1 loop and purity relative to unitary loop.
  {
    QuantumDynamicsSpec qspec;
    qspec.H = Complex(0.5, 0.0) * physis::quantum::pauli_z();
    qspec.jumps = thermal_qubit_jumps(1.0, 1.0, 2.5);
    qspec.rho0 = physis::quantum::pure_state({Complex(1.0, 0.0), Complex(1.0, 0.0)});
    qspec.duration = 2.0 * pi;
    qspec.n_steps = 24;
    qspec.beta = 1.0;
    const auto rep_diss = topologicalize_quantum_dynamics(qspec);
    s.require("Open GKSL dissipation collapses Bloch H_1 persistence and relaxes coherence & purity",
              rep_diss.dominant_h1_persistence < 0.25 * rep_q_unitary.dominant_h1_persistence &&
                  rep_diss.coherence_trajectory.back() < 1e-3 &&
                  rep_diss.purity_trajectory.back() < rep_diss.purity_trajectory.front());
  }

  // 19. Von Neumann superselection center: classical diagonal dephasing algebra is strictly Abelian.
  {
    QuantumDynamicsSpec qspec;
    qspec.H = physis::quantum::pauli_z();
    qspec.jumps = {Complex(std::sqrt(0.5), 0.0) * physis::quantum::pauli_z()};
    qspec.rho0 = physis::quantum::pure_state({Complex(1.0, 0.0), Complex(1.0, 0.0)});
    qspec.duration = 2.0;
    qspec.n_steps = 16;
    const auto rep = topologicalize_quantum_dynamics(qspec);
    s.require("Classical commuting diagonal Lindblad yields Abelian W*-algebra (dim Z = 2, noncomm = 0)",
              rep.von_neumann.dim_center_complex == 2 && rep.von_neumann.dim_bicommutant_complex == 2 &&
                  rep.von_neumann.is_abelian && !rep.von_neumann.is_factor &&
                  rep.von_neumann.noncommutativity_index == 0.0 &&
                  rep.regime == QuantumRegime::ClassicalDecoheringAlgebra);
  }

  // 20. Von Neumann superselection center: full non-commutative factor vs. block-diagonal qutrit (dim Z = 2).
  {
    // (a) Non-commutative qubit factor (H = sigma_z + 0.5 sigma_x).
    QuantumDynamicsSpec q_fac;
    q_fac.H = physis::quantum::pauli_z() + Complex(0.5, 0.0) * physis::quantum::pauli_x();
    q_fac.jumps = thermal_qubit_jumps(1.0, 1.0, 0.4);
    q_fac.rho0 = physis::quantum::basis_state(2, 0);
    q_fac.duration = 2.0;
    q_fac.n_steps = 12;
    const auto rep_fac = topologicalize_quantum_dynamics(q_fac);

    // (b) Block-diagonal qutrit: coherent 2x2 block on {|0>, |1>} (+) classical sector {|2>}.
    Op H3(3);
    H3(0, 0) = 1.0;
    H3(1, 1) = -1.0;
    H3(0, 1) = 0.6;
    H3(1, 0) = 0.6;
    H3(2, 2) = 2.5;
    Op L3(3);
    L3(1, 0) = 0.5;  // transitions strictly within {|0>, |1>} block
    QuantumDynamicsSpec q_blk;
    q_blk.H = H3;
    q_blk.jumps = {L3};
    q_blk.rho0 = physis::quantum::basis_state(3, 0);
    q_blk.duration = 1.0;
    q_blk.n_steps = 10;
    const auto rep_blk = topologicalize_quantum_dynamics(q_blk);

    s.require("Von Neumann decomposition distinguishes full factor (dim Z=1) and qutrit 2-sector superselection (dim Z=2)",
              rep_fac.von_neumann.dim_center_complex == 1 && rep_fac.von_neumann.is_factor &&
                  !rep_fac.von_neumann.is_abelian &&
                  std::fabs(rep_fac.von_neumann.noncommutativity_index - 0.75) < 1e-12 &&
                  rep_blk.von_neumann.dim_center_complex == 2 && !rep_blk.von_neumann.is_factor &&
                  !rep_blk.von_neumann.is_abelian && rep_blk.von_neumann.dim_bicommutant_complex == 5);
  }

  // 21. Thermal detailed-balance qubit Lindblad -> exact KMS zero, GNS fidelity < 1e-12, ThermalKmsEquilibrium.
  {
    const double omega = 1.4;
    const double beta = 0.9;
    QuantumDynamicsSpec qspec;
    qspec.H = Complex(0.5 * omega, 0.0) * physis::quantum::pauli_z();
    qspec.jumps = thermal_qubit_jumps(omega, beta, 0.7);
    qspec.rho0 = physis::quantum::basis_state(2, 0);
    qspec.duration = 3.0;
    qspec.n_steps = 16;
    qspec.beta = beta;
    const auto rep = topologicalize_quantum_dynamics(qspec);
    s.require("Thermal detailed-balance qubit Lindblad achieves exact KMS equilibrium and GNS fidelity < 1e-12",
              rep.has_gns && rep.gns.is_faithful && rep.gns.hilbert_dim == 4 &&
                  rep.gns.max_fidelity_error < 1e-12 && rep.gns.star_homomorphism_error < 1e-12 &&
                  rep.has_kms && rep.kms.is_kms_equilibrium && rep.lindblad.is_kms_equilibrium &&
                  rep.kms.kms_basis_max_residual < 1e-11 && rep.kms.relative_entropy < 1e-11 &&
                  rep.kms.modular_invariance_error < 1e-12 &&
                  rep.regime == QuantumRegime::ThermalKmsEquilibrium);
  }

  // 22. Driven non-equilibrium qubit Lindblad -> strictly nonzero KMS breaking & steady coherence.
  {
    const double omega = 1.4;
    const double beta = 0.9;
    QuantumDynamicsSpec qspec;
    qspec.H = Complex(0.5 * omega, 0.0) * physis::quantum::pauli_z() +
              Complex(0.85, 0.0) * physis::quantum::pauli_x();
    qspec.jumps = thermal_qubit_jumps(omega, beta, 0.7);
    qspec.rho0 = physis::quantum::basis_state(2, 0);
    qspec.duration = 3.0;
    qspec.n_steps = 16;
    qspec.beta = beta;
    const auto rep = topologicalize_quantum_dynamics(qspec);
    s.require("Driven non-equilibrium qubit Lindblad exhibits nonzero KMS breaking and exact GNS fidelity",
              rep.has_gns && rep.gns.is_faithful && rep.gns.max_fidelity_error < 1e-12 &&
                  rep.has_kms && !rep.kms.is_kms_equilibrium && !rep.lindblad.is_kms_equilibrium &&
                  rep.kms.kms_basis_max_residual > 1e-2 && rep.kms.relative_entropy > 1e-3 &&
                  rep.lindblad.coherence_ratio_stationary > 1e-2 &&
                  rep.regime == QuantumRegime::DrivenNonEquilibriumSteadyState);
  }

  // 23. Open thermal qutrit (n=3) exact KMS + zero-temperature pure-state sink (non-faithful -> GNS pure, no KMS).
  {
    const double w = 1.0;
    const double beta = 0.8;
    Op H3(3);
    H3(0, 0) = 0.0;
    H3(1, 1) = w;
    H3(2, 2) = 2.0 * w;
    const double gd = 0.6;
    const double gu = gd * std::exp(-beta * w);
    Op L01(3), L10(3), L12(3), L21(3);
    L01(0, 1) = std::sqrt(gd);
    L10(1, 0) = std::sqrt(gu);
    L12(1, 2) = std::sqrt(gd);
    L21(2, 1) = std::sqrt(gu);

    QuantumDynamicsSpec q3;
    q3.H = H3;
    q3.jumps = {L01, L10, L12, L21};
    q3.rho0 = physis::quantum::basis_state(3, 2);
    q3.duration = 3.0;
    q3.n_steps = 14;
    q3.beta = beta;
    const auto rep_q3 = topologicalize_quantum_dynamics(q3);

    QuantumDynamicsSpec q_sink;
    q_sink.H = Complex(0.5, 0.0) * physis::quantum::pauli_z();
    q_sink.jumps = {Complex(1.0, 0.0) * physis::quantum::lowering()};  // T = 0 decay to pure |1><1|
    q_sink.rho0 = physis::quantum::basis_state(2, 0);
    q_sink.duration = 4.0;
    q_sink.n_steps = 12;
    q_sink.beta = 1.0;
    const auto rep_sink = topologicalize_quantum_dynamics(q_sink);

    s.require("Thermal qutrit (n=3) hits exact KMS & GNS dim=9; T=0 sink hits pure GNS dim=2 without KMS crash",
              rep_q3.has_gns && rep_q3.gns.hilbert_dim == 9 && rep_q3.gns.max_fidelity_error < 1e-12 &&
                  rep_q3.has_kms && rep_q3.kms.is_kms_equilibrium && rep_q3.kms.kms_basis_max_residual < 1e-11 &&
                  rep_sink.has_gns && rep_sink.gns.is_pure && rep_sink.gns.hilbert_dim == 2 &&
                  rep_sink.gns.max_fidelity_error < 1e-12 && !rep_sink.has_kms &&
                  rep_sink.regime == QuantumRegime::PureStateSink);
  }

  // =========================================================================
  // Part V: QWZ Chern Insulator, Local U(1) Gauge Invariance, Bott & Braiding
  // =========================================================================

  QuantumTopologicalReport rep_qwz_topo;
  // 24. QWZ Chern insulator phases: m = -1 (C_1 = +1), m = +1 (C_1 = -1), m = +3 (trivial C_1 = 0).
  {
    auto make_qwz_spec = [](double m) {
      QuantumDynamicsSpec qs;
      qs.H = Complex(0.5, 0.0) * physis::quantum::pauli_z();
      qs.jumps = thermal_qubit_jumps(1.0, 1.0, 0.5);
      qs.rho0 = physis::quantum::basis_state(2, 0);
      qs.duration = 1.0;
      qs.n_steps = 8;
      qs.beta = 1.0;
      qs.qwz_mass = m;
      qs.qwz_nk = 14;
      return qs;
    };
    rep_qwz_topo = topologicalize_quantum_dynamics(make_qwz_spec(-1.0));
    const auto rep_neg = topologicalize_quantum_dynamics(make_qwz_spec(+1.0));
    const auto rep_triv = topologicalize_quantum_dynamics(make_qwz_spec(+3.0));
    s.require("QWZ Chern insulator classifies m=-1 (C_1=+1), m=+1 (C_1=-1), and trivial m=+3 (C_1=0)",
              rep_qwz_topo.has_chern && rep_qwz_topo.chern.chern_integer == 1 &&
                  rep_qwz_topo.chern.quantization_error < 1e-12 &&
                  rep_qwz_topo.regime == QuantumRegime::TopologicalChernOrBottPhase &&
                  rep_neg.has_chern && rep_neg.chern.chern_integer == -1 &&
                  rep_neg.regime == QuantumRegime::TopologicalChernOrBottPhase &&
                  rep_triv.has_chern && rep_triv.chern.chern_integer == 0 &&
                  rep_triv.chern.quantization_error < 1e-12 &&
                  rep_triv.regime != QuantumRegime::TopologicalChernOrBottPhase);
  }

  // 25. Local U(1) Bloch gauge invariance on QWZ m = -1 + Bloch Hamiltonian grid BandTorusInput mode.
  {
    const std::size_t nk = 14;
    const auto model = ploke::topalg::qwz_chern_model(nk, -1.0);

    // Apply arbitrary k-dependent local U(1) gauge phases e^{i theta(k_x, k_y)} to every Bloch state.
    BandTorusInput gauged_bt;
    gauged_bt.nk1 = nk;
    gauged_bt.nk2 = nk;
    gauged_bt.n_occupied_bands = 1;
    gauged_bt.occupied_frames.resize(nk * nk);
    for (std::size_t i = 0; i < nk * nk; ++i) {
      const double phase = 1.73 * std::sin(0.41 * static_cast<double>(i + 1)) + 0.29 * static_cast<double>(i);
      const Complex g = std::polar(1.0, phase);
      auto psi = model.lower_band_states[i];
      for (Complex& c : psi) c *= g;
      gauged_bt.occupied_frames[i] = {std::move(psi)};
    }

    // Also build explicit Bloch Hamiltonians H(kx, ky) on the same torus.
    BandTorusInput ham_bt;
    ham_bt.nk1 = nk;
    ham_bt.nk2 = nk;
    ham_bt.n_occupied_bands = 1;
    ham_bt.hamiltonians.reserve(nk * nk);
    const double dk = 2.0 * pi / static_cast<double>(nk);
    const Op sx = physis::quantum::pauli_x();
    const Op sy = physis::quantum::pauli_y();
    const Op sz = physis::quantum::pauli_z();
    for (std::size_t ix = 0; ix < nk; ++ix) {
      const double kx = static_cast<double>(ix) * dk;
      for (std::size_t iy = 0; iy < nk; ++iy) {
        const double ky = static_cast<double>(iy) * dk;
        const Op Hk = Complex(std::sin(kx), 0.0) * sx + Complex(std::sin(ky), 0.0) * sy +
                      Complex(-1.0 + std::cos(kx) + std::cos(ky), 0.0) * sz;
        ham_bt.hamiltonians.push_back(Hk);
      }
    }

    auto base_spec = [&]() {
      QuantumDynamicsSpec qs;
      qs.H = Complex(0.5, 0.0) * sz;
      qs.jumps = thermal_qubit_jumps(1.0, 1.0, 0.5);
      qs.rho0 = physis::quantum::basis_state(2, 0);
      qs.duration = 1.0;
      qs.n_steps = 8;
      qs.beta = 1.0;
      return qs;
    };

    auto qs_g = base_spec();
    qs_g.band_torus = gauged_bt;
    const auto rep_g = topologicalize_quantum_dynamics(qs_g);

    auto qs_h = base_spec();
    qs_h.band_torus = ham_bt;
    const auto rep_h = topologicalize_quantum_dynamics(qs_h);

    double max_curv_diff = 0.0;
    for (std::size_t i = 0; i < nk * nk; ++i) {
      max_curv_diff = std::max(max_curv_diff,
                               std::fabs(rep_g.chern.berry_curvature[i] - rep_qwz_topo.chern.berry_curvature[i]));
      max_curv_diff = std::max(max_curv_diff,
                               std::fabs(rep_h.chern.berry_curvature[i] - rep_qwz_topo.chern.berry_curvature[i]));
    }
    const auto qinv = verify_topological_invariance(rep_qwz_topo, rep_g);
    s.require("QWZ Chern number and Berry curvature are strictly invariant under local U(1) gauge & Bloch H(k) diagonalization",
              rep_g.has_chern && rep_g.chern.chern_integer == 1 &&
                  rep_h.has_chern && rep_h.chern.chern_integer == 1 &&
                  rep_h.band_min_gap > 1.5 && max_curv_diff < 1e-11 &&
                  qinv.compared_chern && qinv.chern_match && qinv.invariants_match);
  }

  // 26. Real-space disordered Loring-Hastings Bott index via BottLatticeInput (6x6 QWZ torus).
  {
    const std::size_t L = 6;
    std::vector<double> disorder(L * L, 0.0);
    for (std::size_t i = 0; i < L * L; ++i) {
      disorder[i] = 0.25 * std::sin(1.3 * static_cast<double>(i + 1));
    }
    const auto rs_topo = ploke::topalg::qwz_real_space_model(L, L, -1.0, disorder);
    const auto rs_triv = ploke::topalg::qwz_real_space_model(L, L, +3.0, disorder);

    auto run_bott = [&](const ploke::topalg::QwzRealSpaceModel& rs) {
      QuantumDynamicsSpec qs;
      qs.H = Complex(0.5, 0.0) * physis::quantum::pauli_z();
      qs.jumps = thermal_qubit_jumps(1.0, 1.0, 0.5);
      qs.rho0 = physis::quantum::basis_state(2, 0);
      qs.duration = 0.5;
      qs.n_steps = 6;
      qs.beta = 1.0;
      BottLatticeInput bl;
      bl.occupied_basis = rs.occupied_basis;
      bl.x_coords = rs.x_coords;
      bl.y_coords = rs.y_coords;
      bl.Lx = static_cast<double>(L);
      bl.Ly = static_cast<double>(L);
      qs.bott_lattice = std::move(bl);
      return topologicalize_quantum_dynamics(qs);
    };

    const auto rep_bt_topo = run_bott(rs_topo);
    const auto rep_bt_triv = run_bott(rs_triv);
    s.require("Real-space disordered QWZ Bott index yields +1 (topological) vs. 0 (trivial)",
              rep_bt_topo.has_bott && rep_bt_topo.bott.gap_open && rep_bt_topo.bott.bott_integer == 1 &&
                  rep_bt_topo.bott.quantization_error < 1e-10 &&
                  rep_bt_topo.regime == QuantumRegime::TopologicalChernOrBottPhase &&
                  rep_bt_triv.has_bott && rep_bt_triv.bott.gap_open && rep_bt_triv.bott.bott_integer == 0 &&
                  rep_bt_triv.bott.quantization_error < 1e-10);
  }

  // 27. Anyonic exchange braiding inside topologicalize_quantum_dynamics -> unitary Fibonacci A_4 TL C* rep.
  {
    QuantumDynamicsSpec qs;
    qs.H = Complex(0.5, 0.0) * physis::quantum::pauli_z();
    qs.jumps = thermal_qubit_jumps(1.0, 1.0, 0.5);
    qs.rho0 = physis::quantum::basis_state(2, 0);
    qs.duration = 1.0;
    qs.n_steps = 8;
    qs.beta = 1.0;
    morphe::algebra::Braid b(3);
    b.word = {1, -2, 1, -2};  // squared pseudo-Anosov anyonic exchange
    qs.exchange_braid = b;
    qs.tl_level_k = 5;
    const auto rep = topologicalize_quantum_dynamics(qs);
    s.require("Quantum anyonic exchange braid computes Dynnikov entropy & unitary Fibonacci A_4 TL C* rep",
              rep.has_exchange_braid && rep.exchange_braid.dynnikov_entropy > 1.8 &&
                  rep.has_temperley_lieb && rep.temperley_lieb.is_unitary_path_rep &&
                  rep.temperley_lieb.braid_unitarity_error < 1e-13 &&
                  rep.temperley_lieb.max_braid_relation_error < 1e-13 &&
                  rep.temperley_lieb.jones_modulus > 0.0 && rep.temperley_lieb.spectral_phase_spread > 0.1);
  }

  // =========================================================================
  // Part VI: Strict Input Validation & Composite LossManifest Accounting
  // =========================================================================

  // 28. Strict invalid-input validation on topologicalize_classical_dynamics.
  {
    const bool empty_throws = throws_invalid([] {
      ClassicalDynamicsSpec sp;
      (void)topologicalize_classical_dynamics(sp);
    });
    const bool nan_throws = throws_invalid([] {
      ClassicalDynamicsSpec sp;
      sp.trajectory_points = {{0.0, 1.0}, {std::numeric_limits<double>::quiet_NaN(), 2.0}};
      (void)topologicalize_classical_dynamics(sp);
    });
    const bool bad_ulam_throws = throws_invalid([] {
      ClassicalDynamicsSpec sp;
      sp.trajectory_points = make_circle_trajectory(12);
      sp.ulam_bins = 20;  // exceeds kMaxEmpiricalUlamBins = 16
      (void)topologicalize_classical_dynamics(sp);
    });
    const bool bad_gamma_throws = throws_invalid([] {
      ClassicalDynamicsSpec sp;
      sp.trajectory_points = make_circle_trajectory(12);
      sp.wstar_coherence_gamma = 1.5;
      (void)topologicalize_classical_dynamics(sp);
    });
    const bool bad_stoch_throws = throws_invalid([] {
      ClassicalDynamicsSpec sp;
      sp.explicit_transition_matrix = {{0.5, 0.2}, {0.1, 0.9}};  // row 0 sums to 0.7
      (void)topologicalize_classical_dynamics(sp);
    });
    const bool bad_seg_throws = throws_invalid([] {
      ClassicalDynamicsSpec sp;
      sp.trajectory_points = make_circle_trajectory(10);
      sp.trajectory_segment_lengths = {4, 4};  // sums to 8 != 10
      (void)topologicalize_classical_dynamics(sp);
    });
    s.require("Classical topologicalization rejects empty, NaN, out-of-range ulam/gamma, non-stochastic, and bad segment inputs",
              empty_throws && nan_throws && bad_ulam_throws && bad_gamma_throws && bad_stoch_throws && bad_seg_throws);
  }

  // 29. Strict invalid-input validation on topologicalize_quantum_dynamics & pancharatnam_berry_phase.
  {
    const bool non_herm_throws = throws_invalid([] {
      QuantumDynamicsSpec qs;
      qs.H = Op(2);
      qs.H(0, 1) = 1.0;  // non-Hermitian
      qs.rho0 = physis::quantum::basis_state(2, 0);
      (void)topologicalize_quantum_dynamics(qs);
    });
    const bool neg_beta_throws = throws_invalid([] {
      QuantumDynamicsSpec qs;
      qs.H = physis::quantum::pauli_z();
      qs.rho0 = physis::quantum::basis_state(2, 0);
      qs.beta = -1.0;
      (void)topologicalize_quantum_dynamics(qs);
    });
    const bool dim_mismatch_throws = throws_invalid([] {
      QuantumDynamicsSpec qs;
      qs.H = physis::quantum::pauli_z();
      qs.rho0 = physis::quantum::basis_state(3, 0);
      (void)topologicalize_quantum_dynamics(qs);
    });
    const bool bad_torus_throws = throws_invalid([] {
      QuantumDynamicsSpec qs;
      qs.H = physis::quantum::pauli_z();
      qs.rho0 = physis::quantum::basis_state(2, 0);
      BandTorusInput bt;
      bt.nk1 = 4;
      bt.nk2 = 4;
      qs.band_torus = bt;  // no frames, projectors, or hamiltonians
      (void)topologicalize_quantum_dynamics(qs);
    });
    const bool zero_berry_throws = throws_invalid([] {
      (void)pancharatnam_berry_phase({{Complex(0.0, 0.0), Complex(0.0, 0.0)}, {Complex(1.0, 0.0), Complex(0.0, 0.0)}});
    });
    s.require("Quantum topologicalization and Berry phase reject non-Hermitian H, beta<=0, dim mismatch, empty torus, and zero ket",
              non_herm_throws && neg_beta_throws && dim_mismatch_throws && bad_torus_throws && zero_berry_throws);
  }

  // 30. Composite LossManifest completeness & loss transparency on full classical + quantum reports.
  {
    ClassicalDynamicsSpec cspec;
    cspec.trajectory_points = make_circle_trajectory(24, 1.0);
    cspec.planar_strands = pa_strands;
    cspec.strand_times = pa_times;
    cspec.braid_assumptions.speed = {2.0};
    cspec.wstar_coherence_gamma = 0.25;
    const auto crep = topologicalize_classical_dynamics(cspec);

    QuantumDynamicsSpec qspec;
    qspec.H = Complex(0.5, 0.0) * physis::quantum::pauli_z();
    qspec.jumps = thermal_qubit_jumps(1.0, 1.0, 0.6);
    qspec.rho0 = physis::quantum::basis_state(2, 0);
    qspec.duration = 1.0;
    qspec.n_steps = 10;
    qspec.beta = 1.0;
    qspec.qwz_mass = -1.0;
    qspec.qwz_nk = 10;
    qspec.pure_state_loop = {
        {Complex(1.0, 0.0), Complex(0.0, 0.0)},
        {Complex(1.0, 0.0), Complex(1.0, 0.0)},
        {Complex(1.0, 0.0), Complex(0.0, 1.0)},
    };
    morphe::algebra::Braid eb(3);
    eb.word = {1, -2};
    qspec.exchange_braid = eb;
    const auto qrep = topologicalize_quantum_dynamics(qspec);

    s.require("Composite classical and quantum LossManifests transparently record preserved invariants and discarded structure",
              !crep.loss_manifest.representation_name.empty() && !crep.loss_manifest.algebraic_target.empty() &&
                  crep.loss_manifest.preserved.size() >= 5 && crep.loss_manifest.lost.size() >= 3 &&
                  !crep.loss_manifest.reversible &&
                  !qrep.loss_manifest.representation_name.empty() && !qrep.loss_manifest.algebraic_target.empty() &&
                  qrep.loss_manifest.preserved.size() >= 8 && qrep.loss_manifest.lost.size() >= 3 &&
                  !qrep.loss_manifest.reversible);
  }

  // =========================================================================
  // Part VII: Hardening Regression Tests (C1, M5, M6, M7)
  // =========================================================================

  // 31. C1 & M5: Closed unitary H = sx + 2*sz keeps PSD stationary state, has_gns==true, has_kms==true, purity<=1.
  {
    QuantumDynamicsSpec qs;
    qs.H = physis::quantum::pauli_x() + Complex(2.0, 0.0) * physis::quantum::pauli_z();
    qs.jumps = {};
    qs.rho0 = physis::quantum::basis_state(2, 0);
    qs.duration = 2.0;
    qs.n_steps = 16;
    qs.beta = 1.0;
    const auto rep = topologicalize_quantum_dynamics(qs);
    bool purity_bounded = true;
    for (double p : rep.purity_trajectory) {
      if (p > 1.0 + 1e-12) purity_bounded = false;
    }
    s.require("C1 & M5: Closed unitary H=sx+2sz keeps PSD rho_inf, has_gns, has_kms, and purity_trajectory<=1",
              rep.has_gns && rep.has_kms &&
                  ploke::opalg::is_positive_semidefinite(rep.lindblad.rho_stationary) &&
                  rep.lindblad.purity_stationary <= 1.0 && rep.lindblad.entropy_stationary >= 0.0 &&
                  rep.lindblad.relative_entropy_to_gibbs >= 0.0 &&
                  std::isfinite(rep.lindblad.spectral_gap) && purity_bounded);
  }

  // 32. M5: Strictly rejects non-Hermitian rho0 BEFORE hermitian_part and non-finite jump operators.
  {
    const bool non_herm_rho0_throws = throws_invalid([] {
      QuantumDynamicsSpec qs;
      qs.H = physis::quantum::pauli_z();
      qs.rho0 = Op(2);
      qs.rho0(0, 0) = 0.5;
      qs.rho0(1, 1) = 0.5;
      qs.rho0(0, 1) = 1.0;  // non-Hermitian; hermitian_part would silently yield valid |+><+|!
      (void)topologicalize_quantum_dynamics(qs);
    });
    const bool nan_jump_throws = throws_invalid([] {
      QuantumDynamicsSpec qs;
      qs.H = physis::quantum::pauli_z();
      qs.rho0 = physis::quantum::basis_state(2, 0);
      Op J(2);
      J(1, 0) = Complex(std::numeric_limits<double>::quiet_NaN(), 0.0);
      qs.jumps = {J};
      (void)topologicalize_quantum_dynamics(qs);
    });
    s.require("M5: Rejects non-Hermitian rho0 before symmetrization and non-finite jump operators",
              non_herm_rho0_throws && nan_jump_throws);
  }

  // 33. M6 & M7: Non-overlapping invariance returns false, quantum trace_rips enters invariants_match,
  //     braid_assumptions.angle validated unconditionally, and braid-only manifest omits Z/2 torsion.
  {
    // (a) Unconditional validation of braid_assumptions.angle.
    const bool nan_angle_throws = throws_invalid([] {
      ClassicalDynamicsSpec sp;
      sp.trajectory_points = make_circle_trajectory(12);
      sp.braid_assumptions.angle = std::numeric_limits<double>::quiet_NaN();
      (void)topologicalize_classical_dynamics(sp);
    });

    // (b) Classical invariance with zero overlapping blocks -> topologically_equivalent == false.
    ClassicalDynamicsSpec braid_only_spec;
    braid_only_spec.planar_strands = {
        {{0.0, 0.0}, {0.0, 0.0}, {0.0, 0.0}},
        {{1.0, 0.0}, {1.0, 0.0}, {1.0, 0.0}},
    };
    const auto rep_braid_trivial = topologicalize_classical_dynamics(braid_only_spec);
    ClassicalTopologicalReport rep_traj_stub;
    rep_traj_stub.regime = rep_braid_trivial.regime;
    const auto cmp_no_overlap = verify_topological_invariance(rep_braid_trivial, rep_traj_stub);

    // (c) Braid-only report (has_rips == false) must NOT list Z/2 torsion in loss_manifest.lost.
    bool mentions_z2 = false;
    for (const auto& item : rep_braid_trivial.loss_manifest.lost) {
      if (item.find("Z/2") != std::string::npos || item.find("torsion") != std::string::npos) {
        mentions_z2 = true;
      }
    }

    // (d) Quantum invariance incorporates trace_rips bottleneck distance into invariants_match.
    QuantumDynamicsSpec qa;
    qa.H = Complex(0.5, 0.0) * physis::quantum::pauli_z();
    qa.jumps = {};
    qa.rho0 = physis::quantum::pure_state({Complex(1.0, 0.0), Complex(1.0, 0.0)});
    qa.duration = 2.0 * pi;
    qa.n_steps = 20;
    qa.beta = 1.0;

    QuantumDynamicsSpec qb = qa;
    qb.duration = 0.25;  // small arc instead of full Bloch equator loop -> different trace_rips!
    const auto rep_qa = topologicalize_quantum_dynamics(qa);
    const auto rep_qb = topologicalize_quantum_dynamics(qb);
    const auto qcmp = verify_topological_invariance(rep_qa, rep_qb, 1e-3);

    s.require("M6 & M7: Validates angle, rejects 0-overlap classical invariance, checks trace_rips in quantum invariance, omits Z/2 when !has_rips",
              nan_angle_throws && !cmp_no_overlap.topologically_equivalent && !mentions_z2 &&
                  rep_qa.regime == rep_qb.regime && qcmp.compared_trace_rips &&
                  qcmp.h1_bottleneck > 1e-2 && !qcmp.invariants_match);
  }

  return s.done();
}
