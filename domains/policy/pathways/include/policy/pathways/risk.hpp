// Conditional upper-tail loss under a total-variation neighborhood of
// a finite law. Only events with positive nominal support are possible.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <span>
#include <stdexcept>
#include <vector>

namespace policy::pathways {
using Values = std::vector<double>;

struct Risk {
  double radius = 0;   // TV distance, half the L1 norm
  double fraction = 1; // mass of the upper tail
  double mix = 0;      // blend of stressed mean (0) and stressed expected shortfall (1)
};

struct Conditional {
  double value = 0;
  Values adverse; // maximizing law inside the TV ball
  Values tail;    // unit-sum weights on the worst fraction of that law
  Values weights; // (1-mix)*adverse + mix*tail
};

namespace detail {
inline void require(bool ok, const char* why) {
  if (!ok) throw std::invalid_argument(why);
}
inline double number(long double x) {
  if (!std::isfinite(x) || std::abs(x) > std::numeric_limits<double>::max())
    throw std::overflow_error("pathways numerical range exceeded");
  return static_cast<double>(x);
}
inline void unit(double x) { require(x >= 0 && x <= 1, "probability or risk parameter outside [0,1]"); }
inline void check(Risk r) {
  unit(r.radius);
  unit(r.fraction);
  unit(r.mix);
  require(r.fraction > 0, "positive upper-tail mass required");
}
inline Values probabilities(std::span<const double> p) {
  require(!p.empty(), "missing probability law");
  long double sum = 0;
  for (double x : p) {
    unit(x);
    sum += x;
  }
  require(std::abs(sum - 1) <= 1e-10L, "probabilities must sum to one");
  Values a;
  for (double x : p)
    a.push_back(static_cast<double>(x / sum));
  return a;
}
inline double dot(std::span<const double> p, std::span<const double> y) {
  long double sum = 0;
  for (std::size_t j = 0; j < p.size(); ++j)
    sum += static_cast<long double>(p[j]) * y[j];
  return number(sum);
}
} // namespace detail

// Move probability from the cheapest outcomes to the worst supported
// outcome. The resulting law maximizes every upper level-set probability
// simultaneously, hence both the mean and the top-fraction average.
inline Conditional conditional(std::span<const double> p, std::span<const double> loss, Risk r = {}) {
  detail::check(r);
  detail::require(p.size() == loss.size(), "one loss per outcome");
  for (double x : loss)
    detail::require(std::isfinite(x), "nonfinite loss");
  Conditional out;
  out.adverse = detail::probabilities(p);
  std::vector<std::size_t> index;
  for (std::size_t i = 0; i < p.size(); ++i)
    if (p[i] > 0) index.push_back(i);
  std::stable_sort(index.begin(), index.end(), [&](auto i, auto j) { return loss[i] < loss[j]; });
  const auto last = index.back();
  // A tiny probability on a large negative loss can matter even when
  // the law's largest probability rounds to one. Avoid subtracting it
  // from one to determine the available mass.
  long double left = r.radius;
  for (auto i : index) {
    if (left <= 0 || loss[i] == loss[last]) break;
    const double shift = std::min(static_cast<double>(left), out.adverse[i]);
    out.adverse[i] -= shift;
    out.adverse[last] += shift;
    left -= shift;
  }
  if (r.radius == 1) {
    out.adverse.assign(p.size(), 0);
    out.adverse[last] = 1;
  } else {
    out.adverse[last] = std::min(1., out.adverse[last]);
  }
  if (r.fraction == 1) {
    out.tail = out.adverse;
  } else {
    out.tail.assign(p.size(), 0);
    long double remaining = r.fraction;
    for (auto it = index.rbegin(); it != index.rend() && remaining > 0; ++it) {
      const auto i = *it;
      const long double use = std::min<long double>(remaining, out.adverse[i]);
      out.tail[i] = static_cast<double>(use / r.fraction);
      remaining -= use;
    }
  }
  out.weights.resize(p.size());
  for (std::size_t j = 0; j < p.size(); ++j)
    out.weights[j] = std::lerp(out.adverse[j], out.tail[j], r.mix);
  out.value = detail::dot(out.weights, loss);
  return out;
}
} // namespace policy::pathways
