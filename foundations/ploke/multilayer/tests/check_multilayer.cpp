// Comprehensive pure C++20 verification suite for ploke::multilayer (ADR 0192):
// (A) Supra-Laplacian & Radicchi-Arenas Multilayer Criticality Engine
// (B) Multilayer Percolation & Inclusion Barrier-Removal Engine
// (C) Relational Functional Diversity, Bridging & Weighted Augmented Forman-Ricci Curvature
// (D) Geodesic GIS Spatial Autocorrelation (Moran's I, LISA, Getis-Ord Gi*) & Spatial-Relational Divergence
// (E) Edge-case & NaN/Inf Safety Fortress

#include <ploke/multilayer.hpp>

#include <calx/linalg/dense.hpp>
#include <calx/linalg/eigen.hpp>
#include <calx/verification/check.hpp>

#include <cmath>
#include <cstddef>
#include <iostream>
#include <limits>
#include <numeric>
#include <string>
#include <vector>

using namespace ploke::multilayer;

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

// Build a canonical 2-layer multiplex (N = 8) with distinct modular partitions:
//   Layer 0: two K_4 modules {0,1,2,3} and {4,5,6,7} linked by weak bridge (3,4) of weight w_bridge
//   Layer 1: two K_4 modules {0,1,4,5} and {2,3,6,7} linked by weak bridge (1,2) of weight w_bridge
MultilayerGraph make_distinct_modularity_multiplex(double w_bridge, double p_coupling) {
  MultilayerGraph g;
  g.n_nodes = 8;
  g.n_layers = 2;
  g.layer_names = {"person-person", "community-community"};
  g.interlayer_coupling = p_coupling;

  Mat l0 = make_zero_mat(8);
  add_clique(l0, {0, 1, 2, 3}, 1.0);
  add_clique(l0, {4, 5, 6, 7}, 1.0);
  if (w_bridge > 0.0) add_edge(l0, 3, 4, w_bridge);

  Mat l1 = make_zero_mat(8);
  add_clique(l1, {0, 1, 4, 5}, 1.0);
  add_clique(l1, {2, 3, 6, 7}, 1.0);
  if (w_bridge > 0.0) add_edge(l1, 1, 2, w_bridge);

  g.layer_adj = {l0, l1};
  return g;
}

// Compute exact Fiedler eigenvalue of the average aggregate Laplacian (1/L) sum_a L^(a).
double exact_aggregate_fiedler(const MultilayerGraph& g) {
  const std::size_t n = static_cast<std::size_t>(g.n_nodes);
  const std::size_t l = static_cast<std::size_t>(g.n_layers);
  calx::linalg::Matrix L_bar(n);
  const double inv_l = 1.0 / static_cast<double>(l);
  for (std::size_t a = 0; a < l; ++a) {
    for (std::size_t i = 0; i < n; ++i) {
      double deg = 0.0;
      for (std::size_t j = 0; j < n; ++j) {
        if (i == j) continue;
        const double w = g.layer_adj[a][i][j];
        if (w > 0.0) {
          L_bar(i, j) -= inv_l * w;
          deg += w;
        }
      }
      L_bar(i, i) += inv_l * deg;
    }
  }
  const auto eig = calx::linalg::symmetric_eigen(L_bar);
  return eig.values[1];
}

bool all_finite(const std::vector<double>& v) {
  for (double x : v) {
    if (!std::isfinite(x)) return false;
  }
  return true;
}

bool report_finite(const SupraLaplacianReport& r) {
  return std::isfinite(r.fiedler_lambda2) && std::isfinite(r.lambda_max) &&
         std::isfinite(r.spectral_gap_ratio) && std::isfinite(r.layer_participation_entropy) &&
         std::isfinite(r.diffusion_susceptibility) && std::isfinite(r.p_critical_est) &&
         std::isfinite(r.max_dlambda2_dp) && all_finite(r.coupling_grid) &&
         all_finite(r.fiedler_curve) && all_finite(r.eigenvalues_low);
}

bool report_finite(const PercolationReport& r) {
  bool ok = std::isfinite(r.gmcc_fraction) && std::isfinite(r.mean_layer_gcc_fraction) &&
            std::isfinite(r.percolation_susceptibility) && std::isfinite(r.critical_threshold_est) &&
            std::isfinite(r.inclusion_accessibility_index) && all_finite(r.threshold_grid) &&
            all_finite(r.gmcc_curve) && all_finite(r.susceptibility_curve);
  for (const auto& b : r.top_bridges) {
    ok = ok && std::isfinite(b.delta_gmcc) && std::isfinite(b.delta_inclusion_index);
  }
  return ok;
}

bool report_finite(const DiversityInclusionReport& r) {
  return std::isfinite(r.hill_d0_richness) && std::isfinite(r.hill_d1_shannon) &&
         std::isfinite(r.hill_d2_simpson) && std::isfinite(r.rao_quadratic_entropy) &&
         std::isfinite(r.cross_group_bridging_ratio) && std::isfinite(r.exposure_index) &&
         std::isfinite(r.isolation_index) && std::isfinite(r.mean_forman_ricci) &&
         std::isfinite(r.min_forman_ricci) && std::isfinite(r.negative_curvature_fraction) &&
         std::isfinite(r.inclusion_diversity_balance);
}

bool report_finite(const SpatialGISReport& r) {
  return std::isfinite(r.morans_i) && std::isfinite(r.morans_i_expected) &&
         std::isfinite(r.morans_i_variance) && std::isfinite(r.morans_i_z) &&
         std::isfinite(r.morans_i_p_two_sided) &&
         std::isfinite(r.spatial_relational_divergence) &&
         all_finite(r.getis_ord_gi_star_z) && all_finite(r.local_moran_i);
}

}  // namespace

int main() {
  calx::verification::Suite s;

  // =========================================================================
  // (A) Supra-Laplacian & Radicchi-Arenas Multilayer Criticality Engine
  // =========================================================================

  // 1. Distinct-modularity 2-layer multiplex at p = 0 has decoupled lambda_2(0) == 0.
  const MultilayerGraph mux_p0 = make_distinct_modularity_multiplex(0.2, 0.0);
  const double agg_l2 = exact_aggregate_fiedler(mux_p0);
  const SupraLaplacianReport rep_p0 = analyze_supra_laplacian(mux_p0);
  s.check("Supra-Laplacian at p=0 gives lambda_2 == 0", rep_p0.fiedler_lambda2, 1e-12);

  // 2. Exact Radicchi-Arenas linear interlayer branch lambda_2(p) == 2*p below p*.
  const double p_low = 0.05;
  const MultilayerGraph mux_low = make_distinct_modularity_multiplex(0.2, p_low);
  const SupraLaplacianReport rep_low = analyze_supra_laplacian(mux_low);
  s.check("Radicchi-Arenas subcritical branch lambda_2(p) == 2*p",
          std::fabs(rep_low.fiedler_lambda2 - 2.0 * p_low), 1e-11);

  // 3. Fiedler curve is monotonically non-decreasing, detects transition p* in (0, 0.5*lambda2_agg + 0.1),
  //    and observes interlayer slope max_dlambda2_dp ~= 2.0.
  {
    bool monotone = rep_low.fiedler_curve.size() == rep_low.coupling_grid.size() &&
                    rep_low.fiedler_curve.size() >= 10;
    for (std::size_t k = 1; k < rep_low.fiedler_curve.size(); ++k) {
      if (rep_low.fiedler_curve[k] + 1e-11 < rep_low.fiedler_curve[k - 1]) monotone = false;
    }
    const bool p_star_ok = (rep_low.p_critical_est > 0.05) &&
                           (rep_low.p_critical_est <= 0.5 * agg_l2 + 0.15);
    const bool slope_ok = std::fabs(rep_low.max_dlambda2_dp - 2.0) < 1e-3;
    s.require("Radicchi-Arenas curve monotonicity, critical p*, and max slope ~= 2.0",
              monotone && p_star_ok && slope_ok && report_finite(rep_low));
  }

  // 4. High-coupling saturation: lambda_2(p) converges to aggregate Laplacian Fiedler value.
  const MultilayerGraph mux_high = make_distinct_modularity_multiplex(0.2, 50.0);
  const SupraLaplacianReport rep_high = analyze_supra_laplacian(mux_high);
  s.check("High-coupling lambda_2 saturates to aggregate Laplacian Fiedler value",
          std::fabs(rep_high.fiedler_lambda2 - agg_l2), 0.05);

  // 5. Regime classification across DECOUPLED -> NEAR_CRITICAL -> RIGIDLY_SYNCHRONIZED.
  {
    const MultilayerGraph mux_crit =
        make_distinct_modularity_multiplex(0.2, rep_low.p_critical_est);
    const SupraLaplacianReport rep_crit = analyze_supra_laplacian(mux_crit);
    s.require("Supra-Laplacian regimes distinguish decoupled, near-critical, and synchronized",
              rep_low.regime == "DECOUPLED_FRAGMENTED" &&
                  rep_crit.regime == "NEAR_CRITICAL_COUPLED" &&
                  rep_high.regime == "RIGIDLY_SYNCHRONIZED");
  }

  // 6. Spectral gap ratio identity and ascending low eigenvalues.
  {
    bool ascending = rep_high.eigenvalues_low.size() >= 4 &&
                     rep_high.eigenvalues_low[0] < 1e-12 &&
                     std::fabs(rep_high.eigenvalues_low[1] - rep_high.fiedler_lambda2) < 1e-12;
    for (std::size_t k = 1; k < rep_high.eigenvalues_low.size(); ++k) {
      if (rep_high.eigenvalues_low[k] + 1e-12 < rep_high.eigenvalues_low[k - 1]) ascending = false;
    }
    const double gap_err =
        std::fabs(rep_high.spectral_gap_ratio - rep_high.fiedler_lambda2 / rep_high.lambda_max);
    s.require("Spectral gap ratio and low eigenvalue ordering are exact",
              ascending && gap_err < 1e-12 && rep_high.spectral_gap_ratio > 0.0 &&
                  rep_high.spectral_gap_ratio <= 1.0);
  }

  // 7. Layer-participation entropy: uniform symmetric layers (~1.0) vs asymmetric bottleneck layer (<0.85).
  {
    MultilayerGraph asym;
    asym.n_nodes = 8;
    asym.n_layers = 2;
    asym.interlayer_coupling = 0.25;
    // Layer 0: very weakly bridged 2-clique (bottleneck), Layer 1: dense K_8
    Mat l0 = make_zero_mat(8);
    add_clique(l0, {0, 1, 2, 3}, 1.0);
    add_clique(l0, {4, 5, 6, 7}, 1.0);
    add_edge(l0, 3, 4, 0.05);
    Mat l1 = make_complete_graph(8, 2.0);
    asym.layer_adj = {l0, l1};
    const SupraLaplacianReport rep_asym = analyze_supra_laplacian(asym);
    s.require("Layer participation entropy distinguishes symmetric vs localized Fiedler modes",
              rep_high.layer_participation_entropy > 0.99 &&
                  rep_asym.layer_participation_entropy < 0.85 &&
                  rep_asym.layer_participation_entropy >= 0.0);
  }

  // 8. Diffusion susceptibility decreases monotonically from weak coupling to strong coupling.
  s.require("Diffusion susceptibility decreases as interlayer coupling strengthens",
            rep_low.diffusion_susceptibility > rep_high.diffusion_susceptibility &&
                rep_high.diffusion_susceptibility > 0.0);

  // 9. Canonical 5-stratum urban multiplex (L = 5, N = 8).
  {
    MultilayerGraph urban5;
    urban5.n_nodes = 8;
    urban5.n_layers = 5;
    urban5.layer_names = canonical_urban_strata_names();
    urban5.interlayer_coupling = 25.0;
    Mat s0 = make_cycle_graph(8, 1.0);
    Mat s1 = make_zero_mat(8);
    add_clique(s1, {0, 1, 2, 3}, 1.0);
    add_clique(s1, {4, 5, 6, 7}, 1.0);
    add_edge(s1, 2, 5, 0.4);
    Mat s2 = make_zero_mat(8);
    add_clique(s2, {0, 2, 4, 6}, 1.0);
    add_clique(s2, {1, 3, 5, 7}, 1.0);
    add_edge(s2, 0, 1, 0.5);
    Mat s3 = make_complete_graph(8, 0.3);
    Mat s4 = make_zero_mat(8);
    for (int i = 0; i < 7; ++i) add_edge(s4, i, i + 1, 0.8);
    urban5.layer_adj = {s0, s1, s2, s3, s4};

    const double agg5_l2 = exact_aggregate_fiedler(urban5);
    const SupraLaplacianReport r5 = analyze_supra_laplacian(urban5);
    urban5.interlayer_coupling = 100.0;
    const SupraLaplacianReport r5_hi = analyze_supra_laplacian(urban5);
    s.require("5-stratum urban multiplex supra-Laplacian saturates cleanly to aggregate Fiedler",
              report_finite(r5) && report_finite(r5_hi) && urban5.layer_names.size() == 5 &&
                  r5.fiedler_lambda2 < r5_hi.fiedler_lambda2 &&
                  std::fabs(r5_hi.fiedler_lambda2 - agg5_l2) < 0.03 &&
                  r5_hi.layer_participation_entropy > 0.98 &&
                  r5_hi.regime == "RIGIDLY_SYNCHRONIZED",
              "l2(25)=" + std::to_string(r5.fiedler_lambda2) +
                  " l2(100)=" + std::to_string(r5_hi.fiedler_lambda2) +
                  " agg=" + std::to_string(agg5_l2) +
                  " H=" + std::to_string(r5_hi.layer_participation_entropy) +
                  " reg=" + r5_hi.regime);
  }

  // 10. Custom unsorted coupling_sweep is sorted and evaluated cleanly.
  {
    const std::vector<double> sweep = {3.0, 0.0, 0.5, 0.1, 1.2};
    const SupraLaplacianReport rc = analyze_supra_laplacian(mux_low, sweep);
    const bool sorted_ok = rc.coupling_grid.size() == 5 && rc.fiedler_curve.size() == 5 &&
                           rc.coupling_grid[0] == 0.0 && rc.coupling_grid[1] == 0.1 &&
                           rc.coupling_grid[2] == 0.5 && rc.coupling_grid[3] == 1.2 &&
                           rc.coupling_grid[4] == 3.0 &&
                           rc.fiedler_curve[0] < 1e-12 &&
                           rc.fiedler_curve[4] > rc.fiedler_curve[1];
    s.require("Custom unsorted coupling_sweep produces sorted grid and valid Fiedler curve",
              sorted_ok);
  }

  // 11. Single-layer (L = 1) cycle C_6 recovers exact analytical eigenvalues lambda_2 = 1, lambda_max = 4.
  {
    MultilayerGraph c6;
    c6.n_nodes = 6;
    c6.n_layers = 1;
    c6.layer_adj = {make_cycle_graph(6, 1.0)};
    const SupraLaplacianReport r_c6 = analyze_supra_laplacian(c6);
    s.require("Single-layer C_6 recovers exact Laplacian lambda_2 = 1.0 and lambda_max = 4.0",
              std::fabs(r_c6.fiedler_lambda2 - 1.0) < 1e-12 &&
                  std::fabs(r_c6.lambda_max - 4.0) < 1e-12 &&
                  r_c6.layer_participation_entropy == 0.0);
  }

  // =========================================================================
  // (B) Multilayer Percolation & Inclusion Barrier-Removal Engine
  // =========================================================================

  // 12. Fully connected 2-layer multiplex: GMCC = 1, 1 MCC, zero susceptibility, empty top_bridges.
  {
    const MultilayerGraph conn = make_distinct_modularity_multiplex(0.5, 1.0);
    const PercolationReport pr = analyze_multilayer_percolation(conn, 25, 10);
    s.require("Fully connected 2-layer multiplex yields GMCC=1, 1 MCC, chi=0, inclusion=1",
              std::fabs(pr.gmcc_fraction - 1.0) < 1e-12 &&
                  std::fabs(pr.mean_layer_gcc_fraction - 1.0) < 1e-12 &&
                  pr.n_mutually_connected_components == 1 &&
                  std::fabs(pr.percolation_susceptibility) < 1e-12 &&
                  std::fabs(pr.inclusion_accessibility_index - 1.0) < 1e-12 &&
                  pr.top_bridges.empty());
  }

  // 13. Orthogonal disconnected 2-layer multiplex: 4 MCCs of size 2 => GMCC = 0.25, mean GCC = 0.5.
  {
    const MultilayerGraph disc = make_distinct_modularity_multiplex(0.0, 1.0);
    const PercolationReport pr = analyze_multilayer_percolation(disc, 25, 10);
    s.require("Orthogonal disconnected 2-layer multiplex has 4 MCCs, GMCC=0.25 <= mean_GCC=0.5",
              std::fabs(pr.gmcc_fraction - 0.25) < 1e-12 &&
                  std::fabs(pr.mean_layer_gcc_fraction - 0.50) < 1e-12 &&
                  pr.n_mutually_connected_components == 4 &&
                  pr.gmcc_fraction <= pr.mean_layer_gcc_fraction);
  }

  // 14. Multi-step cascading Buldyrev/Baxter fixed point:
  //     Layer 0 = path 0-1-2-3-4-5 (1 component), Layer 1 = clique {0,1,2,4,5} + isolated {3}.
  //     Removing node 3 from the Layer-1 giant component severs Layer 0 into {0,1,2} and {4,5}!
  //     Exact MCCs = {0,1,2}, {4,5}, {3} => GMCC = 3/6 = 0.5, chi = (2^2 + 1^2)/(2+1) = 5/3.
  MultilayerGraph cascade;
  cascade.n_nodes = 6;
  cascade.n_layers = 2;
  {
    Mat l0 = make_zero_mat(6);
    for (int i = 0; i < 5; ++i) add_edge(l0, i, i + 1, 1.0);
    Mat l1 = make_zero_mat(6);
    add_clique(l1, {0, 1, 2, 4, 5}, 1.0);
    cascade.layer_adj = {l0, l1};
    const PercolationReport pr = analyze_multilayer_percolation(cascade, 25, 10);
    s.require("Buldyrev/Baxter cascading fixed point finds exact MCCs {0,1,2},{4,5},{3} and chi=5/3",
              pr.n_mutually_connected_components == 3 &&
                  std::fabs(pr.gmcc_fraction - 0.5) < 1e-12 &&
                  std::fabs(pr.mean_layer_gcc_fraction - (1.0 + 5.0 / 6.0) * 0.5) < 1e-12 &&
                  std::fabs(pr.percolation_susceptibility - 5.0 / 3.0) < 1e-12);
  }

  // 15. Barrier-removal bridge candidate on split Layer 0 + connected Layer 1 strictly increases GMCC
  //     and applying it reproduces exact predicted delta_gmcc and delta_inclusion_index.
  {
    MultilayerGraph split;
    split.n_nodes = 8;
    split.n_layers = 2;
    Mat l0 = make_zero_mat(8);
    add_clique(l0, {0, 1, 2, 3}, 1.0);
    add_clique(l0, {4, 5, 6, 7}, 1.0);
    Mat l1 = make_complete_graph(8, 1.0);
    split.layer_adj = {l0, l1};

    const PercolationReport before = analyze_multilayer_percolation(split, 25, 10);
    const bool has_bridge = !before.top_bridges.empty() &&
                            before.top_bridges[0].layer == 0 &&
                            std::fabs(before.top_bridges[0].delta_gmcc - 0.5) < 1e-12 &&
                            before.top_bridges[0].delta_inclusion_index > 0.3;
    bool verified_apply = false;
    if (has_bridge) {
      const BarrierCandidate b = before.top_bridges[0];
      MultilayerGraph after_g = split;
      add_edge(after_g.layer_adj[static_cast<std::size_t>(b.layer)], b.u, b.v, 1.0);
      const PercolationReport after = analyze_multilayer_percolation(after_g, 25, 10);
      verified_apply =
          std::fabs((after.gmcc_fraction - before.gmcc_fraction) - b.delta_gmcc) < 1e-12 &&
          std::fabs((after.inclusion_accessibility_index - before.inclusion_accessibility_index) -
                    b.delta_inclusion_index) < 1e-12 &&
          std::fabs(after.gmcc_fraction - 1.0) < 1e-12;
    }
    s.require("Barrier-removal top bridge strictly increases GMCC (+0.5) and matches exact re-eval",
              has_bridge && verified_apply);
  }

  // 16. Cascading graph barrier removal: adding bridge in Layer 1 connecting isolated node 3
  //     yields full GMCC = 1.0 (delta_gmcc = +0.5), beating bypass in Layer 0 (delta_gmcc = +1/3)!
  {
    const PercolationReport pr = analyze_multilayer_percolation(cascade, 25, 10);
    s.require("Cascading barrier removal ranks full-unlock bridge (+0.5) ahead of partial (+1/3)",
              pr.top_bridges.size() >= 2 &&
                  pr.top_bridges[0].layer == 1 &&
                  std::fabs(pr.top_bridges[0].delta_gmcc - 0.5) < 1e-12 &&
                  pr.top_bridges[1].delta_gmcc > 0.3);
  }

  // 17. Weighted percolation threshold sweep: GMCC monotone non-increasing, susceptibility peaks
  //     near inter-cluster bridge threshold (~0.35).
  {
    MultilayerGraph wg;
    wg.n_nodes = 10;
    wg.n_layers = 2;
    Mat l0 = make_zero_mat(10);
    add_clique(l0, {0, 1, 2, 3, 4}, 1.0);
    add_clique(l0, {5, 6, 7, 8, 9}, 0.85);
    add_edge(l0, 4, 5, 0.35);
    Mat l1 = make_zero_mat(10);
    add_clique(l1, {0, 1, 2, 3, 4}, 0.95);
    add_clique(l1, {5, 6, 7, 8, 9}, 0.90);
    add_edge(l1, 0, 9, 0.35);
    wg.layer_adj = {l0, l1};

    const PercolationReport pr = analyze_multilayer_percolation(wg, 25, 10);
    bool monotone_down = pr.gmcc_curve.size() == 25 &&
                         std::fabs(pr.gmcc_curve.front() - 1.0) < 1e-12 &&
                         std::fabs(pr.gmcc_curve.back() - 0.1) < 1e-12;
    double max_chi = 0.0;
    for (std::size_t k = 0; k < pr.gmcc_curve.size(); ++k) {
      if (k > 0 && pr.gmcc_curve[k] > pr.gmcc_curve[k - 1] + 1e-12) monotone_down = false;
      if (pr.susceptibility_curve[k] > max_chi) max_chi = pr.susceptibility_curve[k];
    }
    s.require("Weighted percolation sweep has monotone GMCC, chi peak = 5.0, and theta_c near 0.35",
              monotone_down && std::fabs(max_chi - 5.0) < 1e-12 &&
                  pr.critical_threshold_est >= 0.30 && pr.critical_threshold_est <= 0.45);
  }

  // 18. Uniform-weight complete multiplex fallback detects critical collapse near theta = 1.0.
  {
    MultilayerGraph ku;
    ku.n_nodes = 8;
    ku.n_layers = 2;
    ku.layer_adj = {make_complete_graph(8, 1.0), make_complete_graph(8, 1.0)};
    const PercolationReport pr = analyze_multilayer_percolation(ku, 25, 5);
    s.require("Uniform-weight complete multiplex detects abrupt collapse near theta = 1.0",
              pr.critical_threshold_est > 0.90 && pr.critical_threshold_est <= 1.0);
  }

  // 19. Bridge candidate cap & determinism across repeated runs.
  {
    const MultilayerGraph disc = make_distinct_modularity_multiplex(0.0, 1.0);
    const PercolationReport p1 = analyze_multilayer_percolation(disc, 15, 3);
    const PercolationReport p2 = analyze_multilayer_percolation(disc, 15, 3);
    bool same = p1.top_bridges.size() <= 3 && p1.top_bridges.size() == p2.top_bridges.size();
    for (std::size_t i = 0; i < p1.top_bridges.size(); ++i) {
      if (p1.top_bridges[i].layer != p2.top_bridges[i].layer ||
          p1.top_bridges[i].u != p2.top_bridges[i].u ||
          p1.top_bridges[i].v != p2.top_bridges[i].v) {
        same = false;
      }
    }
    s.require("Percolation bridge cap respected and output is strictly deterministic", same);
  }

  // 20. 5-stratum urban multiplex identifies exact excluded stratum (layer 4: human-object).
  {
    MultilayerGraph u5;
    u5.n_nodes = 8;
    u5.n_layers = 5;
    u5.layer_names = canonical_urban_strata_names();
    Mat k8 = make_complete_graph(8, 1.0);
    Mat divided = make_zero_mat(8);
    add_clique(divided, {0, 1, 2, 3}, 1.0);
    add_clique(divided, {4, 5, 6, 7}, 1.0);
    u5.layer_adj = {k8, k8, k8, k8, divided};
    const PercolationReport pr = analyze_multilayer_percolation(u5, 21, 5);
    s.require("5-stratum urban percolation pinpoints barrier in stratum 4 (human-object)",
              !pr.top_bridges.empty() && pr.top_bridges[0].layer == 4 &&
                  std::fabs(pr.top_bridges[0].delta_gmcc - 0.5) < 1e-12);
  }

  // =========================================================================
  // (C) Relational Functional Diversity, Bridging & Forman-Ricci Curvature
  // =========================================================================

  // 21. Single-group complete graph: ^1D = 1, Q_Rao = 0, bridging = 0, exposure = 0, isolation = 1.
  {
    const Mat k6 = make_complete_graph(6, 1.0);
    const std::vector<int> grp(6, 0);
    const DiversityInclusionReport dr = analyze_relational_diversity_inclusion(k6, grp);
    s.require("Single-group graph gives ^0D=^1D=^2D=1, Q_Rao=0, bridging=0, isolation=1",
              std::fabs(dr.hill_d0_richness - 1.0) < 1e-12 &&
                  std::fabs(dr.hill_d1_shannon - 1.0) < 1e-12 &&
                  std::fabs(dr.hill_d2_simpson - 1.0) < 1e-12 &&
                  std::fabs(dr.rao_quadratic_entropy) < 1e-12 &&
                  std::fabs(dr.cross_group_bridging_ratio) < 1e-12 &&
                  std::fabs(dr.exposure_index) < 1e-12 &&
                  std::fabs(dr.isolation_index - 1.0) < 1e-12 &&
                  std::fabs(dr.inclusion_diversity_balance) < 1e-12);
  }

  // 22. Uniform 4-group balanced complete graph (N = 12, 3 per group).
  {
    const Mat k12 = make_complete_graph(12, 1.0);
    const std::vector<int> grp = {0, 0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 3};
    const DiversityInclusionReport dr = analyze_relational_diversity_inclusion(k12, grp);
    const double expected_bridge = 9.0 / 11.0;  // 54 cross edges / 66 total edges
    s.require("Uniform 4-group balanced graph gives ^1D=^2D=4, Q_Rao=0.75, high bridging & balance",
              std::fabs(dr.hill_d0_richness - 4.0) < 1e-12 &&
                  std::fabs(dr.hill_d1_shannon - 4.0) < 1e-12 &&
                  std::fabs(dr.hill_d2_simpson - 4.0) < 1e-12 &&
                  std::fabs(dr.rao_quadratic_entropy - 0.75) < 1e-12 &&
                  std::fabs(dr.cross_group_bridging_ratio - expected_bridge) < 1e-12 &&
                  std::fabs(dr.exposure_index - expected_bridge) < 1e-12 &&
                  std::fabs(dr.exposure_index + dr.isolation_index - 1.0) < 1e-12 &&
                  dr.inclusion_diversity_balance > 0.75);
  }

  // 23. Strict Hill ordering 1 <= ^2D < ^1D < ^0D for skewed abundances {8, 2, 1, 1}.
  {
    const Mat k12 = make_complete_graph(12, 1.0);
    const std::vector<int> skewed = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 2, 3};
    const DiversityInclusionReport dr = analyze_relational_diversity_inclusion(k12, skewed);
    s.require("Skewed group distribution satisfies strict Hill ordering 1 < ^2D < ^1D < ^0D = 4",
              dr.hill_d2_simpson > 1.0 && dr.hill_d2_simpson < dr.hill_d1_shannon &&
                  dr.hill_d1_shannon < dr.hill_d0_richness &&
                  std::fabs(dr.hill_d0_richness - 4.0) < 1e-12);
  }

  // 24. Custom metric functional_dissimilarity matrix gives exact Rao's quadratic entropy.
  {
    const Mat k4 = make_complete_graph(4, 1.0);
    const std::vector<int> grp = {0, 0, 2, 2};  // non-contiguous labels 0 and 2
    const Mat dissim = {
        {0.0, 0.2, 0.8},
        {0.2, 0.0, 0.5},
        {0.8, 0.5, 0.0},
    };
    // p_0 = 0.5, p_2 = 0.5 => Q = 2 * 0.5 * 0.5 * 0.8 = 0.4
    const DiversityInclusionReport dr = analyze_relational_diversity_inclusion(k4, grp, dissim);
    s.check("Custom functional_dissimilarity matches exact Rao Q = 0.4",
            std::fabs(dr.rao_quadratic_entropy - 0.4), 1e-12);
  }

  // 25. Segregated 2-clique graph vs purely bipartite cross-group graph.
  {
    Mat seg = make_zero_mat(8);
    add_clique(seg, {0, 1, 2, 3}, 1.0);
    add_clique(seg, {4, 5, 6, 7}, 1.0);
    Mat bip = make_zero_mat(8);
    for (int i = 0; i < 4; ++i) {
      for (int j = 4; j < 8; ++j) add_edge(bip, i, j, 1.0);
    }
    const std::vector<int> grp = {0, 0, 0, 0, 1, 1, 1, 1};
    const DiversityInclusionReport r_seg = analyze_relational_diversity_inclusion(seg, grp);
    const DiversityInclusionReport r_bip = analyze_relational_diversity_inclusion(bip, grp);
    s.require("Segregated graph has bridging=exposure=0 vs bipartite bridging=exposure=1",
              std::fabs(r_seg.cross_group_bridging_ratio) < 1e-12 &&
                  std::fabs(r_seg.exposure_index) < 1e-12 &&
                  std::fabs(r_seg.isolation_index - 1.0) < 1e-12 &&
                  std::fabs(r_bip.cross_group_bridging_ratio - 1.0) < 1e-12 &&
                  std::fabs(r_bip.exposure_index - 1.0) < 1e-12 &&
                  std::fabs(r_bip.isolation_index) < 1e-12);
  }

  // 26. Exact unweighted Augmented Forman-Ricci curvature on clique K_5: F(e) == +5.0 everywhere.
  {
    const Mat k5 = make_complete_graph(5, 1.0);
    const std::vector<int> grp = {0, 1, 2, 3, 4};
    const DiversityInclusionReport dr = analyze_relational_diversity_inclusion(k5, grp);
    s.require("Clique K_5 has exact Forman-Ricci curvature +5.0 everywhere and 0 negative fraction",
              std::fabs(dr.mean_forman_ricci - 5.0) < 1e-12 &&
                  std::fabs(dr.min_forman_ricci - 5.0) < 1e-12 &&
                  std::fabs(dr.negative_curvature_fraction) < 1e-12);
  }

  // 27. Exact unweighted Augmented Forman-Ricci curvature on bridge bottleneck (two K_4 + 1 bridge):
  //     Bridge F = 4 - 4 - 4 = -4; 6 incident edges F = +3; 6 non-incident edges F = +4.
  //     Mean = (-4 + 18 + 24)/13 = 38/13; negative fraction = 1/13.
  Mat dumbbell = make_zero_mat(8);
  add_clique(dumbbell, {0, 1, 2, 3}, 1.0);
  add_clique(dumbbell, {4, 5, 6, 7}, 1.0);
  add_edge(dumbbell, 3, 4, 1.0);
  const std::vector<int> dumb_grp = {0, 0, 0, 0, 1, 1, 1, 1};
  const DiversityInclusionReport r_dumb = analyze_relational_diversity_inclusion(dumbbell, dumb_grp);
  s.require("Dumbbell bottleneck has exact min Forman-Ricci = -4, mean = 38/13, neg_frac = 1/13",
            std::fabs(r_dumb.min_forman_ricci - (-4.0)) < 1e-12 &&
                std::fabs(r_dumb.mean_forman_ricci - 38.0 / 13.0) < 1e-12 &&
                std::fabs(r_dumb.negative_curvature_fraction - 1.0 / 13.0) < 1e-12);

  // 28. Weighted Forman-Ricci scale invariance (7.5*W) and pinch-point monotonicity (weak bridge).
  {
    Mat scaled = dumbbell;
    for (auto& row : scaled) {
      for (double& x : row) x *= 7.5;
    }
    const DiversityInclusionReport r_scaled =
        analyze_relational_diversity_inclusion(scaled, dumb_grp);

    Mat weak_bridge = dumbbell;
    add_edge(weak_bridge, 3, 4, 0.25);
    const DiversityInclusionReport r_weak =
        analyze_relational_diversity_inclusion(weak_bridge, dumb_grp);

    s.require("Weighted Forman-Ricci is scale-invariant and flags weaker bridges more negatively",
              std::fabs(r_scaled.mean_forman_ricci - r_dumb.mean_forman_ricci) < 1e-12 &&
                  std::fabs(r_scaled.min_forman_ricci - r_dumb.min_forman_ricci) < 1e-12 &&
                  r_weak.min_forman_ricci < r_dumb.min_forman_ricci - 1.0);
  }

  // 29. Asymmetric input adjacency symmetrization in diversity analysis.
  {
    Mat asym = make_zero_mat(4);
    asym[0][1] = 2.0;  // symmetrized -> 1.0 (cross-group)
    asym[1][2] = 2.0;  // symmetrized -> 1.0 (cross-group)
    asym[2][3] = 2.0;  // symmetrized -> 1.0 (cross-group)
    const std::vector<int> grp = {0, 1, 0, 1};
    const DiversityInclusionReport dr = analyze_relational_diversity_inclusion(asym, grp);
    s.require("Asymmetric adjacency symmetrizes cleanly with exact bridging = 1.0",
              report_finite(dr) && std::fabs(dr.cross_group_bridging_ratio - 1.0) < 1e-12);
  }

  // 30. Isolated nodes (zero edges, 4 uniform groups): exact Hill numbers, safe curvature/isolation.
  {
    const Mat empty_e = make_zero_mat(8);
    const std::vector<int> grp = {0, 0, 1, 1, 2, 2, 3, 3};
    const DiversityInclusionReport dr = analyze_relational_diversity_inclusion(empty_e, grp);
    s.require("Zero-edge 4-group graph gives ^1D=4, curvature=0, exposure=0, isolation=1",
              report_finite(dr) && std::fabs(dr.hill_d1_shannon - 4.0) < 1e-12 &&
                  std::fabs(dr.mean_forman_ricci) < 1e-12 &&
                  std::fabs(dr.exposure_index) < 1e-12 &&
                  std::fabs(dr.isolation_index - 1.0) < 1e-12);
  }

  // =========================================================================
  // (D) Geodesic GIS Spatial Autocorrelation & Spatial-Relational Divergence
  // =========================================================================

  // 31. Exact Haversine geodesic distance checks: London <-> Tokyo, antipodal, zero, symmetry.
  {
    const double d_lon_tyo = haversine_km(51.5074, -0.1278, 35.6762, 139.6503);
    const double d_tyo_lon = haversine_km(35.6762, 139.6503, 51.5074, -0.1278);
    const double d_zero = haversine_km(35.6762, 139.6503, 35.6762, 139.6503);
    const double d_anti = haversine_km(0.0, 0.0, 0.0, 180.0);
    const double pi_r = std::numbers::pi * kEarthMeanRadiusKm;
    s.check("Haversine London-Tokyo distance error vs 9560 km",
            std::fabs(d_lon_tyo - 9560.0), 15.0, "km");
    s.require("Haversine symmetry, zero self-distance, and exact antipodal half-circumference",
              std::fabs(d_lon_tyo - d_tyo_lon) < 1e-9 && d_zero == 0.0 &&
                  std::fabs(d_anti - pi_r) < 1e-6);
  }

  // Build 6x6 urban geodesic lattice around (35.68, 139.76) with 0.02 deg (~2 km) spacing.
  auto make_urban_grid = [&](bool checkerboard) {
    std::vector<SpatialUnit> units;
    units.reserve(36);
    for (int r = 0; r < 6; ++r) {
      for (int c = 0; c < 6; ++c) {
        SpatialUnit u;
        u.lat_deg = 35.60 + 0.02 * static_cast<double>(r);
        u.lon_deg = 139.70 + 0.025 * static_cast<double>(c);
        if (checkerboard) {
          u.value = ((r + c) % 2 == 0) ? 10.0 : -10.0;
        } else {
          u.value = (r < 3) ? -10.0 : 10.0;
        }
        units.push_back(u);
      }
    }
    return units;
  };

  // 32. Clustered spatial field: Moran's I > 0.5, z > 3, p < 0.01.
  const std::vector<SpatialUnit> clustered_units = make_urban_grid(false);
  const SpatialGISReport gis_clust = analyze_spatial_gis_field(clustered_units, 4, 1.0);
  s.require("Clustered urban field yields strong positive Moran's I > 0.5, z > 3, p < 0.01",
            report_finite(gis_clust) && gis_clust.n_units == 36 &&
                gis_clust.morans_i > 0.5 && gis_clust.morans_i_z > 3.0 &&
                gis_clust.morans_i_p_two_sided < 0.01 &&
                std::fabs(gis_clust.morans_i_expected - (-1.0 / 35.0)) < 1e-12 &&
                gis_clust.morans_i_variance > 0.0);

  // 33. Checkerboard / alternating spatial field: Moran's I < -0.3, z < -2, p < 0.05.
  const std::vector<SpatialUnit> checker_units = make_urban_grid(true);
  const SpatialGISReport gis_check = analyze_spatial_gis_field(checker_units, 4, 1.0);
  s.require("Checkerboard urban field yields strong negative Moran's I < -0.3, z < -2, p < 0.05",
            report_finite(gis_check) && gis_check.morans_i < -0.3 &&
                gis_check.morans_i_z < -2.0 && gis_check.morans_i_p_two_sided < 0.05);

  // 34. Exact Anselin (1995) LISA identity: mean(local_moran_i) == global morans_i.
  {
    const double sum_local = std::accumulate(
        gis_clust.local_moran_i.begin(), gis_clust.local_moran_i.end(), 0.0);
    const double mean_local = sum_local / static_cast<double>(gis_clust.n_units);
    s.check("Anselin LISA identity |mean(I_i) - global Moran's I|",
            std::fabs(mean_local - gis_clust.morans_i), 1e-12);
  }

  // 35. Exact Cliff & Ord (1981) complete-graph identity: uniform W => I == -1/(N-1), Var[I] == 0.
  {
    std::vector<SpatialUnit> u10;
    for (int i = 0; i < 10; ++i) {
      u10.push_back(SpatialUnit{35.0 + 0.01 * i, 139.0 + 0.01 * i, static_cast<double>(i * i)});
    }
    const SpatialGISReport r_comp = analyze_spatial_gis_field(u10, 9, 0.0);
    s.require("Complete uniform weights satisfy exact I = -1/(N-1) and randomization Var[I] = 0",
              std::fabs(r_comp.morans_i - (-1.0 / 9.0)) < 1e-12 &&
                  r_comp.morans_i_variance < 1e-14 &&
                  std::fabs(r_comp.morans_i_z) < 1e-12);
  }

  // 36. Getis-Ord Gi* hotspot & coldspot detection on localized urban pockets.
  {
    std::vector<SpatialUnit> pocket_units;
    // 6 hotspot units clustered around (40.70, -74.00)
    for (int i = 0; i < 6; ++i) {
      pocket_units.push_back(
          SpatialUnit{40.70 + 0.002 * (i / 3), -74.00 + 0.002 * (i % 3), 20.0});
    }
    // 12 baseline units clustered around (40.80, -73.90)
    for (int i = 0; i < 12; ++i) {
      pocket_units.push_back(
          SpatialUnit{40.80 + 0.004 * (i / 4), -73.90 + 0.004 * (i % 4), 0.0});
    }
    // 6 coldspot units clustered around (40.90, -73.80)
    for (int i = 0; i < 6; ++i) {
      pocket_units.push_back(
          SpatialUnit{40.90 + 0.002 * (i / 3), -73.80 + 0.002 * (i % 3), -20.0});
    }
    const SpatialGISReport r_hs = analyze_spatial_gis_field(pocket_units, 5, 1.0);
    bool hot_ok = true;
    bool cold_ok = true;
    for (std::size_t i = 0; i < 6; ++i) {
      if (r_hs.getis_ord_gi_star_z[i] <= 1.96) hot_ok = false;
    }
    for (std::size_t i = 18; i < 24; ++i) {
      if (r_hs.getis_ord_gi_star_z[i] >= -1.96) cold_ok = false;
    }
    s.require("Getis-Ord Gi* detects all 6 hotspots (z > 1.96) and 6 coldspots (z < -1.96)",
              hot_ok && cold_ok && r_hs.n_hotspots_p05 == 6 && r_hs.n_coldspots_p05 == 6);
  }

  // 37. Spatial-Relational Divergence == 0 when W_rel == W_geo (and under positive row scaling).
  {
    Mat w_geo = build_geodesic_weights(clustered_units, 4, 1.0);
    const SpatialGISReport r_same = analyze_spatial_gis_field(clustered_units, 4, 1.0, w_geo);
    for (std::size_t i = 0; i < w_geo.size(); ++i) {
      const double row_scale = 1.5 + 0.3 * static_cast<double>(i);
      for (double& x : w_geo[i]) x *= row_scale;
    }
    const SpatialGISReport r_scaled = analyze_spatial_gis_field(clustered_units, 4, 1.0, w_geo);
    s.check("Spatial-Relational Divergence for identical W_rel == W_geo",
            r_same.spatial_relational_divergence, 1e-10);
    s.check("Spatial-Relational Divergence invariant under positive row scaling",
            r_scaled.spatial_relational_divergence, 1e-10);
  }

  // 38. Mismatched non-local relational graph yields strictly positive Spatial-Relational Divergence.
  {
    const std::size_t n = clustered_units.size();
    Mat anti_rel = make_zero_mat(static_cast<int>(n));
    for (std::size_t i = 0; i < n; ++i) {
      const std::size_t opp = n - 1 - i;
      if (opp != i) anti_rel[i][opp] = 1.0;
    }
    const SpatialGISReport r_diff = analyze_spatial_gis_field(clustered_units, 4, 1.0, anti_rel);
    s.require("Mismatched non-local relational graph yields strictly positive divergence > 0.3",
              r_diff.spatial_relational_divergence > 0.3 &&
                  r_diff.spatial_relational_divergence <= std::numbers::sqrt2 + 1e-9);
  }

  // 39. Small-N GIS (N = 3) normality variance branch produces finite valid inference.
  {
    const std::vector<SpatialUnit> u3 = {
        {35.68, 139.76, 1.0},
        {35.69, 139.77, 5.0},
        {35.80, 139.90, -2.0},
    };
    const SpatialGISReport r3 = analyze_spatial_gis_field(u3, 1, 1.0);
    s.require("Small-N GIS (N = 3) produces finite Moran's I, variance, z, and p in [0, 1]",
              report_finite(r3) && r3.n_units == 3 &&
                  r3.morans_i_p_two_sided >= 0.0 && r3.morans_i_p_two_sided <= 1.0);
  }

  // 40. Coincident geographic coordinates do not divide by zero.
  {
    const std::vector<SpatialUnit> dup = {
        {51.50, -0.12, 10.0},
        {51.50, -0.12, 10.0},
        {51.51, -0.11, -5.0},
        {51.52, -0.10, -5.0},
        {51.53, -0.09, -5.0},
    };
    const SpatialGISReport r_dup = analyze_spatial_gis_field(dup, 2, 2.0);
    s.require("Coincident coordinates remain strictly finite without division by zero",
              report_finite(r_dup) && r_dup.morans_i > 0.0);
  }

  // =========================================================================
  // (E) Edge Cases & NaN/Inf Safety Fortress
  // =========================================================================

  // 41. Empty inputs across all four engines.
  {
    const MultilayerGraph empty_g;
    const SupraLaplacianReport r1 = analyze_supra_laplacian(empty_g);
    const PercolationReport r2 = analyze_multilayer_percolation(empty_g);
    const DiversityInclusionReport r3 = analyze_relational_diversity_inclusion({}, {});
    const SpatialGISReport r4 = analyze_spatial_gis_field({});
    s.require("Empty inputs across all four engines return finite NaN-free defaults",
              report_finite(r1) && report_finite(r2) && report_finite(r3) && report_finite(r4) &&
                  r1.regime == "DECOUPLED_FRAGMENTED" && r2.n_mutually_connected_components == 0 &&
                  r3.hill_d0_richness == 0.0 && r4.n_units == 0);
  }

  // 42. Single-node (N = 1) inputs across all four engines.
  {
    MultilayerGraph g1;
    g1.n_nodes = 1;
    g1.n_layers = 2;
    g1.layer_adj = {{{0.0}}, {{0.0}}};
    const SupraLaplacianReport r1 = analyze_supra_laplacian(g1);
    const PercolationReport r2 = analyze_multilayer_percolation(g1);
    const DiversityInclusionReport r3 = analyze_relational_diversity_inclusion({{0.0}}, {0});
    const SpatialGISReport r4 = analyze_spatial_gis_field({{35.68, 139.76, 1.0}});
    s.require("Single-node (N = 1) inputs across all four engines remain finite and consistent",
              report_finite(r1) && report_finite(r2) && report_finite(r3) && report_finite(r4) &&
                  std::fabs(r2.gmcc_fraction - 1.0) < 1e-12 &&
                  r2.n_mutually_connected_components == 1 &&
                  std::fabs(r3.hill_d1_shannon - 1.0) < 1e-12 &&
                  r4.n_units == 1 && r4.morans_i_p_two_sided == 1.0);
  }

  // 43. Zero-variance constant spatial field yields finite null inference and valid divergence.
  {
    std::vector<SpatialUnit> flat = clustered_units;
    for (auto& u : flat) u.value = 42.0;
    const Mat w_geo = build_geodesic_weights(flat, 4, 1.0);
    const SpatialGISReport r_flat = analyze_spatial_gis_field(flat, 4, 1.0, w_geo);
    s.require("Zero-variance constant spatial field yields zero I/z, p=1, zero hotspots, no NaN",
              report_finite(r_flat) && r_flat.morans_i == 0.0 && r_flat.morans_i_z == 0.0 &&
                  r_flat.morans_i_p_two_sided == 1.0 && r_flat.n_hotspots_p05 == 0 &&
                  r_flat.n_coldspots_p05 == 0 && r_flat.spatial_relational_divergence < 1e-10);
  }

  // 44. Adversarial NaN / +Inf / -Inf / negative inputs across all four engines.
  {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    MultilayerGraph bad_g;
    bad_g.n_nodes = 4;
    bad_g.n_layers = 2;
    bad_g.interlayer_coupling = nan;
    bad_g.layer_adj = {
        {{0.0, nan, -3.0, 1.0}, {nan, 0.0, inf, 1.0}, {-3.0, inf, 0.0, 1.0}, {1.0, 1.0, 1.0, 0.0}},
        {{0.0, 1.0, -inf, 0.0}, {1.0, 0.0, 1.0, nan}, {-inf, 1.0, 0.0, 1.0}, {0.0, nan, 1.0, 0.0}},
    };
    const SupraLaplacianReport r1 = analyze_supra_laplacian(bad_g, {nan, -1.0, inf, 0.5});
    const PercolationReport r2 = analyze_multilayer_percolation(bad_g, -5, -3);
    const DiversityInclusionReport r3 = analyze_relational_diversity_inclusion(
        bad_g.layer_adj[0], {0, 1, 0, 1}, {{0.0, nan}, {-2.0, inf}});
    const std::vector<SpatialUnit> bad_u = {
        {nan, 0.0, inf}, {35.0, 139.0, -inf}, {35.1, 139.1, nan}, {35.2, 139.2, 1.0}};
    const SpatialGISReport r4 =
        analyze_spatial_gis_field(bad_u, -2, nan, bad_g.layer_adj[0]);
    const double bad_hav = haversine_km(nan, inf, 0.0, 0.0);
    s.require("Adversarial NaN/Inf/negative inputs yield strictly finite outputs everywhere",
              report_finite(r1) && report_finite(r2) && report_finite(r3) && report_finite(r4) &&
                  std::isfinite(bad_hav));
  }

  // 45. All-zero-weight multilayer graph (N = 6, L = 3, zero edges).
  {
    MultilayerGraph zero_g;
    zero_g.n_nodes = 6;
    zero_g.n_layers = 3;
    zero_g.interlayer_coupling = 1.0;
    zero_g.layer_adj = {make_zero_mat(6), make_zero_mat(6), make_zero_mat(6)};
    const SupraLaplacianReport r1 = analyze_supra_laplacian(zero_g);
    const PercolationReport r2 = analyze_multilayer_percolation(zero_g, 15, 5);
    s.require("All-zero-weight 3-layer graph has lambda_2=0, DECOUPLED, GMCC=1/6, 6 MCCs, chi=0",
              report_finite(r1) && report_finite(r2) &&
                  r1.fiedler_lambda2 < 1e-12 && r1.regime == "DECOUPLED_FRAGMENTED" &&
                  std::fabs(r2.gmcc_fraction - 1.0 / 6.0) < 1e-12 &&
                  r2.n_mutually_connected_components == 6 &&
                  r2.percolation_susceptibility == 0.0);
  }

  // Print concise numerical summary highlights for verification traceability.
  std::cout << "\nKey numerical highlights:\n"
            << "  Radicchi-Arenas 2-layer: p* = " << rep_low.p_critical_est
            << ", max |dlambda2/dp| = " << rep_low.max_dlambda2_dp
            << ", lambda2(0.05) = " << rep_low.fiedler_lambda2
            << ", lambda2(50) = " << rep_high.fiedler_lambda2
            << " (agg = " << agg_l2 << ")\n"
            << "  Dumbbell Forman-Ricci: min = " << r_dumb.min_forman_ricci
            << ", mean = " << r_dumb.mean_forman_ricci
            << ", neg_frac = " << r_dumb.negative_curvature_fraction << "\n"
            << "  Geodesic London-Tokyo = "
            << haversine_km(51.5074, -0.1278, 35.6762, 139.6503) << " km\n"
            << "  Clustered Moran's I = " << gis_clust.morans_i
            << " (z = " << gis_clust.morans_i_z
            << ", p = " << gis_clust.morans_i_p_two_sided << ")\n"
            << "  Checkerboard Moran's I = " << gis_check.morans_i
            << " (z = " << gis_check.morans_i_z
            << ", p = " << gis_check.morans_i_p_two_sided << ")\n";

  return s.done();
}
