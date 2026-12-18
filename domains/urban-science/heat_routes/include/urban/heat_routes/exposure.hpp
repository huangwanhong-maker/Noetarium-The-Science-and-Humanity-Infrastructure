// Integrate a moving receptor through a piecewise spatial and temporal field.
// A single run keeps one physical metric across all streets and scenarios.
#pragma once

#include <urban/thermal/exposure.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace urban::heat_routes {

using Second = std::int64_t; // whole seconds from a common epoch
using Values = std::vector<double>;

enum class Quantity { sun_seconds, shortwave_joules_m2, degree_seconds };

struct Metric {
  Quantity quantity = Quantity::sun_seconds;
  thermal::Field field = thermal::Field::air;
  double base_c = 0.;
  static Metric sunlight() { return {}; }
  static Metric shortwave() { return {Quantity::shortwave_joules_m2}; }
  static Metric excess(thermal::Reading reference) {
    return {Quantity::degree_seconds, reference.field, reference.celsius};
  }
  bool operator==(const Metric&) const = default;
};

// End fraction of traversal, then the rate at the two ends of a time
// window. For temperature supply raw degrees Celsius before thresholding.
struct Band {
  double until = 0., first = std::numeric_limits<double>::quiet_NaN(), last = std::numeric_limits<double>::quiet_NaN();
};
struct Window {
  Second begin = 0, end = 0; // [begin,end)
  std::vector<Band> bands;
};

namespace detail {
inline void require(bool condition, const char* message) {
  if (!condition) throw std::invalid_argument(message);
}
inline double checked(double x) {
  if (!std::isfinite(x)) throw std::overflow_error("heat routes: nonfinite accumulation");
  return x;
}
inline constexpr Second bound = Second{1} << 51;
inline void clock(Second t) { require(t >= -bound && t <= bound, "heat routes: timetags outside supported range"); }
inline void window(Second start, Second duration) {
  clock(start);
  require(duration >= 0 && duration <= bound - start, "heat routes: invalid duration or time overflow");
}
inline void metric(Metric m) {
  if (m.quantity == Quantity::degree_seconds) {
    thermal::detail::check_field(m.field);
    require(std::isfinite(m.base_c) && m.base_c > -thermal::kelvin_offset, "heat routes: invalid temperature reference");
  } else
    require(m == Metric::sunlight() || m == Metric::shortwave(), "heat routes: invalid physical quantity");
}
inline void rate(Metric m, double v) {
  require(std::isfinite(v), "heat routes: a missing exposure needs explicit treatment");
  if (m.quantity == Quantity::degree_seconds)
    require(v > -thermal::kelvin_offset, "heat routes: unphysical temperature");
  else
    require(v >= 0 && (m.quantity != Quantity::sun_seconds || v <= 1), "heat routes: invalid radiative rate");
}
} // namespace detail

class Profile {
  Metric metric_;
  std::vector<Window> windows_;
  bool steady_ = false;

  void validate() const {
    detail::metric(metric_);
    detail::require(!windows_.empty(), "heat routes: no exposure windows");
    auto previous = windows_.front().begin;
    for (const auto& w : windows_) {
      detail::clock(w.begin);
      detail::clock(w.end);
      detail::require(w.begin == previous && w.end > w.begin, "heat routes: exposure windows must partition time");
      previous = w.end;
      double position = 0;
      for (auto b : w.bands) {
        detail::rate(metric_, b.first);
        detail::rate(metric_, b.last);
        detail::require(b.until > position && b.until <= 1 && (!steady_ || b.first == b.last),
                        "heat routes: invalid spatial interval");
        position = b.until;
      }
      detail::require(position == 1., "heat routes: spatial intervals do not cover the link");
    }
  }
  Profile(Metric m, std::vector<Window> w, bool steady) : metric_(m), windows_(std::move(w)), steady_(steady) {
    validate();
  }

public:
  Profile(Metric m, std::vector<Window> w) : Profile(m, std::move(w), false) {}
  static Profile steady(Metric m, std::vector<Band> bands) {
    return Profile(m, {{-detail::bound, detail::bound, std::move(bands)}}, true);
  }
  static Profile constant(Metric m, double rate) { return steady(m, {{1., rate, rate}}); }
  Metric metric() const { return metric_; }
  bool stationary() const { return steady_; }
  bool covers(Second begin, Second end) const {
    return !windows_.empty() && begin >= windows_.front().begin && end <= windows_.back().end && begin <= end;
  }
  const std::vector<Window>& windows() const { return windows_; }

  // Reverse the spatial order only. Time still increases.
  Profile reversed() const {
    auto result = *this;
    for (auto& w : result.windows_) {
      std::vector<Band> v;
      for (std::size_t k = w.bands.size(); k-- > 0;) {
        const auto b = w.bands[k];
        // Subtraction at the opposite end can collapse adjacent
        // breakpoints to one representable fraction.
        const double end = k ? 1. - w.bands[k - 1].until : 1.;
        if (end > (v.empty() ? 0. : v.back().until)) v.push_back({end, b.first, b.last});
      }
      w.bands = std::move(v);
    }
    result.validate();
    return result;
  }

  // Constant walking progress per second within the link. Integrate on
  // every overlap of a spatial band with a clock window, including
  // fractional times at spatial transitions.
  double integrate(Second start, Second duration) const {
    detail::window(start, duration);
    const auto end = start + duration;
    detail::require(covers(start, end), "heat routes: profile does not cover requested traversal");
    long double total = 0;
    auto it =
        std::lower_bound(windows_.begin(), windows_.end(), start, [](const Window& w, Second t) { return w.end <= t; });
    for (; it != windows_.end() && it->begin < end; ++it) {
      const auto& w = *it;
      double position = 0;
      for (const auto& b : w.bands) {
        const double from = std::max(position, double(w.begin - start));
        position = b.until * duration;
        const double to = std::min(position, double(w.end - start));
        if (!(to > from)) continue;
        const auto read = [&](double t) {
          const auto a = (double(start - w.begin) + t) / (w.end - w.begin);
          return std::lerp(b.first, b.last, std::clamp(a, 0., 1.));
        };
        const double x = read(from), y = read(to);
        const double rate = metric_.quantity == Quantity::degree_seconds
                                ? thermal::detail::integrate_positive(x - metric_.base_c, y - metric_.base_c).positive
                                : x * .5 + y * .5;
        total += static_cast<long double>(to - from) * rate;
      }
    }
    return detail::checked(double(total));
  }
};
} // namespace urban::heat_routes
