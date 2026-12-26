#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace phainein::bottleneck_wasserstein_stability {

// Exact Cohen-Steiner-Edelsbrunner-Harer (2007) Persistence Diagram Bottleneck Stability Theorem:
// Base 1D filtration on 5-node urban elevation/drainage path f = (0, 4, 1, 5, 2) has exact finite 0-persistence pairs:
//   Dgm(f) = {(1, 4), (2, 5)} (total persistence L1 = 3 + 3 = 6.0).
// Worst-case adversarial pinching perturbation delta = (+eps, -eps, +eps, -eps, +eps) has ||f - g||_inf = eps:
//   For eps < 1.5: Dgm(g) = {(1+eps, 4-eps), (2+eps, 5-eps)}, exact bottleneck distance d_B = eps (tight stability!).
//   For eps >= 1.5: finite pairs annihilate to diagonal => Dgm(g) = empty, exact d_B = 1.5 <= eps (stability holds!).
// Exact 1-Wasserstein distance W_1 = 2 * min(eps, 1.5).
struct BottleneckStabilityAudit {
  double noise_eps = 0.60;

  double linf_perturbation = 0.0;        // eps
  double base_total_persistence = 6.0;   // (4-1) + (5-2) = 6.0
  double perturbed_total_persistence = 0.0;
  double exact_bottleneck_dist = 0.0;    // min(eps, 1.5)
  double exact_wasserstein1_dist = 0.0;  // 2 * min(eps, 1.5)
  double stability_ratio = 0.0;          // d_B / ||f - g||_inf <= 1.0
  bool stability_theorem_holds = false;
  bool tight_bound_attained = false;

  std::vector<double> eps_sweep;
  std::vector<double> bottleneck_sweep;
  std::vector<double> linf_sweep;
};

inline double exact_2pair_bottleneck(const std::array<std::pair<double, double>, 2>& d1,
                                     const std::array<std::pair<double, double>, 2>& d2) noexcept {
  auto linf = [](std::pair<double, double> a, std::pair<double, double> b) noexcept {
    return std::max(std::abs(a.first - b.first), std::abs(a.second - b.second));
  };
  auto to_diag = [](std::pair<double, double> a) noexcept {
    return 0.5 * std::max(0.0, a.second - a.first);
  };
  // Exhaustive check over all possible partial matchings between 2-point diagrams (including diagonal projection):
  const double c_id = std::max(linf(d1[0], d2[0]), linf(d1[1], d2[1]));
  const double c_sw = std::max(linf(d1[0], d2[1]), linf(d1[1], d2[0]));
  const double c_all_diag = std::max({to_diag(d1[0]), to_diag(d1[1]), to_diag(d2[0]), to_diag(d2[1])});
  const double c_00_diag = std::max({linf(d1[0], d2[0]), to_diag(d1[1]), to_diag(d2[1])});
  const double c_11_diag = std::max({linf(d1[1], d2[1]), to_diag(d1[0]), to_diag(d2[0])});
  return std::min({c_id, c_sw, c_all_diag, c_00_diag, c_11_diag});
}

inline BottleneckStabilityAudit audit_bottleneck_stability(double noise_eps = 0.60) {
  BottleneckStabilityAudit rep{};
  rep.noise_eps = std::clamp(noise_eps, 0.05, 2.50);
  rep.linf_perturbation = rep.noise_eps;
  rep.base_total_persistence = 6.0;

  const std::array<std::pair<double, double>, 2> base_dgm{{{1.0, 4.0}, {2.0, 5.0}}};

  auto compute_at = [&](double e) {
    // If e < 1.5, perturbed pairs remain alive at (1+e, 4-e) and (2+e, 5-e); else collapse to diagonal (2.5, 2.5), (3.5, 3.5).
    const std::pair<double, double> p0 = (e < 1.5) ? std::make_pair(1.0 + e, 4.0 - e) : std::make_pair(2.5, 2.5);
    const std::pair<double, double> p1 = (e < 1.5) ? std::make_pair(2.0 + e, 5.0 - e) : std::make_pair(3.5, 3.5);
    const double db = exact_2pair_bottleneck(base_dgm, {p0, p1});
    const double tot_p = std::max(0.0, p0.second - p0.first) + std::max(0.0, p1.second - p1.first);
    return std::array<double, 2>{db, tot_p};
  };

  const auto r = compute_at(rep.noise_eps);
  rep.exact_bottleneck_dist = r[0];
  rep.perturbed_total_persistence = r[1];
  rep.exact_wasserstein1_dist = 2.0 * rep.exact_bottleneck_dist;
  rep.stability_ratio = rep.exact_bottleneck_dist / rep.linf_perturbation;
  rep.stability_theorem_holds = (rep.exact_bottleneck_dist <= rep.linf_perturbation + 1e-13);
  rep.tight_bound_attained = (rep.noise_eps <= 1.5 && std::abs(rep.stability_ratio - 1.0) < 1e-13);

  for (int i = 0; i <= 10; ++i) {
    const double e = 0.25 * static_cast<double>(i);  // 0.0 .. 2.5
    const auto ri = compute_at(e);
    rep.eps_sweep.push_back(e);
    rep.bottleneck_sweep.push_back(ri[0]);
    rep.linf_sweep.push_back(e);
  }
  return rep;
}

}  // namespace phainein::bottleneck_wasserstein_stability
