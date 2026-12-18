#pragma once
// Conservative discrete travel times for uniform supply during each
// input interval. Time units are arbitrary but must agree throughout.

#include <calx/special_functions/gamma.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace hydrology::response {
using Vector = std::vector<double>;

namespace detail {
inline bool positive(double x) { return x > 0 && std::isfinite(x); }
inline bool nonnegative(double x) { return x >= 0 && std::isfinite(x); }
inline double finite(double x) {
  if (!std::isfinite(x)) throw std::overflow_error("response arithmetic overflow");
  return x;
}
inline std::size_t length(std::size_t a, std::size_t b) {
  if (a == 0 || b == 0 || a - 1 > Vector{}.max_size() - b)
    throw std::invalid_argument("invalid response convolution size");
  return a - 1 + b;
}
} // namespace detail

struct Kernel {
  Vector fraction; // fraction j arrives j intervals after the source interval
  double tail = 0; // unresolved fraction arriving at or after fraction.size()
  void validate() const {
    if (fraction.empty() || !detail::nonnegative(tail)) throw std::invalid_argument("invalid response kernel");
    long double total = tail;
    for (double w : fraction) {
      if (!detail::nonnegative(w)) throw std::invalid_argument("negative or invalid response fraction");
      total += w;
    }
    if (std::abs(total - 1.L) > 1e-12L) throw std::invalid_argument("nonconservative response kernel");
  }
};

inline Kernel delay(std::size_t count, double step, double lag) {
  if (!count || !detail::positive(step) || !detail::nonnegative(lag))
    throw std::invalid_argument("invalid response translation parameters");
  Kernel k{Vector(count), 0};
  double bins = lag / step;
  if (bins >= static_cast<double>(count))
    k.tail = 1;
  else {
    auto i = static_cast<std::size_t>(bins);
    double remainder = bins - i;
    k.fraction[i] = 1 - remainder;
    if (i + 1 == count)
      k.tail = remainder;
    else
      k.fraction[i + 1] = remainder;
  }
  return k;
}

// A unit pulse spread uniformly through the first interval passes a
// delay and a gamma response. Integer shape gives the Nash cascade.
// Average the CDF over the supply interval analytically. Use the upper
// incomplete gamma at late times so a small residual remains observable.
inline Kernel cascade(std::size_t count, double step, double shape, double scale, double lag = 0) {
  using calx::special_functions::gamma_p;
  using calx::special_functions::gamma_q;
  if (!count || !detail::positive(step) || !detail::positive(shape) || !detail::positive(scale) ||
      !detail::nonnegative(lag) || !detail::positive(shape * scale) || !detail::positive(count * step))
    throw std::invalid_argument("invalid cascade parameters");
  const double mean = shape * scale;
  auto lower = [&](double t) {
    return t <= 0 ? 0. : t * gamma_p(shape, t / scale) - mean * gamma_p(shape + 1, t / scale);
  };
  auto upper = [&](double t) { return mean * gamma_q(shape + 1, t / scale) - t * gamma_q(shape, t / scale); };
  Kernel k{Vector(count), 1};
  double previous = 0, remaining = 1;
  for (std::size_t i = 0; i < count; ++i) {
    double b = (i + 1) * step - lag, a = i * step - lag;
    if (b <= 0) continue;
    bool upper_half = a >= mean;
    double probability = detail::finite(upper_half ? (upper(a) - upper(b)) / step : (lower(b) - lower(a)) / step);
    double weight = upper_half ? remaining - probability : probability - previous;
    if (weight < -2e-12 || probability < -2e-12 || probability > 1 + 2e-12)
      throw std::runtime_error("cascade bin below numerical resolution");
    k.fraction[i] = std::max(0., weight);
    probability = std::clamp(probability, 0., 1.);
    previous = upper_half ? 1 - probability : probability;
    remaining = upper_half ? probability : 1 - probability;
  }
  k.tail = remaining;
  k.validate();
  return k;
}

struct Delivery {
  Vector received;
  double after_window = 0, unresolved = 0;
};

// Input and output are interval amounts. No mass from the unspecified
// kernel tail is assigned to a particular bin, even in a long window.
inline Delivery route(const Kernel& kernel, std::span<const double> source, std::size_t window) {
  kernel.validate();
  if (!window || source.empty()) throw std::invalid_argument("empty response window or source");
  (void)detail::length(source.size(), kernel.fraction.size());
  Delivery d{Vector(window)};
  for (std::size_t i = 0; i < source.size(); ++i) {
    if (!detail::nonnegative(source[i])) throw std::invalid_argument("invalid response supply");
    d.unresolved = detail::finite(d.unresolved + source[i] * kernel.tail);
    for (std::size_t j = 0; j < kernel.fraction.size(); ++j) {
      auto& dest = i + j < window ? d.received[i + j] : d.after_window;
      dest = detail::finite(dest + source[i] * kernel.fraction[j]);
    }
  }
  return d;
}
inline Delivery route(const Kernel& kernel, std::span<const double> source) {
  return route(kernel, source, detail::length(source.size(), kernel.fraction.size()));
}

struct Gradient {
  Vector source, fraction;
};

// Pull back a scalar objective on received amounts only. On the unit
// simplex use fraction[j]-fraction[k] for shifting mass from k to j.
inline Gradient pullback(const Kernel& kernel, std::span<const double> source, std::span<const double> score) {
  kernel.validate();
  if (source.empty() || score.empty()) throw std::invalid_argument("empty response gradient");
  Gradient g{Vector(source.size()), Vector(kernel.fraction.size())};
  for (double v : score)
    if (!std::isfinite(v)) throw std::invalid_argument("invalid response score");
  for (std::size_t i = 0; i < source.size(); ++i) {
    if (!detail::nonnegative(source[i])) throw std::invalid_argument("invalid response supply");
    if (i >= score.size()) continue;
    for (std::size_t j = 0; j < std::min(kernel.fraction.size(), score.size() - i); ++j) {
      g.source[i] = detail::finite(g.source[i] + score[i + j] * kernel.fraction[j]);
      g.fraction[j] = detail::finite(g.fraction[j] + score[i + j] * source[i]);
    }
  }
  return g;
}
} // namespace hydrology::response
