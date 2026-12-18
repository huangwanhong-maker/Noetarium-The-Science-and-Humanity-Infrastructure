// Continuous-time records, prescribed forcing and normalized delay laws.
// Times and decay scales use a single caller-chosen unit. See triggering/README.md.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace klimax::triggering {

using Values = std::vector<double>;

namespace detail {
inline double finite(long double v) {
  if (!std::isfinite(v) || std::abs(v) > std::numeric_limits<double>::max())
    throw std::overflow_error("triggering: nonfinite arithmetic");
  return static_cast<double>(v);
}
inline void nonnegative(double v) {
  if (!(v >= 0 && std::isfinite(v))) throw std::invalid_argument("triggering: expected finite nonnegative value");
}
inline double positive(long double v) {
  const auto y = finite(v);
  if (!(y > 0)) throw std::domain_error("triggering: positive value outside numerical range");
  return y;
}
inline long double decay_integral_factor(long double x) { return x == 0 ? 1 : std::expm1(x) / x; }
} // namespace detail

// Relative background f(t)=(1+(t-origin)/offset)^(-power), including
// constant forcing at power zero. A segment cannot straddle an onset.
struct Forcing {
  double origin = 0, offset = 1, power = 0;

private:
  long double age(double t) const {
    detail::nonnegative(power);
    if (!(offset > 0 && std::isfinite(offset) && std::isfinite(origin) && std::isfinite(t)))
      throw std::invalid_argument("triggering: invalid forcing coordinates");
    if (power == 0) return 1;
    if (t < origin) throw std::invalid_argument("triggering: forcing before onset");
    return (static_cast<long double>(t) - origin) + offset;
  }

public:
  double value(double t) const {
    age(t);
    if (power == 0) return 1;
    const auto x = (static_cast<long double>(t) - origin) / offset;
    return detail::positive(std::exp(-power * std::log1p(x)));
  }
  double integral(double a, double b) const {
    const auto h = age(a);
    if (!(a <= b && std::isfinite(b))) throw std::invalid_argument("triggering: invalid forcing interval");
    if (a == b) return 0;
    if (!power) return detail::positive(static_cast<long double>(b) - a);
    const auto l = std::log1p((static_cast<long double>(b) - a) / h);
    return detail::positive(value(a) * h * l * detail::decay_integral_factor((1.L - power) * l));
  }
  // Inverse CDF of one background event conditional on [a,b).
  double quantile(double a, double b, double u) const {
    const auto h = age(a);
    if (!(a < b && std::isfinite(b) && u > 0 && u < 1))
      throw std::invalid_argument("triggering: quantile requires a proper interval and open probability");
    const long double width = static_cast<long double>(b) - a;
    const auto l = std::log1p(width / h);
    const auto k = 1.L - power;
    const auto log_age = k == 0 ? u * l : std::log1p(u * std::expm1(k * l)) / k;
    const auto t = detail::finite(a + (power ? h * std::expm1(log_age) : u * width));
    if (!(a < t && t < b)) throw std::domain_error("triggering: increase time resolution");
    return t;
  }
};

struct Segment {
  double until;
  std::size_t group = 0; // same group means same fitted amplitude
  Forcing shape{};
};

class Window {
  double start_;
  std::vector<Segment> blocks_;
  Values areas_;

public:
  Window(double start, std::vector<Segment> blocks) : start_(start), blocks_(std::move(blocks)) {
    if (blocks_.empty() || !std::isfinite(start)) throw std::invalid_argument("triggering: empty or invalid window");
    double a = start;
    for (const auto& b : blocks_) {
      if (!(b.until > a && std::isfinite(b.until) && std::isfinite(b.until - start) && b.group < blocks_.size()))
        throw std::invalid_argument("triggering: intervals must increase and groups must be dense");
      if (areas_.size() <= b.group) areas_.resize(b.group + 1);
      b.shape.value(b.until);
      areas_[b.group] = detail::positive(static_cast<long double>(areas_[b.group]) + b.shape.integral(a, b.until));
      a = b.until;
    }
    if (std::find(areas_.begin(), areas_.end(), 0.) != areas_.end())
      throw std::invalid_argument("triggering: missing background group");
  }
  Window(double start, double stop) : Window(start, std::vector<Segment>{{stop}}) {}
  double start() const { return start_; }
  double stop() const { return blocks_.back().until; }
  const std::vector<Segment>& segments() const { return blocks_; }
  const Values& areas() const { return areas_; }
  std::size_t segment(double t) const {
    if (!(t >= start_ && t < stop())) throw std::out_of_range("triggering: time outside [start,stop)");
    return std::upper_bound(blocks_.begin(), blocks_.end(), t, [](double x, const Segment& b) { return x < b.until; }) -
           blocks_.begin();
  }
  void check(std::span<const double> rates) const {
    if (rates.size() != areas_.size()) throw std::invalid_argument("triggering: one rate per background group");
    for (double v : rates)
      detail::nonnegative(v);
  }
  // Integrated deterministic intensity, including any empty segments.
  double integral(std::span<const double> rates, double a, double b) const {
    check(rates);
    if (!(a >= start_ && a <= b && b <= stop())) throw std::out_of_range("triggering: exposure outside window");
    if (a == b) return 0;
    long double total = 0;
    for (std::size_t i = segment(a); a < b; ++i) {
      const auto& block = blocks_[i];
      const auto last = std::min(b, block.until);
      total += static_cast<long double>(rates[block.group]) * block.shape.integral(a, last);
      a = last;
    }
    return detail::finite(total);
  }
};

class Catalogue {
  Window window_;
  Values times_, past_;

public:
  Catalogue(Window window, Values times, Values past = {})
      : window_(std::move(window)), times_(std::move(times)), past_(std::move(past)) {
    double previous = -std::numeric_limits<double>::infinity();
    for (double t : past_) {
      if (!(std::isfinite(t) && previous < t && t < window_.start() && std::isfinite(window_.stop() - t)))
        throw std::invalid_argument("triggering: invalid strictly preceding history");
      previous = t;
    }
    for (double t : times_) {
      if (!(previous < t && t >= window_.start() && t < window_.stop()))
        throw std::invalid_argument("triggering: need distinct increasing events in [start,stop)");
      previous = t;
    }
  }
  const Window& window() const { return window_; }
  const Values& times() const { return times_; }
  const Values& past() const { return past_; }
};

struct Mode {
  double weight, scale;
};

class Kernel {
  std::vector<Mode> modes_;
  double slowest_ = 0;

public:
  // Each weight gives relative mass, not the height at lag zero.
  explicit Kernel(std::vector<Mode> modes) : modes_(std::move(modes)) {
    if (modes_.empty()) throw std::invalid_argument("triggering: empty delay law");
    long double sum = 0;
    for (const auto& m : modes_) {
      if (!(m.weight > 0 && std::isfinite(m.weight) && m.scale > 0 && std::isfinite(m.scale) &&
            std::isfinite(1 / m.scale)))
        throw std::invalid_argument("triggering: invalid kernel weight or scale");
      sum += m.weight;
      slowest_ = std::max(slowest_, m.scale);
    }
    for (auto& m : modes_)
      m.weight = detail::positive(m.weight / sum);
  }
  explicit Kernel(double scale) : Kernel(std::vector<Mode>{{1, scale}}) {}
  const std::vector<Mode>& modes() const { return modes_; }

  // Dominant real pole of the expected descendant response. Increasing
  // across zero at unit branching. Zero excitation has no response pole.
  double pole(double mass) const {
    if (!(mass > 0 && std::isfinite(mass))) throw std::invalid_argument("triggering: pole requires positive mass");
    if (mass == 1) return 0;
    if (modes_.size() == 1) return detail::finite((static_cast<long double>(mass) - 1) / slowest_);
    long double lower = (mass - 1.L) / slowest_, upper = lower;
    for (const auto& m : modes_) {
      const auto x = (mass - 1.L) / m.scale;
      lower = std::min(lower, x);
      upper = std::max(upper, x);
    }
    lower = std::max(-1.L / slowest_, lower);
    for (unsigned i = 0; i < 2200 && lower < upper; ++i) {
      const auto mid = std::midpoint(lower, upper);
      if (mid == lower || mid == upper) break;
      // Near criticality compare n-1 to n sum w s*tau/(1+s*tau)
      // without subtracting nearly equal numbers near one.
      const bool near = std::abs(mass - 1) < 0.5;
      long double score = near ? mass - 1.L : -1.L;
      for (const auto& m : modes_) {
        const auto x = m.scale * mid;
        if (1.L + x <= 0) {
          score = 1;
          break;
        }
        score += static_cast<long double>(mass) * m.weight * (near ? -x : 1.L) / (1.L + x);
      }
      if (score > 0)
        lower = mid;
      else
        upper = mid;
    }
    return detail::finite(std::midpoint(lower, upper));
  }
};

} // namespace klimax::triggering
