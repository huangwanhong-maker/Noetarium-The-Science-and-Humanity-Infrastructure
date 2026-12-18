// Partial identification at fixed NEE: nonnegative respiration and gross
// uptake bounds and a limit on changes in the respiration correction.
// The time constraint is on the departure from a chosen baseline.
#pragma once
#include "exchange.hpp"

namespace ecology::flux {
struct Band {
  double lower, upper;
};
struct Constraints {
  double net, baseline;
  Band respiration, uptake;
};
struct Envelope {
  std::vector<Response> lower, upper;     // two feasible complete trajectories
  Band respiration_carbon, uptake_carbon; // g C m^-2
  double net_carbon;
};

// For a fixed net N, G = R - N. Write d=R-R0. Intersect the two
// component boxes in d, then impose |d_i-d_(i-1)| <= max_change per
// interval. Two sweeps give attainable simultaneous lower and upper
// endpoints. The first and last intervals are not linked.
inline std::optional<Envelope> bounds(std::span<const Constraints> sequence, unsigned minutes,
                                      double max_change = std::numeric_limits<double>::infinity()) {
  using namespace detail;
  const auto scale = carbon_per_interval(minutes);
  require(!sequence.empty() && max_change >= 0, "flux: invalid time constraint");
  auto valid = [](Band b) { return b.lower >= 0 && b.lower <= b.upper && std::isfinite(b.upper); };
  struct Interval {
    long double lo, hi;
  };
  std::vector<Interval> offsets;
  offsets.reserve(sequence.size());
  for (const auto& q : sequence) {
    require(valid(q.respiration) && valid(q.uptake) && std::isfinite(q.net) && q.baseline >= 0 &&
                std::isfinite(q.baseline),
            "flux: invalid component bounds");
    const auto lo = std::max<long double>(q.respiration.lower, static_cast<long double>(q.net) + q.uptake.lower);
    const auto hi = std::min<long double>(q.respiration.upper, static_cast<long double>(q.net) + q.uptake.upper);
    offsets.push_back({lo - q.baseline, hi - q.baseline});
  }
  auto intersect = [&](Interval& current, Interval previous) {
    current.lo = std::max(current.lo, previous.lo - max_change);
    current.hi = std::min(current.hi, previous.hi + max_change);
  };
  for (std::size_t i = 1; i < offsets.size(); ++i)
    intersect(offsets[i], offsets[i - 1]);
  for (std::size_t i = offsets.size() - 1; i > 0; --i)
    intersect(offsets[i - 1], offsets[i]);
  Envelope out{};
  long double lo = 0, hi = 0, net = 0, g_lo = 0, g_hi = 0;
  for (std::size_t i = 0; i < offsets.size(); ++i) {
    const auto& q = sequence[i];
    const auto d = offsets[i];
    const auto tol = 32 * std::numeric_limits<double>::epsilon() *
                     std::max<long double>({std::abs(d.lo), std::abs(d.hi), q.baseline, std::abs(q.net)});
    if (d.lo - d.hi > tol) return {};
    const auto first = d.lo + q.baseline, last = std::max(d.lo, d.hi) + q.baseline;
    auto pair = [&](long double value) {
      return Response{std::clamp(double(value), q.respiration.lower, q.respiration.upper),
                      std::clamp(double(value - q.net), q.uptake.lower, q.uptake.upper)};
    };
    out.lower.push_back(pair(first));
    out.upper.push_back(pair(last));
    lo += out.lower.back().respiration;
    hi += out.upper.back().respiration;
    for (const auto& value : {out.lower.back(), out.upper.back()}) {
      const auto tolerance = 32 * std::numeric_limits<double>::epsilon() *
                             std::max({std::abs(value.net()), value.uptake, value.respiration, std::abs(q.net)});
      if (std::abs(value.net() - q.net) > tolerance) return {};
    }
    g_lo += out.lower.back().uptake;
    g_hi += out.upper.back().uptake;
    net += q.net;
  }
  out.respiration_carbon = {finite(double(lo * scale)), finite(double(hi * scale))};
  out.uptake_carbon = {finite(double(g_lo * scale)), finite(double(g_hi * scale))};
  out.net_carbon = finite(double(net * scale));
  return out;
}
} // namespace ecology::flux
