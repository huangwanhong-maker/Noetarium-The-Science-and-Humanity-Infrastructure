// Fisher test for one common sharp hypothesis, using frozen policy
// statistics and the joint assignment of each block's clusters.
#pragma once

#include <economics/targeting/evaluation.hpp>
#include <peira/design/design.hpp>
#include <cstdint>

namespace economics::targeting {
struct Permutations {
  Index enumerate_until = 100000;
  Index draws = 9999;
  std::uint64_t seed = 0;
};
struct SharpTest {
  Vector expected; // target values implied by the imputed potential outcomes
  Vector null_sd;
  Vector statistic;    // signed deviations divided by fixed sharp-null SD
  Vector p, maximum_p; // two-sided raw and single-step maximum-statistic tails
  bool exact;
  Index assignments;
};

// Under Y_i(1) - Y_i(0) = effect for every person, both potential
// outcomes are known. Only assignment residuals vary. Their centered
// sum is linear in cluster assignments, even for unequal cluster sizes.
inline SharpTest sharp_test(const Sample& data, const Predictions& predictions, const std::vector<Quantity>& quantities,
                            double effect = 0, Permutations options = {}) {
  using detail::finite;
  using detail::require;
  using detail::Wide;
  auto k = quantities.size();
  require(std::isfinite(effect) && options.enumerate_until <= 10000000 && options.draws <= 10000000,
          "targeting: invalid sharp hypothesis or assignment count");
  // Use the same input and design checks as paired policy evaluation.
  auto actual = evaluate(data, predictions, quantities);
  auto design = detail::design(data);
  auto mass = static_cast<long double>(detail::mass(roster(data)));
  struct Block {
    Index assigned;
    std::vector<Wide> centered;
  };
  std::vector<Block> blocks;
  Wide variance(k), observed(k), expected(k);
  bool exact = true;
  Index count = 1;
  for (const auto& [label, arms] : design.blocks) {
    Index m = arms.second.size(), n = m + arms.first.size();
    if (exact) {
      auto ways = peira::design::binomial_coefficient(n, m);
      if (!(ways <= options.enumerate_until / count))
        exact = false;
      else
        count *= Index(ways);
    }
    Block block{m, {}};
    Wide mean(k);
    long double inv0 = static_cast<long double>(n) / (n - m), inv1 = static_cast<long double>(n) / m;
    // Put the observed offers first to retain their indices.
    for (bool arm : {true, false})
      for (auto id : arm ? arms.second : arms.first) {
        Wide delta(k);
        for (auto i : design.groups.at(id).rows) {
          auto& x = data[i];
          long double w = x.person.weight / mass;
          long double y0 = static_cast<long double>(x.outcome) - (arm ? effect : 0.);
          long double y1 = y0 + effect;
          for (Index j = 0; j < k; ++j) {
            auto& q = quantities[j];
            expected[j] += w * (q.control[i] * y0 + q.offer[i] * y1 + q.offset[i]);
            delta[j] += w * (inv1 * q.offer[i] * (y1 - predictions[i].offer) -
                             inv0 * q.control[i] * (y0 - predictions[i].control));
          }
        }
        block.centered.push_back(std::move(delta));
      }
    // Subtract one reference first so constant contributions have
    // exactly zero variance, even with a large common level.
    auto base = block.centered.front();
    for (auto& d : block.centered)
      for (Index j = 0; j < k; ++j) {
        d[j] -= base[j];
        mean[j] += d[j] / n;
      }
    auto factor = static_cast<long double>(m) * (n - m) / n / (n - 1);
    for (Index i = 0; i < n; ++i)
      for (Index j = 0; j < k; ++j) {
        auto& d = block.centered[i][j];
        d -= mean[j];
        variance[j] += factor * d * d;
        if (i < m) observed[j] += d;
      }
    blocks.push_back(std::move(block));
  }
  require(exact || options.draws > 0, "targeting: enumeration limit exceeded and no random draws requested");
  SharpTest result{{}, {}, {}, Vector(k), Vector(k), exact, 0};
  for (Index j = 0; j < k; ++j) {
    double sd = finite(std::sqrt(variance[j]));
    result.null_sd.push_back(sd);
    result.expected.push_back(finite(expected[j]));
    result.statistic.push_back(sd > 0 ? finite(observed[j] / sd) : 0.);
    double scale = std::max({1., std::abs(actual.estimates[j]), std::abs(result.expected[j]), sd});
    if (!(std::abs(actual.estimates[j] - expected[j] - observed[j]) <= 1.e-10 * scale))
      throw std::runtime_error("targeting: sharp-null statistic failed reconstruction");
  }
  auto record = [&](const Wide& delta) {
    ++result.assignments;
    double largest = 0;
    for (Index j = 0; j < k; ++j) {
      double v = result.null_sd[j] > 0 ? finite(std::abs(delta[j]) / result.null_sd[j]) : 0.;
      largest = std::max(largest, v);
      if (v + 1.e-11 >= std::abs(result.statistic[j])) ++result.p[j];
    }
    for (Index j = 0; j < k; ++j)
      if (largest + 1.e-11 >= std::abs(result.statistic[j])) ++result.maximum_p[j];
  };
  auto append = [&](Wide& total, Index b, const peira::design::Assignment& z) {
    for (Index i = 0; i < z.size(); ++i)
      if (z[i])
        for (Index j = 0; j < k; ++j)
          total[j] += blocks[b].centered[i][j];
  };
  if (exact) {
    auto enumerate = [&](auto&& self, Index b, const Wide& sum) -> void {
      if (b == blocks.size()) {
        record(sum);
        return;
      }
      peira::design::each_complete(blocks[b].centered.size(), blocks[b].assigned, [&](const auto& z) {
        auto total = sum;
        append(total, b, z);
        self(self, b + 1, total);
      });
    };
    enumerate(enumerate, 0, Wide(k));
    if (count != result.assignments) throw std::runtime_error("targeting: inconsistent enumeration");
  } else {
    calx::random::Stream rng(options.seed, 0, 0, 0);
    for (Index r = 0; r < options.draws; ++r) {
      Wide sum(k);
      for (Index b = 0; b < blocks.size(); ++b)
        append(sum, b, peira::design::complete(blocks[b].centered.size(), blocks[b].assigned, rng));
      record(sum);
    }
  }
  // Include the observed assignment once when sampling with replacement.
  double extra = exact ? 0. : 1.;
  for (Index j = 0; j < k; ++j) {
    result.p[j] = (result.p[j] + extra) / (result.assignments + extra);
    result.maximum_p[j] = (result.maximum_p[j] + extra) / (result.assignments + extra);
  }
  return result;
}
} // namespace economics::targeting
