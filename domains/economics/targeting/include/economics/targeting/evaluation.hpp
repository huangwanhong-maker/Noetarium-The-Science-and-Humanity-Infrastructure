// Design-based inference for frozen rules and paired comparisons.
// Randomization is complete within blocks at the cluster level.
#pragma once

#include <economics/targeting/scores.hpp>
#include <optional>

namespace economics::targeting {

// Target is the person-weighted mean of control[i] Y_i(0) +
// offer[i] Y_i(1) + offset[i]. All coefficients must be fixed under
// the conditional randomization used for evaluation.
struct Quantity {
  Vector control, offer, offset;
};
inline Quantity value(const Vector& policy, const Vector& cost = {}) {
  if (!cost.empty()) detail::check(cost, policy.size());
  Quantity q;
  for (Index i = 0; i < policy.size(); ++i) {
    detail::probability(policy[i]);
    q.control.push_back(1 - policy[i]);
    q.offer.push_back(policy[i]);
    q.offset.push_back(cost.empty() ? 0. : -cost[i] * policy[i]);
  }
  return q;
}

inline Quantity gain(const Vector& policy, const Vector& comparator, const Vector& cost = {}) {
  detail::check(comparator, policy.size());
  auto q = value(policy, cost);
  for (Index i = 0; i < policy.size(); ++i) {
    detail::probability(comparator[i]);
    q.offer[i] -= comparator[i];
    q.control[i] = -q.offer[i];
    if (!cost.empty()) q.offset[i] = -cost[i] * q.offer[i];
  }
  return q;
}

// Reweight a quantity for a fixed target population. The denominator
// uses every unit, including both observed arms, without outcomes.
inline Quantity reweight(Quantity q, const Roster& people, const Vector& multiplier) {
  auto n = people.size();
  long double total = detail::mass(people), target = 0;
  detail::check(multiplier, n);
  for (Index i = 0; i < n; ++i) {
    detail::require(multiplier[i] >= 0, "targeting: negative target multiplier");
    target += static_cast<long double>(people[i].weight) * multiplier[i];
  }
  detail::require(target > 0 && std::isfinite(target), "targeting: no finite target support");
  for (auto a : {&q.control, &q.offer, &q.offset}) {
    detail::check(*a, n);
    for (Index i = 0; i < n; ++i)
      (*a)[i] = detail::finite((total / target) * multiplier[i] * (*a)[i]);
  }
  return q;
}

struct Range {
  double low, high;
};
struct FiniteSample {
  Range outcomes; // common a priori support of both potential outcomes
  double alpha = .05;
};
struct Bounds {
  Range identification; // attainable given observed outcomes and support alone
  Range simultaneous;   // joint design-based coverage at least 1-alpha
};
struct Evaluation {
  Vector estimates;
  Vector standard_errors;
  calx::linalg::Matrix covariance;
  Index blocks, clusters;
  double largest_cluster_share;
  std::vector<Bounds> bounds; // empty when no support supplied
};

namespace detail {
using Wide = std::vector<long double>;
struct Interval {
  long double low = 0, high = 0;
  void add(long double a, long double b) {
    low += std::min(a, b);
    high += std::max(a, b);
  }
};
// Per-arm sample covariance of cluster residual totals. The covariance
// of their sum under complete assignment is bounded above in expectation
// by dropping the unidentified positive semidefinite effect term.
inline void accumulate(const std::vector<Wide>& residuals, Index count, Wide& covariance) {
  auto n = residuals.size();
  auto k = residuals.front().size();
  Wide center(k);
  for (auto& v : residuals)
    for (Index j = 0; j < k; ++j)
      center[j] += v[j] / n;
  long double factor = static_cast<long double>(count) * count / n / (n - 1);
  for (auto& v : residuals)
    for (Index j = 0; j < k; ++j)
      for (Index l = 0; l <= j; ++l)
        covariance[j * k + l] += factor * (v[j] - center[j]) * (v[l] - center[l]);
}
} // namespace detail

inline Evaluation evaluate(const Sample& sample, const Predictions& predictions, const std::vector<Quantity>& targets,
                           std::optional<FiniteSample> support = {}) {
  using detail::finite;
  using detail::Interval;
  using detail::require;
  using detail::Wide;
  auto design = detail::design(sample);
  long double mass = detail::mass(roster(sample));
  auto n = sample.size(), k = targets.size();
  require(predictions.size() == n && k > 0 && k <= 256, "targeting: need arm predictions and 1 to 256 quantities");
  for (auto& q : targets) {
    detail::check(q.control, n);
    detail::check(q.offer, n);
    detail::check(q.offset, n);
  }
  if (support) {
    auto [low, high] = support->outcomes;
    require(std::isfinite(low) && std::isfinite(high) && low <= high && support->alpha > 0 && support->alpha < 1,
            "targeting: invalid outcome support or confidence level");
    for (auto& row : sample)
      require(low <= row.outcome && row.outcome <= high, "targeting: outcome outside declared support");
  }
  Wide estimate(k), cov(k * k), proxy(k);
  std::vector<Interval> identified(k);
  double largest = 0;
  for (const auto& [block, arms] : design.blocks) {
    auto n0 = arms.first.size(), n1 = arms.second.size(), count = n0 + n1;
    require(n0 >= 2 && n1 >= 2, "targeting: covariance requires two clusters per block and arm");
    long double inverse[2] = {static_cast<long double>(count) / n0, static_cast<long double>(count) / n1};
    Wide low(k, std::numeric_limits<long double>::infinity()), high(k, -std::numeric_limits<long double>::infinity());
    for (bool offered : {false, true}) {
      std::vector<Wide> residuals;
      for (auto id : (offered ? arms.second : arms.first)) {
        long double cluster_weight = 0;
        Wide residual(k);
        std::vector<Interval> contrasts(k);
        for (auto i : design.groups.at(id).rows) {
          const auto& row = sample[i];
          long double w = row.person.weight / mass;
          cluster_weight += w;
          long double y = row.outcome, m0 = predictions[i].control, m1 = predictions[i].offer;
          require(std::isfinite(m0) && std::isfinite(m1), "targeting: invalid evaluation prediction");
          for (Index j = 0; j < k; ++j) {
            auto& q = targets[j];
            long double a = w * q.control[i], b = w * q.offer[i];
            estimate[j] += a * m0 + b * m1 + w * q.offset[i];
            residual[j] += offered ? b * (y - m1) : a * (y - m0);
            if (support) {
              long double l = support->outcomes.low, u = support->outcomes.high;
              auto known = (offered ? b : a) * y + w * q.offset[i];
              auto missing = offered ? a : b;
              identified[j].add(known + missing * l, known + missing * u);
              // Range of the cluster score difference if chosen
              // for offer rather than control, before assignment.
              contrasts[j].add(b * inverse[1] * (l - m1), b * inverse[1] * (u - m1));
              contrasts[j].add(-a * inverse[0] * (l - m0), -a * inverse[0] * (u - m0));
            }
          }
        }
        largest = std::max(largest, finite(cluster_weight));
        for (Index j = 0; j < k; ++j) {
          estimate[j] += residual[j] * inverse[offered];
          low[j] = std::min(low[j], contrasts[j].low);
          high[j] = std::max(high[j], contrasts[j].high);
        }
        residuals.push_back(std::move(residual));
      }
      detail::accumulate(residuals, count, cov);
    }
    // Hoeffding comparison with sampling with replacement. Sum the
    // shorter arm or equivalently subtract its complement, then use
    // independence across blocks.
    for (Index j = 0; j < k; ++j)
      proxy[j] += std::min(n0, n1) * (high[j] - low[j]) * (high[j] - low[j]);
  }
  Evaluation out{{}, {}, calx::linalg::Matrix(k), design.blocks.size(), design.groups.size(), largest, {}};
  for (Index j = 0; j < k; ++j) {
    out.estimates.push_back(finite(estimate[j]));
    out.standard_errors.push_back(finite(std::sqrt(cov[j * k + j])));
    for (Index l = 0; l <= j; ++l)
      out.covariance(j, l) = out.covariance(l, j) = finite(cov[j * k + l]);
    if (support) {
      long double r = std::sqrt(.5L * proxy[j] * (std::log(2.L * k) - std::log(support->alpha)));
      out.bounds.push_back(
          {{finite(identified[j].low), finite(identified[j].high)}, {finite(estimate[j] - r), finite(estimate[j] + r)}});
    }
  }
  return out;
}

} // namespace economics::targeting
