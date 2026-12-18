// Continuous first-order carbon transfers. Stocks in kg C per ha.
// Product retirement is immediate oxidation at the boundary of this model.
#pragma once
#include "dynamics_checks.hpp"

#include <algorithm>
#include <cmath>

namespace ecology::forest::dynamics {

struct Pools {
  double snag = 0, down = 0, roots = 0, durable = 0, short_lived = 0;
  double detritus() const { return snag + down + roots; }
  double products() const { return durable + short_lived; }
  double total() const { return detritus() + products(); }
};

struct Decay {
  double snag = 0, fall = 0, down = 0, roots = 0, durable = 0, short_lived = 0; // per year
  double q10 = 1;                                                               // biological decay multiplier per 10 C
};

inline double rate_from_half_life(double years) {
  detail::positive(years);
  return detail::finite(std::log(2.) / years);
}

struct Turnover {
  Pools remaining;
  double respiration = 0, oxidation = 0, fallen = 0;
  double released() const { return respiration + oxidation; }
};

namespace detail {
inline void check_pools(const Pools& p) {
  for (double x : {p.snag, p.down, p.roots, p.durable, p.short_lived, p.total()})
    nonnegative(x);
}
inline Decay warmed(Decay k, double warming_c) {
  for (double x : {k.snag, k.fall, k.down, k.roots, k.durable, k.short_lived})
    nonnegative(x);
  positive(k.q10);
  if (!std::isfinite(warming_c)) throw std::invalid_argument("invalid temperature anomaly");
  const double f = finite(std::pow(k.q10, warming_c / 10));
  k.snag = finite(f * k.snag);
  k.down = finite(f * k.down);
  k.roots = finite(f * k.roots);
  finite(k.fall + k.snag);
  return k;
}
// Bateman solution for the impulse-to-downwood transfer. Scaled to avoid
// exponentially large factors and cancellation when the two rates are close.
inline double transfer(double from, double to, double fall, double years) {
  if (fall == 0) return 0;
  const double a = std::min(from, to);
  const double b = std::abs(from - to);
  const double x = b * years;
  if (x < 1) return (fall * years * std::exp(-a * years)) * (x == 0 ? 1 : -std::expm1(-x) / x);
  return std::exp(-a * years) * (-std::expm1(-x)) * (fall / b);
}
inline Turnover impulse(Pools p, const Decay& k, double years) {
  const double leave = k.snag + k.fall;
  const double fall_share = leave == 0 ? 0 : k.fall / leave;
  const double lost = p.snag * -std::expm1(-leave * years);
  const double fallen = lost * fall_share;
  const double landed = p.snag * transfer(leave, k.down, k.fall, years);
  const double from_down = p.down * -std::expm1(-k.down * years);
  const double from_roots = p.roots * -std::expm1(-k.roots * years);
  const double respiration = (lost - fallen) + std::max(0., fallen - landed) + from_down + from_roots;
  const double oxidation =
      p.durable * -std::expm1(-k.durable * years) + p.short_lived * -std::expm1(-k.short_lived * years);
  return {{p.snag * std::exp(-leave * years), p.down * std::exp(-k.down * years) + landed,
           p.roots * std::exp(-k.roots * years), p.durable * std::exp(-k.durable * years),
           p.short_lived * std::exp(-k.short_lived * years)},
          respiration,
          oxidation,
          fallen};
}
} // namespace detail

inline Turnover decompose(Pools p, const Decay& decay, double years, double warming_c = 0) {
  detail::check_pools(p);
  detail::nonnegative(years);
  const auto k = detail::warmed(decay, warming_c);
  detail::finite((k.snag + k.fall) * years);
  auto out = detail::impulse(p, k, years);
  detail::check_pools(out.remaining);
  return out;
}

} // namespace ecology::forest::dynamics
