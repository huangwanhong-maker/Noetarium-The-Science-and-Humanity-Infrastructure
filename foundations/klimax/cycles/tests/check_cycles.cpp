// Comprehensive pure C++20 verification suite for klimax::cycles (ADR 0197):
//   1. analyze_cycle_circulation:
//      Exact gradient null (oint dPhi = 0, non_conservative_fraction = 0, curl = 0),
//      exact discrete Helmholtz-Hodge orthogonality & Pythagorean norm conservation,
//      2-cell discrete Stokes theorem, gradient-invariance of circulations,
//      exact Johnson elementary cycle enumeration (|V| <= 12), and spanning-forest
//      fundamental cycle basis + multi-component zero-mean gauge (|V| > 12).
//   2. analyze_nonhermitian_holonomy:
//      Exact analytic d=1 and d=2 monodromy/Floquet gain/phase, Bloch-sphere
//      gauge-invariant discrete Pancharatnam-Berry geometric phase (Omega/2 = pi/4),
//      near-exceptional-point Petermann divergence, non-normal transient snowball
//      surge with rho(M) < 1, and complex d=3, d=4 Householder-Hessenberg QR tests.
//   3. analyze_schnakenberg_affinity:
//      Exact Kolmogorov detailed balance zero-violation null, driven 3-state
//      ratchet exact affinity & current, and 4-state two-cycle exact Schnakenberg
//      entropy-production decomposition identity sum J_alpha A_alpha = Sigma_dot_tot.
//   4. detect_trajectory_snowball:
//      Exact zero Levy area on collinear linear drift, exact time-reversal
//      antisymmetry A(X^rev) = -A(X), reversible ellipse (OscillatoryNoRatchet,
//      nullopt lead time), expanding snowball spiral (ConfirmedSnowballRatchet,
//      calibrated T_crit), already-irreversible clamp, and Gaussian noise null.
//   5. plan_early_intervention:
//      Exact cycle-gain elasticity, hub multi-cycle participation & leverage ranking,
//      exact min-cost subset cutting (single loop, figure-8 shared hub, partial
//      damping), greedy+pruning path (|E| > 14), and runway feasibility verdicts.
//   6. NaN/Inf/degenerate domain sanitization and deterministic reproducibility.

#include <klimax/cycles.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <numbers>
#include <string>
#include <vector>

using namespace klimax::cycles;

int main() {
  calx::verification::Suite s;
  constexpr double kPi = std::numbers::pi;

  // ==========================================================================
  // Section 1: Cycle Enumeration, Helmholtz-Hodge & Discrete Stokes Curl
  // ==========================================================================
  {
    // 1.1 Exact gradient 1-form omega = dPhi on a 4-vertex directed graph with 3 cycles.
    const std::vector<double> phi_true = {1.5, -0.7, 2.3, -1.1};
    auto grad_edge = [&](int u, int v) -> DirectedEdge {
      return DirectedEdge{u, v, phi_true[static_cast<std::size_t>(v)] -
                                    phi_true[static_cast<std::size_t>(u)]};
    };

    CycleCirculationConfig gcfg;
    gcfg.n_vertices = 4;
    gcfg.edges = {
        grad_edge(0, 1), grad_edge(1, 2), grad_edge(2, 0),
        grad_edge(0, 2), grad_edge(2, 3), grad_edge(3, 0),
        grad_edge(1, 3)
    };
    gcfg.two_cells = {TwoCell{{0, 1, 2}}, TwoCell{{0, 2, 3}}};

    const auto grep = analyze_cycle_circulation(gcfg);
    s.require("CIRC-1: Pure gradient 1-form analysis succeeds with exact Johnson enumeration",
              grep.ok && grep.used_exact_johnson && grep.cycles.size() >= 3 &&
                  grep.first_betti_number == 4);
    s.check("CIRC-2: Pure gradient 1-form has zero non_conservative_fraction",
            grep.non_conservative_fraction, 1e-13);
    s.check("CIRC-3: Pure gradient 1-form has zero orthogonality residual |<dPhi, omega_ng>|",
            grep.orthogonality_residual, 1e-13);

    double max_abs_grad_circ = 0.0;
    for (const auto& cyc : grep.cycles) {
      max_abs_grad_circ = std::max(max_abs_grad_circ, std::fabs(cyc.circulation));
    }
    s.check("CIRC-4: Every elementary cycle has exact zero circulation under omega = dPhi",
            max_abs_grad_circ, 1e-12);
    s.require("CIRC-5: Zero snowball cycles and zero 2-cell Stokes curl for exact gradient",
              grep.n_snowball_cycles == 0 && grep.max_abs_curl < 1e-12);

    // 1.2 Pure rotational/snowball 1-form on triangulated square (two 2-cells sharing diagonal).
    //     Triangle 1: 0 -> 1 -> 2 -> 0 (circulation 3.0)
    //     Triangle 2: 0 -> 2 -> 3 -> 0 (using reversed diagonal 2->0 gives curl 1.5; outer 0->1->2->3->0 gives 4.5!)
    CycleCirculationConfig ccfg;
    ccfg.n_vertices = 4;
    ccfg.edges = {
        {0, 1, 1.0},   // e0
        {1, 2, 1.0},   // e1
        {2, 0, 1.0},   // e2 (shared diagonal oriented 2->0)
        {2, 3, 1.25},  // e3
        {3, 0, 1.25}   // e4
    };
    // 2-cell sigma_1 = (0, 1, 2): boundary 0->1 (+1) + 1->2 (+1) + 2->0 (+1) = +3.0
    // 2-cell sigma_2 = (0, 2, 3): boundary 0->2 (-1 via rev e2) + 2->3 (+1.25) + 3->0 (+1.25) = +1.5
    // Outer loop (0, 1, 2, 3): 0->1 (+1) + 1->2 (+1) + 2->3 (+1.25) + 3->0 (+1.25) = +4.5 = sigma_1 + sigma_2!
    ccfg.two_cells = {TwoCell{{0, 1, 2}}, TwoCell{{0, 2, 3}}};
    const auto crep = analyze_cycle_circulation(ccfg);
    s.require("CIRC-6: Triangulated snowball network detects both elementary snowball cycles",
              crep.ok && crep.cycles.size() == 2 && crep.n_snowball_cycles == 2 &&
                  crep.non_conservative_fraction > 0.9);
    s.check("CIRC-7: Discrete Stokes theorem (curl_1 + curl_2 == outer loop circulation = 4.5)",
            std::fabs((crep.two_cell_curls[0].stokes_curl + crep.two_cell_curls[1].stokes_curl) -
                      4.5),
            1e-12);
    const double pyth_err = std::fabs(crep.total_omega_norm * crep.total_omega_norm -
                                      (crep.gradient_norm * crep.gradient_norm +
                                       crep.non_gradient_norm * crep.non_gradient_norm));
    s.check("CIRC-8: Helmholtz-Hodge Pythagorean norm identity ||w||^2 = ||dPhi||^2 + ||w_ng||^2",
            pyth_err, 1e-12);

    // 1.3 Gauge invariance: adding an arbitrary gradient dPsi to ccfg leaves EVERY cycle circulation
    //     and non_gradient_norm strictly invariant!
    const std::vector<double> psi = {3.2, -1.8, 0.9, 4.7};
    CycleCirculationConfig mcfg = ccfg;
    for (auto& e : mcfg.edges) {
      e.weight += psi[static_cast<std::size_t>(e.to)] - psi[static_cast<std::size_t>(e.from)];
    }
    const auto mrep = analyze_cycle_circulation(mcfg);
    s.check("CIRC-9: Adding gradient dPsi leaves non_gradient_norm strictly invariant",
            std::fabs(mrep.non_gradient_norm - crep.non_gradient_norm), 1e-12);
    s.check("CIRC-10: Adding gradient dPsi leaves max cycle circulation & orthogonality exact",
            std::max(std::fabs(mrep.max_circulation - crep.max_circulation),
                     mrep.orthogonality_residual),
            1e-12);

    // 1.4 Large graph (|V| = 16 > 12, two disconnected components) uses spanning-tree fundamental basis.
    CycleCirculationConfig lcfg;
    lcfg.n_vertices = 16;
    // Component 1: 10-vertex ring 0->1->...->9->0 (pure curl weight +0.5/edge => C = 5.0)
    for (int i = 0; i < 10; ++i) {
      lcfg.edges.push_back({i, (i + 1) % 10, 0.5});
    }
    // Component 2: 6-vertex ring 10->11->...->15->10 (pure gradient weight => C = 0)
    const std::vector<double> phi2 = {0.0, 1.0, -2.0, 3.0, 0.5, -1.5};
    for (int i = 0; i < 6; ++i) {
      lcfg.edges.push_back({10 + i, 10 + ((i + 1) % 6),
                            phi2[static_cast<std::size_t>((i + 1) % 6)] -
                                phi2[static_cast<std::size_t>(i)]});
    }
    const auto lrep = analyze_cycle_circulation(lcfg);
    s.require("CIRC-11: Large multi-component graph (|V|=16) uses fundamental basis with exact Betti=2",
              lrep.ok && !lrep.used_exact_johnson && lrep.n_components == 2 &&
                  lrep.first_betti_number == 2 && lrep.cycles.size() == 2 &&
                  lrep.n_snowball_cycles == 1 && std::fabs(lrep.cycles[0].circulation - 5.0) < 1e-12 &&
                  std::fabs(lrep.cycles[1].circulation) < 1e-12 &&
                  lrep.orthogonality_residual < 1e-12);
  }

  // ==========================================================================
  // Section 2: Non-Hermitian Loop Holonomy, Geometric Phase & Transient Surge
  // ==========================================================================
  {
    // 2.1 d = 1 complex scalar loop: T_0 = 1.2 e^{i pi/6}, T_1 = 1.5 e^{i pi/3}.
    //     Monodromy = 1.8 e^{i pi/2}, T_gamma = 2.0 => Lambda = log(1.8)/2, theta = pi/2.
    NonHermitianHolonomyConfig h1;
    h1.dim = 1;
    h1.cycle_period = 2.0;
    h1.edges = {
        {{1.2 * std::cos(kPi / 6.0)}, {1.2 * std::sin(kPi / 6.0)}},
        {{1.5 * std::cos(kPi / 3.0)}, {1.5 * std::sin(kPi / 3.0)}}
    };
    const auto r1 = analyze_nonhermitian_holonomy(h1);
    s.require("HOL-1: d=1 complex loop detects exponential snowball with unit Petermann factor",
              r1.ok && r1.is_exponential_snowball && !r1.transient_snowball_risk &&
                  std::fabs(r1.petermann_factor - 1.0) < 1e-13 && r1.normality_defect < 1e-14);
    s.check("HOL-2: d=1 spectral radius rho = 1.8 and Floquet gain log(1.8)/2",
            std::max(std::fabs(r1.spectral_radius - 1.8),
                     std::fabs(r1.floquet_exponent - std::log(1.8) / 2.0)),
            1e-12);
    s.check("HOL-3: d=1 monodromy phase equals pi/2",
            std::fabs(r1.monodromy_phase - 0.5 * kPi), 1e-12);

    // 2.2 d = 2 real scaled rotation loop: 3 edges rotating by pi/4 each with gain 1.1 each.
    auto make_rot = [](double g, double phi) -> EdgeTransferMatrix {
      const double c = g * std::cos(phi);
      const double sn = g * std::sin(phi);
      return EdgeTransferMatrix{{c, -sn, sn, c}, {}};
    };
    NonHermitianHolonomyConfig h2;
    h2.dim = 2;
    h2.cycle_period = 3.0;
    h2.edges = {make_rot(1.1, kPi / 4.0), make_rot(1.1, kPi / 4.0), make_rot(1.1, kPi / 4.0)};
    const auto r2 = analyze_nonhermitian_holonomy(h2);
    s.check("HOL-4: d=2 scaled rotation loop matches exact rho = 1.1^3 and |theta| = 3pi/4",
            std::max(std::fabs(r2.spectral_radius - 1.331),
                     std::fabs(std::fabs(r2.monodromy_phase) - 0.75 * kPi)),
            1e-12);
    s.require("HOL-5: Normal 2D rotation loop has Petermann factor = 1 and zero normality defect",
              r2.ok && std::fabs(r2.petermann_factor - 1.0) < 1e-12 && r2.normality_defect < 1e-12);

    // 2.3 Exact Bloch-sphere octant triangle Pancharatnam-Berry geometric phase (Omega/2 = pi/4):
    //     |phi_0> = (1, 0), |phi_1> = (1, 1)/sqrt(2), |phi_2> = (1, i)/sqrt(2).
    //     T_k = 2.0 * |phi_k><phi_k| (rank-1 projector loop).
    using cd = std::complex<double>;
    auto make_proj = [](const std::vector<cd>& psi, double gain) -> EdgeTransferMatrix {
      EdgeTransferMatrix m;
      m.real_data.resize(4);
      m.imag_data.resize(4);
      for (std::size_t i = 0; i < 2; ++i) {
        for (std::size_t j = 0; j < 2; ++j) {
          const cd val = gain * psi[i] * std::conj(psi[j]);
          m.real_data[i * 2 + j] = val.real();
          m.imag_data[i * 2 + j] = val.imag();
        }
      }
      return m;
    };
    const double inv_s2 = 1.0 / std::sqrt(2.0);
    const std::vector<cd> psi0 = {{1.0, 0.0}, {0.0, 0.0}};
    const std::vector<cd> psi1 = {{inv_s2, 0.0}, {inv_s2, 0.0}};
    const std::vector<cd> psi2 = {{inv_s2, 0.0}, {0.0, inv_s2}};

    NonHermitianHolonomyConfig h_pb;
    h_pb.dim = 2;
    h_pb.edges = {make_proj(psi0, 2.0), make_proj(psi1, 2.0), make_proj(psi2, 2.0)};
    const auto r_pb = analyze_nonhermitian_holonomy(h_pb);
    s.check("HOL-6: Bloch-sphere octant triangle exact Pancharatnam-Berry phase = +pi/4",
            std::fabs(r_pb.pancharatnam_phase - 0.25 * kPi), 1e-12);
    s.check("HOL-7: Bloch-sphere octant visibility = 1/(2*sqrt(2)) and monodromy phase = -pi/4",
            std::max(std::fabs(r_pb.pancharatnam_visibility - 1.0 / (2.0 * std::sqrt(2.0))),
                     std::fabs(r_pb.monodromy_phase - (-0.25 * kPi))),
            1e-12);

    // Verify exact gauge invariance of Pancharatnam phase under arbitrary U(1) rephasing of psi_k.
    const std::vector<cd> psi1_g = {std::exp(cd{0.0, 1.37}) * psi1[0],
                                    std::exp(cd{0.0, 1.37}) * psi1[1]};
    const std::vector<cd> psi2_g = {std::exp(cd{0.0, -2.11}) * psi2[0],
                                    std::exp(cd{0.0, -2.11}) * psi2[1]};
    NonHermitianHolonomyConfig h_pb_g = h_pb;
    h_pb_g.edges = {make_proj(psi0, 2.0), make_proj(psi1_g, 2.0), make_proj(psi2_g, 2.0)};
    const auto r_pb_g = analyze_nonhermitian_holonomy(h_pb_g);
    s.check("HOL-8: Pancharatnam-Berry phase is strictly U(1) gauge-invariant",
            std::fabs(r_pb_g.pancharatnam_phase - r_pb.pancharatnam_phase), 1e-13);

    // 2.4 Near-exceptional-point Petermann factor divergence & non-normal transient snowball surge:
    //     M = [[0.85, 4.0], [eps, 0.85]] with eps = 1e-4:
    //     rho = 0.85 + 0.02 = 0.87 < 1 (asymptotically stable!), yet strong transient surge!
    //     Exact Petermann factor for [[a, b], [eps, a]]: r ~ (sqrt(b), sqrt(eps)), l ~ (sqrt(eps), sqrt(b))
    //     => kappa_P = (b + eps) / (2 * sqrt(b * eps)) = 4.0001 / 0.04 = 100.0025!
    const double b_ep = 4.0;
    const double eps_ep = 1e-4;
    const double exact_petermann = (b_ep + eps_ep) / (2.0 * std::sqrt(b_ep * eps_ep));
    NonHermitianHolonomyConfig h_ep;
    h_ep.dim = 2;
    h_ep.max_transient_powers = 25;
    h_ep.edges = {{{0.85, b_ep, eps_ep, 0.85}, {}}};
    const auto r_ep = analyze_nonhermitian_holonomy(h_ep);
    s.check("HOL-9: Near-exceptional-point Petermann factor matches exact analytic formula",
            calx::verification::relative(r_ep.petermann_factor, exact_petermann), 1e-9);
    s.require("HOL-10: Asymptotically stable (rho<1) non-normal loop triggers transient_snowball_risk",
              r_ep.ok && !r_ep.is_exponential_snowball && r_ep.near_exceptional_point &&
                  r_ep.transient_snowball_risk && r_ep.max_transient_norm > 8.0 &&
                  r_ep.peak_transient_power >= 3,
              "rho=" + std::to_string(r_ep.spectral_radius) +
                  " max_norm=" + std::to_string(r_ep.max_transient_norm));

    // 2.5 d = 3 non-normal upper-triangular + cyclic-permutation similarity benchmark.
    //     M_3 = [[0, 0, 1.728], [1, 0, 0], [0, 1, 0]] => eigenvalues 1.2 * {1, e^{+-i 2pi/3}}.
    NonHermitianHolonomyConfig h3;
    h3.dim = 3;
    h3.edges = {{{0.0, 0.0, 1.728,
                  1.0, 0.0, 0.0,
                  0.0, 1.0, 0.0},
                 {}}};
    const auto r3 = analyze_nonhermitian_holonomy(h3);
    s.check("HOL-11: d=3 cyclic companion matrix exact spectral radius rho = 1.2",
            std::fabs(r3.spectral_radius - 1.2), 1e-11);

    // 2.6 d = 4 block-diagonal complex unitary + non-normal surge test.
    NonHermitianHolonomyConfig h4;
    h4.dim = 4;
    h4.edges = {{{0.8, 3.0, 0.0, 0.0,
                  0.0, 0.8, 0.0, 0.0,
                  0.0, 0.0, 0.0, -0.5,
                  0.0, 0.0, 0.5, 0.0},
                 {}}};
    const auto r4 = analyze_nonhermitian_holonomy(h4);
    s.require("HOL-12: d=4 complex QR spectrum exact (rho=0.8) with transient_snowball_risk",
              r4.ok && std::fabs(r4.spectral_radius - 0.8) < 1e-10 &&
                  !r4.is_exponential_snowball && r4.transient_snowball_risk &&
                  r4.max_transient_norm > 4.0);
  }

  // ==========================================================================
  // Section 3: Stochastic Schnakenberg Cycle Affinity & Ratchet Pumping
  // ==========================================================================
  {
    // 3.1 Exact Kolmogorov detailed-balance 3-state ring: w01*w12*w20 == w10*w21*w02.
    //     2 * 3 * 1 == 1 * 2 * 3 = 6!
    SchnakenbergConfig db3;
    db3.n_states = 3;
    db3.rates = {
        {0.0, 2.0, 3.0},
        {1.0, 0.0, 3.0},
        {1.0, 2.0, 0.0}
    };
    const auto r_db3 = analyze_schnakenberg_affinity(db3);
    s.require("SCH-1: Kolmogorov detailed-balance 3-state chain satisfies DB cleanly",
              r_db3.ok && r_db3.satisfies_detailed_balance && r_db3.cycles.size() == 1 &&
                  !r_db3.cycles[0].is_driven_ratchet);
    s.check("SCH-2: Detailed-balance violation, affinity, EPR, and stationarity residual are zero",
            std::max({r_db3.detailed_balance_violation, r_db3.max_abs_affinity,
                      r_db3.total_entropy_production_rate, r_db3.stationarity_residual}),
            1e-13);

    // 3.2 Driven 3-state non-equilibrium ratchet:
    //     Forward 0->1 (3), 1->2 (4), 2->0 (5); Reverse 1->0 (1), 2->1 (1), 0->2 (1).
    //     Exact affinity A = log((3*4*5)/(1*1*1)) = log(60).
    SchnakenbergConfig dr3;
    dr3.n_states = 3;
    dr3.rates = {
        {0.0, 3.0, 1.0},
        {1.0, 0.0, 4.0},
        {5.0, 1.0, 0.0}
    };
    const auto r_dr3 = analyze_schnakenberg_affinity(dr3);
    s.require("SCH-3: Driven 3-state ratchet breaks detailed balance with positive EPR",
              r_dr3.ok && !r_dr3.satisfies_detailed_balance && r_dr3.cycles.size() == 1 &&
                  r_dr3.cycles[0].is_driven_ratchet && r_dr3.detailed_balance_violation > 0.3 &&
                  r_dr3.total_entropy_production_rate > 1.0);
    s.check("SCH-4: Exact Schnakenberg cycle affinity A = log(60)",
            std::fabs(r_dr3.cycles[0].affinity - std::log(60.0)), 1e-12);
    s.check("SCH-5: Exact Schnakenberg identity Sigma_dot_tot == J_gamma * A(gamma)",
            r_dr3.schnakenberg_identity_residual, 1e-12);

    // 3.3 4-state theta-graph (2 coupled fundamental cycles sharing edge 0-2):
    //     Edges: (0,1), (1,2), (2,0), (2,3), (3,0) with asymmetric driven rates.
    SchnakenbergConfig dr4;
    dr4.n_states = 4;
    dr4.rates = {
        {0.0, 4.0, 1.5, 0.8},
        {1.0, 0.0, 3.5, 0.0},
        {2.5, 0.7, 0.0, 5.0},
        {3.0, 0.0, 1.2, 0.0}
    };
    const auto r_dr4 = analyze_schnakenberg_affinity(dr4);
    s.require("SCH-6: 4-state coupled two-cycle network finds 2 fundamental cycles with positive EPR",
              r_dr4.ok && r_dr4.cycles.size() == 2 && !r_dr4.satisfies_detailed_balance &&
                  r_dr4.total_entropy_production_rate > 0.5 && r_dr4.stationarity_residual < 1e-13);
    s.check("SCH-7: Multi-cycle exact Schnakenberg decomposition |Sigma_tot - sum J_a A_a|",
            r_dr4.schnakenberg_identity_residual, 1e-12);

    // 3.4 Passing explicit stationary distribution reproduces identical EPR & affinities.
    SchnakenbergConfig dr3_pi = dr3;
    dr3_pi.stationary_distribution = r_dr3.stationary_distribution;
    const auto r_dr3_pi = analyze_schnakenberg_affinity(dr3_pi);
    s.check("SCH-8: Explicit stationary distribution matches auto-solved EPR identically",
            std::fabs(r_dr3_pi.total_entropy_production_rate - r_dr3.total_entropy_production_rate),
            1e-13);
  }

  // ==========================================================================
  // Section 4: Empirical Multivariate Trajectory Snowball-Loop Detector
  // ==========================================================================
  {
    // 4.1 Linear collinear 1D scalar drift in 3D: exact zero Levy area tensor & ReversibleOrNull.
    const std::size_t N_lin = 200;
    std::vector<std::vector<double>> X_lin(N_lin, std::vector<double>(3, 0.0));
    std::vector<double> D_lin(N_lin, 0.0);
    for (std::size_t t = 0; t < N_lin; ++t) {
      const double u = static_cast<double>(t) * 0.05;
      X_lin[t] = {u, 2.0 * u - 1.0, -0.5 * u + 3.0};
      D_lin[t] = 0.01 * u;
    }
    const auto rep_lin = detect_trajectory_snowball(X_lin, D_lin);
    s.check("TRAJ-1: Linear collinear 1D drift has exact zero Levy area Frobenius norm",
            rep_lin.circulation_frobenius, 1e-12);
    s.require("TRAJ-2: Linear collinear drift classified as ReversibleOrNull",
              rep_lin.ok && rep_lin.verdict == SnowballVerdict::ReversibleOrNull);

    // 4.2 Reversible closed ellipse with purely oscillatory zero-ratchet damage D(t):
    //     6 clean revolutions, period = 40 samples, N = 241.
    const std::size_t N_cyc = 241;
    const double period_steps = 40.0;
    const double omega = 2.0 * kPi / period_steps;
    std::vector<std::vector<double>> X_ell(N_cyc, std::vector<double>(2, 0.0));
    std::vector<double> D_ell(N_cyc, 0.0);
    for (std::size_t t = 0; t < N_cyc; ++t) {
      const double th = omega * static_cast<double>(t);
      X_ell[t] = {2.0 * std::cos(th), std::sin(th)};
      D_ell[t] = 1.0 + 0.4 * std::sin(th);
    }
    TrajectorySnowballConfig ell_cfg;
    ell_cfg.dt = 0.25;
    ell_cfg.min_loop_length = 20;
    ell_cfg.n_surrogates = 200;
    ell_cfg.damage_threshold = 10.0;

    const auto rep_ell = detect_trajectory_snowball(X_ell, D_ell, ell_cfg);
    s.require("TRAJ-3: Reversible closed ellipse detects loops with zero secular drift -> OscillatoryNoRatchet",
              rep_ell.ok && rep_ell.n_loops >= 5 && rep_ell.p_value_circulation < 0.02 &&
                  std::fabs(rep_ell.mean_loop_damage_delta) < 0.05 &&
                  rep_ell.verdict == SnowballVerdict::OscillatoryNoRatchet,
              "n_loops=" + std::to_string(rep_ell.n_loops) +
                  " p_circ=" + std::to_string(rep_ell.p_value_circulation) +
                  " dD=" + std::to_string(rep_ell.mean_loop_damage_delta));
    s.require("TRAJ-4: Closed ellipse has unit amplification ratio and nullopt lead time",
              std::fabs(rep_ell.mean_loop_amplification - 1.0) < 0.05 &&
                  !rep_ell.has_finite_lead_time && !rep_ell.time_to_irreversibility.has_value());

    // 4.3 Exact time-reversal antisymmetry A(X^rev) == -A(X).
    std::vector<std::vector<double>> X_ell_rev(X_ell.rbegin(), X_ell.rend());
    const auto rep_ell_rev = detect_trajectory_snowball(X_ell_rev, D_ell, ell_cfg);
    s.check("TRAJ-5: Exact time-reversal antisymmetry A_{01}(X^rev) == -A_{01}(X)",
            std::fabs(rep_ell_rev.levy_area_matrix[0][1] + rep_ell.levy_area_matrix[0][1]), 1e-11);

    // 4.4 Confirmed snowball ratchet spiral in 3D:
    //     6 turns, period = 40, dt = 0.25 (loop duration T_gamma = 10.0),
    //     slowly growing radius + steady positive secular damage +0.6 per cycle!
    //     Final D(240) = 3.6, D_crit = 6.6 => remaining margin 3.0 => exact 5.0 cycles, T_crit = 50.0!
    std::vector<std::vector<double>> X_sb(N_cyc, std::vector<double>(3, 0.0));
    std::vector<double> D_sb(N_cyc, 0.0);
    for (std::size_t t = 0; t < N_cyc; ++t) {
      const double turns = static_cast<double>(t) / period_steps;
      const double th = 2.0 * kPi * turns;
      const double rad = 1.0 + 0.06 * turns;
      X_sb[t] = {rad * std::cos(th), rad * std::sin(th), 0.15 * std::cos(2.0 * th)};
      D_sb[t] = 0.6 * turns + 0.08 * std::sin(th);
    }
    TrajectorySnowballConfig sb_cfg;
    sb_cfg.dt = 0.25;
    sb_cfg.min_loop_length = 20;
    sb_cfg.n_surrogates = 250;
    sb_cfg.damage_threshold = 6.6;

    const auto rep_sb = detect_trajectory_snowball(X_sb, D_sb, sb_cfg);
    s.require("TRAJ-6: Snowball ratchet spiral classified as ConfirmedSnowballRatchet",
              rep_sb.ok && rep_sb.dominant_plane_i == 0 && rep_sb.dominant_plane_j == 1 &&
                  rep_sb.n_loops >= 5 && rep_sb.p_value_circulation < 0.02 &&
                  rep_sb.p_value_secular_drift < 0.02 &&
                  rep_sb.verdict == SnowballVerdict::ConfirmedSnowballRatchet,
              "p_circ=" + std::to_string(rep_sb.p_value_circulation) +
                  " p_drift=" + std::to_string(rep_sb.p_value_secular_drift));
    s.check("TRAJ-7: Oriented winding angle recovers 6 full turns (12*pi rad)",
            calx::verification::relative(rep_sb.dominant_winding_angle, 12.0 * kPi), 0.05);
    s.check("TRAJ-8: Mean loop damage delta recovers +0.60 per cycle",
            std::fabs(rep_sb.mean_loop_damage_delta - 0.6), 0.06);
    s.require("TRAJ-9: Lead time to irreversibility matches exact T_crit ~ 50.0 and ~5 remaining cycles",
              rep_sb.has_finite_lead_time && rep_sb.time_to_irreversibility.has_value() &&
                  rep_sb.remaining_cycles_to_crit.has_value() &&
                  std::fabs(*rep_sb.time_to_irreversibility - 50.0) < 6.0 &&
                  std::fabs(*rep_sb.remaining_cycles_to_crit - 5.0) < 0.6,
              "T_crit=" + std::to_string(rep_sb.time_to_irreversibility.value_or(-1.0)));

    // 4.5 Already-crossed irreversibility threshold returns T_crit == 0.0 and already_irreversible.
    TrajectorySnowballConfig sb_crossed = sb_cfg;
    sb_crossed.damage_threshold = 2.0;
    const auto rep_cr = detect_trajectory_snowball(X_sb, D_sb, sb_crossed);
    s.require("TRAJ-10: Already-exceeded D_crit sets already_irreversible and T_crit == 0",
              rep_cr.ok && rep_cr.already_irreversible && rep_cr.time_to_irreversibility.has_value() &&
                  *rep_cr.time_to_irreversibility == 0.0);

    // 4.6 Uncorrelated 2D Gaussian noise null & bit-exact determinism.
    Xoshiro256StarStar rng(777123456ULL);
    auto next_gauss = [&]() {
      const double u1 = std::max(rng.next_uniform(), 1e-15);
      const double u2 = rng.next_uniform();
      return std::sqrt(-2.0 * std::log(u1)) * std::cos(2.0 * kPi * u2);
    };
    std::vector<std::vector<double>> X_noise(200, std::vector<double>(2, 0.0));
    std::vector<double> D_noise(200, 0.0);
    for (std::size_t t = 0; t < 200; ++t) {
      X_noise[t] = {next_gauss(), next_gauss()};
      D_noise[t] = 0.2 * next_gauss();
    }
    const auto rep_n1 = detect_trajectory_snowball(X_noise, D_noise);
    const auto rep_n2 = detect_trajectory_snowball(X_noise, D_noise);
    s.require("TRAJ-11: Uncorrelated noise is ReversibleOrNull and bit-exact deterministic",
              rep_n1.ok && rep_n1.verdict == SnowballVerdict::ReversibleOrNull &&
                  rep_n1.p_value_circulation == rep_n2.p_value_circulation &&
                  rep_n1.circulation_frobenius == rep_n2.circulation_frobenius);

    // 4.7 Amplifying spiral with zero secular damage -> TransientAmplifying verdict.
    std::vector<std::vector<double>> X_amp(N_cyc, std::vector<double>(2, 0.0));
    std::vector<double> D_flat(N_cyc, 0.0);
    for (std::size_t t = 0; t < N_cyc; ++t) {
      const double turns = static_cast<double>(t) / period_steps;
      const double th = 2.0 * kPi * turns;
      const double rad = std::pow(1.30, turns);
      X_amp[t] = {rad * std::cos(th), rad * std::sin(th)};
      D_flat[t] = 0.2 * std::sin(th);
    }
    TrajectorySnowballConfig amp_cfg;
    amp_cfg.dt = 0.25;
    amp_cfg.min_loop_length = 20;
    amp_cfg.recurrence_radius = 0.85;
    amp_cfg.n_surrogates = 200;
    const auto rep_amp = detect_trajectory_snowball(X_amp, D_flat, amp_cfg);
    s.require("TRAJ-12: Rapidly amplifying spiral without secular damage -> TransientAmplifying",
              rep_amp.ok && rep_amp.n_loops >= 2 && rep_amp.p_value_circulation < 0.02 &&
                  rep_amp.mean_loop_amplification > 1.25 &&
                  rep_amp.verdict == SnowballVerdict::TransientAmplifying,
              "amp=" + std::to_string(rep_amp.mean_loop_amplification) +
                  " loops=" + std::to_string(rep_amp.n_loops));

    // 4.8 Reversible stationary 2D Ornstein-Uhlenbeck (colored noise, zero curl) -> ReversibleOrNull.
    std::vector<std::vector<double>> X_ou(300, std::vector<double>(2, 0.0));
    std::vector<double> D_ou(300, 0.0);
    double ox = 0.0, oy = 0.0;
    for (std::size_t t = 0; t < 300; ++t) {
      ox = 0.85 * ox + 0.5 * next_gauss();
      oy = 0.85 * oy + 0.5 * next_gauss();
      X_ou[t] = {ox, oy};
      D_ou[t] = 0.1 * (ox + oy);
    }
    const auto rep_ou = detect_trajectory_snowball(X_ou, D_ou);
    s.require("TRAJ-13: Reversible colored 2D OU process has non-significant circulation -> ReversibleOrNull",
              rep_ou.ok && rep_ou.p_value_circulation > 0.05 &&
                  rep_ou.verdict == SnowballVerdict::ReversibleOrNull,
              "p_circ=" + std::to_string(rep_ou.p_value_circulation));
  }

  // ==========================================================================
  // Section 5: Early-Intervention Minimal Cycle-Cutting & Loop-Damping Optimizer
  // ==========================================================================
  {
    // 5.1 Single snowball triangle (gain 1.2^3 = 1.728, damage circ = 3.0) with asymmetric costs.
    EarlyInterventionConfig ic1;
    ic1.n_vertices = 3;
    ic1.edges = {
        {0, 1, 1.2, 1.0, 5.0, 0.0, 0.0},
        {1, 2, 1.2, 1.0, 1.5, 0.0, 0.0},  // cheapest edge!
        {2, 0, 1.2, 1.0, 4.0, 0.0, 0.0}
    };
    ic1.intervention_time = 2.0;
    ic1.time_to_irreversibility = 5.0;
    const auto ir1 = plan_early_intervention(ic1);
    s.require("INT-1: Single snowball triangle selects exact cheapest edge (idx=1, cost=1.5)",
              ir1.ok && ir1.used_exact_subset_search && ir1.all_cycles_stabilized &&
                  ir1.selected_edge_indices.size() == 1 && ir1.selected_edge_indices[0] == 1 &&
                  std::fabs(ir1.total_intervention_cost - 1.5) < 1e-12 &&
                  ir1.max_cycle_gain_after <= 0.95 && ir1.n_snowball_cycles_after == 0);
    s.check("INT-2: Exact cycle-gain elasticity == 1.0 on every edge of single dominant cycle",
            std::fabs(ir1.ranked_edges[0].cycle_gain_elasticity - 1.0), 1e-12);
    s.require("INT-3: Runway feasibility FeasibleBeforeIrreversibility with margin 3.0",
              ir1.feasibility == InterventionFeasibility::FeasibleBeforeIrreversibility &&
                  std::fabs(ir1.runway_margin - 3.0) < 1e-12);

    // 5.2 Figure-8 overlapping two-loop network sharing a single hub edge (0 -> 1):
    //     Loop A: 0->1->2->0 (gain 1.5*1.1*1.1 = 1.815), Loop B: 0->1->3->0 (gain 1.5*1.2*1.1 = 1.98).
    //     Cutting shared hub edge 0->1 costs 2.0 vs cutting one edge in each loop costs 1.5+1.5 = 3.0!
    EarlyInterventionConfig ic2;
    ic2.n_vertices = 4;
    ic2.edges = {
        {0, 1, 1.5, 1.0, 2.0, 0.0, 0.0},  // e0: shared hub edge in BOTH loops!
        {1, 2, 1.1, 0.5, 1.5, 0.0, 0.0},  // e1
        {2, 0, 1.1, 0.5, 1.5, 0.0, 0.0},  // e2
        {1, 3, 1.2, 0.6, 1.5, 0.0, 0.0},  // e3
        {3, 0, 1.1, 0.5, 1.5, 0.0, 0.0}   // e4
    };
    const auto ir2 = plan_early_intervention(ic2);
    s.require("INT-4: Shared hub edge ranks #1 with participation=2 and is sole optimal cut (cost=2.0)",
              ir2.ok && ir2.all_cycles_stabilized && ir2.n_snowball_cycles_before == 2 &&
                  ir2.ranked_edges[0].edge_index == 0 &&
                  ir2.ranked_edges[0].snowball_cycle_participation == 2 &&
                  ir2.selected_edge_indices.size() == 1 && ir2.selected_edge_indices[0] == 0 &&
                  std::fabs(ir2.total_intervention_cost - 2.0) < 1e-12);

    // 5.3 Partial damping (damped_gain_factor = 0.6): 1 edge drops gain 2.0 -> 1.2 (>0.95),
    //     2 edges drop gain 2.0 -> 0.72 (<= 0.95)!
    EarlyInterventionConfig ic3;
    ic3.n_vertices = 3;
    ic3.edges = {
        {0, 1, 2.0, 0.0, 1.0, 0.6, 0.0},
        {1, 2, 1.0, 0.0, 2.0, 0.6, 0.0},
        {2, 0, 1.0, 0.0, 5.0, 0.6, 0.0}
    };
    const auto ir3 = plan_early_intervention(ic3);
    s.require("INT-5: Partial damping picks optimal 2-edge set {0, 1} (cost=3.0, gain_after=0.72)",
              ir3.ok && ir3.all_cycles_stabilized && ir3.selected_edge_indices.size() == 2 &&
                  std::fabs(ir3.total_intervention_cost - 3.0) < 1e-12 &&
                  std::fabs(ir3.max_cycle_gain_after - 0.72) < 1e-12);

    // 5.4 InsufficientRunway when intervention_time >= time_to_irreversibility.
    EarlyInterventionConfig ic4 = ic1;
    ic4.intervention_time = 6.5;
    ic4.time_to_irreversibility = 5.0;
    const auto ir4 = plan_early_intervention(ic4);
    s.require("INT-6: intervention_time >= T_crit classifies as InsufficientRunway",
              ir4.ok && ir4.feasibility == InterventionFeasibility::InsufficientRunway &&
                  ir4.runway_margin < 0.0);

    // 5.5 AlreadyStable when all loops already below target thresholds.
    EarlyInterventionConfig ic5 = ic1;
    ic5.edges[0].gain = 0.5;
    ic5.edges[0].damage_weight = 0.0;
    ic5.edges[1].damage_weight = 0.0;
    ic5.edges[2].damage_weight = 0.0;
    const auto ir5 = plan_early_intervention(ic5);
    s.require("INT-7: Already-damped network selects 0 edges with AlreadyStable verdict",
              ir5.ok && ir5.feasibility == InterventionFeasibility::AlreadyStable &&
                  ir5.selected_edge_indices.empty() && ir5.total_intervention_cost == 0.0);

    // 5.6 CannotStabilize when damped_gain_factor leaves cycle above target.
    EarlyInterventionConfig ic6 = ic1;
    for (auto& e : ic6.edges) e.damped_gain_factor = 0.95;  // 1.728 * 0.95^3 = 1.48 > 0.95
    const auto ir6 = plan_early_intervention(ic6);
    s.require("INT-8: Unstabilizable damping constraint sets all_cycles_stabilized=false & CannotStabilize",
              ir6.ok && !ir6.all_cycles_stabilized &&
                  ir6.feasibility == InterventionFeasibility::CannotStabilize);

    // 5.7 Large edge set (|E| = 16 > 14) exercises greedy + reverse-pruning path cleanly.
    EarlyInterventionConfig ic7;
    ic7.n_vertices = 8;
    // Two disjoint 4-cycles + chords (total 16 edges).
    for (int i = 0; i < 4; ++i) {
      ic7.edges.push_back({i, (i + 1) % 4, 1.3, 0.5, 1.0 + 0.5 * i, 0.0, 0.0});
      ic7.edges.push_back({4 + i, 4 + ((i + 1) % 4), 1.3, 0.5, 1.0 + 0.5 * i, 0.0, 0.0});
    }
    for (int i = 0; i < 8; ++i) {
      // Weak non-snowball bridge edges
      ic7.edges.push_back({i, (i + 4) % 8, 0.2, -1.0, 10.0, 0.0, 0.0});
    }
    const auto ir7 = plan_early_intervention(ic7);
    s.require("INT-9: Large network (|E|=16 > 14) stabilizes cleanly via greedy+pruning",
              ir7.ok && !ir7.used_exact_subset_search && ir7.all_cycles_stabilized &&
                  ir7.n_snowball_cycles_after == 0 && ir7.total_intervention_cost <= 2.5);
  }

  // ==========================================================================
  // Section 6: NaN/Inf/Invalid Domain Sanitization
  // ==========================================================================
  {
    const double qnan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();

    CycleCirculationConfig bad_c;
    bad_c.n_vertices = 3;
    bad_c.edges = {{0, 1, qnan}};
    s.require("EDGE-1: NaN edge weight in analyze_cycle_circulation returns ok == false",
              !analyze_cycle_circulation(bad_c).ok);

    NonHermitianHolonomyConfig bad_h;
    bad_h.dim = 2;
    bad_h.edges = {{{1.0, inf, 0.0, 1.0}, {}}};
    s.require("EDGE-2: Inf matrix entry in analyze_nonhermitian_holonomy returns ok == false",
              !analyze_nonhermitian_holonomy(bad_h).ok);

    SchnakenbergConfig bad_s;
    bad_s.n_states = 2;
    bad_s.rates = {{0.0, -1.0}, {1.0, 0.0}};
    s.require("EDGE-3: Negative transition rate in analyze_schnakenberg_affinity returns ok == false",
              !analyze_schnakenberg_affinity(bad_s).ok);

    s.require("EDGE-4: NaN trajectory in detect_trajectory_snowball returns ok == false",
              !detect_trajectory_snowball(std::vector<std::vector<double>>(20, {1.0, qnan}),
                                          std::vector<double>(20, 0.0)).ok);

    EarlyInterventionConfig bad_i;
    bad_i.n_vertices = 2;
    bad_i.edges = {{0, 1, 1.5, 1.0, 0.0, 0.0, 0.0}};  // non-positive cost
    s.require("EDGE-5: Zero intervention cost in plan_early_intervention returns ok == false",
              !plan_early_intervention(bad_i).ok);

    CycleCirculationConfig bad_v;
    bad_v.n_vertices = 2;
    bad_v.edges = {{0, 5, 1.0}};  // out-of-range vertex
    s.require("EDGE-6: Out-of-range vertex index returns ok == false",
              !analyze_cycle_circulation(bad_v).ok);
  }

  return s.done();
}
