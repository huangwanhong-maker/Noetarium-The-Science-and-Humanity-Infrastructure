// Comprehensive pure C++20 verification suite for klimax::rg (ADR 0193):
//   (A) Laplacian Renormalization Group (LRG) for Complex Networks
//   (B1) Wilsonian Dynamical RG Flow, Beta Functions, Fixed Points & Real Schur Eigensolver
//   (B2) Analytical Benchmarks (1D Ising Decimation, Wilson-Fisher phi^4) & Empirical Multi-Scale Flow
//   (C) Operator-Algebraic Coarse-Graining & c-Theorem Scale-Information Loss
//   (D) Edge-Case & Adversarial NaN/Inf Safety Fortress

#include <klimax/rg.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <limits>
#include <numbers>
#include <numeric>
#include <vector>

using namespace klimax::rg;

namespace {

using Mat = std::vector<std::vector<double>>;

Mat make_zero_mat(int n) {
  return Mat(static_cast<std::size_t>(n), std::vector<double>(static_cast<std::size_t>(n), 0.0));
}

void add_edge(Mat& a, int u, int v, double w = 1.0) {
  a[static_cast<std::size_t>(u)][static_cast<std::size_t>(v)] = w;
  a[static_cast<std::size_t>(v)][static_cast<std::size_t>(u)] = w;
}

void add_clique(Mat& a, const std::vector<int>& nodes, double w = 1.0) {
  for (std::size_t i = 0; i < nodes.size(); ++i) {
    for (std::size_t j = i + 1; j < nodes.size(); ++j) {
      add_edge(a, nodes[i], nodes[j], w);
    }
  }
}

Mat make_complete_graph(int n, double w = 1.0) {
  Mat a = make_zero_mat(n);
  for (int i = 0; i < n; ++i) {
    for (int j = i + 1; j < n; ++j) {
      add_edge(a, i, j, w);
    }
  }
  return a;
}

Mat make_cycle_graph(int n, double w = 1.0) {
  Mat a = make_zero_mat(n);
  for (int i = 0; i < n; ++i) {
    add_edge(a, i, (i + 1) % n, w);
  }
  return a;
}

Mat make_two_community_graph(int clique_size, double w_intra, double w_bridge) {
  const int n = 2 * clique_size;
  Mat a = make_zero_mat(n);
  std::vector<int> c1(static_cast<std::size_t>(clique_size));
  std::vector<int> c2(static_cast<std::size_t>(clique_size));
  for (int i = 0; i < clique_size; ++i) {
    c1[static_cast<std::size_t>(i)] = i;
    c2[static_cast<std::size_t>(i)] = clique_size + i;
  }
  add_clique(a, c1, w_intra);
  add_clique(a, c2, w_intra);
  if (w_bridge > 0.0) {
    add_edge(a, clique_size - 1, clique_size, w_bridge);
  }
  return a;
}

bool vec_finite(const std::vector<double>& v) {
  for (double x : v) {
    if (!std::isfinite(x)) return false;
  }
  return true;
}

bool mat_finite(const Mat& m) {
  for (const auto& r : m) {
    if (!vec_finite(r)) return false;
  }
  return true;
}

bool report_finite(const LRGReport& r) {
  if (!std::isfinite(r.characteristic_tau) || !std::isfinite(r.max_specific_heat) ||
      !std::isfinite(r.scale_invariance_index) || !std::isfinite(r.semigroup_composition_error)) {
    return false;
  }
  for (const auto& pt : r.flow) {
    if (!std::isfinite(pt.tau) || !std::isfinite(pt.spectral_entropy) ||
        !std::isfinite(pt.specific_heat) || !std::isfinite(pt.effective_rank) ||
        !std::isfinite(pt.fiedler_lambda2)) {
      return false;
    }
  }
  return mat_finite(r.renormalized_laplacian) && mat_finite(r.renormalized_adj);
}

bool report_finite(const FixedPointReport& r) {
  if (!std::isfinite(r.residual_norm) || !std::isfinite(r.correlation_exponent_nu)) return false;
  if (!vec_finite(r.fixed_point) || !mat_finite(r.stability_jacobian)) return false;
  for (const auto& dir : r.directions) {
    if (!std::isfinite(dir.eigenvalue) || !vec_finite(dir.eigenvector)) return false;
  }
  return true;
}

bool report_finite(const EmpiricalRGFlowReport& r) {
  if (!vec_finite(r.log_scales) || !mat_finite(r.discrete_beta) || !vec_finite(r.mean_beta) ||
      !vec_finite(r.scaling_exponents) || !mat_finite(r.scale_migration_jacobian)) {
    return false;
  }
  for (const auto& dir : r.jacobian_directions) {
    if (!std::isfinite(dir.eigenvalue) || !vec_finite(dir.eigenvector)) return false;
  }
  return true;
}

bool report_finite(const CoarseGrainingInfoReport& r) {
  return std::isfinite(r.micro_entropy) && std::isfinite(r.macro_entropy) &&
         std::isfinite(r.information_loss_kl) && std::isfinite(r.effective_degrees_of_freedom_c) &&
         vec_finite(r.c_curve_by_scale) && vec_finite(r.info_loss_curve);
}

double eigenpair_residual(const Mat& J, double lam, const std::vector<double>& v) {
  const std::size_t d = J.size();
  double err_sq = 0.0;
  for (std::size_t i = 0; i < d; ++i) {
    double jv = 0.0;
    for (std::size_t j = 0; j < d; ++j) jv += J[i][j] * v[j];
    const double diff = jv - lam * v[i];
    err_sq += diff * diff;
  }
  return std::sqrt(err_sq);
}

}  // namespace

int main() {
  calx::verification::Suite s;

  // ==========================================================================
  // (A) Laplacian Renormalization Group (LRG) for Complex Networks
  // ==========================================================================

  // 1. Complete graph K_6: exact combinatorial Laplacian & analytical heat kernel K(tau).
  {
    const int n = 6;
    const Mat k6 = make_complete_graph(n, 1.0);
    const Mat L = build_graph_laplacian(k6);
    double row_sum_err = 0.0;
    for (int i = 0; i < n; ++i) {
      double rs = 0.0;
      for (int j = 0; j < n; ++j) rs += L[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)];
      row_sum_err = std::max(row_sum_err, std::fabs(rs));
    }
    s.check("K_6 Laplacian zero row-sum error", row_sum_err, 1e-13);

    const double tau = 0.25;
    const Mat K = heat_kernel(k6, tau);
    const double exp_nt = std::exp(-static_cast<double>(n) * tau);
    const double k_diag_exact = (1.0 + static_cast<double>(n - 1) * exp_nt) / static_cast<double>(n);
    const double k_off_exact = (1.0 - exp_nt) / static_cast<double>(n);
    double max_k_err = 0.0;
    double max_stoch_err = 0.0;
    for (int i = 0; i < n; ++i) {
      double rs = 0.0;
      for (int j = 0; j < n; ++j) {
        const double val = K[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)];
        rs += val;
        const double exact = (i == j) ? k_diag_exact : k_off_exact;
        max_k_err = std::max(max_k_err, std::fabs(val - exact));
      }
      max_stoch_err = std::max(max_stoch_err, std::fabs(rs - 1.0));
    }
    s.check("K_6 heat kernel vs exact closed form", max_k_err, 1e-13);
    s.check("K_6 heat kernel doubly stochastic row sum", max_stoch_err, 1e-13);
  }

  // 2. Exact analytical specific heat C(tau) matches central finite difference -dS/d(ln tau) < 1e-6.
  const Mat mod2 = make_two_community_graph(5, 1.0, 0.05);
  {
    // Add asymmetric weights inside communities for a genuinely rich multi-scale spectrum.
    Mat het = mod2;
    add_edge(het, 0, 1, 2.5);
    add_edge(het, 2, 3, 0.4);
    add_edge(het, 5, 6, 1.8);
    add_edge(het, 7, 8, 0.3);

    const std::vector<double> test_taus = {0.03, 0.15, 0.6, 2.5, 18.0, 90.0};
    const double h = 1e-4;
    double max_c_diff = 0.0;
    for (double tau : test_taus) {
      LRGOptions opt;
      opt.tau_grid = {tau * std::exp(-h), tau, tau * std::exp(h)};
      const LRGReport r = analyze_laplacian_rg(het, opt);
      const double c_analytic = r.flow[1].specific_heat;
      const double c_numeric = -(r.flow[2].spectral_entropy - r.flow[0].spectral_entropy) / (2.0 * h);
      max_c_diff = std::max(max_c_diff, std::fabs(c_analytic - c_numeric));
    }
    s.check("Analytical specific heat C(tau) vs central diff -dS/d(ln tau)", max_c_diff, 1e-6);
  }

  // 3. Exact semigroup identity ||exp(-tau1 L) exp(-tau2 L) - exp(-(tau1+tau2) L)||_F < 1e-12.
  {
    const double err_a = heat_kernel_semigroup_error(mod2, 0.35, 0.85);
    const double err_b = heat_kernel_semigroup_error(mod2, 0.07, 4.20);
    s.check("Heat kernel semigroup error (tau1=0.35, tau2=0.85)", err_a, 1e-12);
    s.check("Heat kernel semigroup error (tau1=0.07, tau2=4.20)", err_b, 1e-12);
  }

  // 4-9. Modular 2-community graph (two K_5 cliques linked by weak bridge w_b = 0.05):
  //   - Crisp mesoscopic specific heat peak separating intra- and inter-community scales
  //   - Exact 2-community recovery by Kadanoff metanode clustering
  //   - Exact Galerkin renormalized Laplacian L' = P L P^T and adjacency A'
  //   - Entropy monotonicity & microscopic/macroscopic boundary limits
  const LRGReport r_mod2 = analyze_laplacian_rg(mod2);
  {
    s.require("Modular 2-community LRG report is finite and populated",
              report_finite(r_mod2) && r_mod2.n_nodes == 10 && r_mod2.flow.size() >= 30);

    s.check("Modular 2-community LRGReport semigroup composition error",
            r_mod2.semigroup_composition_error, 1e-12);

    // Intra-community scale ~ 1/5 = 0.2; inter-community Fiedler ~ 0.02 -> 1/lambda2 ~ 50.
    // Characteristic tau* = argmax C(tau) must lie cleanly in the mesoscopic range (0.2, 5.0)
    // with a crisp specific heat peak (> 0.35).
    s.require("Modular 2-community crisp specific-heat peak at mesoscopic tau*",
              r_mod2.characteristic_tau > 0.2 && r_mod2.characteristic_tau < 5.0 &&
                  r_mod2.max_specific_heat > 0.35);

    // Verify S(tau) is monotonically non-increasing across the entire flow and spans ~1 -> ~0.
    bool entropy_monotone = true;
    for (std::size_t k = 1; k < r_mod2.flow.size(); ++k) {
      if (r_mod2.flow[k].spectral_entropy > r_mod2.flow[k - 1].spectral_entropy + 1e-12) {
        entropy_monotone = false;
      }
    }
    s.require("Spectral entropy S(tau) monotonically decreases from ~1 (micro) to ~0 (macro)",
              entropy_monotone && r_mod2.flow.front().spectral_entropy > 0.99 &&
                  r_mod2.flow.back().spectral_entropy < 0.05 &&
                  r_mod2.flow.front().effective_rank > 9.8 &&
                  r_mod2.flow.back().effective_rank < 1.15);

    // Exact 2-community recovery: {0,1,2,3,4} -> label 0 and {5,6,7,8,9} -> label 1.
    bool exact_2comm = (r_mod2.coarse_labels.size() == 10);
    if (exact_2comm) {
      const int c0 = r_mod2.coarse_labels[0];
      const int c1 = r_mod2.coarse_labels[5];
      exact_2comm = (c0 != c1);
      for (int i = 0; i < 5; ++i) {
        if (r_mod2.coarse_labels[static_cast<std::size_t>(i)] != c0) exact_2comm = false;
      }
      for (int i = 5; i < 10; ++i) {
        if (r_mod2.coarse_labels[static_cast<std::size_t>(i)] != c1) exact_2comm = false;
      }
    }
    s.require("Kadanoff metanode clustering recovers exact 2 communities {0..4} & {5..9}", exact_2comm);

    // Exact Galerkin renormalized Laplacian L' = [[0.05, -0.05], [-0.05, 0.05]] and A' = [[0, 0.05], [0.05, 0]].
    bool galerkin_ok = (r_mod2.renormalized_laplacian.size() == 2 &&
                        r_mod2.renormalized_adj.size() == 2);
    double galerkin_err = 1.0;
    if (galerkin_ok) {
      galerkin_err = std::max({
          std::fabs(r_mod2.renormalized_laplacian[0][0] - 0.05),
          std::fabs(r_mod2.renormalized_laplacian[0][1] + 0.05),
          std::fabs(r_mod2.renormalized_laplacian[1][0] + 0.05),
          std::fabs(r_mod2.renormalized_laplacian[1][1] - 0.05),
          std::fabs(r_mod2.renormalized_adj[0][1] - 0.05),
          std::fabs(r_mod2.renormalized_adj[1][0] - 0.05),
          std::fabs(r_mod2.renormalized_adj[0][0]),
          std::fabs(r_mod2.renormalized_adj[1][1]),
      });
    }
    s.check("Galerkin renormalized L' = P L P^T & A' exact bridge weight preservation",
            galerkin_err, 1e-12);

    // Metanode count transitions from N=10 (microscopic) to 1 (macroscopic IR fixed point).
    s.require("LRG flow metanode count spans micro (10) -> macro (1)",
              r_mod2.flow.front().n_metanodes == 10 && r_mod2.flow.back().n_metanodes == 1);
  }

  // 10. 3-community modular ring of K_4 cliques: exact 3-supernode recovery & explicit target_supernodes.
  {
    Mat mod3 = make_zero_mat(12);
    add_clique(mod3, {0, 1, 2, 3}, 1.0);
    add_clique(mod3, {4, 5, 6, 7}, 1.0);
    add_clique(mod3, {8, 9, 10, 11}, 1.0);
    add_edge(mod3, 3, 4, 0.05);
    add_edge(mod3, 7, 8, 0.05);
    add_edge(mod3, 11, 0, 0.05);

    const LRGReport r3 = analyze_laplacian_rg(mod3);
    bool exact_3comm = (r3.renormalized_adj.size() == 3);
    if (exact_3comm) {
      for (int c = 0; c < 3; ++c) {
        const int base = 4 * c;
        const int lbl = r3.coarse_labels[static_cast<std::size_t>(base)];
        for (int k = 1; k < 4; ++k) {
          if (r3.coarse_labels[static_cast<std::size_t>(base + k)] != lbl) exact_3comm = false;
        }
      }
      if (r3.coarse_labels[0] == r3.coarse_labels[4] ||
          r3.coarse_labels[0] == r3.coarse_labels[8] ||
          r3.coarse_labels[4] == r3.coarse_labels[8]) {
        exact_3comm = false;
      }
    }
    s.require("3-community ring of K_4 recovers exact 3 communities & 3x3 renormalized triangle",
              exact_3comm && std::fabs(r3.renormalized_adj[0][1] - 0.05) < 1e-12 &&
                  std::fabs(r3.renormalized_adj[1][2] - 0.05) < 1e-12 &&
                  std::fabs(r3.renormalized_adj[0][2] - 0.05) < 1e-12);

    LRGOptions opt_target;
    opt_target.target_supernodes = 4;
    const LRGReport r_t4 = analyze_laplacian_rg(mod3, opt_target);
    s.require("Explicit target_supernodes=4 yields exact 4x4 renormalized Laplacian",
              r_t4.renormalized_laplacian.size() == 4 && r_t4.renormalized_adj.size() == 4);
  }

  // 11. Scale-invariance index: 1D ring C_24 (extended spectral plateau) > complete graph K_24 (single peak).
  {
    const Mat ring24 = make_cycle_graph(24, 1.0);
    const Mat k24 = make_complete_graph(24, 1.0);
    const LRGReport r_ring = analyze_laplacian_rg(ring24);
    const LRGReport r_k24 = analyze_laplacian_rg(k24);
    s.require("Scale-invariance index: 1D lattice C_24 plateau exceeds single-scale K_24 peak",
              r_ring.scale_invariance_index > r_k24.scale_invariance_index &&
                  r_ring.scale_invariance_index <= 1.0 && r_k24.scale_invariance_index >= 0.0);
  }

  // 12. Disconnected graph (2 disjoint K_4 cliques): exact asymptotic effective_rank = 2 & never merges.
  {
    const Mat disc = make_two_community_graph(4, 1.0, 0.0);
    LRGOptions opt;
    opt.tau_grid = {0.01, 0.5, 5.0, 100.0, 1e6};
    const LRGReport r_disc = analyze_laplacian_rg(disc, opt);
    const double s_inf_exact = std::log(2.0) / std::log(8.0);
    s.require("Disconnected 2xK_4 preserves 2 components even at tau=1e6 (shift-invariant, no underflow)",
              report_finite(r_disc) &&
                  std::fabs(r_disc.flow.back().effective_rank - 2.0) < 1e-10 &&
                  std::fabs(r_disc.flow.back().spectral_entropy - s_inf_exact) < 1e-10 &&
                  r_disc.flow.back().n_metanodes == 2 &&
                  r_disc.flow.back().fiedler_lambda2 < 1e-12);
  }

  // ==========================================================================
  // (B1) Wilsonian Dynamical RG Flow, Fixed Points & Real Schur Eigensolver
  // ==========================================================================

  // 13. 1D Ising exact Kadanoff decimation: exact formula, K=0 fixed point, large-K overflow immunity.
  {
    s.check("1D Ising Kadanoff step at K=0 exact fixed point", ising1d_decimation_step(0.0), 1e-15);

    double max_formula_err = 0.0;
    for (double k_val : {0.1, 0.5, 1.0, 2.5, 5.0}) {
      const double exact = 0.5 * std::log(std::cosh(2.0 * k_val));
      max_formula_err = std::max(max_formula_err, std::fabs(ising1d_decimation_step(k_val) - exact));
    }
    s.check("1D Ising Kadanoff step matches (1/2) ln cosh(2K)", max_formula_err, 1e-14);

    // At K = 500, cosh(1000) overflows double; asymptotic identity must remain exact & finite.
    const double k_large = 500.0;
    const double k_next_large = ising1d_decimation_step(k_large);
    const double k_large_exact = k_large - 0.5 * std::numbers::ln2;
    s.check("1D Ising large-K=500 overflow-free decimation (T->0 fixed point)",
            k_next_large - k_large_exact, 1e-12);
    s.require("1D Ising T->0 fixed point ratio K'/K -> 1",
              std::fabs(k_next_large / k_large - 1.0) < 1e-3);
  }

  // 14. 1D Ising Kadanoff RG flow monotonically decays to K* = 0 (no finite-T transition in 1D).
  {
    const Ising1DRGResult traj = run_ising1d_decimation(2.0, 35);
    bool strict_dec = true;
    for (std::size_t i = 1; i < traj.trajectory.size(); ++i) {
      if (traj.trajectory[i] > traj.trajectory[i - 1]) strict_dec = false;
    }
    s.require("1D Ising flow from K0=2.0 monotonically decays to K*=0 (<1e-12)",
              traj.monotone_decreasing && strict_dec && traj.final_k < 1e-12 &&
                  traj.trajectory.size() == 36 && traj.free_energy_shift.size() == 35);

    const FixedPointReport fp_ising = analyze_rg_fixed_point(ising1d_beta, {0.35});
    const double expected_eig = -1.0 / std::numbers::ln2;
    s.require("1D Ising beta function fixed point at K*=0 is IR-attractive (Irrelevant)",
              report_finite(fp_ising) && fp_ising.converged &&
                  std::fabs(fp_ising.fixed_point[0]) < 1e-10 &&
                  fp_ising.n_irrelevant == 1 && fp_ising.n_relevant == 0 &&
                  std::fabs(fp_ising.directions[0].eigenvalue - expected_eig) < 1e-6);
  }

  // 15-16. Wilson-Fisher phi^4 (epsilon = 0.5): Gaussian fixed point (0, 0).
  const double eps_wf = 0.5;
  const FixedPointReport wf_gauss = analyze_wilson_fisher_fixed_point(eps_wf, {0.04, 0.04});
  {
    s.require("Wilson-Fisher Gaussian FP (eps=0.5) converges to (0, 0)",
              report_finite(wf_gauss) && wf_gauss.converged && wf_gauss.residual_norm < 1e-11 &&
                  std::fabs(wf_gauss.fixed_point[0]) < 1e-10 &&
                  std::fabs(wf_gauss.fixed_point[1]) < 1e-10);

    s.require("Gaussian FP has 2 Relevant directions (y1=2.0, y2=0.5) and nu=0.5",
              wf_gauss.n_relevant == 2 && wf_gauss.n_marginal == 0 && wf_gauss.n_irrelevant == 0 &&
                  wf_gauss.directions.size() == 2 &&
                  std::fabs(wf_gauss.directions[0].eigenvalue - 2.0) < 1e-7 &&
                  std::fabs(wf_gauss.directions[1].eigenvalue - 0.5) < 1e-7 &&
                  std::fabs(wf_gauss.correlation_exponent_nu - 0.5) < 1e-7);

    const double eig_res_g = std::max(
        eigenpair_residual(wf_gauss.stability_jacobian, wf_gauss.directions[0].eigenvalue,
                           wf_gauss.directions[0].eigenvector),
        eigenpair_residual(wf_gauss.stability_jacobian, wf_gauss.directions[1].eigenvalue,
                           wf_gauss.directions[1].eigenvector));
    s.check("Gaussian FP non-symmetric Jacobian right eigenpair residual", eig_res_g, 1e-10);
  }

  // 17-20. Wilson-Fisher phi^4 (epsilon = 0.5): Non-trivial Wilson-Fisher fixed point.
  const FixedPointReport wf_nt = analyze_wilson_fisher_fixed_point(eps_wf, {-0.15, 0.4});
  const double g_star_exact = 2.0 * eps_wf / 3.0;
  const double r_star_exact = 0.5 * (-1.0 + std::sqrt(1.0 - 2.0 * g_star_exact));
  const double yt_exact = 2.0 - g_star_exact / ((1.0 + r_star_exact) * (1.0 + r_star_exact));
  const double nu_wf_exact = 1.0 / yt_exact;
  {
    s.require("Wilson-Fisher non-trivial FP (eps=0.5) converges with residual < 1e-11",
              report_finite(wf_nt) && wf_nt.converged && wf_nt.residual_norm < 1e-11);

    const double fp_err = std::hypot(wf_nt.fixed_point[0] - r_star_exact,
                                     wf_nt.fixed_point[1] - g_star_exact);
    s.check("Wilson-Fisher non-trivial FP location (r*, g* = 2*eps/3)", fp_err, 1e-10);

    s.require("Wilson-Fisher FP has 1 Relevant thermal + 1 Irrelevant quartic direction",
              wf_nt.n_relevant == 1 && wf_nt.n_marginal == 0 && wf_nt.n_irrelevant == 1 &&
                  wf_nt.directions.size() == 2 &&
                  wf_nt.directions[0].classification == CouplingClass::Relevant &&
                  wf_nt.directions[1].classification == CouplingClass::Irrelevant);

    s.check("Wilson-Fisher quartic irrelevant eigenvalue vs exact -eps = -0.5",
            wf_nt.directions[1].eigenvalue - (-eps_wf), 1e-7);

    s.check("Wilson-Fisher thermal eigenvalue y_t vs analytical exact",
            wf_nt.directions[0].eigenvalue - yt_exact, 1e-7);

    s.check("Wilson-Fisher correlation exponent nu = 1/y_t (> 0.5 mean-field)",
            wf_nt.correlation_exponent_nu - nu_wf_exact, 1e-7);

    const double eig_res_wf = std::max(
        eigenpair_residual(wf_nt.stability_jacobian, wf_nt.directions[0].eigenvalue,
                           wf_nt.directions[0].eigenvector),
        eigenpair_residual(wf_nt.stability_jacobian, wf_nt.directions[1].eigenvalue,
                           wf_nt.directions[1].eigenvector));
    s.check("Wilson-Fisher non-symmetric Jacobian right eigenpair residual", eig_res_wf, 1e-10);
  }

  // 21. Wilson-Fisher phi^4 at small epsilon = 0.1 verifies smooth epsilon-expansion scaling.
  {
    const double eps_small = 0.1;
    const FixedPointReport wf_s = analyze_wilson_fisher_fixed_point(eps_small, {-0.03, 0.08});
    const double gs = 2.0 * eps_small / 3.0;
    s.require("Wilson-Fisher eps=0.1 locates g*=2*eps/3 with y_g=-0.1 and nu > 0.5",
              wf_s.converged && std::fabs(wf_s.fixed_point[1] - gs) < 1e-10 &&
                  std::fabs(wf_s.directions[1].eigenvalue + eps_small) < 1e-7 &&
                  wf_s.correlation_exponent_nu > 0.5);
  }

  // 22-23. 3D non-symmetric RG flow (tests Francis real Schur + back-substitution for d=3):
  //   (a) Full non-symmetric J = P diag(1.5, 2e-4, -0.8) P^{-1} + quadratic nonlinearity:
  //       1 Relevant (+1.5), 1 Marginal (+2e-4 within marginal_tol=1e-3), 1 Irrelevant (-0.8).
  //   (b) Exact singular zero-eigenvalue Jacobian J0 = P diag(1.5, 0.0, -0.8) P^{-1} (marginal line).
  {
    const Mat P = {{1.0, 1.0, 0.0}, {1.0, 2.0, 1.0}, {0.0, 1.0, 2.0}};
    const Mat Pinv = {{3.0, -2.0, 1.0}, {-2.0, 2.0, -1.0}, {1.0, -1.0, 1.0}};
    auto make_sim_mat = [&](const std::vector<double>& eigs) {
      Mat M = make_zero_mat(3);
      for (std::size_t i = 0; i < 3; ++i) {
        for (std::size_t j = 0; j < 3; ++j) {
          double acc = 0.0;
          for (std::size_t k = 0; k < 3; ++k) acc += P[i][k] * eigs[k] * Pinv[k][j];
          M[i][j] = acc;
        }
      }
      return M;
    };

    const Mat J3 = make_sim_mat({1.5, 2e-4, -0.8});
    const std::vector<double> x_star = {1.0, -2.0, 0.5};
    auto beta3 = [J3, x_star](const std::vector<double>& x) {
      std::vector<double> dx(3, 0.0);
      for (std::size_t i = 0; i < 3; ++i) dx[i] = x[i] - x_star[i];
      const double r2 = dx[0] * dx[0] + dx[1] * dx[1] + dx[2] * dx[2];
      const double nl_scale = 1.0 + 0.25 * r2;
      std::vector<double> out(3, 0.0);
      for (std::size_t i = 0; i < 3; ++i) {
        for (std::size_t j = 0; j < 3; ++j) out[i] += nl_scale * J3[i][j] * dx[j];
      }
      return out;
    };

    const FixedPointReport fp3 = analyze_rg_fixed_point(beta3, {1.2, -1.7, 0.3});
    s.require("3D non-symmetric RG flow locates exact fixed point with 1 Rel, 1 Marg, 1 Irrel",
              report_finite(fp3) && fp3.converged &&
                  std::fabs(fp3.fixed_point[0] - 1.0) < 1e-8 &&
                  std::fabs(fp3.fixed_point[1] + 2.0) < 1e-8 &&
                  std::fabs(fp3.fixed_point[2] - 0.5) < 1e-8 &&
                  fp3.n_relevant == 1 && fp3.n_marginal == 1 && fp3.n_irrelevant == 1 &&
                  std::fabs(fp3.directions[0].eigenvalue - 1.5) < 1e-6 &&
                  std::fabs(fp3.directions[1].eigenvalue - 2e-4) < 1e-6 &&
                  std::fabs(fp3.directions[2].eigenvalue + 0.8) < 1e-6 &&
                  std::fabs(fp3.correlation_exponent_nu - (1.0 / 1.5)) < 1e-6);

    double max_res3 = 0.0;
    for (const auto& dir : fp3.directions) {
      max_res3 = std::max(max_res3, eigenpair_residual(fp3.stability_jacobian, dir.eigenvalue, dir.eigenvector));
    }
    s.check("3D non-symmetric Francis real Schur right eigenpair residual", max_res3, 1e-9);

    // Exact-zero marginal eigenvalue (singular Jacobian at fixed-point line).
    const Mat J3_zero = make_sim_mat({1.5, 0.0, -0.8});
    auto beta3_zero = [J3_zero](const std::vector<double>& x) {
      std::vector<double> out(3, 0.0);
      for (std::size_t i = 0; i < 3; ++i) {
        for (std::size_t j = 0; j < 3; ++j) out[i] += J3_zero[i][j] * x[j];
      }
      return out;
    };
    const FixedPointReport fp3_z = analyze_rg_fixed_point(beta3_zero, {0.4, -0.3, 0.2});
    s.require("3D singular exact-zero marginal flow converges to fixed manifold with eigs (1.5, 0, -0.8)",
              report_finite(fp3_z) && fp3_z.converged && fp3_z.residual_norm < 1e-11 &&
                  fp3_z.n_relevant == 1 && fp3_z.n_marginal == 1 && fp3_z.n_irrelevant == 1 &&
                  std::fabs(fp3_z.directions[0].eigenvalue - 1.5) < 1e-7 &&
                  std::fabs(fp3_z.directions[1].eigenvalue) < 1e-7 &&
                  std::fabs(fp3_z.directions[2].eigenvalue + 0.8) < 1e-7);
  }

  // 24. 4D non-symmetric RG flow with mixed real + complex-conjugate spiral eigenvalues.
  {
    // Block diagonal B = diag(1.2, [[-0.3, 2.0], [-2.0, -0.3]], -0.7), conjugated by orthogonal Householder H = I - 2 u u^T.
    const Mat B4 = {
        {1.2, 0.0, 0.0, 0.0},
        {0.0, -0.3, 2.0, 0.0},
        {0.0, -2.0, -0.3, 0.0},
        {0.0, 0.0, 0.0, -0.7},
    };
    const std::vector<double> u = {0.5, -0.5, 0.5, 0.5};  // ||u|| = 1
    Mat H = make_zero_mat(4);
    for (std::size_t i = 0; i < 4; ++i) {
      for (std::size_t j = 0; j < 4; ++j) {
        H[i][j] = ((i == j) ? 1.0 : 0.0) - 2.0 * u[i] * u[j];
      }
    }
    Mat J4 = make_zero_mat(4);
    for (std::size_t i = 0; i < 4; ++i) {
      for (std::size_t j = 0; j < 4; ++j) {
        double acc = 0.0;
        for (std::size_t a = 0; a < 4; ++a) {
          for (std::size_t b = 0; b < 4; ++b) acc += H[i][a] * B4[a][b] * H[b][j];
        }
        J4[i][j] = acc;
      }
    }
    auto beta4 = [J4](const std::vector<double>& x) {
      std::vector<double> out(4, 0.0);
      for (std::size_t i = 0; i < 4; ++i) {
        for (std::size_t j = 0; j < 4; ++j) out[i] += J4[i][j] * x[j];
      }
      return out;
    };
    const FixedPointReport fp4 = analyze_rg_fixed_point(beta4, {0.3, -0.2, 0.4, -0.1});
    const double eig_err4 = std::max({
        std::fabs(fp4.directions[0].eigenvalue - 1.2),
        std::fabs(fp4.directions[1].eigenvalue + 0.3),
        std::fabs(fp4.directions[2].eigenvalue + 0.3),
        std::fabs(fp4.directions[3].eigenvalue + 0.7),
    });
    s.check("4D mixed real + complex-conjugate spiral Schur real-part eigenvalues", eig_err4, 1e-7);
    s.require("4D spiral flow classifies 1 Relevant (+1.2) and 3 Irrelevant (-0.3+-2i, -0.7)",
              report_finite(fp4) && fp4.converged && fp4.n_relevant == 1 &&
                  fp4.n_marginal == 0 && fp4.n_irrelevant == 3);
  }

  // ==========================================================================
  // (B2) Empirical Multi-Scale Coupling Flow Estimator
  // ==========================================================================

  // 25-28. Power-law multi-scale couplings: amplifying (b^+0.8), constant (b^0), decaying (b^-1.1).
  const std::vector<double> emp_scales = {1.0, 2.0, 4.0, 8.0, 16.0};
  Mat emp_couplings;
  for (double b : emp_scales) {
    emp_couplings.push_back({0.5 * std::pow(b, 0.8), 2.25, 3.0 * std::pow(b, -1.1)});
  }
  const EmpiricalRGFlowReport emp_rep = estimate_empirical_rg_flow(emp_scales, emp_couplings);
  {
    s.require("Empirical RG flow classifies amplifying/constant/decaying as Relevant/Marginal/Irrelevant",
              report_finite(emp_rep) && emp_rep.n_scales == 5 && emp_rep.n_couplings == 3 &&
                  emp_rep.classifications[0] == CouplingClass::Relevant &&
                  emp_rep.classifications[1] == CouplingClass::Marginal &&
                  emp_rep.classifications[2] == CouplingClass::Irrelevant &&
                  emp_rep.n_relevant == 1 && emp_rep.n_marginal == 1 && emp_rep.n_irrelevant == 1);

    const double exp_err = std::max({
        std::fabs(emp_rep.scaling_exponents[0] - 0.8),
        std::fabs(emp_rep.scaling_exponents[1] - 0.0),
        std::fabs(emp_rep.scaling_exponents[2] + 1.1),
    });
    s.check("Empirical RG scaling exponents vs exact (+0.8, 0.0, -1.1)", exp_err, 1e-10);

    // Check discrete beta_hat = Delta theta / Delta ln b at every step.
    double beta_err = 0.0;
    for (std::size_t k = 0; k + 1 < emp_scales.size(); ++k) {
      const double d_ell = std::log(emp_scales[k + 1] / emp_scales[k]);
      for (std::size_t i = 0; i < 3; ++i) {
        const double exact_b = (emp_couplings[k + 1][i] - emp_couplings[k][i]) / d_ell;
        beta_err = std::max(beta_err, std::fabs(emp_rep.discrete_beta[k][i] - exact_b));
      }
    }
    s.check("Empirical discrete log-scale beta_hat = Delta theta / Delta ln b", beta_err, 1e-13);

    // Verify scale-migration Jacobian T_{l0 -> l_end} maps theta(b_0) to theta(b_end) exactly.
    double mig_err = 0.0;
    for (std::size_t i = 0; i < 3; ++i) {
      double pred = 0.0;
      for (std::size_t j = 0; j < 3; ++j) {
        pred += emp_rep.scale_migration_jacobian[i][j] * emp_couplings.front()[j];
      }
      mig_err = std::max(mig_err, std::fabs(pred - emp_couplings.back()[i]));
    }
    s.check("Empirical scale-migration Jacobian T_{l0->l_end} * theta(b0) = theta(b_end)", mig_err, 1e-10);
  }

  // 29. Unsorted scales & negative-signed amplifying/decaying couplings.
  {
    const std::vector<double> scrambled_b = {8.0, 1.0, 16.0, 2.0, 4.0};
    Mat scrambled_th;
    for (double b : scrambled_b) {
      scrambled_th.push_back({-0.4 * std::pow(b, 0.6), -1.5, -2.0 * std::pow(b, -0.9)});
    }
    const EmpiricalRGFlowReport r_sc = estimate_empirical_rg_flow(scrambled_b, scrambled_th);
    s.require("Unsorted scales & negative couplings sorted and classified accurately",
              report_finite(r_sc) &&
                  std::fabs(r_sc.scaling_exponents[0] - 0.6) < 1e-10 &&
                  std::fabs(r_sc.scaling_exponents[1]) < 1e-10 &&
                  std::fabs(r_sc.scaling_exponents[2] + 0.9) < 1e-10 &&
                  r_sc.classifications[0] == CouplingClass::Relevant &&
                  r_sc.classifications[1] == CouplingClass::Marginal &&
                  r_sc.classifications[2] == CouplingClass::Irrelevant);
  }

  // 30. Coupled multi-scale flow with off-diagonal mixing generator G = [[0.4, 0.3], [0, -0.6]].
  {
    // Exact solution for d theta / d ell = G theta with theta(0) = (0.2, 1.5):
    //   theta_1(ell) = 1.5 * exp(-0.6 ell)
    //   theta_0(ell) = (0.2 + 0.45) * exp(0.4 ell) - 0.45 * exp(-0.6 ell)
    //   (check: theta_0'(ell) = 0.26 e^{0.4 l} + 0.27 e^{-0.6 l} = 0.4 theta_0 + 0.3 theta_1!)
    const std::vector<double> b_cpl = {1.0, 1.3, 1.7, 2.2, 2.9, 3.8};
    Mat th_cpl;
    for (double b : b_cpl) {
      const double ell = std::log(b);
      const double t1 = 1.5 * std::exp(-0.6 * ell);
      const double t0 = 0.65 * std::exp(0.4 * ell) - 0.45 * std::exp(-0.6 * ell);
      th_cpl.push_back({t0, t1});
    }
    const EmpiricalRGFlowReport r_cpl = estimate_empirical_rg_flow(b_cpl, th_cpl);
    double pred_err = 0.0;
    for (std::size_t i = 0; i < 2; ++i) {
      double pred = 0.0;
      for (std::size_t j = 0; j < 2; ++j) pred += r_cpl.scale_migration_jacobian[i][j] * th_cpl.front()[j];
      pred_err = std::max(pred_err, std::fabs(pred - th_cpl.back()[i]));
    }
    s.check("Coupled 2x2 multi-scale flow migration Jacobian propagation error", pred_err, 5e-2);
    s.require("Coupled 2x2 flow Jacobian directions separate relevant (+0.4) & irrelevant (-0.6)",
              report_finite(r_cpl) && r_cpl.jacobian_directions.size() == 2 &&
                  r_cpl.jacobian_directions[0].classification == CouplingClass::Relevant &&
                  r_cpl.jacobian_directions[1].classification == CouplingClass::Irrelevant);
  }

  // ==========================================================================
  // (C) Operator-Algebraic Coarse-Graining & c-Theorem Scale-Information Loss
  // ==========================================================================

  const std::vector<double> skewed_p = {0.32, 0.08, 0.18, 0.02, 0.15, 0.05, 0.14, 0.06};
  const std::vector<std::vector<int>> nested_ladder = {
      {0, 1, 2, 3, 4, 5, 6, 7},  // identity (8 blocks)
      {0, 0, 1, 1, 2, 2, 3, 3},  // 4 blocks
      {0, 0, 0, 0, 1, 1, 1, 1},  // 2 blocks
      {0, 0, 0, 0, 0, 0, 0, 0},  // 1 trivial block
  };

  // 31. Identity partition yields exact 0 KL loss and c_macro == c_micro.
  {
    const CoarseGrainingInfoReport r_id =
        analyze_coarse_graining_loss(skewed_p, {{0, 1, 2, 3, 4, 5, 6, 7}});
    s.check("Identity partition exact zero information loss D(rho || E(rho))",
            r_id.information_loss_kl, 1e-14);
    s.require("Identity partition preserves exact micro entropy and c_macro == c_micro",
              report_finite(r_id) && r_id.dpi_monotone_ok &&
                  std::fabs(r_id.macro_entropy - r_id.micro_entropy) < 1e-14 &&
                  std::fabs(r_id.effective_degrees_of_freedom_c - std::exp(r_id.micro_entropy)) < 1e-13);
  }

  // 32-34. Nested ladder: exact DPI monotonicity, c-theorem decrease, and Umegaki Pythagorean identity.
  const CoarseGrainingInfoReport r_lad = analyze_coarse_graining_loss(skewed_p, nested_ladder);
  {
    bool c_mono = true;
    bool kl_mono = true;
    for (std::size_t k = 1; k < r_lad.c_curve_by_scale.size(); ++k) {
      if (r_lad.c_curve_by_scale[k] > r_lad.c_curve_by_scale[k - 1] + 1e-12) c_mono = false;
      if (r_lad.info_loss_curve[k] + 1e-12 < r_lad.info_loss_curve[k - 1]) kl_mono = false;
    }
    const double max_loss_exact = std::log(8.0) - r_lad.micro_entropy;
    s.require("Nested coarse-graining satisfies DPI (c decreases -> 1, D_KL increases -> ln N - H)",
              report_finite(r_lad) && r_lad.dpi_monotone_ok && c_mono && kl_mono &&
                  r_lad.info_loss_curve.front() < 1e-14 &&
                  std::fabs(r_lad.info_loss_curve.back() - max_loss_exact) < 1e-13 &&
                  std::fabs(r_lad.c_curve_by_scale.back() - 1.0) < 1e-13 &&
                  r_lad.macro_entropy < 1e-14);

    // Unequal block sizes {0}, {1,2}, {3,4,5,6,7}: check exact Umegaki identity D(rho||E(rho)) = H(E(rho)) - H(rho).
    const std::vector<int> unequal_part = {10, -5, -5, 99, 99, 99, 99, 99};
    const CoarseGrainingInfoReport r_uneq = analyze_coarse_graining_loss(skewed_p, {unequal_part});
    const double p0 = skewed_p[0];
    const double p12 = skewed_p[1] + skewed_p[2];
    const double p37 = skewed_p[3] + skewed_p[4] + skewed_p[5] + skewed_p[6] + skewed_p[7];
    const double h_e_rho = -p0 * std::log(p0) - p12 * std::log(p12 / 2.0) - p37 * std::log(p37 / 5.0);
    const double kl_exact = h_e_rho - r_uneq.micro_entropy;
    s.check("Unequal-block Umegaki identity D(rho || E(rho)) = H(E(rho)) - H(rho)",
            r_uneq.information_loss_kl - kl_exact, 1e-13);
  }

  // 35. Uniform distribution: zero KL loss at every scale while c(ell) = exact number of equal blocks.
  {
    const std::vector<double> unif(8, 0.125);
    const CoarseGrainingInfoReport r_unif = analyze_coarse_graining_loss(unif, nested_ladder);
    double max_kl_u = 0.0;
    for (double v : r_unif.info_loss_curve) max_kl_u = std::max(max_kl_u, v);
    const double c_exact_err = std::max({
        std::fabs(r_unif.c_curve_by_scale[0] - 8.0),
        std::fabs(r_unif.c_curve_by_scale[1] - 4.0),
        std::fabs(r_unif.c_curve_by_scale[2] - 2.0),
        std::fabs(r_unif.c_curve_by_scale[3] - 1.0),
    });
    s.check("Uniform distribution KL loss identically 0 across nested partitions", max_kl_u, 1e-14);
    s.check("Uniform distribution c(ell) equals exact macrostate count (8->4->2->1)", c_exact_err, 1e-12);
  }

  // 36. Reversed (refining) partition ladder cleanly flags dpi_monotone_ok == false.
  {
    const std::vector<std::vector<int>> reversed_ladder = {
        {0, 0, 0, 0, 0, 0, 0, 0},
        {0, 0, 0, 0, 1, 1, 1, 1},
        {0, 1, 2, 3, 4, 5, 6, 7},
    };
    const CoarseGrainingInfoReport r_rev = analyze_coarse_graining_loss(skewed_p, reversed_ladder);
    s.require("Reversed (non-coarsening) ladder flags dpi_monotone_ok == false",
              report_finite(r_rev) && !r_rev.dpi_monotone_ok);
  }

  // 37. End-to-end LRG -> Operator-Algebraic c-theorem integration on 2-community graph.
  {
    std::vector<double> deg_prob(10, 0.0);
    for (std::size_t i = 0; i < 10; ++i) {
      double d_i = 0.0;
      for (std::size_t j = 0; j < 10; ++j) d_i += mod2[i][j];
      deg_prob[i] = d_i * (1.0 + 0.1 * static_cast<double>(i));  // unnormalized heterogeneous weights
    }
    const std::vector<std::vector<int>> lrg_hierarchy = {
        {0, 1, 2, 3, 4, 5, 6, 7, 8, 9},
        r_mod2.coarse_labels,
        std::vector<int>(10, 0),
    };
    const CoarseGrainingInfoReport r_pipe = analyze_coarse_graining_loss(deg_prob, lrg_hierarchy);
    s.require("End-to-end LRG hierarchy -> c-theorem pipeline satisfies exact DPI",
              report_finite(r_pipe) && r_pipe.dpi_monotone_ok &&
                  r_pipe.c_curve_by_scale[0] > r_pipe.c_curve_by_scale[1] &&
                  r_pipe.c_curve_by_scale[1] > r_pipe.c_curve_by_scale[2] &&
                  r_pipe.info_loss_curve[1] > 0.0 &&
                  r_pipe.info_loss_curve[2] >= r_pipe.info_loss_curve[1]);
  }

  // ==========================================================================
  // (D) Edge-Case & Adversarial NaN/Inf Safety Fortress
  // ==========================================================================

  // 38. Empty graph (N = 0).
  {
    const Mat empty_g;
    const LRGReport r0 = analyze_laplacian_rg(empty_g);
    const Mat l0 = build_graph_laplacian(empty_g);
    const Mat k0 = heat_kernel(empty_g, 1.0);
    const double se0 = heat_kernel_semigroup_error(empty_g, 0.5, 1.0);
    s.require("Empty graph (N=0) returns clean empty finite outputs",
              report_finite(r0) && r0.n_nodes == 0 && r0.flow.empty() && l0.empty() &&
                  k0.empty() && se0 == 0.0);
  }

  // 39. 1-node graph (N = 1).
  {
    const Mat g1 = {{0.0}};
    const LRGReport r1 = analyze_laplacian_rg(g1);
    s.require("1-node graph (N=1) has S=0, C=0, eff_rank=1, 1 metanode, no NaN",
              report_finite(r1) && r1.n_nodes == 1 && r1.max_specific_heat == 0.0 &&
                  !r1.flow.empty() && r1.flow[0].spectral_entropy == 0.0 &&
                  r1.flow[0].effective_rank == 1.0 && r1.coarse_labels.size() == 1 &&
                  r1.coarse_labels[0] == 0 && r1.renormalized_laplacian.size() == 1 &&
                  r1.renormalized_laplacian[0][0] == 0.0);
  }

  // 40. Edgeless graph (N = 5, all zero weights).
  {
    const Mat g_zero = make_zero_mat(5);
    const LRGReport rz = analyze_laplacian_rg(g_zero);
    s.require("Edgeless 5-node graph has C=0, eff_rank=5, 5 metanodes, scale_invariance=0",
              report_finite(rz) && rz.max_specific_heat == 0.0 &&
                  rz.scale_invariance_index == 0.0 &&
                  std::fabs(rz.flow.back().effective_rank - 5.0) < 1e-12 &&
                  rz.flow.back().n_metanodes == 5 && rz.flow.back().fiedler_lambda2 == 0.0);
  }

  // 41. Adversarial NaN / +Inf / -Inf / negative / ragged inputs in LRG.
  {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    const Mat bad_adj = {
        {nan, 1.0, -3.0, inf},
        {1.0, 0.0, nan},  // ragged row!
        {-inf, 2.0, 0.0, 1.0},
        {0.0, -1.0, 1.0, nan},
    };
    LRGOptions bad_opt;
    bad_opt.tau_grid = {nan, -2.0, 0.0, inf, 0.5, 2.0};
    bad_opt.cluster_quantile = nan;
    bad_opt.target_supernodes = -5;
    const LRGReport r_bad = analyze_laplacian_rg(bad_adj, bad_opt);
    const double se_bad = heat_kernel_semigroup_error(bad_adj, nan, inf);
    const Mat k_bad = heat_kernel(bad_adj, -inf);
    s.require("Adversarial NaN/Inf/negative/ragged LRG inputs yield strictly finite outputs",
              report_finite(r_bad) && std::isfinite(se_bad) && mat_finite(k_bad));
  }

  // 42. Adversarial NaN / Inf / empty / null / singular inputs in Wilsonian RG & benchmarks.
  {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    const FixedPointReport r_empty = analyze_rg_fixed_point(make_wilson_fisher_beta(0.5), {});
    const FixedPointReport r_null = analyze_rg_fixed_point(nullptr, {0.1, 0.2});
    const FixedPointReport r_nan = analyze_rg_fixed_point(
        make_wilson_fisher_beta(nan), {nan, inf}, nan, -1.0, -5);
    // Singular Jacobian at origin: beta(x, y) = (x^2 + y^2, x^2 + y^2)
    auto singular_beta = [](const std::vector<double>& x) {
      const double q = x[0] * x[0] + x[1] * x[1];
      return std::vector<double>{q, q};
    };
    const FixedPointReport r_sing = analyze_rg_fixed_point(singular_beta, {0.0, 0.0});
    const double ising_nan = ising1d_decimation_step(nan);
    const double ising_inf = ising1d_decimation_step(inf);
    const Ising1DRGResult ising_neg = run_ising1d_decimation(-3.0, -10);
    const std::vector<double> wf_pole = wilson_fisher_beta({-1.0, 0.5}, 0.5);
    s.require("Adversarial NaN/Inf/null/singular Wilsonian RG & benchmark inputs remain strictly finite",
              report_finite(r_empty) && !r_empty.converged &&
                  report_finite(r_null) && !r_null.converged &&
                  report_finite(r_nan) && report_finite(r_sing) &&
                  std::isfinite(ising_nan) && std::isfinite(ising_inf) &&
                  std::isfinite(ising_neg.final_k) && vec_finite(wf_pole));
  }

  // 43. Adversarial NaN / Inf / empty / 1-scale / ragged inputs in Empirical RG & Coarse-Graining.
  {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    const EmpiricalRGFlowReport e_empty = estimate_empirical_rg_flow({}, {});
    const EmpiricalRGFlowReport e_one = estimate_empirical_rg_flow({2.0}, {{1.0, 2.0}});
    const EmpiricalRGFlowReport e_bad = estimate_empirical_rg_flow(
        {nan, -1.0, 0.0, 1.0, inf, 2.0},
        {{nan}, {1.0, 2.0}, {3.0}, {nan, inf, 1.0}, {0.0, 0.0}, {-inf, 2.0}});
    const CoarseGrainingInfoReport c_empty = analyze_coarse_graining_loss({}, {});
    const CoarseGrainingInfoReport c_bad = analyze_coarse_graining_loss(
        {nan, -2.0, inf, 0.0}, {{0, 0}, {0}});
    s.require("Adversarial NaN/Inf/empty/ragged Empirical RG & Coarse-Graining inputs remain strictly finite",
              report_finite(e_empty) && report_finite(e_one) && report_finite(e_bad) &&
                  report_finite(c_empty) && report_finite(c_bad));
  }

  // Print concise numerical verification highlights.
  std::cout << "\nKey numerical highlights:\n"
            << "  LRG 2-community (2xK5, wb=0.05): tau* = " << r_mod2.characteristic_tau
            << ", C_max = " << r_mod2.max_specific_heat
            << ", semigroup_err = " << r_mod2.semigroup_composition_error
            << ", L'_01 = " << r_mod2.renormalized_laplacian[0][1] << "\n"
            << "  Wilson-Fisher (eps=0.5) Gaussian FP: ("
            << wf_gauss.fixed_point[0] << ", " << wf_gauss.fixed_point[1]
            << "), eigs = (" << wf_gauss.directions[0].eigenvalue << ", "
            << wf_gauss.directions[1].eigenvalue << "), nu = "
            << wf_gauss.correlation_exponent_nu << "\n"
            << "  Wilson-Fisher (eps=0.5) Non-trivial FP: ("
            << wf_nt.fixed_point[0] << ", " << wf_nt.fixed_point[1]
            << "), eigs = (" << wf_nt.directions[0].eigenvalue << ", "
            << wf_nt.directions[1].eigenvalue << "), nu = "
            << wf_nt.correlation_exponent_nu << "\n"
            << "  Empirical RG exponents: (" << emp_rep.scaling_exponents[0] << ", "
            << emp_rep.scaling_exponents[1] << ", " << emp_rep.scaling_exponents[2] << ")\n"
            << "  Coarse-graining c(ell): [" << r_lad.c_curve_by_scale[0] << " -> "
            << r_lad.c_curve_by_scale[1] << " -> " << r_lad.c_curve_by_scale[2] << " -> "
            << r_lad.c_curve_by_scale[3] << "], D_KL_max = " << r_lad.information_loss_kl << "\n";

  return s.done();
}
