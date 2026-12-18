// Bound how much storage is needed to capture a target fraction of
// incoming load. An inlet bottleneck may rule out every storage volume.
#pragma once

#include "scheduling.hpp"

namespace civil_engineering::overflow {

struct Bracket {
  double lower_m3, upper_m3; // upper feasible, lower infeasible unless equal
};
struct Sizing {
  double maximum_fraction;
  std::optional<Bracket> ideal, passive;
};

// Vary only capacity. The initial amount is fixed in absolute units.
// Empty-event load fractions are undefined. All captured load, including
// terminal storage, counts. No credit for pumping initial contents.
inline Sizing size_storage(const Event& event, double inlet_m3_s, double target_fraction, double tolerance_m3 = .01,
                           Amount initial = {}) {
  using detail::Real;
  detail::fraction(target_fraction);
  if (!(tolerance_m3 > 0 && std::isfinite(tolerance_m3)))
    throw std::invalid_argument("overflow: invalid sizing tolerance");
  Facility f{initial.m3, inlet_m3_s, initial};
  detail::validate(f, event);
  Real load = 0, eligible = 0, volume = initial.m3;
  for (const auto& b : event) {
    const detail::Parcel p(f, b);
    load += p.c * p.volume;
    eligible += p.c * p.limit;
    volume += p.limit;
  }
  if (!(load > 0)) throw std::domain_error("overflow: fraction of zero event load undefined");
  detail::number(load);
  Sizing result{detail::number(eligible / load), {}, {}};
  if (target_fraction > result.maximum_fraction) return result;
  const double target = detail::number(std::min(eligible, Real(target_fraction) * load));
  const auto solve = [&](bool hindsight) {
    const auto enough = [&](double capacity) {
      f.capacity_m3 = capacity;
      const auto r = hindsight ? ideal_capture(f, event) : passive(f, event);
      return r.admitted.kg >= target;
    };
    double lo = initial.m3, hi = detail::number(volume);
    if (enough(lo)) return Bracket{lo, lo};
    // Pad the sum for roundoff when all available mass is required.
    hi = detail::number(
        Real(hi) + std::max(Real(tolerance_m3), Real(hi) * (event.size() + 1) * std::numeric_limits<double>::epsilon()));
    if (!enough(hi)) throw std::runtime_error("overflow: unresolved upper sizing bracket");
    while (hi - lo > tolerance_m3) {
      const double mid = lo + (hi - lo) / 2;
      if (mid <= lo || mid >= hi) throw std::runtime_error("overflow: sizing tolerance finer than storage resolution");
      if (enough(mid))
        hi = mid;
      else
        lo = mid;
    }
    return Bracket{lo, hi};
  };
  result.ideal = solve(true);
  result.passive = solve(false);
  return result;
}

} // namespace civil_engineering::overflow
