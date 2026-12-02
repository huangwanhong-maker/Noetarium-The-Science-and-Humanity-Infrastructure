// Comprehensive verification suite for ploke::topalg (ADR 0191):
//   1. Takens delay embedding, Vietoris-Rips Z/2 persistence (circle S^1, sphere S^2, quantum trace
//      metric, persistence entropy), exact Hungarian 1-Wasserstein & Mendelsohn-Dulmage bottleneck
//      distances, metric axioms, and Gromov-Hausdorff bottleneck stability.
//   2. Discrete Conley Index & Morse Decomposition (Tarjan SCCs, double-well repeller/attractors,
//      3-tier repeller-saddle-periodic-orbit-attractor-isolated system, exact relative cellular
//      homology H_*(N_k, L_k; Z/2), Hasse poset reduction, and weighted threshold filtering).
//   3. Dynamical Braiding (certified 3-strand pseudo-Anosov trajectories via kinesis::braids,
//      Dehornoy handle reduction, Burau lower bound & exact Dynnikov golden-ratio entropy,
//      Alexander polynomial) + Experimental Temperley-Lieb TL_n(d) / Yang-Baxter representations
//      (U_q(sl_2) spin-1/2 tensor rep & strictly unitary Jones-Wenzl C*-path rep, verifying all
//      algebraic/braid/unitarity relations to < 1e-13 and exact Jones polynomials of unknot,
//      trefoil 3_1, and figure-eight 4_1).
//   4. Discrete Topological Band Invariants (FHS lattice Chern number across QWZ phases, U(1) &
//      non-Abelian U(2) multi-band gauge invariance, projector-grid Chern, Loring-Hastings real-space
//      Bott index on clean & disordered QWZ lattices) + strict NaN/Inf/shape validation checks.

#include <ploke/topalg/topological_algebra.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <string>
#include <vector>

using namespace ploke::topalg;

namespace {

template <class Fn>
bool throws_invalid_argument(Fn&& fn) {
  try {
    fn();
    return false;
  } catch (const std::invalid_argument&) {
    return true;
  } catch (...) {
    return false;
  }
}

// Build a smooth, dense, collision-free 3-strand planar trajectory executing the pseudo-Anosov
// braid sigma_1 * sigma_2^{-1} (first strands 0,1 swap counterclockwise with left passing below;
// then strands in slots 1,2 swap clockwise with left passing above).
kinesis::braids::Samples make_pseudo_anosov_samples(std::size_t steps_per_half = 40) {
  kinesis::braids::Samples s;
  s.labels = {"p0", "p1", "p2"};
  const double pi = std::numbers::pi;
  const std::size_t total_steps = 2 * steps_per_half;
  const double dt = 1.0 / static_cast<double>(steps_per_half);

  // Initial positions: p0 at (-1, 0), p1 at (0, 0), p2 at (+1, 0).
  // Half 1 [0, 1]: counterclockwise half-exchange of p0 (-1,0) and p1 (0,0) about (-0.5, 0)
  //   with radius 0.5, angle theta in [0, pi]:
  //     p0(theta) = (-0.5 - 0.5 cos theta, -0.5 sin theta)  [passes below -> +s1]
  //     p1(theta) = (-0.5 + 0.5 cos theta, +0.5 sin theta)
  //     p2 fixed at (+1, 0).
  //   At t = 1: p1 is at (-1, 0), p0 is at (0, 0), p2 is at (+1, 0).
  // Half 2 [1, 2]: clockwise half-exchange of p0 (0,0) and p2 (+1,0) about (+0.5, 0)
  //   with radius 0.5, angle theta in [0, pi]:
  //     p0(theta) = (+0.5 - 0.5 cos theta, +0.5 sin theta)  [left passes above -> -s2]
  //     p2(theta) = (+0.5 + 0.5 cos theta, -0.5 sin theta)
  //     p1 fixed at (-1, 0).
  for (std::size_t k = 0; k <= total_steps; k++) {
    const double t = static_cast<double>(k) * dt;
    s.times.push_back(t);
    if (k <= steps_per_half) {
      const double theta = pi * static_cast<double>(k) / static_cast<double>(steps_per_half);
      const double c = std::cos(theta), sn = std::sin(theta);
      s.at.push_back({
          {-0.5 - 0.5 * c, -0.5 * sn},
          {-0.5 + 0.5 * c, +0.5 * sn},
          {1.0, 0.0},
      });
    } else {
      const double theta = pi * static_cast<double>(k - steps_per_half) / static_cast<double>(steps_per_half);
      const double c = std::cos(theta), sn = std::sin(theta);
      s.at.push_back({
          {0.5 - 0.5 * c, +0.5 * sn},
          {-1.0, 0.0},
          {0.5 + 0.5 * c, -0.5 * sn},
      });
    }
  }
  return s;
}

}  // namespace

int main() {
  calx::verification::Suite s;
  const double pi = std::numbers::pi;

  // ==========================================================================
  // 1. Takens Delay Embedding & Metric Vietoris-Rips Persistent Homology
  // ==========================================================================

  // 1.1 Takens delay embedding of scalar sinusoid recovers an S^1 limit cycle (1 dominant H1 bar).
  {
    const std::size_t n_samples = 24;
    std::vector<double> signal(n_samples);
    for (std::size_t t = 0; t < n_samples; t++) {
      signal[t] = std::sin(2.0 * pi * static_cast<double>(t) / 16.0);
    }
    // Delay = 4 is quarter-period for period 16 => (sin(theta), cos(theta)) unit circle!
    const auto cloud = takens_embed(signal, 2, 4);
    s.require("takens_embed scalar shape matches N - (d-1)*tau",
              cloud.size() == n_samples - 4 && cloud[0].size() == 2);

    // Take one full period (16 points on the unit circle) and compute Rips persistence.
    // Note: at max_radius = 2.05 (> diameter 2), the 2-skeleton is the complete 2-skeleton of
    // Delta^15, whose exact Z/2 Betti numbers are (beta_0=1, beta_1=0, beta_2=C(15,3)=455).
    std::vector<std::vector<double>> cycle(cloud.begin(), cloud.begin() + 16);
    const auto ph = rips_persistent_homology(cycle, 2.05, 2);
    s.require("Takens limit cycle yields 1 dominant finite H1 loop and exact 2-skeleton Betti numbers",
              ph.bars_h1.size() == 1 && !ph.bars_h1[0].is_essential &&
                  ph.max_lifetime_h1 > 1.2 && ph.betti_at(1.0) == std::array<std::size_t, 3>{1, 1, 0} &&
                  ph.betti_at_max_radius == std::array<std::size_t, 3>{1, 0, 455});

    // Multivariate Takens embedding shape & values.
    std::vector<std::vector<double>> mv{{1.0, 2.0}, {3.0, 4.0}, {5.0, 6.0}, {7.0, 8.0}};
    const auto mv_emb = takens_embed(mv, 2, 2);
    s.require("takens_embed multivariate concatenates delayed channels exactly",
              mv_emb.size() == 2 && mv_emb[0] == std::vector<double>({1.0, 2.0, 5.0, 6.0}) &&
                  mv_emb[1] == std::vector<double>({3.0, 4.0, 7.0, 8.0}));
  }

  // 1.2 Exact analytical Vietoris-Rips persistence of regular 12-gon on unit circle S^1:
  //     H1 birth = 2 sin(pi/12), H1 death = sqrt(3) (Adamaszek-Adams 2017);
  //     H0 has 11 equal bars of lifetime 2 sin(pi/12) => persistence_entropy_h0 = ln(11).
  std::vector<std::vector<double>> circle12;
  circle12.reserve(12);
  for (std::size_t i = 0; i < 12; i++) {
    const double th = 2.0 * pi * static_cast<double>(i) / 12.0;
    circle12.push_back({std::cos(th), std::sin(th)});
  }
  const auto ph_s1 = rips_persistent_homology(circle12, 2.1, 2);
  const double expected_b1 = 2.0 * std::sin(pi / 12.0);
  const double expected_d1 = std::sqrt(3.0);
  s.require("Rips S^1 (12-gon) produces exact 1 finite H1 bar and valid LossManifest",
            ph_s1.bars_h1.size() == 1 && !ph_s1.bars_h1[0].is_essential &&
                !ph_s1.loss_manifest.preserved.empty() && !ph_s1.loss_manifest.lost.empty() &&
                !ph_s1.loss_manifest.reversible);
  s.check("Rips S^1 H1 birth radius matches 2*sin(pi/12)",
          ph_s1.bars_h1[0].birth_radius - expected_b1, 1e-12);
  s.check("Rips S^1 H1 death radius matches sqrt(3)",
          *ph_s1.bars_h1[0].death_radius - expected_d1, 1e-12);
  s.check("Rips S^1 H0 persistence entropy matches ln(11)",
          ph_s1.persistence_entropy_h0 - std::log(11.0), 1e-12);
  s.check("Rips S^1 single-bar H1 persistence entropy is 0",
          ph_s1.persistence_entropy_h1, 1e-12);

  // 1.3 Hollow octahedron S^2 in R^3 with max_dim = 3: exact H2 sphere born at sqrt(2), dies at 2.
  {
    const std::vector<std::vector<double>> oct{
        {1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1},
    };
    const auto ph_s2 = rips_persistent_homology(oct, 2.1, 3);
    s.require("Rips S^2 octahedron (max_dim=3) detects exact H2 sphere class",
              ph_s2.bars_h2.size() == 1 && !ph_s2.bars_h2[0].is_essential &&
                  ph_s2.betti_at(1.6) == std::array<std::size_t, 3>{1, 0, 1} &&
                  ph_s2.betti_at_max_radius == std::array<std::size_t, 3>{1, 0, 0});
    s.check("Rips S^2 octahedron H2 lifetime matches 2 - sqrt(2)",
            ph_s2.max_lifetime_h2 - (2.0 - std::sqrt(2.0)), 1e-12);
  }

  // 1.4 Arbitrary non-Euclidean metric space: quantum trace distance matrix of 4 Bloch equator states.
  {
    // States |+>, |+i>, |->, |-i>: adjacent trace dist = 1/sqrt(2), antipodal = 1.
    const double adj = std::sqrt(0.5);
    calx::linalg::Matrix Dq(4);
    for (std::size_t i = 0; i < 4; i++) {
      for (std::size_t j = 0; j < 4; j++) {
        if (i == j) Dq(i, j) = 0.0;
        else if ((i + 2) % 4 == j) Dq(i, j) = 1.0;
        else Dq(i, j) = adj;
      }
    }
    const auto ph_q = rips_persistent_homology_from_distances(Dq, 1.1, 2);
    s.require("Quantum trace-distance Rips homology recovers equatorial H1 cycle",
              ph_q.bars_h1.size() == 1 && !ph_q.bars_h1[0].is_essential &&
                  std::fabs(ph_q.bars_h1[0].birth_radius - adj) < 1e-12 &&
                  std::fabs(*ph_q.bars_h1[0].death_radius - 1.0) < 1e-12);
  }

  // 1.5 Exact Hungarian 1-Wasserstein & Mendelsohn-Dulmage bottleneck distances + metric axioms.
  {
    auto mk = [](double b, double d) {
      MetricPersistenceBar bar;
      bar.dimension = 1;
      bar.birth_radius = b;
      bar.death_radius = d;
      bar.is_essential = false;
      return bar;
    };
    const std::vector<MetricPersistenceBar> d1{mk(0.0, 2.0), mk(1.0, 5.0)};
    const std::vector<MetricPersistenceBar> d2{mk(0.0, 2.5), mk(1.2, 4.8), mk(3.0, 3.4)};
    const std::vector<MetricPersistenceBar> d3{mk(0.1, 2.1), mk(0.9, 5.3)};

    const double w12 = diagram_wasserstein_1(d1, d2);
    const double w21 = diagram_wasserstein_1(d2, d1);
    const double b12 = diagram_bottleneck(d1, d2);
    const double b21 = diagram_bottleneck(d2, d1);

    s.check("Exact 1-Wasserstein matches analytical optimal matching (0.9)", w12 - 0.9, 1e-12);
    s.check("Exact bottleneck matches analytical optimal matching (0.5)", b12 - 0.5, 1e-12);
    s.require("Persistence diagram distances satisfy identity, symmetry, triangle inequality & d_B <= W_1",
              std::fabs(diagram_wasserstein_1(d1, d1)) < 1e-12 &&
                  std::fabs(diagram_bottleneck(d1, d1)) < 1e-12 &&
                  std::fabs(w12 - w21) < 1e-12 &&
                  std::fabs(b12 - b21) < 1e-12 &&
                  b12 <= w12 + 1e-12 &&
                  diagram_wasserstein_1(d1, d3) <= w12 + diagram_wasserstein_1(d2, d3) + 1e-12 &&
                  diagram_bottleneck(d1, d3) <= b12 + diagram_bottleneck(d2, d3) + 1e-12);

    // Gromov-Hausdorff bottleneck stability: perturb circle12 by <= eps = 0.05 => d_B <= 2*eps.
    const double eps = 0.05;
    auto perturbed = circle12;
    for (std::size_t i = 0; i < perturbed.size(); i++) {
      const double sgn = (i % 2 == 0) ? 1.0 : -1.0;
      perturbed[i][0] += sgn * eps * 0.6;
      perturbed[i][1] -= sgn * eps * 0.8;
    }
    const auto ph_pert = rips_persistent_homology(perturbed, 2.2, 2);
    const double db_stab = diagram_bottleneck(ph_s1, ph_pert, 1);
    s.check("Bottleneck stability theorem d_B(H1(X), H1(X')) <= 2*eps", db_stab, 2.0 * eps + 1e-12);
  }

  // ==========================================================================
  // 2. Discrete Conley Index & Morse Decomposition
  // ==========================================================================

  // 2.1 Double-well gradient Ulam map: 1 repeller (cell 3) -> transient cells {1,2,4,5} -> 2 attractors {0}, {6}.
  {
    calx::linalg::Matrix T(7);
    T(0, 0) = 1.0;
    T(1, 0) = 1.0;
    T(2, 1) = 1.0;
    T(3, 3) = 0.5;
    T(3, 2) = 0.25;
    T(3, 4) = 0.25;
    T(4, 5) = 1.0;
    T(5, 6) = 1.0;
    T(6, 6) = 1.0;
    // Add weak sub-threshold noise edge 0 -> 1 of weight 0.05 to verify threshold filtering.
    T(0, 1) = 0.05;

    const auto cm = conley_morse_decomposition(T, 0.1);
    s.require("Double-well Morse decomposition counts 1 repeller, 2 attractors, 4 transient cells",
              cm.morse_sets.size() == 3 && cm.n_repellers == 1 && cm.n_attractors == 2 &&
                  cm.n_saddles == 0 && cm.transient_cells == std::vector<std::size_t>({1, 2, 4, 5}) &&
                  std::fabs(cm.transient_fraction - 4.0 / 7.0) < 1e-12 &&
                  cm.condensation_acyclic && cm.morse_poset_acyclic &&
                  cm.morse_poset_edges.size() == 2);

    const std::size_t r_id = *cm.cell_to_morse_set[3];
    const std::size_t a0_id = *cm.cell_to_morse_set[0];
    const std::size_t a6_id = *cm.cell_to_morse_set[6];
    const auto& R = cm.morse_sets[r_id];
    const auto& A0 = cm.morse_sets[a0_id];
    const auto& A6 = cm.morse_sets[a6_id];
    s.require("Double-well Conley indices: attractors (b0=1,b1=0,chi=+1), 1D repeller (b0=0,b1=1,chi=-1)",
              R.kind == MorseSetKind::Repeller && R.conley_betti_0 == 0 && R.conley_betti_1 == 1 &&
                  R.conley_euler_characteristic == -1 && R.exit_set == std::vector<std::size_t>({2, 4}) &&
                  A0.kind == MorseSetKind::Attractor && A0.conley_betti_0 == 1 && A0.conley_betti_1 == 0 &&
                  A0.conley_euler_characteristic == 1 && A0.exit_set.empty() &&
                  A6.kind == MorseSetKind::Attractor && A6.conley_betti_0 == 1 && A6.conley_betti_1 == 0 &&
                  A6.conley_euler_characteristic == 1);
  }

  // 2.2 Multi-tier system: Repeller (0) -> Saddle (1) -> Fixed Attractor (2) & Periodic Orbit (3->4->5->3),
  //     plus direct heteroclinic bypass 0 -> 2 (verifying Hasse transitive reduction) and Isolated fixed point (6).
  {
    std::vector<std::vector<std::size_t>> adj(7);
    adj[0] = {0, 1, 2};  // Repeller
    adj[1] = {1, 2, 3};  // Saddle
    adj[2] = {2};        // Fixed Attractor
    adj[3] = {4};        // Periodic Orbit Attractor (3-cycle)
    adj[4] = {5};
    adj[5] = {3};
    adj[6] = {6};        // Isolated fixed point

    const auto cm = conley_morse_decomposition(7, adj);
    const auto& S = cm.morse_sets[*cm.cell_to_morse_set[1]];
    const auto& P = cm.morse_sets[*cm.cell_to_morse_set[3]];
    const auto& I = cm.morse_sets[*cm.cell_to_morse_set[6]];

    s.require("Multi-tier Morse decomposition classifies Repeller, Saddle, 2 Attractors (fixed + periodic), Isolated",
              cm.morse_sets.size() == 5 && cm.n_repellers == 1 && cm.n_saddles == 1 &&
                  cm.n_attractors == 2 && cm.n_isolated == 1 && cm.transient_cells.empty() &&
                  cm.morse_poset_acyclic && cm.morse_poset_edges.size() == 3 &&
                  cm.morse_reachability_edges.size() == 5);
    s.require("Periodic orbit Conley index (b0=1, b1=1, chi=0), saddle (b0=0, b1=1, chi=-1), isolated (b0=1, b1=0, chi=+1)",
              P.kind == MorseSetKind::Attractor && P.conley_betti_0 == 1 && P.conley_betti_1 == 1 &&
                  P.conley_euler_characteristic == 0 &&
                  S.kind == MorseSetKind::Saddle && S.conley_betti_0 == 0 && S.conley_betti_1 == 1 &&
                  S.conley_euler_characteristic == -1 &&
                  I.kind == MorseSetKind::IsolatedFixedOrPeriodic && I.conley_betti_0 == 1 &&
                  I.conley_betti_1 == 0 && I.conley_euler_characteristic == 1);
  }

  // ==========================================================================
  // 3. Dynamical Braiding + Experimental Temperley-Lieb / Yang-Baxter Lift
  // ==========================================================================

  // 3.1 Certified 3-strand pseudo-Anosov trajectory (sigma_1 sigma_2^{-1}) via kinesis::braids.
  {
    const auto samples = make_pseudo_anosov_samples(40);
    kinesis::braids::Assumptions A;
    // Max speed of moving point on radius 0.5 semicircle over duration 1 is 0.5*pi ~= 1.571; use 2.0.
    A.speed = {2.0};
    A.error = 0.005;
    A.angle = 0.0;

    const auto dyn = analyze_dynamical_braid(samples, A);
    const double phi_gold = 0.5 * (1.0 + std::sqrt(5.0));
    const double exact_entropy = 2.0 * std::log(phi_gold);  // log((3 + sqrt(5))/2) ~= 0.96242365

    s.require("Certified pseudo-Anosov trajectory reads exact braid s1 s2^-1 with positive margin",
              dyn.has_certificate && dyn.certified && dyn.certificate_margin > 0.0 &&
                  dyn.braid.word == std::vector<int>({1, -2}) && dyn.writhe == 0 &&
                  !dyn.is_trivial && !dyn.is_pure && dyn.entropy_settled &&
                  dyn.braiding_exponent > 0.0);
    s.check("Pseudo-Anosov s1 s2^-1 Dynnikov entropy matches 2*ln(phi)",
            dyn.dynnikov_entropy - exact_entropy, 1e-7);
    s.check("Pseudo-Anosov s1 s2^-1 Burau lower bound matches 2*ln(phi) for 3 strands",
            dyn.burau_entropy_lower_bound - exact_entropy, 1e-4);
  }

  // 3.2 Dehornoy handle reduction (Artin braid relation identity) and figure-eight knot Alexander polynomial.
  {
    const morphe::algebra::Braid trivial_comm(3, {1, 2, 1, -2, -1, -2});
    const auto res_triv = analyze_dynamical_braid(trivial_comm);
    s.require("Dehornoy handle reduction proves s1 s2 s1 s2^-1 s1^-1 s2^-1 is trivial with zero entropy",
              res_triv.word_length == 6 && res_triv.reduced_word_length == 0 &&
                  res_triv.is_trivial && res_triv.writhe == 0 &&
                  std::fabs(res_triv.dynnikov_entropy) < 1e-12);

    const morphe::algebra::Braid fig8(3, {1, -2, 1, -2});
    const auto res_fig8 = analyze_dynamical_braid(fig8);
    const double exact_fig8_ent = 4.0 * std::log(0.5 * (1.0 + std::sqrt(5.0)));
    s.require("Figure-eight braid (s1 s2^-1)^2 has Alexander polynomial 1 - 3t + t^2 (degree 2)",
              res_fig8.alexander_computed && res_fig8.alexander_degree == 2 &&
                  res_fig8.alexander_str == "1 - 3t + t^2" && res_fig8.writhe == 0);
    s.check("Figure-eight braid Dynnikov entropy matches 4*ln(phi)",
            res_fig8.dynnikov_entropy - exact_fig8_ent, 1e-7);
  }

  // 3.3 Experimental Temperley-Lieb U_q(sl_2) spin-1/2 representation on (C^2)^n (n = 4, generic phi).
  {
    const morphe::algebra::Braid b4(4, {1, 2, -3, 1, -2});
    const double phi = 0.63;
    const auto tl = temperley_lieb_braid_rep(b4, phi);

    s.check("TL_4 U_q(sl_2) idempotence ||e_i^2 - d e_i||_F", tl.max_idempotence_error, 1e-13);
    s.check("TL_4 U_q(sl_2) cubic relation ||e_i e_{i+-1} e_i - e_i||_F", tl.max_tl_relation_error, 1e-13);
    s.check("TL_4 U_q(sl_2) Artin braid relation ||R_i R_{i+1} R_i - R_{i+1} R_i R_{i+1}||_F",
            tl.max_braid_relation_error, 1e-13);
    s.check("TL_4 U_q(sl_2) far commutation ||R_i R_j - R_j R_i||_F", tl.max_far_commutation_error, 1e-13);
    s.check("TL_4 U_q(sl_2) exact inverse ||R_i R_i^{-1} - I||_F", tl.max_inverse_error, 1e-13);
    s.check("TL_4 U_q(sl_2) spin-flip pseudo-unitarity ||R_i^dag J R_i - J||_F",
            tl.max_spin_flip_unitarity_error, 1e-13);

    // At phi = pi/2 (A = i, d = 2), e_i is strictly Hermitian and R_i is strictly unitary on (C^2)^n.
    const auto tl_unitary_pt = temperley_lieb_braid_rep(b4, 0.5 * pi);
    s.check("TL_4 U_q(sl_2) at A=i (d=2) strict unitarity ||R_i^dag R_i - I||_F",
            tl_unitary_pt.max_unitarity_error, 1e-13);

    // Braid group homomorphism invariance: U(s1 s2 s1) == U(s2 s1 s2).
    const auto rep_lhs = temperley_lieb_braid_rep(morphe::algebra::Braid(3, {1, 2, 1}), phi);
    const auto rep_rhs = temperley_lieb_braid_rep(morphe::algebra::Braid(3, {2, 1, 2}), phi);
    s.check("TL_3 homomorphism invariance ||U(s1 s2 s1) - U(s2 s1 s2)||_F",
            detail::frobenius_diff(rep_lhs.braid_matrix, rep_rhs.braid_matrix), 1e-13);

    // Exact Kauffman / Jones polynomial verification: unknot, trefoil 3_1, and figure-eight 4_1.
    const Complex t = std::polar(1.0, -4.0 * phi);
    const Complex t_inv = std::conj(t);
    const auto tl_unknot = temperley_lieb_braid_rep(morphe::algebra::Braid(4, {1, 2, 3}), phi);
    const auto tl_trefoil = temperley_lieb_braid_rep(morphe::algebra::Braid(2, {1, 1, 1}), phi);
    const auto tl_fig8 = temperley_lieb_braid_rep(morphe::algebra::Braid(3, {1, -2, 1, -2}), phi);
    const Complex expected_trefoil = t + t * t * t - t * t * t * t;
    const Complex expected_fig8 = t_inv * t_inv - t_inv + Complex(1.0, 0.0) - t + t * t;

    s.check("TL_4 unknot (s1 s2 s3) Jones evaluation matches 1",
            std::abs(tl_unknot.jones_bracket_value - Complex(1.0, 0.0)), 1e-13);
    s.check("TL_2 trefoil (s1^3) Jones evaluation matches t + t^3 - t^4",
            std::abs(tl_trefoil.jones_bracket_value - expected_trefoil), 1e-13);
    s.check("TL_3 figure-eight (s1 s2^-1)^2 Jones evaluation matches t^-2 - t^-1 + 1 - t + t^2",
            std::abs(tl_fig8.jones_bracket_value - expected_fig8), 1e-13);
  }

  // 3.4 Strictly Unitary Jones-Wenzl C*-Algebra Path Representation (Fibonacci k=5 & Ising k=4).
  {
    const morphe::algebra::Braid fig8_3(3, {1, -2, 1, -2});
    const morphe::algebra::Braid braid4(4, {1, 2, -3, 1, -2});
    const auto fib4 = temperley_lieb_unitary_path_rep(braid4, 5);   // d = (1 + sqrt(5))/2
    const auto ising4 = temperley_lieb_unitary_path_rep(braid4, 4); // d = sqrt(2)

    s.check("Unitary Jones-Wenzl (k=5 Fibonacci, n=4) Hermiticity ||e_i^dag - e_i||_F",
            fib4.max_hermiticity_error, 1e-13);
    s.check("Unitary Jones-Wenzl (k=5 Fibonacci, n=4) idempotence ||e_i^2 - d e_i||_F",
            fib4.max_idempotence_error, 1e-13);
    s.check("Unitary Jones-Wenzl (k=5 Fibonacci, n=4) TL relation ||e_i e_{i+-1} e_i - e_i||_F",
            fib4.max_tl_relation_error, 1e-13);
    s.check("Unitary Jones-Wenzl (k=5 Fibonacci, n=4) strict unitarity ||R_i^dag R_i - I||_F",
            fib4.max_unitarity_error, 1e-13);
    s.check("Unitary Jones-Wenzl (k=5 Fibonacci, n=4) Artin braid ||R_i R_{i+1} R_i - R_{i+1} R_i R_{i+1}||_F",
            fib4.max_braid_relation_error, 1e-13);
    s.check("Unitary Jones-Wenzl (k=5 Fibonacci, n=4) full braid unitarity ||U^dag U - I||_F",
            fib4.braid_unitarity_error, 1e-13);
    s.check("Unitary Jones-Wenzl (k=4 Ising, n=4) strict unitarity ||R_i^dag R_i - I||_F",
            ising4.max_unitarity_error, 1e-13);

    double max_unit_circle_err = 0.0;
    for (const Complex& lam : fib4.eigenvalues) {
      max_unit_circle_err = std::max(max_unit_circle_err, std::fabs(std::abs(lam) - 1.0));
    }
    s.check("Unitary Jones-Wenzl U(beta) eigenvalues all lie on unit circle S^1",
            max_unit_circle_err, 1e-12);

    const auto id_fib = temperley_lieb_unitary_path_rep(morphe::algebra::Braid(4, {}), 5);
    s.require("Spectral phase spread is 0 for identity braid and positive for non-trivial braid",
              std::fabs(id_fib.spectral_phase_spread) < 1e-12 && fib4.spectral_phase_spread > 0.1);

    // Cross-representation Jones polynomial agreement on figure-eight knot at k=5.
    const auto fib_fig8 = temperley_lieb_unitary_path_rep(fig8_3, 5);
    const auto uq_fig8 = temperley_lieb_braid_rep(fig8_3, fib_fig8.phi);
    const Complex t5 = std::polar(1.0, -4.0 * fib_fig8.phi);
    const Complex t5_inv = std::conj(t5);
    const Complex exact_v41 = t5_inv * t5_inv - t5_inv + Complex(1.0, 0.0) - t5 + t5 * t5;
    s.check("Cross-rep Jones polynomial agreement (Unitary Path vs U_q(sl_2) vs exact V_{4_1})",
            std::max(std::abs(fib_fig8.jones_bracket_value - exact_v41),
                     std::abs(fib_fig8.jones_bracket_value - uq_fig8.jones_bracket_value)),
            1e-12);
  }

  // ==========================================================================
  // 4. Discrete Topological Band Invariants: FHS Chern Number & Bott Index
  // ==========================================================================

  // 4.1 QWZ momentum-space FHS Chern number phase diagram: m in {-3, -1, +1, +3} -> {0, +1, -1, 0}.
  {
    const std::size_t nk = 16;
    const auto q_m3 = qwz_chern_model(nk, -3.0);
    const auto q_m1 = qwz_chern_model(nk, -1.0);
    const auto q_p1 = qwz_chern_model(nk, +1.0);
    const auto q_p3 = qwz_chern_model(nk, +3.0);

    const auto c_m3 = discrete_chern_number(nk, nk, q_m3.lower_band_states);
    const auto c_m1 = discrete_chern_number(nk, nk, q_m1.lower_band_states);
    const auto c_p1 = discrete_chern_number(nk, nk, q_p1.lower_band_states);
    const auto c_p3 = discrete_chern_number(nk, nk, q_p3.lower_band_states);

    s.require("FHS Chern QWZ topological phase transitions C1(-3)=0, C1(-1)=+1, C1(+1)=-1, C1(+3)=0",
              c_m3.chern_integer == 0 && c_m1.chern_integer == 1 &&
                  c_p1.chern_integer == -1 && c_p3.chern_integer == 0);
    s.check("FHS Chern exact integer quantization error across all QWZ phases",
            std::max({c_m3.quantization_error, c_m1.quantization_error,
                      c_p1.quantization_error, c_p3.quantization_error}),
            1e-13);

    // Projector-grid Chern matches eigenvector-grid Chern identically.
    const auto cp_m1 = discrete_chern_number_from_projectors(nk, nk, q_m1.lower_band_projectors);
    const auto cp_p1 = discrete_chern_number_from_projectors(nk, nk, q_p1.lower_band_projectors);
    s.require("FHS Chern from band projectors matches eigenvector grid (+1 and -1)",
              cp_m1.chern_integer == 1 && cp_p1.chern_integer == -1 &&
                  cp_m1.quantization_error < 1e-13 && cp_p1.quantization_error < 1e-13);

    // Exact local U(1) Bloch gauge invariance of every plaquette Berry curvature F_12(k).
    auto gauged_states = q_m1.lower_band_states;
    for (std::size_t idx = 0; idx < gauged_states.size(); idx++) {
      const double theta = 1.7320508 * static_cast<double>(idx * idx + 3 * idx + 1);
      const Complex phase = std::polar(1.0, theta);
      for (Complex& amp : gauged_states[idx]) amp *= phase;
    }
    const auto c_gauged = discrete_chern_number(nk, nk, gauged_states);
    double max_curv_diff = 0.0;
    for (std::size_t i = 0; i < c_m1.berry_curvature.size(); i++) {
      max_curv_diff = std::max(max_curv_diff, std::fabs(c_gauged.berry_curvature[i] - c_m1.berry_curvature[i]));
    }
    s.check("FHS plaquette Berry curvature exact local U(1) gauge invariance", max_curv_diff, 1e-13);

    // Multi-band non-Abelian Slater-determinant FHS Chern: QWZ(-1) (+) QWZ(-1) => C1 = +2,
    // scrambled by a k-dependent U(2) frame rotation at every k-point!
    std::vector<std::vector<std::vector<Complex>>> two_band_plus(nk * nk);
    std::vector<std::vector<std::vector<Complex>>> two_band_zero(nk * nk);
    for (std::size_t i = 0; i < nk * nk; i++) {
      const auto& v1 = q_m1.lower_band_states[i];
      const auto& v2 = q_p1.lower_band_states[i];
      std::vector<Complex> b0{v1[0], v1[1], Complex(0, 0), Complex(0, 0)};
      std::vector<Complex> b1{Complex(0, 0), Complex(0, 0), v1[0], v1[1]};
      std::vector<Complex> z1{Complex(0, 0), Complex(0, 0), v2[0], v2[1]};

      // Deterministic k-dependent U(2) mixing matrix.
      const double ang = 0.41 * static_cast<double>(i);
      const Complex ph = std::polar(1.0, 0.77 * static_cast<double>(i));
      const double c = std::cos(ang), sn = std::sin(ang);
      std::vector<Complex> m0(4), m1(4);
      for (std::size_t r = 0; r < 4; r++) {
        m0[r] = c * b0[r] + sn * ph * b1[r];
        m1[r] = -sn * std::conj(ph) * b0[r] + c * b1[r];
      }
      two_band_plus[i] = {std::move(m0), std::move(m1)};
      two_band_zero[i] = {b0, z1};
    }
    const auto c_multi_2 = discrete_chern_number_multiband(nk, nk, two_band_plus);
    const auto c_multi_0 = discrete_chern_number_multiband(nk, nk, two_band_zero);
    s.require("Multi-band U(2) gauge-scrambled FHS Chern computes exact C1=+2 and C1=0",
              c_multi_2.chern_integer == 2 && c_multi_2.quantization_error < 1e-13 &&
                  c_multi_0.chern_integer == 0 && c_multi_0.quantization_error < 1e-13);
  }

  // 4.2 Loring-Hastings Real-Space Bott Index on clean 6x6 QWZ torus across all 4 topological phases.
  {
    const std::size_t L = 6;
    const auto rs_m3 = qwz_real_space_model(L, L, -3.0);
    const auto rs_m1 = qwz_real_space_model(L, L, -1.0);
    const auto rs_p1 = qwz_real_space_model(L, L, +1.0);
    const auto rs_p3 = qwz_real_space_model(L, L, +3.0);

    const auto b_m3 = bott_index(rs_m3.occupied_projector, rs_m3.x_coords, rs_m3.y_coords,
                                 static_cast<double>(L), static_cast<double>(L));
    const auto b_m1 = bott_index(rs_m1.occupied_projector, rs_m1.x_coords, rs_m1.y_coords,
                                 static_cast<double>(L), static_cast<double>(L));
    const auto b_p1 = bott_index(rs_p1.occupied_projector, rs_p1.x_coords, rs_p1.y_coords,
                                 static_cast<double>(L), static_cast<double>(L));
    const auto b_p3 = bott_index(rs_p3.occupied_projector, rs_p3.x_coords, rs_p3.y_coords,
                                 static_cast<double>(L), static_cast<double>(L));

    s.require("Real-space Bott index matches FHS Chern on 6x6 QWZ: B(-3)=0, B(-1)=+1, B(+1)=-1, B(+3)=0",
              b_m3.bott_integer == 0 && b_m1.bott_integer == 1 &&
                  b_p1.bott_integer == -1 && b_p3.bott_integer == 0 &&
                  b_m1.gap_open && b_p1.gap_open && b_m1.commutator_norm > 0.0);
    s.check("Real-space Bott index integer quantization error across clean QWZ phases",
            std::max({b_m3.quantization_error, b_m1.quantization_error,
                      b_p1.quantization_error, b_p3.quantization_error}),
            1e-10);

    // 4.3 Topological protection under translational-symmetry-breaking spatial on-site disorder!
    std::vector<double> disorder(L * L, 0.0);
    for (std::size_t idx = 0; idx < L * L; idx++) {
      // Deterministic pseudo-random spatial mass disorder in [-0.35, +0.35].
      disorder[idx] = 0.35 * std::sin(1.6180339887 * static_cast<double>(idx * idx + 5 * idx + 2));
    }
    const auto rs_dis = qwz_real_space_model(L, L, -1.0, disorder);
    const auto b_dis = bott_index(rs_dis.occupied_projector, rs_dis.x_coords, rs_dis.y_coords,
                                  static_cast<double>(L), static_cast<double>(L));
    s.require("Disordered non-periodic real-space QWZ preserves Bott index = +1 with open gap",
              rs_dis.spectral_gap > 0.5 && b_dis.gap_open && b_dis.bott_integer == 1);
    s.check("Disordered QWZ Bott index integer quantization error", b_dis.quantization_error, 1e-10);
  }

  // 4.4 Defensive input validation (rejecting NaN/Inf, invalid dimensions, non-Hermitian/non-idempotent inputs).
  {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();

    calx::linalg::Matrix asym(2);
    asym(0, 1) = 1.0;
    asym(1, 0) = 2.0;

    calx::linalg::Matrix neg_t(2);
    neg_t(0, 1) = -0.5;

    Operator non_proj(2);
    non_proj(0, 0) = 2.0;  // 2^2 = 4 != 2

    const bool all_rejected =
        throws_invalid_argument([&] { takens_embed({1.0, nan, 3.0}, 2, 1); }) &&
        throws_invalid_argument([&] { takens_embed({1.0, 2.0}, 3, 1); }) &&
        throws_invalid_argument([&] { rips_persistent_homology_from_distances(asym, 2.0, 2); }) &&
        throws_invalid_argument([&] { rips_persistent_homology_from_distances(calx::linalg::Matrix(2), -1.0, 2); }) &&
        throws_invalid_argument([&] { conley_morse_decomposition(neg_t, 0.0); }) &&
        throws_invalid_argument([&] { conley_morse_decomposition(2, {{0, 5}, {1}}); }) &&
        throws_invalid_argument([&] { temperley_lieb_braid_rep(morphe::algebra::Braid(7, {1}), 0.5); }) &&
        throws_invalid_argument([&] { temperley_lieb_braid_rep(morphe::algebra::Braid(3, {1}), inf); }) &&
        throws_invalid_argument([&] { temperley_lieb_unitary_path_rep(morphe::algebra::Braid(3, {1}), 2); }) &&
        throws_invalid_argument([&] { bott_index(non_proj, {0.0, 1.0}, {0.0, 1.0}, 2.0, 2.0); }) &&
        throws_invalid_argument([&] { qwz_chern_model(1, -1.0); });

    s.require("Strict validation rejects NaN/Inf, invalid shapes, asymmetric distances, out-of-range strands & non-projectors",
              all_rejected);
  }

  // =========================================================================
  // 5. Hardening Regression Tests (M2, M3, M7)
  // =========================================================================

  // 5.1 M2: Direct complex Hermitian Jacobi eigensolver is scale-invariant down to ||H|| = 1e-10 and 1e-15.
  {
    const double s10 = 1e-10;
    const Operator H10 = Complex(s10, 0.0) * physis::quantum::pauli_z();
    const auto eig10 = detail::hermitian_eigen(H10);

    // Rotated complex 2x2 Hermitian matrix at scale 1e-15.
    const double s15 = 1e-15;
    Operator H15(2);
    H15(0, 0) = Complex(0.5 * s15, 0.0);
    H15(1, 1) = Complex(-0.5 * s15, 0.0);
    H15(0, 1) = Complex(0.0, -s15);
    H15(1, 0) = Complex(0.0, s15);
    const auto eig15 = detail::hermitian_eigen(H15);
    const double expected_lam15 = std::hypot(0.5, 1.0) * s15;

    Complex ip15(0.0, 0.0);
    for (std::size_t i = 0; i < 2; i++) ip15 += std::conj(eig15.vectors[0][i]) * eig15.vectors[1][i];

    s.require("M2: Direct complex Jacobi hermitian_eigen solves 1e-10*sigma_z and 1e-15 complex Hermitian accurately",
              eig10.values.size() == 2 &&
                  std::fabs(eig10.values[0] + s10) < 1e-13 * s10 &&
                  std::fabs(eig10.values[1] - s10) < 1e-13 * s10 &&
                  std::fabs(eig15.values[0] + expected_lam15) < 1e-13 * expected_lam15 &&
                  std::fabs(eig15.values[1] - expected_lam15) < 1e-13 * expected_lam15 &&
                  std::abs(ip15) < 1e-14);
  }

  // 5.2 M3: complex_eigenvalues deflation handles tiny-diagonal shift matrix cleanly.
  {
    Operator C4(4);
    C4(0, 1) = Complex(1.0, 0.0);
    C4(1, 2) = Complex(1.0, 0.0);
    C4(2, 3) = Complex(1.0, 0.0);
    C4(3, 0) = Complex(1.0, 0.0);
    for (std::size_t i = 0; i < 4; i++) C4(i, i) = Complex(1e-17, 0.0);
    const auto eigs = detail::complex_eigenvalues(C4);
    const std::vector<Complex> targets{Complex(1, 0), Complex(0, 1), Complex(-1, 0), Complex(0, -1)};
    double max_err = 0.0;
    for (const Complex& t : targets) {
      double best = 1e9;
      for (const Complex& ev : eigs) best = std::min(best, std::abs(ev - t));
      max_err = std::max(max_err, best);
    }
    s.check("M3: complex_eigenvalues converges cleanly on tiny-diagonal cyclic permutation matrix", max_err, 1e-12);
  }

  // 5.3 M7: Huge level_k TL path rep (no OOM), projector idempotency, unnormalized FHS frames & Bott orthonormality.
  {
    const morphe::algebra::Braid b3(3, {1, -2});
    const auto tl_huge = temperley_lieb_unitary_path_rep(b3, 1000000000ULL);

    // Unnormalized FHS frames scaled by 1e-8 still recover exact C_1 = +1.
    const std::size_t nk = 10;
    const auto qwz = qwz_chern_model(nk, -1.0);
    std::vector<std::vector<std::vector<Complex>>> scaled_frames(nk * nk);
    for (std::size_t i = 0; i < nk * nk; i++) {
      auto psi = qwz.lower_band_states[i];
      for (Complex& c : psi) c *= 1e-8;
      scaled_frames[i] = {std::move(psi)};
    }
    const auto c_scaled = discrete_chern_number_multiband(nk, nk, scaled_frames);

    // Non-idempotent projector grid rejected.
    auto bad_projs = qwz.lower_band_projectors;
    bad_projs[0] = Complex(2.0, 0.0) * bad_projs[0];

    // Non-orthonormal basis rejected by bott_index_from_basis.
    std::vector<std::vector<Complex>> bad_basis{{Complex(2.0, 0.0), Complex(0.0, 0.0)}};

    s.require("M7: Huge level_k TL avoids OOM; unnormalized FHS works; non-idempotent P & non-orthonormal Bott rejected",
              tl_huge.braid_unitarity_error < 1e-13 && tl_huge.max_braid_relation_error < 1e-13 &&
                  c_scaled.chern_integer == 1 && c_scaled.quantization_error < 1e-12 &&
                  c_scaled.min_link_overlap > 0.5 &&
                  throws_invalid_argument([&] { (void)discrete_chern_number_from_projectors(nk, nk, bad_projs); }) &&
                  throws_invalid_argument([&] { (void)bott_index_from_basis(bad_basis, {0.0, 1.0}, {0.0, 0.0}, 2.0, 2.0); }));
  }

  return s.done();
}
