// A measured overflow reaches an off-line capture facility. Within each
// block all rates are constant, pump capacity and mixing act continuously.
// A kg is 1,000 (mg/L) m^3. No reaction or treatment credit is applied.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <stdexcept>
#include <vector>

namespace civil_engineering::overflow {

struct Amount {
  double m3 = 0, kg = 0;
};
struct Facility {
  double capacity_m3, inlet_m3_s;
  Amount initial{};
};
struct Block {
  double seconds, flow_m3_s, concentration_mg_l, pump_m3_s;
  std::optional<double> reading_mg_l{}; // signal recorded during this block, independent of the accounting input
};
using Event = std::vector<Block>;
using Admissions = std::vector<double>; // accepted cubic metres, one entry per block
struct Step {
  Amount admitted, bypassed, transferred, stored;
};
struct Run {
  std::vector<Step> steps;
  Amount inflow, admitted, bypassed, transferred, stored;
  Amount residual; // initial + inflow - bypassed - transferred - stored
  double peak_bypass_m3_s = 0;
};

namespace detail {
using Real = long double;
inline double number(Real x) {
  if (!(std::isfinite(x) && std::abs(x) <= std::numeric_limits<double>::max()))
    throw std::overflow_error("overflow: rescale quantities");
  return static_cast<double>(x);
}
inline void positive(double x) {
  if (!(x >= 0 && std::isfinite(x))) throw std::invalid_argument("overflow: expected finite nonnegative quantity");
}
inline void fraction(double x) {
  if (!(x >= 0 && x <= 1)) throw std::invalid_argument("overflow: expected fraction in [0,1]");
}
inline void validate(Facility f, const Event& event) {
  positive(f.capacity_m3);
  positive(f.inlet_m3_s);
  positive(f.initial.m3);
  positive(f.initial.kg);
  if (f.initial.m3 > f.capacity_m3 || (!f.initial.m3 && f.initial.kg))
    throw std::invalid_argument("overflow: impossible initial storage");
  if (event.empty()) throw std::invalid_argument("overflow: empty series");
  for (const auto& b : event) {
    positive(b.flow_m3_s);
    positive(b.concentration_mg_l);
    positive(b.pump_m3_s);
    if (b.reading_mg_l) positive(*b.reading_mg_l);
    if (!(b.seconds > 0 && std::isfinite(b.seconds))) throw std::invalid_argument("overflow: expected positive duration");
  }
}
struct Quantity {
  Real v = 0, m = 0;
  Amount report() const { return {number(v), number(m)}; }
  Quantity& operator+=(Quantity x) {
    v += x.v;
    m += x.m;
    return *this;
  }
};
struct Parcel {
  Real volume, limit, pump, c; // m³, m³, m³, kg/m³
  Parcel(Facility f, const Block& b)
      : volume(Real(b.seconds) * b.flow_m3_s), limit(Real(b.seconds) * std::min(f.inlet_m3_s, b.flow_m3_s)),
        pump(Real(b.seconds) * b.pump_m3_s), c(Real(b.concentration_mg_l) / 1000) {
    number(volume);
    number(pump);
  }
};
// Exact conservative mixing at variable volume. For a full or partial
// drain, only the initial mass and the admitted mass can be transferred.
inline Quantity advance(Quantity& s, Real x, Real d, Real c) {
  const auto next = std::max(Real(0), s.v > x ? (s.v - d) + x : (x - d) + s.v);
  const auto pumped = next > 0 ? d : s.v + x;
  if (!pumped) {
    s += {x, c * x};
    return {};
  }
  if (!next) {
    Quantity out{pumped, s.m + c * x};
    s = {};
    return out;
  }
  if (!s.v) {
    s = {next, c * next};
    return {pumped, c * pumped};
  }
  // f = integral_0^1 dt / (S + (x-d)t). Use log1p for a small
  // relative change and log differences near a complete drain.
  const Real change = x - d;
  const Real f = !change
                     ? 1 / s.v
                     : (std::abs(change) < s.v / 2 ? std::log1p(change / s.v) : std::log(next) - std::log(s.v)) / change;
  const Real old_out = -std::expm1(-d * f);
  const Real fresh_kept = std::min(x, next * (-std::expm1(-x * f)));
  const Real sent = s.m * old_out + c * (x - fresh_kept);
  s = {next, s.m * std::exp(-d * f) + c * fresh_kept};
  return {pumped, sent};
}
template <class Choose> Run run(Facility f, const Event& event, Choose choose) {
  validate(f, event);
  Run result;
  result.steps.reserve(event.size());
  Quantity s{f.initial.m3, f.initial.kg}, in, accepted, bypass, sent;
  Real time = 0, rounding = 0;
  for (std::size_t i = 0; i < event.size(); ++i) {
    const auto& b = event[i];
    const Parcel p(f, b);
    auto x = choose(i, s.v, time, p);
    const Real room = std::max(0.L, Real(f.capacity_m3) - s.v);
    const Real maximum = std::min(p.limit, room + p.pump);
    // A public schedule may round each admissible volume to double.
    rounding += std::abs(x) * 4 * std::numeric_limits<double>::epsilon();
    if (!(x >= 0 && std::isfinite(x)) || x > maximum + rounding ||
        x > p.limit * (1 + 4.L * std::numeric_limits<double>::epsilon()))
      throw std::invalid_argument("overflow: infeasible admission volume");
    x = std::min(maximum, x);
    const Quantity accepted_here{x, x * p.c}, bypass_here{p.volume - x, (p.volume - x) * p.c};
    const Quantity sent_here = advance(s, x, p.pump, p.c);
    in += {p.volume, p.volume * p.c};
    accepted += accepted_here;
    bypass += bypass_here;
    sent += sent_here;
    result.steps.push_back({accepted_here.report(), bypass_here.report(), sent_here.report(), s.report()});
    result.peak_bypass_m3_s = std::max(result.peak_bypass_m3_s, number(bypass_here.v / b.seconds));
    time += b.seconds;
  }
  result.inflow = in.report();
  result.admitted = accepted.report();
  result.bypassed = bypass.report();
  result.transferred = sent.report();
  result.stored = s.report();
  result.residual = {number(f.initial.m3 + in.v - bypass.v - sent.v - s.v),
                     number(f.initial.kg + in.m - bypass.m - sent.m - s.m)};
  return result;
}
} // namespace detail

inline Run replay(Facility f, const Event& event, const Admissions& x) {
  if (x.size() != event.size()) throw std::invalid_argument("overflow: need one admission per block");
  return detail::run(f, event, [&](std::size_t i, auto, auto, const auto&) { return detail::Real(x[i]); });
}

inline Run passive(Facility f, const Event& event) {
  return detail::run(f, event, [&](auto, auto volume, auto, const auto& p) {
    return std::min(p.limit, p.pump + std::max(0.L, f.capacity_m3 - volume));
  });
}

} // namespace civil_engineering::overflow
