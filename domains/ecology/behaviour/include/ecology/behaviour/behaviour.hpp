// Ecology — Behavioural Ecology: Charnov (1976) Marginal Value Theorem (Optimal Patch Foraging) and
// Maynard Smith & Price (1973) Hawk-Dove Evolutionary Stable Strategy (ESS) & Replicator Dynamics.
//
// Pure header-only C++20, zero I/O. (ADR 0061, ADR 0286)

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace ecology::behaviour {

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("ecology::behaviour: ") + what);
}
}  // namespace detail

// ---- 1. Charnov (1976, Theor. Popul. Biol. 9:129) Marginal Value Theorem (MVT) Optimal Foraging ----------------------------
// Diminishing patch energy gain g(t) = G_max * (1 - exp(-alpha * t)), travel time tau between patches.
// Optimal patch residence time t* maximizes mean intake rate R(t) = g(t) / (tau + t), satisfying the exact
// tangent condition g'(t*) == g(t*) / (tau + t*)  <=>  exp(alpha * t*) == 1 + alpha * (tau + t*).

struct ForagingOptimum {
  double optimal_residence_t = 0.0;
  double optimal_intake_rate = 0.0;
  double patch_gain_at_opt = 0.0;
  double tangent_residual = 0.0;  // |g'(t*) - g(t*) / (tau + t*)|
};

inline ForagingOptimum marginal_value_optimum(double travel_time, double G_max = 100.0, double depletion_alpha = 0.5) {
  detail::require(travel_time > 0.0 && G_max > 0.0 && depletion_alpha > 0.0, "invalid MVT foraging parameters");
  // Solve h(t) = exp(alpha * t) - 1 - alpha * (tau + t) == 0 (strictly increasing for t > 0, h(0) = -alpha*tau < 0).
  double lo = 0.0, hi = std::max(1.0, travel_time + 2.0 / depletion_alpha);
  auto h = [&](double t) { return std::exp(depletion_alpha * t) - 1.0 - depletion_alpha * (travel_time + t); };
  while (h(hi) <= 0.0) hi *= 2.0;
  for (int iter = 0; iter < 90; ++iter) {
    const double mid = 0.5 * (lo + hi);
    if (h(mid) < 0.0) lo = mid; else hi = mid;
  }
  const double t_star = 0.5 * (lo + hi);
  const double g_val = G_max * (1.0 - std::exp(-depletion_alpha * t_star));
  const double g_prime = G_max * depletion_alpha * std::exp(-depletion_alpha * t_star);
  const double rate = g_val / (travel_time + t_star);
  return {t_star, rate, g_val, std::fabs(g_prime - rate)};
}

// ---- 2. Maynard Smith & Price (1973) Hawk-Dove Evolutionary Game & Replicator Dynamics -------------------------------------

struct HawkDoveParams {
  double resource_V = 4.0;   // Contested resource benefit V > 0
  double injury_C = 10.0;    // Hawk-Hawk escalation cost C > 0
};

struct HawkDoveESS {
  double ess_hawk_fraction = 0.0;  // Exact p* = min(1, V / C)
  double ess_mean_payoff = 0.0;    // Exact mean fitness at ESS
  bool mixed_ess = false;
};

inline HawkDoveESS hawk_dove_ess(const HawkDoveParams& p) {
  detail::require(p.resource_V > 0.0 && p.injury_C > 0.0, "V and C must be positive");
  if (p.resource_V >= p.injury_C) {
    return {1.0, 0.5 * (p.resource_V - p.injury_C), false};
  }
  const double p_star = p.resource_V / p.injury_C;
  const double mean_w = 0.5 * p.resource_V * (1.0 - p_star);
  return {p_star, mean_w, true};
}

// Replicator equation dp/dt = p * (1 - p) * (W_H(p) - W_D(p)) = 0.5 * p * (1 - p) * (V - C * p).
struct ReplicatorTrace {
  std::vector<double> t;
  std::vector<double> p_hawk;
  double final_p_hawk = 0.0;
};

inline ReplicatorTrace simulate_hawk_dove_replicator(const HawkDoveParams& p, double p0 = 0.1,
                                                     double t_end = 20.0, double dt = 0.02) {
  detail::require(p0 > 0.0 && p0 < 1.0 && t_end > 0.0 && dt > 0.0, "invalid replicator initial conditions");
  const std::size_t steps = static_cast<std::size_t>(std::ceil(t_end / dt));
  ReplicatorTrace out;
  double x = p0;
  auto rhs = [&](double pv) { return 0.5 * pv * (1.0 - pv) * (p.resource_V - p.injury_C * pv); };
  for (std::size_t k = 0; k <= steps; ++k) {
    if (k % 10 == 0 || k == steps) {
      out.t.push_back(static_cast<double>(k) * dt);
      out.p_hawk.push_back(x);
    }
    if (k == steps) break;
    const double k1 = rhs(x);
    const double k2 = rhs(x + 0.5 * dt * k1);
    const double k3 = rhs(x + 0.5 * dt * k2);
    const double k4 = rhs(x + dt * k3);
    x = std::clamp(x + (dt / 6.0) * (k1 + 2.0 * k2 + 2.0 * k3 + k4), 0.0, 1.0);
  }
  out.final_p_hawk = x;
  return out;
}

}  // namespace ecology::behaviour
