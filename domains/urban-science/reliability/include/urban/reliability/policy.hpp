// Compare fixed holding policies under uncertain demand and vehicle delays.
#pragma once

#include <urban/reliability/connections.hpp>
#include <calx/random/stream.hpp>
#include <cstdint>

namespace urban::reliability {
struct Burden {
  double passenger_seconds, vehicle_seconds;
  double cost(double through) const {
    detail::require(detail::nonnegative(through) && detail::nonnegative(passenger_seconds) &&
                        detail::nonnegative(vehicle_seconds),
                    "reliability: invalid burden or through load");
    return detail::checked(passenger_seconds + static_cast<long double>(through) * vehicle_seconds);
  }
};
struct Regret {
  double worst = 0;
  std::size_t scenario = 0, competitor = 0;
  double through = 0;
  std::vector<std::optional<Interval>> optimal; // through loads optimal in each scenario
};
struct Choice {
  std::size_t policy = 0;
  std::vector<Regret> regrets;
};

// Rows are demand/capacity scenarios. Keep columns (policies) aligned.
// Costs in a row must use the same exposure denominator. The through
// load scales vehicle delay to a cost measured in passenger-seconds.
inline Choice minimax(std::span<const std::vector<Burden>> scenarios, Interval through) {
  detail::validate(through);
  detail::require(!scenarios.empty() && !scenarios.front().empty(), "reliability: no alternatives");
  Choice out;
  out.regrets.resize(scenarios.front().size());
  for (std::size_t s = 0; s < scenarios.size(); ++s) {
    auto& row = scenarios[s];
    detail::require(row.size() == out.regrets.size(), "reliability: inconsistent policy count");
    for (auto b : row)
      (void)b.cost(through.high);
    for (std::size_t p = 0; p < row.size(); ++p) {
      auto& result = out.regrets[p];
      long double lo = through.low, hi = through.high;
      for (std::size_t j = 0; j < row.size(); ++j) {
        // Against one competitor the regret is affine, so an endpoint
        // always witnesses its maximum, even if the best policy changes.
        long double a = static_cast<long double>(row[p].passenger_seconds) - row[j].passenger_seconds;
        long double b = static_cast<long double>(row[p].vehicle_seconds) - row[j].vehicle_seconds;
        double w = b > 0 ? through.high : through.low;
        double loss = detail::checked(a + b * w);
        if ((s == 0 && j == 0) || loss > result.worst) {
          result.worst = loss;
          result.scenario = s;
          result.competitor = j;
          result.through = w;
        }
        if (b > 0)
          hi = std::min(hi, -a / b);
        else if (b < 0)
          lo = std::max(lo, -a / b);
        else if (a > 0)
          lo = std::numeric_limits<long double>::infinity();
      }
      if (lo <= hi)
        result.optimal.emplace_back(Interval{static_cast<double>(lo), static_cast<double>(hi)});
      else
        result.optimal.emplace_back();
    }
  }
  for (std::size_t p = 1; p < out.regrets.size(); ++p)
    if (out.regrets[p].worst < out.regrets[out.policy].worst) out.policy = p;
  return out;
}

struct Contrast {
  double mean;           // candidate minus comparator per period
  double standard_error; // exact conditional circular block bootstrap SD
  double low, high;      // sampled equal-tail percentile limits
};

// Keep consecutive day pairs together. Each resample draws floor(n/b)
// complete blocks and, if needed, one independent block of length n%b.
// Repetitions affect percentile limits only.
inline Contrast paired(std::span<const double> candidate, std::span<const double> comparator, std::size_t block,
                       std::size_t repetitions = 10000, std::uint64_t seed = 1, double level = .95) {
  const auto n = candidate.size();
  detail::require(n == comparator.size() && block > 0 && block < n && repetitions >= 2 && level > 0 && level < 1,
                  "reliability: invalid paired block design");
  std::vector<long double> delta(n);
  long double mean = 0;
  for (std::size_t i = 0; i < n; ++i) {
    detail::require(std::isfinite(candidate[i]) && std::isfinite(comparator[i]), "reliability: missing pair");
    delta[i] = static_cast<long double>(candidate[i]) - comparator[i];
    mean += delta[i];
  }
  mean /= n;
  auto blocks = [&](std::size_t length) {
    std::vector<long double> sums(n);
    for (std::size_t j = 0; j < length; ++j)
      sums[0] += delta[j] - mean;
    for (std::size_t i = 1; i < n; ++i)
      sums[i] = sums[i - 1] + (delta[(i - 1 + length) % n] - delta[i - 1]);
    return sums;
  };
  const auto full = blocks(block), part = blocks(n % block);
  auto variance = [&](const auto& sums) { return std::inner_product(sums.begin(), sums.end(), sums.begin(), 0.L) / n; };
  auto se = std::sqrt((n / block) * variance(full) + variance(part)) / n;
  calx::random::Stream stream(seed, 0, 0, 0);
  std::vector<double> draws(repetitions);
  for (auto& d : draws) {
    long double shift = 0;
    for (std::size_t j = 0; j < n / block; ++j)
      shift += full[stream.below(n)];
    if (n % block) shift += part[stream.below(n)];
    d = detail::checked(mean + shift / n);
  }
  std::sort(draws.begin(), draws.end());
  auto index = static_cast<std::size_t>(std::floor((1.L - level) * repetitions / 2));
  index = std::min(index, (repetitions - 1) / 2); // protect even samples at levels near zero
  return {detail::checked(mean), detail::checked(se), draws[index], draws[repetitions - 1 - index]};
}
} // namespace urban::reliability
