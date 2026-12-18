// Steady advection, mixing and extended Streeter–Phelps oxygen sag.
// Each demand pool carries an ultimate oxygen equivalent, not elemental mass.
#pragma once
#include "oxygen.hpp"
#include <cstddef>
#include <numeric>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace hydrology::oxygen {
struct Water {
  double oxygen, carbon = 0, nitrogen = 0; // mg O2/L
};
struct Rates {
  double saturation_mg_l;
  double exchange, carbon = 0, nitrogen = 0; // day^-1, natural-log convention
  double background = 0;                     // net oxygen production minus other sinks, mg/L/day
};
struct Flow {
  double m3_s;
  Water water;
};
struct Exposure {
  double begin_days, end_days; // crossings or the limits of the reach
};
struct Sag {
  Water end;
  double minimum_mg_l, critical_days;
  std::optional<Exposure> below;
  double carbon_used, nitrogen_used, gas_gain, background_gain; // mg/L
};

namespace detail {
inline void validate(Water w, Rates k) {
  nonnegative(w.oxygen);
  nonnegative(w.carbon);
  nonnegative(w.nitrogen);
  nonnegative(k.saturation_mg_l);
  nonnegative(k.exchange);
  nonnegative(k.carbon);
  nonnegative(k.nitrogen);
  require(std::isfinite(k.background), "oxygen: nonfinite background");
}

// The demand kernel is (exp(-a*t)-exp(-b*t))/(b-a), evaluated without
// subtracting nearly equal exponentials. Scaling by exp(m*t) is safe
// for m <= min(a,b) and lets us locate the oxygen minimum on long reaches.
inline long double kernel(long double a, long double b, long double t, long double m = 0) {
  return std::exp(-(std::min(a, b) - m) * t) * residence(std::abs(b - a), t);
}

class Profile {
  const Water w;
  const Rates r;
  const long double k, c, n, a, b, m;

public:
  Profile(Water inlet, Rates rates)
      : w(inlet), r(rates), k(r.exchange), c(r.carbon), n(r.nitrogen), a(c * w.carbon), b(n * w.nitrogen),
        m(std::min({k, a > 0 ? c : k, b > 0 ? n : k})) {}

  long double oxygen(long double t) const {
    return w.oxygen * std::exp(-k * t) - r.saturation_mg_l * std::expm1(-k * t) + r.background * residence(k, t) -
           a * kernel(c, k, t) - b * kernel(n, k, t);
  }
  // e^(k*t) O'(t) is nondecreasing. Scale by the slower active decay
  // instead to keep the sign test finite even after many e-foldings.
  long double slope(long double t) const {
    const auto initial = k * (static_cast<long double>(r.saturation_mg_l) - w.oxygen) + r.background - a - b;
    return initial * std::exp(-(k - m) * t) + (a > 0 ? a * c * kernel(c, k, t, m) : 0) +
           (b > 0 ? b * n * kernel(n, k, t, m) : 0);
  }

  Sag assess(double days, double floor) const {
    auto crossing = [](double lo, double hi, auto on_left) {
      // Stop at the precision of the bracket, including at the origin.
      for (int i = 0; i < 1100; ++i) {
        const double mid = std::midpoint(lo, hi);
        if (mid == lo || mid == hi) break;
        if (on_left(mid))
          lo = mid;
        else
          hi = mid;
      }
      return std::midpoint(lo, hi);
    };
    double critical = 0;
    if (slope(0) < 0) {
      critical = slope(days) <= 0 ? days : crossing(0, days, [&](double x) { return slope(x) < 0; });
    }
    const double minimum = checked(oxygen(critical));
    const Water end{checked(oxygen(days)), checked(w.carbon * std::exp(-c * days)),
                    checked(w.nitrogen * std::exp(-n * days))};
    std::optional<Exposure> below;
    if (minimum < floor && days > 0) {
      const double start = w.oxygen <= floor ? 0 : crossing(0, critical, [&](double x) { return oxygen(x) > floor; });
      const double finish =
          end.oxygen <= floor ? days : crossing(critical, days, [&](double x) { return oxygen(x) < floor; });
      below = Exposure{start, finish};
    }
    const long double dc = -w.carbon * std::expm1(-c * days);
    const long double dn = -w.nitrogen * std::expm1(-n * days);
    const long double gas = k == 0 ? 0
                                   : (w.oxygen - static_cast<long double>(r.saturation_mg_l)) * std::expm1(-k * days) -
                                         r.background * (days - residence(k, days)) + (dc - a * kernel(c, k, days)) +
                                         (dn - b * kernel(n, k, days));
    return {end, minimum, critical, below, checked(dc), checked(dn), checked(gas), checked(r.background * days)};
  }
};

class Mixer {
  long double q = 0, o = 0, c = 0, n = 0;

public:
  void add(Flow f) {
    const long double v = f.m3_s;
    q += v;
    o += v * f.water.oxygen;
    c += v * f.water.carbon;
    n += v * f.water.nitrogen;
  }
  Flow mixed() const {
    require(q > 0, "oxygen: empty mixing junction");
    return {checked(q), {checked(o / q), checked(c / q), checked(n / q)}};
  }
};
} // namespace detail

inline Flow mix(std::span<const Flow> inputs) {
  detail::Mixer m;
  for (auto flow : inputs) {
    detail::positive(flow.m3_s);
    detail::validate(flow.water, {});
    m.add(flow);
  }
  return m.mixed();
}

inline Sag sag(Water inlet, Rates rates, double travel_days, double floor_mg_l = 0) {
  detail::validate(inlet, rates);
  detail::nonnegative(travel_days);
  detail::nonnegative(floor_mg_l);
  return detail::Profile(inlet, rates).assess(travel_days, floor_mg_l);
}

struct Reach {
  std::vector<std::size_t> upstream; // earlier reaches, each routed once
  std::vector<Flow> local;           // headwater, tributary or discharge
  Rates rates;
  double travel_days, length_km;
};
struct Scenario {
  std::vector<Reach> reaches;
  double floor_mg_l;
};
struct Segment {
  Flow inlet;
  Sag profile;
  double critical_km, below_km;
};
struct Load {
  // All fluxes are oxygen equivalents in kg/day.
  double oxygen = 0, carbon = 0, nitrogen = 0;
};
struct Budget {
  Load incoming, outgoing;
  double carbon_used = 0, nitrogen_used = 0, gas_gain = 0, background_gain = 0;
  Load residual;
};
struct Network {
  std::vector<Segment> segments;
  Budget budget;
  double below_km = 0;
  bool oxygen_limited = false; // a negative model minimum invalidates aerobic kinetics
};

inline Network route(const Scenario& scenario) {
  using namespace detail;
  nonnegative(scenario.floor_mg_l);
  require(!scenario.reaches.empty(), "oxygen: empty network");
  std::vector<bool> used(scenario.reaches.size());
  Network out;
  auto& b = out.budget;
  auto add_load = [](Load& load, Flow flow) {
    const auto v = 86.4L * flow.m3_s;
    load.oxygen = checked(load.oxygen + v * flow.water.oxygen);
    load.carbon = checked(load.carbon + v * flow.water.carbon);
    load.nitrogen = checked(load.nitrogen + v * flow.water.nitrogen);
  };
  for (const auto& reach : scenario.reaches) {
    positive(reach.length_km);
    positive(reach.travel_days);
    validate({}, reach.rates);
    Mixer junction;
    for (auto j : reach.upstream) {
      require(j < out.segments.size() && !used[j], "oxygen: reaches require topological order without duplicated flow");
      used[j] = true;
      const auto& u = out.segments[j];
      junction.add({u.inlet.m3_s, u.profile.end});
    }
    for (auto f : reach.local) {
      positive(f.m3_s);
      validate(f.water, {});
      junction.add(f);
      add_load(b.incoming, f);
    }
    const auto inlet = junction.mixed();
    const auto s = Profile(inlet.water, reach.rates).assess(reach.travel_days, scenario.floor_mg_l);
    const double distance = s.below ? (s.below->end_days - s.below->begin_days) / reach.travel_days * reach.length_km : 0;
    out.segments.push_back({inlet, s, s.critical_days / reach.travel_days * reach.length_km, distance});
    out.below_km = checked(out.below_km + distance);
    if (s.minimum_mg_l < 0) out.oxygen_limited = true;
    const auto v = 86.4L * inlet.m3_s;
    b.carbon_used = checked(b.carbon_used + v * s.carbon_used);
    b.nitrogen_used = checked(b.nitrogen_used + v * s.nitrogen_used);
    b.gas_gain = checked(b.gas_gain + v * s.gas_gain);
    b.background_gain = checked(b.background_gain + v * s.background_gain);
  }
  for (std::size_t j = 0; j < used.size(); ++j) {
    const auto& r = out.segments[j];
    if (!used[j]) add_load(b.outgoing, {r.inlet.m3_s, r.profile.end});
  }
  b.residual = {
      checked(b.incoming.oxygen - b.outgoing.oxygen + b.background_gain + b.gas_gain - b.carbon_used - b.nitrogen_used),
      checked(b.incoming.carbon - b.outgoing.carbon - b.carbon_used),
      checked(b.incoming.nitrogen - b.outgoing.nitrogen - b.nitrogen_used)};
  return out;
}
} // namespace hydrology::oxygen
