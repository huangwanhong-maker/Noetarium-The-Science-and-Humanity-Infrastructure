// Assignment changes who has a measured outcome. Each arm gives a
// sub-probability law for people selected under that assignment.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

namespace economics::principal {

struct Atom {
  double value;
  double mass; // fraction of the whole arm, not just selected observations
};
using Law = std::vector<Atom>;
struct Interval {
  double lower = 0, upper = 1;
};
struct Caps {
  double lost = 1;  // selected under control only
  double added = 1; // selected under offer only
};
struct Stratum {
  Law control, offer;
  double weight = 1; // target population share, normalized over strata
  Caps caps{};
};
struct Arm {
  std::size_t assigned = 0;
  std::vector<double> selected; // one outcome per selected record, including zeros
};
struct Sample {
  Arm control, offer;
  double weight = 1;
  Caps caps{};
};

namespace detail {
using Real = long double;
inline constexpr Real tolerance = 128.L * std::numeric_limits<double>::epsilon();

inline double finite(Real x) {
  if (!(std::isfinite(x) && std::abs(x) <= std::numeric_limits<double>::max()))
    throw std::overflow_error("principal: rescale values");
  return static_cast<double>(x);
}
inline void probability(double p) {
  if (!(p >= 0 && p <= 1)) throw std::invalid_argument("principal: expected probability in [0,1]");
}
inline void range(Interval x) {
  probability(x.lower);
  probability(x.upper);
  if (x.lower > x.upper) throw std::invalid_argument("principal: reversed share interval");
}
struct Bin {
  double value;
  Real mass;
};
using Tail = std::vector<Bin>;
struct Margin {
  Tail bottom, top;
  Real low, high;
};
struct Cell {
  Margin control, offer;
  Real weight, low, high;
};

inline Margin prepare(Law law, Real radius, Interval support, std::size_t assigned = 0) {
  for (const auto& a : law)
    if (!(std::isfinite(a.value) && a.mass > 0 && a.mass <= 1 && support.lower <= a.value && a.value <= support.upper))
      throw std::invalid_argument("principal: invalid selected outcome, support or probability mass");
  std::sort(law.begin(), law.end(), [](const Atom& a, const Atom& b) { return a.value < b.value; });
  Real mass = 0;
  Tail values;
  for (const auto& a : law) {
    mass += a.mass;
    if (!values.empty() && values.back().value == a.value)
      values.back().mass += a.mass;
    else
      values.push_back({a.value, a.mass});
  }
  // For sample input, add exact integer counts before dividing once
  // per atom. This avoids accumulating roundoff from repeated 1/n.
  if (assigned) {
    mass /= assigned;
    for (auto& bin : values)
      bin.mass /= assigned;
  }
  if (mass > 1 + tolerance) throw std::invalid_argument("principal: selected mass above one");
  Margin result{{}, {}, std::max(0.L, mass - radius), std::min(1.L, mass + radius)};
  result.low = std::min(1.L, result.low);
  // An empirical lower-tail CDF plus epsilon is attained by adding
  // epsilon at the support endpoint and truncating the total at one.
  // The upper-tail envelope is constructed separately.
  const auto tail = [&](bool reverse) {
    Tail out;
    if (radius) out.push_back({reverse ? support.upper : support.lower, radius});
    Real left = result.high - radius;
    for (std::size_t j = 0; j < values.size() && left > 0; ++j) {
      const auto& b = values[reverse ? values.size() - 1 - j : j];
      out.push_back({b.value, std::min(b.mass, left)});
      left -= out.back().mass;
    }
    return out;
  };
  result.bottom = tail(false);
  result.top = tail(true);
  return result;
}

inline Cell cell(Margin control, Margin offer, double weight, Caps caps) {
  probability(caps.lost);
  probability(caps.added);
  if (!(weight > 0 && std::isfinite(weight)))
    throw std::invalid_argument("principal: need positive finite target weights");
  const Real low = std::max({0.L, control.low + offer.low - 1, control.low - caps.lost, offer.low - caps.added});
  const Real high = std::min(control.high, offer.high);
  if (low > high + tolerance) throw std::domain_error("principal: selection rates incompatible with switching caps");
  return {std::move(control), std::move(offer), weight, std::min(low, high), high};
}
inline constexpr Interval unbounded{-std::numeric_limits<double>::infinity(), std::numeric_limits<double>::infinity()};
inline Margin empirical(const Arm& a, Real log_factor, Interval support) {
  if (!a.assigned || a.selected.size() > a.assigned)
    throw std::invalid_argument("principal: expected a positive arm size covering all selected records");
  Law law;
  for (double y : a.selected)
    law.push_back({y, 1.});
  const auto radius = std::min(1.L, std::sqrt(log_factor / (2.L * a.assigned)));
  return prepare(std::move(law), radius, support, a.assigned);
}
} // namespace detail

class Study {
  std::vector<detail::Cell> groups_;
  detail::Real low_ = 0, high_ = 0;
  bool band_ = false;
  Study() = default;
  void finish(Interval overall) {
    detail::range(overall);
    if (groups_.empty()) throw std::invalid_argument("principal: empty study");
    detail::Real total = 0;
    for (const auto& g : groups_)
      total += g.weight;
    if (!std::isfinite(total)) throw std::overflow_error("principal: rescale population weights");
    for (auto& g : groups_) {
      g.weight /= total;
      if (!g.weight) throw std::overflow_error("principal: target share underflow");
      low_ += g.weight * g.low;
      high_ += g.weight * g.high;
    }
    low_ = std::max(low_, static_cast<detail::Real>(overall.lower));
    high_ = std::min(high_, static_cast<detail::Real>(overall.upper));
    if (low_ > high_ + detail::tolerance) throw std::domain_error("principal: incompatible overall share");
    low_ = std::min(low_, high_);
  }
  static Study assemble(const std::vector<Sample>& observations, Interval overall, detail::Real factor, Interval support) {
    Study result;
    result.band_ = factor > 0;
    for (const auto& g : observations)
      result.groups_.push_back(detail::cell(detail::empirical(g.control, factor, support),
                                            detail::empirical(g.offer, factor, support), g.weight, g.caps));
    result.finish(overall);
    return result;
  }

public:
  explicit Study(std::vector<Stratum> strata, Interval overall = {}) {
    for (auto& g : strata)
      groups_.push_back(detail::cell(detail::prepare(std::move(g.control), 0, detail::unbounded),
                                     detail::prepare(std::move(g.offer), 0, detail::unbounded), g.weight, g.caps));
    finish(overall);
  }
  static Study plugin(const std::vector<Sample>& observations, Interval overall = {}) {
    return assemble(observations, overall, 0, detail::unbounded);
  }
  // Simultaneous outer region using DKW on two augmented tails per
  // arm and stratum. Requires independent identically distributed units
  // within each arm, bounded outcomes and fixed target weights.
  static Study confidence(const std::vector<Sample>& observations, Interval support, double alpha, Interval overall = {}) {
    if (observations.empty() || !(std::isfinite(support.lower) && std::isfinite(support.upper) &&
                                  support.lower <= support.upper && alpha > 0 && alpha < 1))
      throw std::invalid_argument("principal: need bounded support, samples and error probability in (0,1)");
    return assemble(observations, overall,
                    std::log(8.L * observations.size()) - std::log(static_cast<detail::Real>(alpha)), support);
  }
  Interval common() const { return {static_cast<double>(low_), static_cast<double>(high_)}; }
  bool is_confidence_region() const { return band_; }
  const std::vector<detail::Cell>& cells() const { return groups_; }
  detail::Real minimum_mass() const { return low_; }
  detail::Real maximum_mass() const { return high_; }
};

} // namespace economics::principal
