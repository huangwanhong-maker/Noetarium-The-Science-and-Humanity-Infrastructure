// Robust expected losses, expected shortfall and service guarantees under
// partial probability information on a finite set of shared futures.
#pragma once
#include <policy/robustness/weights.hpp>

namespace policy::robustness {
struct Tail {
  double mean;
  Values probabilities;
  Values tail_weights; // sum to 1, and fraction*q_s <= p_s in every state
};

// Maximize the mean over the worst fraction of probability under any
// admissible law. The maximizing law for the mean need not maximize the tail.
inline Tail worst_tail(const Weights& laws, std::span<const double> loss, double fraction) {
  detail::require(fraction > 0 && fraction <= 1, "policy: tail fraction outside (0,1]");
  detail::check(loss, laws.dimension);
  detail::Program lp(laws, true);
  const std::size_t offset = lp.columns - lp.n;
  for (std::size_t i = 0; i < lp.n; ++i) {
    Values row(lp.columns);
    row[i] = -1;
    row[offset + i] = fraction;
    lp.at_most(std::move(row), 0);
  }
  const auto solution = lp.solve(loss, true, offset);
  detail::require(solution.has_value(), "policy: incompatible probability restrictions");
  Values p(solution->begin(), solution->begin() + lp.n);
  Values q(solution->begin() + offset, solution->end());
  for (std::size_t i = 0; i < lp.n; ++i)
    if (q[i] > p[i] / fraction + 1e-8) throw std::runtime_error("policy: tail mass below solver resolution");
  return {detail::dot(q, loss), std::move(p), std::move(q)};
}

struct Plan {
  Values loss;
  std::vector<bool> failure;
};
struct Stress {
  Range expected_loss;
  Tail tail;
  Witness worst_failure;
  Witness regret; // compared with the best plan if the future were known
  bool feasible;
};
struct Assessment {
  std::vector<Stress> plans;
  Values oracle_loss;
  // All tied, feasible indices. Empty when the guardrail is unattainable.
  std::vector<std::size_t> lowest_worst_mean, lowest_worst_tail, lowest_worst_regret;
};

inline Assessment stress_test(const Weights& laws, std::span<const Plan> policies, double fraction, double failure_limit,
                              double loss_tolerance = 1e-9) {
  detail::require(!policies.empty() && failure_limit >= 0 && failure_limit <= 1 && loss_tolerance >= 0 &&
                      std::isfinite(loss_tolerance),
                  "policy: invalid loss comparison");
  const detail::Program lp(laws);
  Assessment result;
  result.oracle_loss.assign(laws.dimension, infinity);
  for (const auto& p : policies) {
    detail::check(p.loss, laws.dimension);
    detail::require(p.failure.size() == laws.dimension, "policy: missing failure outcomes");
    for (std::size_t s = 0; s < laws.dimension; ++s)
      result.oracle_loss[s] = std::min(result.oracle_loss[s], p.loss[s]);
  }
  double mean = infinity, tail = infinity, regret = infinity;
  for (const auto& p : policies) {
    const Values failed(p.failure.begin(), p.failure.end());
    const auto worst = detail::extremum(lp, failed, true);
    Stress stress{detail::range(lp, p.loss), worst_tail(laws, p.loss, fraction), worst,
                  detail::extremum(lp, detail::difference(p.loss, result.oracle_loss), true),
                  worst.value <= failure_limit + 1e-10};
    if (stress.feasible) {
      mean = std::min(mean, stress.expected_loss.upper.value);
      tail = std::min(tail, stress.tail.mean);
      regret = std::min(regret, stress.regret.value);
    }
    result.plans.push_back(std::move(stress));
  }
  for (std::size_t i = 0; i < result.plans.size(); ++i) {
    const auto& p = result.plans[i];
    if (!p.feasible) continue;
    if (p.expected_loss.upper.value <= mean + loss_tolerance) result.lowest_worst_mean.push_back(i);
    if (p.tail.mean <= tail + loss_tolerance) result.lowest_worst_tail.push_back(i);
    if (p.regret.value <= regret + loss_tolerance) result.lowest_worst_regret.push_back(i);
  }
  return result;
}
} // namespace policy::robustness
