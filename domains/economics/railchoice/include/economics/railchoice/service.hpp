#pragma once

#include <economics/railchoice/mixture.hpp>

namespace economics::railchoice {
struct Service {
  Vector passengers, after, revenue, benefit, losses;
  // passengers, after are probabilities for the route being tracked.
  // Revenue covers all routes. Losses indicate a negative expected gain.
};

inline Service compare(std::span<const Taste> grid, std::span<const Route> before, std::span<const Route> after,
                       std::size_t first, std::size_t second) {
  if (grid.empty() || first >= before.size() || second >= after.size())
    throw std::invalid_argument("grid and two valid monitored routes required");
  auto receipts = [](std::span<const Route> menu, const Logit& prediction) {
    double total = 0;
    for (std::size_t j = 0; j < menu.size(); ++j)
      total += menu[j].fare * std::exp(prediction.log_probabilities[j]);
    return total;
  };
  Service out;
  for (auto t : grid) {
    auto a = evaluate(before, t), b = evaluate(after, t);
    const double change = b.surplus - a.surplus;
    const double revenue = receipts(after,b) - receipts(before,a);
    if (!std::isfinite(change) || !std::isfinite(revenue)) throw std::overflow_error("nonfinite service comparison");
    out.passengers.push_back(std::exp(a.log_probabilities[first]));
    out.after.push_back(std::exp(b.log_probabilities[second]));
    out.revenue.push_back(revenue);
    out.benefit.push_back(change);
    const double threshold = 32 * std::numeric_limits<double>::epsilon() *
                             std::max({1.,std::abs(a.surplus),std::abs(b.surplus)});
    out.losses.push_back(change < -threshold ? 1. : 0.);
  }
  return out;
}

struct Fare {
  double amount, share, slope, standard_error; // share derivative per monetary unit
};

// Required fare on one route to attain an externally specified share of
// trips. Keep other fares and the total number of trips fixed.
inline Fare fare_for_share(const Mixture& mix, std::span<const Taste> grid, Menu routes, std::size_t index,
                            double target, double minimum, double maximum) {
  if (grid.size() != mix.mass().size() || routes.size() < 2 || index >= routes.size() ||
      !(target > 0 && target < 1 && minimum < maximum && std::isfinite(minimum) && std::isfinite(maximum)))
    throw std::invalid_argument("invalid load target, mixture or fare bracket");
  Vector demand(grid.size());
  double slope;
  auto share = [&](double x) {
    routes[index].fare = x;
    slope = 0;
    double predicted = 0;
    for (std::size_t j = 0; j < grid.size(); ++j) {
      const double p = std::exp(evaluate(routes, grid[j]).log_probabilities[index]);
      demand[j] = p;
      predicted += mix.mass()[j] * p;
      slope -= mix.mass()[j] * grid[j].scale * p * (1 - p);
    }
    return predicted;
  };
  if (share(minimum) < target || share(maximum) > target)
    throw std::domain_error("target share outside fare bracket");
  double fare = 0, actual = 0;
  for (int iter = 0; iter < 100; ++iter) {
    fare = std::midpoint(minimum, maximum);
    actual = share(fare);
    if (actual == target || fare == minimum || fare == maximum) break;
    if (actual > target) minimum = fare;
    else maximum = fare;
  }
  if (!(slope < 0 && std::isfinite(slope) && std::abs(actual - target) < 1e-10))
    throw std::runtime_error("fare or local response unresolved");
  const double se = mix.estimate(demand).standard_error / -slope;
  if (!std::isfinite(se)) throw std::overflow_error("fare uncertainty overflow");
  return {fare, actual, slope, se};
}
} // namespace economics::railchoice
