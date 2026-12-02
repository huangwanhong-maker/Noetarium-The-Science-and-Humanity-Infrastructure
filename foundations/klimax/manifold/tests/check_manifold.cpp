// Comprehensive pure C++20 verification suite for klimax::manifold (ADR 0193):
//   (1) Intrinsic Smooth-Manifold Geometry Primitives (Euclidean, Hypersphere, FisherSimplex)
//   (2) Intrinsic Riemannian Frechet / Karcher Mean
//   (3) Pure Gradient Equilibration & Exact Lyapunov Monotonicity
//   (4) Non-Gradient Rotational Curl & Exact Helmholtz-Hodge Decomposition
//   (5) Multi-Community Coherence, Overlap Bridges & Distinct Centroids
//   (6) Emergent Positional Power Hierarchy without Statutory Law
//   (7) Stiff AI Alignment Prior Asymmetry
//   (8) Stochastic Noise, Edge Cases (N=0, N=1, dim=2, empty communities, zero weights) & NaN/Inf Fortress

#include <klimax/manifold.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <limits>
#include <numbers>
#include <numeric>
#include <vector>

using namespace klimax::manifold;

namespace {

using Vec = std::vector<double>;

bool vec_finite(const Vec& v) {
  for (double x : v) {
    if (!std::isfinite(x)) return false;
  }
  return true;
}

double vec_l2_diff(const Vec& a, const Vec& b) {
  if (a.size() != b.size()) return std::numeric_limits<double>::infinity();
  double s = 0.0;
  for (std::size_t i = 0; i < a.size(); ++i) {
    const double d = a[i] - b[i];
    s += d * d;
  }
  return std::sqrt(s);
}

double vec_sum(const Vec& v) {
  double s = 0.0;
  for (double x : v) s += x;
  return s;
}

double vec_norm(const Vec& v) {
  double s = 0.0;
  for (double x : v) s += x * x;
  return std::sqrt(s);
}

bool report_finite(const RelationalEquilibriumReport& r) {
  if (!std::isfinite(r.final_tangent_norm) || !std::isfinite(r.initial_tangent_norm) ||
      !std::isfinite(r.equilibration_ratio) || !std::isfinite(r.lyapunov_potential_initial) ||
      !std::isfinite(r.lyapunov_potential_final) || !std::isfinite(r.gradient_energy_share) ||
      !std::isfinite(r.rotational_energy_share) ||
      !std::isfinite(r.mean_intra_community_coherence) ||
      !std::isfinite(r.mean_inter_community_distance) ||
      !std::isfinite(r.global_order_parameter) || !std::isfinite(r.emergent_power_gini) ||
      !std::isfinite(r.emergent_power_entropy) || !std::isfinite(r.dominant_center_share)) {
    return false;
  }
  if (!vec_finite(r.emergent_power_weights) || !vec_finite(r.tangent_norm_history) ||
      !vec_finite(r.power_gini_history) || !vec_finite(r.lyapunov_history)) {
    return false;
  }
  for (const auto& s : r.final_states) {
    if (!vec_finite(s)) return false;
  }
  for (const auto& c : r.community_centroids) {
    if (!vec_finite(c)) return false;
  }
  for (const auto& row : r.final_weights) {
    if (!vec_finite(row)) return false;
  }
  for (const auto& frame : r.state_trajectories) {
    for (const auto& st : frame) {
      if (!vec_finite(st)) return false;
    }
  }
  return true;
}

bool all_on_manifold(const std::vector<Vec>& states, ManifoldType type) {
  for (const auto& x : states) {
    if (!vec_finite(x) || x.empty()) return false;
    if (type == ManifoldType::Hypersphere) {
      if (std::fabs(vec_norm(x) - 1.0) > 1e-10) return false;
    } else if (type == ManifoldType::FisherSimplex) {
      if (std::fabs(vec_sum(x) - 1.0) > 1e-10) return false;
      const double eps_eff = std::min(kSimplexEps, 0.5 / static_cast<double>(x.size()));
      for (double v : x) {
        if (v < eps_eff * 0.5) return false;
      }
    }
  }
  return true;
}

double weight_total(const std::vector<Vec>& W) {
  double s = 0.0;
  for (std::size_t i = 0; i < W.size(); ++i) {
    for (std::size_t j = 0; j < W[i].size(); ++j) {
      if (i != j) s += W[i][j];
    }
  }
  return s;
}

std::vector<CommunityAgentSpec> make_single_comm_sphere_agents() {
  std::vector<CommunityAgentSpec> agents;
  const std::vector<Vec> raw = {
      {1.0, 0.2, 0.1, -0.1},
      {0.3, 1.0, -0.2, 0.2},
      {-0.2, 0.4, 1.0, 0.3},
      {0.1, -0.3, 0.4, 1.0},
      {0.6, 0.5, -0.3, 0.2},
      {-0.1, 0.7, 0.5, -0.2},
  };
  for (std::size_t i = 0; i < raw.size(); ++i) {
    CommunityAgentSpec sp;
    sp.id = static_cast<int>(i);
    sp.communities = {0};
    sp.adaptation_rate = 0.25;
    sp.prior_stiffness = 0.0;
    sp.initial_state = project_to_manifold(raw[i], ManifoldType::Hypersphere);
    agents.push_back(sp);
  }
  return agents;
}

std::vector<CommunityAgentSpec> make_two_comm_bridge_sphere_agents() {
  std::vector<CommunityAgentSpec> agents;
  // Community 0 core: agents 0..3 clustered near e_0
  const std::vector<Vec> c0 = {
      {1.00, 0.10, 0.05, -0.04},
      {0.98, 0.14, -0.06, 0.05},
      {0.97, 0.08, 0.09, 0.07},
      {0.99, 0.06, -0.05, -0.08},
  };
  for (std::size_t i = 0; i < c0.size(); ++i) {
    CommunityAgentSpec sp;
    sp.id = static_cast<int>(i);
    sp.communities = {0};
    sp.adaptation_rate = 0.25;
    sp.initial_state = project_to_manifold(c0[i], ManifoldType::Hypersphere);
    agents.push_back(sp);
  }
  // Overlap bridge agent 4 in BOTH communities {0, 1}
  {
    CommunityAgentSpec bridge;
    bridge.id = 4;
    bridge.communities = {0, 1};
    bridge.adaptation_rate = 0.25;
    bridge.initial_state = project_to_manifold({0.72, 0.70, 0.02, -0.02}, ManifoldType::Hypersphere);
    agents.push_back(bridge);
  }
  // Community 1 core: agents 5..8 clustered near e_1
  const std::vector<Vec> c1 = {
      {0.09, 1.00, -0.04, 0.05},
      {0.12, 0.98, 0.06, -0.06},
      {0.07, 0.97, -0.08, -0.07},
      {0.05, 0.99, 0.07, 0.04},
  };
  for (std::size_t i = 0; i < c1.size(); ++i) {
    CommunityAgentSpec sp;
    sp.id = static_cast<int>(5 + i);
    sp.communities = {1};
    sp.adaptation_rate = 0.25;
    sp.initial_state = project_to_manifold(c1[i], ManifoldType::Hypersphere);
    agents.push_back(sp);
  }
  return agents;
}

}  // namespace

int main() {
  calx::verification::Suite s;

  // ==========================================================================
  // (1) Intrinsic Smooth-Manifold Geometry Primitives
  // ==========================================================================

  // 1. Euclidean exact identities.
  {
    const Vec x = {1.2, -0.5, 2.3, 0.7};
    const Vec y = {-0.8, 1.5, 0.3, -1.3};
    const Vec v = {0.4, -1.1, 0.2, 0.9};
    const Vec y_rec = exp_map(x, log_map(x, y, ManifoldType::Euclidean), ManifoldType::Euclidean);
    const double d_exp =
        geodesic_distance(x, exp_map(x, v, ManifoldType::Euclidean), ManifoldType::Euclidean);
    const double n_v = tangent_norm(x, v, ManifoldType::Euclidean);
    const Vec pt = parallel_transport(x, y, v, ManifoldType::Euclidean);
    s.check("Euclidean exp(log(y)) roundtrip error", vec_l2_diff(y, y_rec), 1e-13);
    s.check("Euclidean dist(x, exp(x,v)) == ||v|| error", std::fabs(d_exp - n_v), 1e-13);
    s.check("Euclidean parallel_transport identity", vec_l2_diff(pt, v), 1e-14);
  }

  // 2. Hypersphere (S^3) projection & tangent orthogonality.
  {
    const Vec raw = {3.0, -4.0, 0.0, 12.0};
    const Vec x = project_to_manifold(raw, ManifoldType::Hypersphere);
    const Vec x_zero = project_to_manifold({0.0, 0.0, 0.0, 0.0}, ManifoldType::Hypersphere);
    const Vec v_raw = {1.5, -0.7, 2.2, 0.4};
    const Vec vt = project_to_tangent(x, v_raw, ManifoldType::Hypersphere);
    const Vec vt2 = project_to_tangent(x, vt, ManifoldType::Hypersphere);
    double dot_x_vt = 0.0;
    for (std::size_t k = 0; k < 4; ++k) dot_x_vt += x[k] * vt[k];
    s.require("Hypersphere projection unit norm, zero-fallback, tangent orthogonality & idempotence",
              std::fabs(vec_norm(x) - 1.0) < 1e-14 && std::fabs(vec_norm(x_zero) - 1.0) < 1e-14 &&
                  std::fabs(dot_x_vt) < 1e-14 && vec_l2_diff(vt, vt2) < 1e-14);
  }

  // 3. Hypersphere (S^3) exact exp_x(log_x(y)) == y across multiple angle scales (< 1e-11).
  {
    const Vec x = project_to_manifold({0.6, -0.3, 0.5, 0.4}, ManifoldType::Hypersphere);
    const Vec y_far = project_to_manifold({-0.4, 0.7, -0.2, 0.5}, ManifoldType::Hypersphere);
    const Vec y_near =
        project_to_manifold({x[0] + 1e-7, x[1] - 2e-7, x[2] + 1e-7, x[3]}, ManifoldType::Hypersphere);
    const Vec rec_far =
        exp_map(x, log_map(x, y_far, ManifoldType::Hypersphere), ManifoldType::Hypersphere);
    const Vec rec_near =
        exp_map(x, log_map(x, y_near, ManifoldType::Hypersphere), ManifoldType::Hypersphere);
    const double err = std::max(vec_l2_diff(y_far, rec_far), vec_l2_diff(y_near, rec_near));
    s.check("Hypersphere S^3 exp_x(log_x(y)) == y error", err, 1e-12);
  }

  // 4. Hypersphere (S^3) exact dist(x, exp_x(v)) == ||v|| and ||log_x(y)|| == dist(x, y) (< 1e-11).
  {
    const Vec x = project_to_manifold({0.5, 0.5, -0.5, 0.5}, ManifoldType::Hypersphere);
    const Vec v = project_to_tangent(x, {0.35, -0.42, 0.19, 0.28}, ManifoldType::Hypersphere);
    const Vec y = exp_map(x, v, ManifoldType::Hypersphere);
    const double d_exp = geodesic_distance(x, y, ManifoldType::Hypersphere);
    const double n_v = tangent_norm(x, v, ManifoldType::Hypersphere);
    const Vec lg = log_map(x, y, ManifoldType::Hypersphere);
    const double err = std::max({std::fabs(d_exp - n_v),
                                 std::fabs(tangent_norm(x, lg, ManifoldType::Hypersphere) - d_exp),
                                 vec_l2_diff(v, lg)});
    s.check("Hypersphere S^3 dist(x, exp_x(v)) == ||v|| and log(exp(v)) == v", err, 1e-12);
  }

  // 5. Hypersphere (S^3) exact antipodal distance == pi and smooth exp(log(-x)) == -x.
  {
    const Vec x = project_to_manifold({1.0, -2.0, 3.0, -4.0}, ManifoldType::Hypersphere);
    Vec neg_x(4, 0.0);
    for (std::size_t k = 0; k < 4; ++k) neg_x[k] = -x[k];
    const double d_anti = geodesic_distance(x, neg_x, ManifoldType::Hypersphere);
    const Vec rec_anti =
        exp_map(x, log_map(x, neg_x, ManifoldType::Hypersphere), ManifoldType::Hypersphere);
    s.check("Hypersphere antipodal geodesic distance error from pi",
            std::fabs(d_anti - std::numbers::pi), 1e-13);
    s.check("Hypersphere antipodal exp(log(-x)) == -x", vec_l2_diff(neg_x, rec_anti), 1e-12);
  }

  // 6. Hypersphere (S^3) Levi-Civita parallel transport isometry & tangency.
  {
    const Vec x = project_to_manifold({0.7, -0.2, 0.4, 0.5}, ManifoldType::Hypersphere);
    const Vec y = project_to_manifold({-0.3, 0.8, 0.1, -0.4}, ManifoldType::Hypersphere);
    const Vec u = project_to_tangent(x, {0.3, 0.9, -0.4, 0.2}, ManifoldType::Hypersphere);
    const Vec v = project_to_tangent(x, {-0.5, 0.2, 0.7, -0.3}, ManifoldType::Hypersphere);
    const Vec pu = parallel_transport(x, y, u, ManifoldType::Hypersphere);
    const Vec pv = parallel_transport(x, y, v, ManifoldType::Hypersphere);
    const double ip_before = inner_product(x, u, v, ManifoldType::Hypersphere);
    const double ip_after = inner_product(y, pu, pv, ManifoldType::Hypersphere);
    double dot_y_pu = 0.0;
    for (std::size_t k = 0; k < 4; ++k) dot_y_pu += y[k] * pu[k];
    const double err = std::max({std::fabs(ip_before - ip_after),
                                 std::fabs(tangent_norm(x, u, ManifoldType::Hypersphere) -
                                           tangent_norm(y, pu, ManifoldType::Hypersphere)),
                                 std::fabs(dot_y_pu)});
    s.check("Hypersphere Levi-Civita parallel transport isometry", err, 1e-13);
  }

  // 7. FisherSimplex (Delta^3) projection onto strict interior & zero-sum tangent projection.
  {
    const Vec raw = {-0.5, 0.0, 2.0, 6.0};
    const Vec p = project_to_manifold(raw, ManifoldType::FisherSimplex);
    const Vec p2 = project_to_manifold(p, ManifoldType::FisherSimplex);
    const Vec v_raw = {0.3, -0.1, 0.5, 0.2};
    const Vec vt = project_to_tangent(p, v_raw, ManifoldType::FisherSimplex);
    const Vec vt2 = project_to_tangent(p, vt, ManifoldType::FisherSimplex);
    const double min_p = *std::min_element(p.begin(), p.end());
    s.require("FisherSimplex projection interior positivity, sum=1, zero-sum tangent & idempotence",
              std::fabs(vec_sum(p) - 1.0) < 1e-14 && min_p >= kSimplexEps * (1.0 - 1e-9) &&
                  vec_l2_diff(p, p2) < 1e-14 && std::fabs(vec_sum(vt)) < 1e-14 &&
                  vec_l2_diff(vt, vt2) < 1e-14 &&
                  std::fabs(inner_product(p, vt, p, ManifoldType::FisherSimplex)) < 1e-14);
  }

  // 8. FisherSimplex (Delta^3) exact exp_x(log_x(y)) == y (< 1e-11).
  {
    const Vec x = {0.42, 0.28, 0.19, 0.11};
    const Vec y_far = {0.08, 0.17, 0.31, 0.44};
    const Vec y_near = {0.42 + 1e-6, 0.28 - 5e-7, 0.19 - 3e-7, 0.11 - 2e-7};
    const Vec rec_far =
        exp_map(x, log_map(x, y_far, ManifoldType::FisherSimplex), ManifoldType::FisherSimplex);
    const Vec rec_near =
        exp_map(x, log_map(x, y_near, ManifoldType::FisherSimplex), ManifoldType::FisherSimplex);
    const double err = std::max(vec_l2_diff(y_far, rec_far), vec_l2_diff(y_near, rec_near));
    s.check("FisherSimplex Delta^3 exp_x(log_x(y)) == y error", err, 1e-12);
  }

  // 9. FisherSimplex (Delta^3) exact dist(x, exp_x(v)) == ||v||_FR (< 1e-11).
  {
    const Vec x = {0.35, 0.30, 0.20, 0.15};
    const Vec v = project_to_tangent(x, {0.09, -0.04, -0.03, -0.02}, ManifoldType::FisherSimplex);
    const Vec y = exp_map(x, v, ManifoldType::FisherSimplex);
    const double d_exp = geodesic_distance(x, y, ManifoldType::FisherSimplex);
    const double n_v = tangent_norm(x, v, ManifoldType::FisherSimplex);
    const Vec lg = log_map(x, y, ManifoldType::FisherSimplex);
    const double err = std::max({std::fabs(d_exp - n_v),
                                 std::fabs(tangent_norm(x, lg, ManifoldType::FisherSimplex) - d_exp),
                                 vec_l2_diff(v, lg)});
    s.check("FisherSimplex Delta^3 dist(x, exp_x(v)) == ||v||_FR and log(exp(v)) == v", err, 1e-12);
  }

  // 10. FisherSimplex (Delta^3) exact orthogonal vertex distance == pi and strict interior positivity.
  const double d_fr_ortho =
      geodesic_distance({1.0, 0.0, 0.0, 0.0}, {0.0, 1.0, 0.0, 0.0}, ManifoldType::FisherSimplex);
  {
    const Vec p = {0.5, 0.2, 0.2, 0.1};
    const Vec q = {0.499, 0.201, 0.2, 0.1};
    const double d_int = geodesic_distance(p, q, ManifoldType::FisherSimplex);
    const double d_self = geodesic_distance(p, p, ManifoldType::FisherSimplex);
    s.check("FisherSimplex orthogonal vertices distance == pi error",
            std::fabs(d_fr_ortho - std::numbers::pi), 1e-13);
    s.require("FisherSimplex distance strictly positive on distinct interior points, 0 on self",
              d_int > 0.0 && d_int < std::numbers::pi && d_self < 1e-15);
  }

  // 11. FisherSimplex boundary-crash stress test (large tangent shoot).
  {
    const Vec x = {0.85, 0.05, 0.05, 0.05};
    const Vec v_huge = project_to_tangent(x, {-5.0, 2.0, 2.0, 1.0}, ManifoldType::FisherSimplex);
    const Vec y = exp_map(x, v_huge, ManifoldType::FisherSimplex);
    const double min_y = *std::min_element(y.begin(), y.end());
    s.require("FisherSimplex large tangent shoot stays strictly positive, sum=1, zero NaN",
              vec_finite(y) && std::fabs(vec_sum(y) - 1.0) < 1e-12 &&
                  min_y >= kSimplexEps * (1.0 - 1e-9));
  }

  // 12. FisherSimplex Levi-Civita parallel transport isometry.
  {
    const Vec x = {0.45, 0.25, 0.20, 0.10};
    const Vec y = {0.15, 0.35, 0.30, 0.20};
    const Vec u = project_to_tangent(x, {0.08, -0.03, -0.04, -0.01}, ManifoldType::FisherSimplex);
    const Vec v = project_to_tangent(x, {-0.02, 0.06, -0.03, -0.01}, ManifoldType::FisherSimplex);
    const Vec pu = parallel_transport(x, y, u, ManifoldType::FisherSimplex);
    const Vec pv = parallel_transport(x, y, v, ManifoldType::FisherSimplex);
    const double ip_before = inner_product(x, u, v, ManifoldType::FisherSimplex);
    const double ip_after = inner_product(y, pu, pv, ManifoldType::FisherSimplex);
    const double err = std::max({std::fabs(ip_before - ip_after),
                                 std::fabs(vec_sum(pu)), std::fabs(vec_sum(pv))});
    s.check("FisherSimplex Levi-Civita parallel transport isometry", err, 1e-13);
  }

  // 13. Geodesic metric axioms (symmetry + triangle inequality) on all three manifolds.
  {
    bool ok = true;
    const std::vector<ManifoldType> types = {
        ManifoldType::Euclidean, ManifoldType::Hypersphere, ManifoldType::FisherSimplex};
    const Vec a = {0.6, 0.2, 0.15, 0.05};
    const Vec b = {0.1, 0.5, 0.3, 0.1};
    const Vec c = {0.2, 0.1, 0.2, 0.5};
    for (ManifoldType mt : types) {
      const Vec pa = project_to_manifold(a, mt);
      const Vec pb = project_to_manifold(b, mt);
      const Vec pc = project_to_manifold(c, mt);
      const double dab = geodesic_distance(pa, pb, mt);
      const double dba = geodesic_distance(pb, pa, mt);
      const double dbc = geodesic_distance(pb, pc, mt);
      const double dac = geodesic_distance(pa, pc, mt);
      if (std::fabs(dab - dba) > 1e-13 || dac > dab + dbc + 1e-12) ok = false;
    }
    s.require("Metric symmetry and triangle inequality hold on Euclidean, Hypersphere, FisherSimplex",
              ok);
  }

  // ==========================================================================
  // (2) Intrinsic Riemannian Frechet / Karcher Mean
  // ==========================================================================

  // 14. Euclidean weighted mean exactness.
  {
    const std::vector<Vec> pts = {{1.0, 2.0, 3.0}, {4.0, 0.0, -1.0}, {-2.0, 5.0, 2.0}};
    const Vec w = {0.2, 0.5, 0.3};
    const Vec mu = intrinsic_frechet_mean(pts, w, ManifoldType::Euclidean);
    const Vec expected = {0.2 * 1.0 + 0.5 * 4.0 - 0.3 * 2.0, 0.2 * 2.0 + 0.3 * 5.0,
                          0.2 * 3.0 - 0.5 * 1.0 + 0.3 * 2.0};
    s.check("Euclidean weighted Frechet mean exactness", vec_l2_diff(mu, expected), 1e-14);
  }

  // 15. Hypersphere exact spherical midpoint and weighted Karcher first-order optimality.
  {
    const Vec a = project_to_manifold({1.0, 0.0, 0.0, 0.0}, ManifoldType::Hypersphere);
    const Vec b = project_to_manifold({0.0, 1.0, 0.0, 0.0}, ManifoldType::Hypersphere);
    const Vec mid = intrinsic_frechet_mean({a, b}, {0.5, 0.5}, ManifoldType::Hypersphere);
    const Vec exact_mid = project_to_manifold({1.0, 1.0, 0.0, 0.0}, ManifoldType::Hypersphere);
    const double d_a = geodesic_distance(a, mid, ManifoldType::Hypersphere);
    const double d_b = geodesic_distance(b, mid, ManifoldType::Hypersphere);
    s.check("Hypersphere Frechet mean recovers exact spherical midpoint",
            std::max({vec_l2_diff(mid, exact_mid), std::fabs(d_a - std::numbers::pi / 4.0),
                      std::fabs(d_b - std::numbers::pi / 4.0)}),
            1e-12);

    const std::vector<Vec> cluster = {
        project_to_manifold({1.0, 0.2, 0.1, 0.0}, ManifoldType::Hypersphere),
        project_to_manifold({0.4, 0.9, -0.1, 0.2}, ManifoldType::Hypersphere),
        project_to_manifold({0.5, 0.3, 0.8, -0.1}, ManifoldType::Hypersphere),
    };
    const Vec w = {0.5, 0.3, 0.2};
    const Vec kmean = intrinsic_frechet_mean(cluster, w, ManifoldType::Hypersphere);
    Vec grad(4, 0.0);
    for (std::size_t i = 0; i < cluster.size(); ++i) {
      const Vec lg = log_map(kmean, cluster[i], ManifoldType::Hypersphere);
      for (std::size_t k = 0; k < 4; ++k) grad[k] += w[i] * lg[k];
    }
    s.check("Hypersphere weighted Karcher mean zero Riemannian gradient",
            tangent_norm(kmean, grad, ManifoldType::Hypersphere), 1e-11);
  }

  // 16. FisherSimplex Frechet mean recovers exact simplex barycenter.
  {
    const std::vector<Vec> sym_pts = {
        {0.7, 0.1, 0.1, 0.1},
        {0.1, 0.7, 0.1, 0.1},
        {0.1, 0.1, 0.7, 0.1},
        {0.1, 0.1, 0.1, 0.7},
    };
    const Vec bary = intrinsic_frechet_mean(sym_pts, {}, ManifoldType::FisherSimplex);
    const Vec expected = {0.25, 0.25, 0.25, 0.25};
    s.check("FisherSimplex Frechet mean recovers exact simplex barycenter",
            vec_l2_diff(bary, expected), 1e-12);
  }

  // 17. FisherSimplex Frechet mean recovers exact Fisher-Rao geodesic midpoint and beats Euclidean mean.
  {
    const Vec p = {0.75, 0.15, 0.06, 0.04};
    const Vec q = {0.05, 0.10, 0.25, 0.60};
    const Vec mid = intrinsic_frechet_mean({p, q}, {0.5, 0.5}, ManifoldType::FisherSimplex);
    const double d_pq = geodesic_distance(p, q, ManifoldType::FisherSimplex);
    const double d_pm = geodesic_distance(p, mid, ManifoldType::FisherSimplex);
    const double d_mq = geodesic_distance(mid, q, ManifoldType::FisherSimplex);
    Vec euclid_mid(4, 0.0);
    for (std::size_t k = 0; k < 4; ++k) euclid_mid[k] = 0.5 * (p[k] + q[k]);
    const double f_karcher = 0.5 * (d_pm * d_pm + d_mq * d_mq);
    const double d_pe = geodesic_distance(p, euclid_mid, ManifoldType::FisherSimplex);
    const double d_eq = geodesic_distance(euclid_mid, q, ManifoldType::FisherSimplex);
    const double f_euclid = 0.5 * (d_pe * d_pe + d_eq * d_eq);
    s.check("FisherSimplex geodesic midpoint equidistance error",
            std::max(std::fabs(d_pm - 0.5 * d_pq), std::fabs(d_mq - 0.5 * d_pq)), 1e-12);
    s.require("FisherSimplex Karcher mean strictly lowers Frechet variance vs Euclidean midpoint",
              f_karcher < f_euclid);
  }

  // 18. Frechet mean edge cases (single point, zero/NaN weights).
  {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const Vec p1 = {0.4, 0.3, 0.2, 0.1};
    const Vec p2 = {0.1, 0.2, 0.3, 0.4};
    const Vec m_single = intrinsic_frechet_mean({p1}, {}, ManifoldType::FisherSimplex);
    const Vec m_badw = intrinsic_frechet_mean({p1, p2}, {nan, -1.0}, ManifoldType::FisherSimplex);
    s.require("Frechet mean handles single-point and zero/NaN weights cleanly",
              vec_l2_diff(m_single, p1) < 1e-13 && vec_finite(m_badw) &&
                  std::fabs(vec_sum(m_badw) - 1.0) < 1e-12);
  }

  // ==========================================================================
  // (3) Pure Gradient Equilibration & Lyapunov Monotonicity
  // ==========================================================================

  // 19. Pure gradient on Hypersphere S^3: exact monotonic Lyapunov decrease & quasi-equilibrium.
  const auto single_sphere_agents = make_single_comm_sphere_agents();
  ManifoldEquilibrationParams p_grad;
  p_grad.manifold = ManifoldType::Hypersphere;
  p_grad.dim = 4;
  p_grad.dt = 0.04;
  p_grad.steps = 400;
  p_grad.intra_community_coupling = 1.0;
  p_grad.inter_community_coupling = 0.35;
  p_grad.rotational_curl = 0.0;
  p_grad.weight_plasticity = 0.0;
  p_grad.power_reinforcement = 0.0;
  p_grad.noise_sigma = 0.0;
  const RelationalEquilibriumReport r_grad_s3 =
      simulate_relational_equilibration(single_sphere_agents, p_grad);
  {
    bool mono = true;
    for (std::size_t t = 1; t < r_grad_s3.lyapunov_history.size(); ++t) {
      if (r_grad_s3.lyapunov_history[t] > r_grad_s3.lyapunov_history[t - 1] + 1e-12) {
        mono = false;
        break;
      }
    }
    s.require("Pure gradient S^3 strictly monotonic Lyapunov decrease & equilibrium reached",
              report_finite(r_grad_s3) && all_on_manifold(r_grad_s3.final_states, ManifoldType::Hypersphere) &&
                  mono && r_grad_s3.lyapunov_potential_initial > 0.5 &&
                  r_grad_s3.lyapunov_potential_final < 1e-4 &&
                  r_grad_s3.final_tangent_norm < 1e-3 && r_grad_s3.equilibration_ratio < 0.01 &&
                  r_grad_s3.reached_quasi_equilibrium &&
                  std::fabs(r_grad_s3.gradient_energy_share - 1.0) < 1e-12 &&
                  r_grad_s3.rotational_energy_share < 1e-15 &&
                  r_grad_s3.global_order_parameter > 0.999);
  }

  // 20. Pure gradient on FisherSimplex Delta^3: monotonic Lyapunov decrease & positive interior equilibrium.
  {
    std::vector<CommunityAgentSpec> simp_agents;
    const std::vector<Vec> init_p = {
        {0.65, 0.15, 0.10, 0.10},
        {0.10, 0.65, 0.15, 0.10},
        {0.10, 0.10, 0.65, 0.15},
        {0.15, 0.10, 0.10, 0.65},
        {0.40, 0.30, 0.20, 0.10},
    };
    for (std::size_t i = 0; i < init_p.size(); ++i) {
      CommunityAgentSpec sp;
      sp.id = static_cast<int>(i);
      sp.communities = {0};
      sp.adaptation_rate = 0.25;
      sp.initial_state = init_p[i];
      simp_agents.push_back(sp);
    }
    ManifoldEquilibrationParams ps = p_grad;
    ps.manifold = ManifoldType::FisherSimplex;
    const RelationalEquilibriumReport r_fr = simulate_relational_equilibration(simp_agents, ps);
    bool mono = true;
    for (std::size_t t = 1; t < r_fr.lyapunov_history.size(); ++t) {
      if (r_fr.lyapunov_history[t] > r_fr.lyapunov_history[t - 1] + 1e-12) {
        mono = false;
        break;
      }
    }
    s.require("Pure gradient FisherSimplex Delta^3 monotonic Lyapunov decrease & interior equilibrium",
              report_finite(r_fr) && all_on_manifold(r_fr.final_states, ManifoldType::FisherSimplex) &&
                  mono && r_fr.lyapunov_potential_final < 1e-4 &&
                  r_fr.final_tangent_norm < 1e-3 && r_fr.reached_quasi_equilibrium &&
                  r_fr.mean_intra_community_coherence > 0.99);
  }

  // 21. Pure gradient on Euclidean R^4 converges to exact unweighted barycenter.
  {
    std::vector<CommunityAgentSpec> euc_agents;
    const std::vector<Vec> pts = {
        {2.0, -1.0, 0.5, 1.5},
        {-2.0, 3.0, -0.5, 0.5},
        {0.0, -2.0, 3.0, -2.0},
        {4.0, 0.0, -1.0, 0.0},
    };
    Vec true_mean(4, 0.0);
    for (std::size_t i = 0; i < pts.size(); ++i) {
      CommunityAgentSpec sp;
      sp.id = static_cast<int>(i);
      sp.communities = {0};
      sp.adaptation_rate = 0.30;
      sp.initial_state = pts[i];
      euc_agents.push_back(sp);
      for (std::size_t k = 0; k < 4; ++k) true_mean[k] += 0.25 * pts[i][k];
    }
    ManifoldEquilibrationParams pe = p_grad;
    pe.manifold = ManifoldType::Euclidean;
    const RelationalEquilibriumReport r_euc = simulate_relational_equilibration(euc_agents, pe);
    s.require("Pure gradient Euclidean R^4 converges to exact unweighted centroid",
              report_finite(r_euc) && r_euc.reached_quasi_equilibrium &&
                  r_euc.lyapunov_potential_final < 1e-5 &&
                  vec_l2_diff(r_euc.community_centroids[0], true_mean) < 1e-3);
  }

  // 22. Pure gradient WITH active weight_plasticity & power_reinforcement conserves total weight and equilibrates.
  {
    ManifoldEquilibrationParams pp = p_grad;
    pp.weight_plasticity = 0.12;
    pp.power_reinforcement = 0.20;
    const RelationalEquilibriumReport r_pl =
        simulate_relational_equilibration(single_sphere_agents, pp);
    const double expected_w_tot = 6.0 * 5.0 * 1.0;  // K_6 with intra_community_coupling = 1.0
    s.require("Pure gradient with active plasticity reaches equilibrium and conserves total weight",
              report_finite(r_pl) && r_pl.reached_quasi_equilibrium &&
                  r_pl.lyapunov_potential_final < 0.01 * r_pl.lyapunov_potential_initial &&
                  std::fabs(weight_total(r_pl.final_weights) - expected_w_tot) < 1e-10);
  }

  // 23. Determinism & return_trajectories storage verification.
  {
    ManifoldEquilibrationParams pt;
    pt.manifold = ManifoldType::Hypersphere;
    pt.steps = 50;
    pt.noise_sigma = 0.03;
    pt.seed = 424242ULL;
    pt.return_trajectories = true;
    const RelationalEquilibriumReport r1 = simulate_relational_equilibration(single_sphere_agents, pt);
    const RelationalEquilibriumReport r2 = simulate_relational_equilibration(single_sphere_agents, pt);
    bool exact_match = (r1.state_trajectories.size() == 51U) &&
                       (r1.tangent_norm_history.size() == 51U) &&
                       (r1.power_gini_history.size() == 51U) &&
                       (r1.final_tangent_norm == r2.final_tangent_norm) &&
                       (r1.emergent_power_gini == r2.emergent_power_gini);
    for (std::size_t i = 0; i < single_sphere_agents.size() && exact_match; ++i) {
      if (vec_l2_diff(r1.final_states[i], r2.final_states[i]) != 0.0) exact_match = false;
      if (vec_l2_diff(r1.state_trajectories.front()[i], single_sphere_agents[i].initial_state) > 1e-13)
        exact_match = false;
      if (vec_l2_diff(r1.state_trajectories.back()[i], r1.final_states[i]) > 1e-14)
        exact_match = false;
    }
    s.require("Seeded determinism bit-exact and return_trajectories matches endpoints", exact_match);
  }

  // ==========================================================================
  // (4) Non-Gradient Rotational Curl & Exact Helmholtz-Hodge Decomposition
  // ==========================================================================

  // 24. Non-zero rotational_curl > 0 produces strictly positive rotational_energy_share & limit cycle.
  ManifoldEquilibrationParams p_curl = p_grad;
  p_curl.rotational_curl = 0.35;
  p_curl.return_trajectories = true;
  const RelationalEquilibriumReport r_curl_s3 =
      simulate_relational_equilibration(single_sphere_agents, p_curl);
  s.require("Hypersphere rotational_curl=0.35 yields positive rotational share, exact HH sum=1 & sustained orbit",
            report_finite(r_curl_s3) && all_on_manifold(r_curl_s3.final_states, ManifoldType::Hypersphere) &&
                r_curl_s3.rotational_energy_share > 0.15 &&
                std::fabs((r_curl_s3.gradient_energy_share + r_curl_s3.rotational_energy_share) - 1.0) <
                    1e-12 &&
                r_curl_s3.final_tangent_norm > 0.05 && !r_curl_s3.reached_quasi_equilibrium);

  // 25. Monotonicity of rotational_energy_share & final_tangent_norm in rotational_curl.
  {
    ManifoldEquilibrationParams p_low = p_grad;
    p_low.rotational_curl = 0.12;
    ManifoldEquilibrationParams p_high = p_grad;
    p_high.rotational_curl = 0.50;
    const RelationalEquilibriumReport r_low =
        simulate_relational_equilibration(single_sphere_agents, p_low);
    const RelationalEquilibriumReport r_high =
        simulate_relational_equilibration(single_sphere_agents, p_high);
    s.require("Increasing rotational_curl monotonically increases rotational_energy_share & orbital speed",
              r_grad_s3.rotational_energy_share < r_low.rotational_energy_share &&
                  r_low.rotational_energy_share < r_high.rotational_energy_share &&
                  r_grad_s3.final_tangent_norm < r_low.final_tangent_norm &&
                  r_low.final_tangent_norm < r_high.final_tangent_norm);
  }

  // 26. Sustained late-stage orbital motion on S^3 under rotational_curl.
  {
    const auto& traj = r_curl_s3.state_trajectories;
    double late_motion = 0.0;
    for (std::size_t i = 0; i < single_sphere_agents.size(); ++i) {
      late_motion += geodesic_distance(traj[traj.size() - 25][i], traj.back()[i],
                                       ManifoldType::Hypersphere);
    }
    late_motion /= static_cast<double>(single_sphere_agents.size());
    s.require("Rotational curl sustains continuous late-stage geodesic orbital motion on S^3",
              late_motion > 0.10);
  }

  // 27. Rotational curl on FisherSimplex Delta^3 stays strictly inside simplex with exact HH partition.
  {
    std::vector<CommunityAgentSpec> simp_curl_agents;
    const std::vector<Vec> init_p = {
        {0.55, 0.20, 0.15, 0.10},
        {0.15, 0.55, 0.20, 0.10},
        {0.10, 0.15, 0.55, 0.20},
        {0.20, 0.10, 0.15, 0.55},
    };
    for (std::size_t i = 0; i < init_p.size(); ++i) {
      CommunityAgentSpec sp;
      sp.id = static_cast<int>(i);
      sp.communities = {0};
      sp.adaptation_rate = 0.25;
      sp.initial_state = init_p[i];
      simp_curl_agents.push_back(sp);
    }
    ManifoldEquilibrationParams p_fr_curl = p_grad;
    p_fr_curl.manifold = ManifoldType::FisherSimplex;
    p_fr_curl.rotational_curl = 0.40;
    const RelationalEquilibriumReport r_frc =
        simulate_relational_equilibration(simp_curl_agents, p_fr_curl);
    s.require("FisherSimplex rotational_curl > 0 yields positive rotational share, HH sum=1, zero boundary crash",
              report_finite(r_frc) && all_on_manifold(r_frc.final_states, ManifoldType::FisherSimplex) &&
                  r_frc.rotational_energy_share > 0.02 &&
                  std::fabs((r_frc.gradient_energy_share + r_frc.rotational_energy_share) - 1.0) <
                      1e-12);
  }

  // ==========================================================================
  // (5) Multi-Community Coherence, Overlap Bridges & Distinct Centroids
  // ==========================================================================

  // 28. Overlapping 2-community bridge topology preserves distinct centroids with high intra coherence.
  const auto two_comm_agents = make_two_comm_bridge_sphere_agents();
  ManifoldEquilibrationParams p_comm;
  p_comm.manifold = ManifoldType::Hypersphere;
  p_comm.dim = 4;
  p_comm.dt = 0.04;
  p_comm.steps = 250;
  p_comm.intra_community_coupling = 1.0;
  p_comm.inter_community_coupling = 0.05;
  p_comm.rotational_curl = 0.0;
  p_comm.weight_plasticity = 0.12;
  p_comm.power_reinforcement = 0.20;
  p_comm.noise_sigma = 0.0;
  const RelationalEquilibriumReport r_comm_low =
      simulate_relational_equilibration(two_comm_agents, p_comm);
  s.require("Multi-community bridge topology achieves high intra coherence while preserving distinct centroids",
            report_finite(r_comm_low) && r_comm_low.n_communities == 2 &&
                r_comm_low.community_centroids.size() == 2U &&
                r_comm_low.mean_intra_community_coherence > 0.80 &&
                r_comm_low.mean_inter_community_distance > 0.25);

  // 29. Increasing inter_community_coupling merges centroids closer and boosts global order.
  {
    ManifoldEquilibrationParams p_comm_hi = p_comm;
    p_comm_hi.inter_community_coupling = 0.70;
    const RelationalEquilibriumReport r_comm_hi =
        simulate_relational_equilibration(two_comm_agents, p_comm_hi);
    s.require("Stronger inter_community_coupling shrinks inter-centroid distance & raises global order",
              report_finite(r_comm_hi) &&
                  r_comm_hi.mean_inter_community_distance < r_comm_low.mean_inter_community_distance &&
                  r_comm_hi.global_order_parameter > r_comm_low.global_order_parameter);
  }

  // 30. 3-community overlapping topology on FisherSimplex Delta^3.
  {
    std::vector<CommunityAgentSpec> tri_agents;
    const std::vector<Vec> bases = {
        {0.70, 0.10, 0.10, 0.10},
        {0.10, 0.70, 0.10, 0.10},
        {0.10, 0.10, 0.70, 0.10},
    };
    int id = 0;
    for (int c = 0; c < 3; ++c) {
      for (int m = 0; m < 3; ++m) {
        CommunityAgentSpec sp;
        sp.id = id++;
        sp.communities = {c};
        sp.adaptation_rate = 0.25;
        Vec st = bases[static_cast<std::size_t>(c)];
        st[3] += 0.02 * static_cast<double>(m);
        sp.initial_state = project_to_manifold(st, ManifoldType::FisherSimplex);
        tri_agents.push_back(sp);
      }
    }
    CommunityAgentSpec hub;
    hub.id = id++;
    hub.communities = {0, 1, 2};
    hub.adaptation_rate = 0.25;
    hub.initial_state = {0.30, 0.30, 0.30, 0.10};
    tri_agents.push_back(hub);

    ManifoldEquilibrationParams p_tri = p_comm;
    p_tri.manifold = ManifoldType::FisherSimplex;
    p_tri.steps = 200;
    p_tri.inter_community_coupling = 0.04;
    const RelationalEquilibriumReport r_tri = simulate_relational_equilibration(tri_agents, p_tri);
    s.require("3-community FisherSimplex bridge topology yields 3 distinct centroids & hub centrality",
              report_finite(r_tri) && r_tri.n_communities == 3 &&
                  r_tri.community_centroids.size() == 3U &&
                  r_tri.mean_intra_community_coherence > 0.70 &&
                  r_tri.mean_inter_community_distance > 0.20 &&
                  r_tri.dominant_center_agent == 9);
  }

  // 31. Reported community_centroids match exact intrinsic_frechet_mean of community members.
  {
    std::vector<Vec> c0_states;
    std::vector<Vec> c1_states;
    for (std::size_t i = 0; i < two_comm_agents.size(); ++i) {
      for (int cid : two_comm_agents[i].communities) {
        if (cid == 0) c0_states.push_back(r_comm_low.final_states[i]);
        if (cid == 1) c1_states.push_back(r_comm_low.final_states[i]);
      }
    }
    const Vec f0 = intrinsic_frechet_mean(c0_states, {}, ManifoldType::Hypersphere);
    const Vec f1 = intrinsic_frechet_mean(c1_states, {}, ManifoldType::Hypersphere);
    s.check("Reported community_centroids match exact intrinsic Frechet means",
            std::max(vec_l2_diff(f0, r_comm_low.community_centroids[0]),
                     vec_l2_diff(f1, r_comm_low.community_centroids[1])),
            1e-12);
  }

  // ==========================================================================
  // (6) Emergent Positional Power Hierarchy without Statutory Law
  // ==========================================================================

  // 32. Overlap bridge emerges as dominant power center with rising Gini & normalized weights.
  {
    const double sum_p = vec_sum(r_comm_low.emergent_power_weights);
    s.require("Bridge agent emerges as dominant center with growing Gini, sum(p)==1, entropy in (0,1)",
              r_comm_low.dominant_center_agent == 4 &&
                  r_comm_low.dominant_center_share > 1.25 / 9.0 &&
                  r_comm_low.emergent_power_gini > 0.03 &&
                  r_comm_low.power_gini_history.back() > r_comm_low.power_gini_history.front() &&
                  std::fabs(sum_p - 1.0) < 1e-12 &&
                  r_comm_low.emergent_power_entropy > 0.0 &&
                  r_comm_low.emergent_power_entropy < 1.0);
  }

  // 33. Spontaneous symmetry-breaking power emergence from a completely symmetric K_8 graph (Gini(0) == 0!).
  {
    std::vector<CommunityAgentSpec> sym_k8;
    // 4 tightly aligned core agents near e_0 + 4 dispersed peripheral agents, all in community {0}.
    const std::vector<Vec> states = {
        {1.00, 0.03, 0.02, 0.01},
        {1.00, -0.02, 0.03, -0.01},
        {1.00, 0.01, -0.03, 0.02},
        {1.00, -0.03, -0.01, -0.02},
        {-0.40, 0.85, 0.25, -0.20},
        {-0.35, -0.80, 0.35, 0.30},
        {-0.45, 0.20, -0.80, 0.30},
        {-0.30, -0.25, -0.35, -0.85},
    };
    for (std::size_t i = 0; i < states.size(); ++i) {
      CommunityAgentSpec sp;
      sp.id = static_cast<int>(i);
      sp.communities = {0};
      sp.adaptation_rate = 0.25;
      sp.initial_state = project_to_manifold(states[i], ManifoldType::Hypersphere);
      sym_k8.push_back(sp);
    }
    ManifoldEquilibrationParams p_sym;
    p_sym.manifold = ManifoldType::Hypersphere;
    p_sym.dim = 4;
    p_sym.dt = 0.04;
    p_sym.steps = 300;
    p_sym.intra_community_coupling = 1.0;
    p_sym.inter_community_coupling = 0.35;
    p_sym.rotational_curl = 0.0;
    p_sym.weight_plasticity = 0.15;
    p_sym.power_reinforcement = 0.35;
    p_sym.noise_sigma = 0.0;
    const RelationalEquilibriumReport r_sym = simulate_relational_equilibration(sym_k8, p_sym);
    s.require("Spontaneous emergent power hierarchy from symmetric K_8 (Gini 0 -> >0) with zero statutory law",
              report_finite(r_sym) && r_sym.power_gini_history.front() < 1e-12 &&
                  r_sym.emergent_power_gini > 0.02 &&
                  r_sym.dominant_center_share > 1.0 / 8.0 &&
                  r_sym.dominant_center_agent >= 0 && r_sym.dominant_center_agent <= 3 &&
                  std::fabs(vec_sum(r_sym.emergent_power_weights) - 1.0) < 1e-12 &&
                  r_sym.emergent_power_entropy < 0.999);
  }

  // 34. Stronger power_reinforcement amplifies emergent_power_gini and reduces power entropy.
  {
    ManifoldEquilibrationParams p_no_pow = p_comm;
    p_no_pow.weight_plasticity = 0.15;
    p_no_pow.power_reinforcement = 0.0;
    ManifoldEquilibrationParams p_hi_pow = p_comm;
    p_hi_pow.weight_plasticity = 0.15;
    p_hi_pow.power_reinforcement = 0.55;
    const RelationalEquilibriumReport r_np =
        simulate_relational_equilibration(two_comm_agents, p_no_pow);
    const RelationalEquilibriumReport r_hp =
        simulate_relational_equilibration(two_comm_agents, p_hi_pow);
    s.require("Higher power_reinforcement strictly increases emergent_power_gini & lowers power entropy",
              r_hp.emergent_power_gini > r_np.emergent_power_gini &&
                  r_hp.emergent_power_entropy < r_np.emergent_power_entropy);
  }

  // 35. Zero weight_plasticity keeps final_weights exactly static and symmetric.
  {
    ManifoldEquilibrationParams p_static = p_comm;
    p_static.weight_plasticity = 0.0;
    const RelationalEquilibriumReport r_st =
        simulate_relational_equilibration(two_comm_agents, p_static);
    bool sym_ok = true;
    for (std::size_t i = 0; i < r_st.final_weights.size(); ++i) {
      if (r_st.final_weights[i][i] != 0.0) sym_ok = false;
      for (std::size_t j = i + 1; j < r_st.final_weights.size(); ++j) {
        if (std::fabs(r_st.final_weights[i][j] - r_st.final_weights[j][i]) > 1e-14) sym_ok = false;
      }
    }
    s.require("Zero plasticity keeps static symmetric weight matrix and constant power Gini",
              sym_ok && std::fabs(r_st.power_gini_history.back() - r_st.power_gini_history.front()) <
                            1e-12);
  }

  // ==========================================================================
  // (7) Stiff AI Alignment Prior Asymmetry
  // ==========================================================================

  // 36. Hypersphere S^3: Stiff AI prior pulls human community centroid asymmetrically toward prior.
  const Vec ai_prior_s3 = project_to_manifold({0.0, 1.0, 0.0, 0.0}, ManifoldType::Hypersphere);
  auto run_ai_prior_s3 = [&](double stiffness) {
    std::vector<CommunityAgentSpec> group;
    const std::vector<Vec> humans = {
        {1.00, 0.05, 0.04, -0.02},
        {0.99, -0.04, 0.06, 0.05},
        {0.98, 0.02, -0.07, 0.04},
        {0.99, 0.03, 0.02, -0.06},
        {0.97, -0.05, -0.03, 0.08},
    };
    for (std::size_t i = 0; i < humans.size(); ++i) {
      CommunityAgentSpec h;
      h.id = static_cast<int>(i);
      h.is_ai = false;
      h.communities = {0};
      h.adaptation_rate = 0.25;
      h.prior_stiffness = 0.0;
      h.initial_state = project_to_manifold(humans[i], ManifoldType::Hypersphere);
      group.push_back(h);
    }
    CommunityAgentSpec ai;
    ai.id = 5;
    ai.is_ai = true;
    ai.communities = {0};
    ai.adaptation_rate = 0.25;
    ai.prior_stiffness = stiffness;
    ai.prior_state = ai_prior_s3;
    ai.initial_state = ai_prior_s3;
    group.push_back(ai);

    ManifoldEquilibrationParams pa = p_grad;
    pa.steps = 550;
    return simulate_relational_equilibration(group, pa);
  };
  const RelationalEquilibriumReport r_ai_flex = run_ai_prior_s3(0.0);
  const RelationalEquilibriumReport r_ai_mid = run_ai_prior_s3(0.5);
  const RelationalEquilibriumReport r_ai_stiff = run_ai_prior_s3(2.0);
  auto human_centroid_dist = [](const RelationalEquilibriumReport& r, const Vec& target,
                                ManifoldType mt) {
    std::vector<Vec> h_states(r.final_states.begin(), r.final_states.begin() + 5);
    const Vec h_mu = intrinsic_frechet_mean(h_states, {}, mt);
    return geodesic_distance(h_mu, target, mt);
  };
  const double d_flex_s3 = human_centroid_dist(r_ai_flex, ai_prior_s3, ManifoldType::Hypersphere);
  const double d_mid_s3 = human_centroid_dist(r_ai_mid, ai_prior_s3, ManifoldType::Hypersphere);
  const double d_stiff_s3 = human_centroid_dist(r_ai_stiff, ai_prior_s3, ManifoldType::Hypersphere);
  const double d_ai_anchor =
      geodesic_distance(r_ai_stiff.final_states[5], ai_prior_s3, ManifoldType::Hypersphere);
  s.require("Hypersphere stiff AI prior (k=2.0) pulls human centroid asymmetrically closer to prior vs flexible",
            report_finite(r_ai_flex) && report_finite(r_ai_stiff) &&
                d_stiff_s3 < 0.5 * d_flex_s3 && d_ai_anchor < 0.35 &&
                d_ai_anchor < 0.30 * d_flex_s3);

  // 37. Monotonic prior pull across prior_stiffness = 0.0 -> 0.5 -> 2.0.
  s.require("Human community centroid moves monotonically closer to AI prior as prior_stiffness rises",
            d_stiff_s3 < d_mid_s3 && d_mid_s3 < d_flex_s3);

  // 38. FisherSimplex Delta^3: Stiff AI prior pulls human community asymmetrically toward prior.
  {
    const Vec ai_prior_fr = {0.06, 0.06, 0.08, 0.80};
    auto run_ai_fr = [&](double stiffness) {
      std::vector<CommunityAgentSpec> group;
      const std::vector<Vec> humans = {
          {0.72, 0.12, 0.10, 0.06},
          {0.68, 0.15, 0.11, 0.06},
          {0.70, 0.10, 0.14, 0.06},
          {0.66, 0.14, 0.12, 0.08},
          {0.74, 0.10, 0.10, 0.06},
      };
      for (std::size_t i = 0; i < humans.size(); ++i) {
        CommunityAgentSpec h;
        h.id = static_cast<int>(i);
        h.is_ai = false;
        h.communities = {0};
        h.adaptation_rate = 0.25;
        h.prior_stiffness = 0.0;
        h.initial_state = humans[i];
        group.push_back(h);
      }
      CommunityAgentSpec ai;
      ai.id = 5;
      ai.is_ai = true;
      ai.communities = {0};
      ai.adaptation_rate = 0.25;
      ai.prior_stiffness = stiffness;
      ai.prior_state = ai_prior_fr;
      ai.initial_state = ai_prior_fr;
      group.push_back(ai);

      ManifoldEquilibrationParams pa = p_grad;
      pa.manifold = ManifoldType::FisherSimplex;
      pa.steps = 550;
      return simulate_relational_equilibration(group, pa);
    };
    const RelationalEquilibriumReport r_fr_flex = run_ai_fr(0.0);
    const RelationalEquilibriumReport r_fr_stiff = run_ai_fr(2.0);
    const double df = human_centroid_dist(r_fr_flex, ai_prior_fr, ManifoldType::FisherSimplex);
    const double ds = human_centroid_dist(r_fr_stiff, ai_prior_fr, ManifoldType::FisherSimplex);
    s.require("FisherSimplex stiff AI prior (k=2.0) pulls human centroid asymmetrically closer to prior",
              report_finite(r_fr_flex) && report_finite(r_fr_stiff) &&
                  all_on_manifold(r_fr_stiff.final_states, ManifoldType::FisherSimplex) &&
                  ds < 0.5 * df);
  }

  // ==========================================================================
  // (8) Stochastic Noise, Edge Cases & NaN/Inf Fortress
  // ==========================================================================

  // 39. Stochastic intrinsic tangent noise preserves manifold constraints and varies with seed.
  {
    ManifoldEquilibrationParams pn1 = p_grad;
    pn1.steps = 120;
    pn1.noise_sigma = 0.08;
    pn1.seed = 1001ULL;
    ManifoldEquilibrationParams pn2 = pn1;
    pn2.seed = 2002ULL;
    const RelationalEquilibriumReport rn1 = simulate_relational_equilibration(single_sphere_agents, pn1);
    const RelationalEquilibriumReport rn2 = simulate_relational_equilibration(single_sphere_agents, pn2);

    pn1.manifold = ManifoldType::FisherSimplex;
    const RelationalEquilibriumReport rn_fr =
        simulate_relational_equilibration(single_sphere_agents, pn1);
    s.require("Intrinsic Riemannian Brownian noise stays on manifold & varies across seeds",
              report_finite(rn1) && report_finite(rn2) && report_finite(rn_fr) &&
                  all_on_manifold(rn1.final_states, ManifoldType::Hypersphere) &&
                  all_on_manifold(rn_fr.final_states, ManifoldType::FisherSimplex) &&
                  vec_l2_diff(rn1.final_states[0], rn2.final_states[0]) > 1e-4);
  }

  // 40. Edge case N = 0 (empty agent population).
  {
    const RelationalEquilibriumReport r0 = simulate_relational_equilibration({}, p_grad);
    s.require("Edge case N=0 yields clean finite report with reached_quasi_equilibrium=true",
              report_finite(r0) && r0.n_agents == 0 && r0.n_communities == 0 &&
                  r0.reached_quasi_equilibrium && r0.dominant_center_agent == -1 &&
                  r0.final_states.empty() && r0.emergent_power_weights.empty());
  }

  // 41. Edge case N = 1 (single agent, both unanchored and prior-anchored).
  {
    CommunityAgentSpec solo;
    solo.id = 7;
    solo.communities = {0};
    solo.adaptation_rate = 0.30;
    solo.prior_stiffness = 0.0;
    solo.initial_state = project_to_manifold({1.0, 0.0, 0.0, 0.0}, ManifoldType::Hypersphere);
    const RelationalEquilibriumReport r1 = simulate_relational_equilibration({solo}, p_grad);

    solo.prior_stiffness = 1.5;
    solo.prior_state = project_to_manifold({0.0, 1.0, 0.0, 0.0}, ManifoldType::Hypersphere);
    const RelationalEquilibriumReport r1_p = simulate_relational_equilibration({solo}, p_grad);
    const double d_prior =
        geodesic_distance(r1_p.final_states[0], solo.prior_state, ManifoldType::Hypersphere);
    s.require("Edge case N=1 yields unit power share, Gini=0, and prior-anchored convergence",
              report_finite(r1) && report_finite(r1_p) && r1.n_agents == 1 &&
                  r1.reached_quasi_equilibrium && r1.emergent_power_weights.size() == 1U &&
                  std::fabs(r1.emergent_power_weights[0] - 1.0) < 1e-14 &&
                  r1.emergent_power_gini == 0.0 && r1.dominant_center_agent == 7 &&
                  r1.dominant_center_share == 1.0 && r1.global_order_parameter == 1.0 &&
                  d_prior < 1e-2);
  }

  // 42. Edge case dim = 2 on Euclidean R^2, Hypersphere S^1, and FisherSimplex Delta^1.
  {
    std::vector<CommunityAgentSpec> d2_agents(4);
    const std::vector<Vec> init2 = {{0.9, 0.1}, {0.7, 0.3}, {0.3, 0.7}, {0.1, 0.9}};
    for (std::size_t i = 0; i < 4; ++i) {
      d2_agents[i].id = static_cast<int>(i);
      d2_agents[i].communities = {static_cast<int>(i / 2)};
      d2_agents[i].initial_state = init2[i];
    }
    bool all_ok = true;
    for (ManifoldType mt :
         {ManifoldType::Euclidean, ManifoldType::Hypersphere, ManifoldType::FisherSimplex}) {
      ManifoldEquilibrationParams p2;
      p2.manifold = mt;
      p2.dim = 2;
      p2.steps = 150;
      p2.rotational_curl = 0.20;
      p2.noise_sigma = 0.01;
      const RelationalEquilibriumReport r2 = simulate_relational_equilibration(d2_agents, p2);
      if (!report_finite(r2) || r2.dim != 2 || !all_on_manifold(r2.final_states, mt) ||
          std::fabs(vec_sum(r2.emergent_power_weights) - 1.0) > 1e-12) {
        all_ok = false;
      }
    }
    s.require("Edge case dim=2 runs cleanly on Euclidean, Hypersphere S^1, and FisherSimplex Delta^1",
              all_ok);
  }

  // 43. Edge case empty community lists (plus negative/duplicate community ID sanitization).
  {
    std::vector<CommunityAgentSpec> no_comm = single_sphere_agents;
    for (auto& ag : no_comm) ag.communities = {-1, -5};  // all invalid -> effectively empty
    const RelationalEquilibriumReport r_nc = simulate_relational_equilibration(no_comm, p_grad);
    s.require("Edge case empty/negative community lists: n_communities=0, finite, still equilibrates via inter coupling",
              report_finite(r_nc) && r_nc.n_communities == 0 && r_nc.community_centroids.empty() &&
                  r_nc.mean_intra_community_coherence == 0.0 &&
                  r_nc.mean_inter_community_distance == 0.0 && r_nc.reached_quasi_equilibrium);
  }

  // 44. Edge case zero weights (intra=0, inter=0).
  {
    ManifoldEquilibrationParams p_zero;
    p_zero.manifold = ManifoldType::Hypersphere;
    p_zero.dim = 4;
    p_zero.steps = 100;
    p_zero.intra_community_coupling = 0.0;
    p_zero.inter_community_coupling = 0.0;
    p_zero.rotational_curl = 0.25;
    p_zero.weight_plasticity = 0.20;
    p_zero.power_reinforcement = 0.30;
    p_zero.noise_sigma = 0.0;
    const RelationalEquilibriumReport r_z =
        simulate_relational_equilibration(single_sphere_agents, p_zero);
    const double n_inv = 1.0 / static_cast<double>(single_sphere_agents.size());
    bool unif_p = true;
    for (double pw : r_z.emergent_power_weights) {
      if (std::fabs(pw - n_inv) > 1e-12) unif_p = false;
    }
    s.require("Edge case zero weights: uniform power 1/N, Gini=0, entropy=1, zero NaN/Inf",
              report_finite(r_z) && unif_p && r_z.emergent_power_gini < 1e-13 &&
                  std::fabs(r_z.emergent_power_entropy - 1.0) < 1e-12 &&
                  r_z.final_tangent_norm < 1e-14 && weight_total(r_z.final_weights) == 0.0);
  }

  // 45. Adversarial NaN / +Inf / -Inf / negative inputs across all primitives & simulator.
  {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    const Vec bad_x = {nan, inf, -inf, -3.0};
    const Vec bad_y = {-inf, nan, 2.0, inf};
    const Vec bad_v = {inf, nan, -inf, 1.0};
    bool prim_ok = true;
    for (ManifoldType mt :
         {ManifoldType::Euclidean, ManifoldType::Hypersphere, ManifoldType::FisherSimplex}) {
      const Vec px = project_to_manifold(bad_x, mt);
      const Vec vt = project_to_tangent(bad_x, bad_v, mt);
      const double d = geodesic_distance(bad_x, bad_y, mt);
      const Vec ex = exp_map(bad_x, bad_v, mt);
      const Vec lg = log_map(bad_x, bad_y, mt);
      const Vec pt = parallel_transport(bad_x, bad_y, bad_v, mt);
      const Vec fm = intrinsic_frechet_mean({bad_x, bad_y}, {nan, -inf}, mt);
      if (!vec_finite(px) || !vec_finite(vt) || !std::isfinite(d) || !vec_finite(ex) ||
          !vec_finite(lg) || !vec_finite(pt) || !vec_finite(fm)) {
        prim_ok = false;
      }
    }

    std::vector<CommunityAgentSpec> bad_agents(3);
    bad_agents[0] = {0, false, {0, 0, -2}, nan, -5.0, bad_x, bad_x};
    bad_agents[1] = {1, true, {0, 1}, inf, inf, bad_y, {}};
    bad_agents[2] = {2, false, {}, -1.0, nan, {}, bad_v};
    ManifoldEquilibrationParams bad_p;
    bad_p.manifold = ManifoldType::FisherSimplex;
    bad_p.dim = 4;
    bad_p.dt = nan;
    bad_p.steps = 20;
    bad_p.intra_community_coupling = inf;
    bad_p.inter_community_coupling = -2.0;
    bad_p.rotational_curl = nan;
    bad_p.weight_plasticity = inf;
    bad_p.power_reinforcement = nan;
    bad_p.noise_sigma = -inf;
    const RelationalEquilibriumReport r_bad = simulate_relational_equilibration(bad_agents, bad_p);
    s.require("Adversarial NaN/Inf/negative inputs produce strictly finite outputs everywhere",
              prim_ok && report_finite(r_bad) &&
                  all_on_manifold(r_bad.final_states, ManifoldType::FisherSimplex));
  }

  // Concise numerical verification highlights.
  std::cout << "\nKey numerical highlights:\n"
            << "  Fisher-Rao orthogonal vertex distance = " << d_fr_ortho
            << " (pi = " << std::numbers::pi << ")\n"
            << "  Pure gradient S^3: V_init = " << r_grad_s3.lyapunov_potential_initial
            << " -> V_final = " << r_grad_s3.lyapunov_potential_final
            << ", ||v||_final = " << r_grad_s3.final_tangent_norm
            << ", eq_ratio = " << r_grad_s3.equilibration_ratio << "\n"
            << "  Rotational curl (0.35) S^3: grad_share = " << r_curl_s3.gradient_energy_share
            << ", rot_share = " << r_curl_s3.rotational_energy_share
            << ", ||v||_final = " << r_curl_s3.final_tangent_norm << "\n"
            << "  2-Comm bridge S^3: intra_coherence = " << r_comm_low.mean_intra_community_coherence
            << ", inter_dist = " << r_comm_low.mean_inter_community_distance
            << ", power_gini = " << r_comm_low.power_gini_history.front()
            << " -> " << r_comm_low.emergent_power_gini
            << " (center=" << r_comm_low.dominant_center_agent
            << ", share=" << r_comm_low.dominant_center_share
            << ", entropy=" << r_comm_low.emergent_power_entropy << ")\n"
            << "  Stiff AI prior S^3: dist(human, prior) flex=" << d_flex_s3
            << " -> mid=" << d_mid_s3 << " -> stiff=" << d_stiff_s3
            << " (ai_disp=" << d_ai_anchor << ")\n";

  return s.done();
}
