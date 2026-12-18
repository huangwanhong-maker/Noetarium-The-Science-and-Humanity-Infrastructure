// Source and control counts with an unknown background in each channel.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <span>
#include <stdexcept>
#include <vector>

namespace astronomy::high_energy {
using Vector = std::vector<double>;

struct Counts {
  std::uint32_t on, off;
  double alpha; // ratio of expected background in ON to that in OFF
  void validate() const {
    if (!(alpha > 0 && std::isfinite(alpha))) throw std::invalid_argument("invalid exposure ratio");
  }
};
struct Profile {
  double background;       // expected OFF counts
  double deviance;         // twice log likelihood drop from saturated counts
  double slope, curvature; // derivatives of half the deviance versus expected signal
};

namespace detail {
inline void nonnegative(double x) {
  if (!(x >= 0 && std::isfinite(x))) throw std::invalid_argument("invalid source prediction");
}
inline double checked(long double x) {
  if (!std::isfinite(static_cast<double>(x))) throw std::overflow_error("nonfinite count calculation");
  return static_cast<double>(x);
}
inline long double drop(long double n, long double mu) {
  if (n == 0) return mu;
  const auto r = (mu - n) / n;
  if (std::abs(r) < 1e-4L) return n * r * r * (.5L - r * (1.L / 3 - r * (.25L - r * .2L)));
  return mu - n + n * std::log(n / mu);
}
inline long double log_add(long double x, long double y) {
  if (x < y) std::swap(x, y);
  return std::isinf(x) ? x : x + std::log1p(std::exp(y - x));
}
} // namespace detail

inline Profile profile(Counts data, double signal) {
  data.validate();
  detail::nonnegative(signal);
  const long double n = data.on, m = data.off, a = data.alpha, s = signal;
  const auto v = a * (n + m) - (1 + a) * s;
  const auto disc = std::hypot(v, 2 * std::sqrt(a * (1 + a) * m * s));
  // Conjugate form when extracting a small root. With OFF=0 the
  // background may equal zero even with a positive source count.
  const auto b = v < 0 ? 2 * m * s / (disc - v) : (disc + v) / (2 * a * (1 + a));
  const auto mu = s + a * b;
  const auto h = n ? n / (mu * mu) : 0.L;
  const auto second = m ? h * m / (m + a * a * h * b * b) : (b > 0 ? 0.L : h);
  return {detail::checked(b), detail::checked(2 * (detail::drop(n, mu) + detail::drop(m, b))),
          detail::checked(n ? 1 - n / mu : 1), detail::checked(second)};
}

inline double signed_excess(Counts data) {
  const auto null = profile(data, 0.);
  return std::copysign(std::sqrt(null.deviance), data.on - data.alpha * data.off);
}

// Conditional log probability of ON given OFF, for an independent
// Gamma(shape,rate) prior on the expected OFF counts. Evaluate the
// convolution of a Poisson signal and a negative-binomial background.
inline double predictive(Counts data, double signal, double shape, double rate) {
  data.validate();
  detail::nonnegative(signal);
  if (!(shape > 0 && rate > 0 && std::isfinite(shape) && std::isfinite(rate)))
    throw std::invalid_argument("proper positive background prior required");
  const long double r = static_cast<long double>(data.off) + shape;
  const long double scale = 1.L + rate, alpha = data.alpha;
  const long double logq = -std::log1p(scale / alpha);
  const long double logp = -std::log1p(alpha / scale);
  auto term = r * logp;
  // Start with zero signal events and all n background events.
  for (std::uint64_t i = 0; i < data.on; ++i)
    term += logq + std::log((r + i) / (i + 1));
  if (signal == 0) return detail::checked(term);
  term -= signal;
  long double sum = term;
  const auto ln = std::log(static_cast<long double>(signal));
  for (std::uint64_t k = 1; k <= data.on; ++k) {
    const long double b = data.on - k;
    term += ln - std::log(static_cast<long double>(k)) + std::log((b + 1) / (r + b)) - logq;
    sum = detail::log_add(sum, term);
  }
  return detail::checked(sum);
}

struct Amplitude {
  double estimate, lower, upper, deviance, null_deviance;
};

// A fixed nonnegative source template scaled by a single amplitude.
// The profiled Poisson objective is convex, including zero-count bins.
inline Amplitude amplitude(std::span<const Counts> obs, std::span<const double> source, double rise) {
  if (obs.empty() || obs.size() != source.size() || !(rise > 0 && std::isfinite(rise)))
    throw std::invalid_argument("invalid profile interval");
  double sum = 0, total = 0;
  for (std::size_t i = 0; i < obs.size(); ++i) {
    detail::nonnegative(source[i]);
    sum += source[i];
    total += obs[i].on;
  }
  if (!(sum > 0 && std::isfinite(sum))) throw std::invalid_argument("missing exposure");
  auto value = [&](double x, bool score = false) {
    long double out = 0;
    for (std::size_t i = 0; i < obs.size(); ++i) {
      auto v = profile(obs[i], x * source[i]);
      out += score ? v.slope * source[i] : v.deviance;
    }
    return detail::checked(out);
  };
  auto bisect = [](double low, double high, auto below) {
    for (int j = 0; j < 90; ++j) {
      double mid = low + .5 * (high - low);
      if (below(mid))
        low = mid;
      else
        high = mid;
    }
    return low + .5 * (high - low);
  };
  auto end = detail::checked((1.L + total + rise) / sum);
  if (end == 0) throw std::overflow_error("profile resolution");
  double best = value(0, true) >= 0 ? 0. : bisect(0, end, [&](double x) { return value(x, true) < 0; });
  const auto at_min = value(best), null = value(0);
  auto under = [&](double x) { return value(x) - at_min < rise; };
  while (under(end))
    end = detail::checked(2.L * end);
  double low = null - at_min <= rise ? 0. : bisect(0, best, [&](double x) { return !under(x); });
  return {best, low, bisect(best, end, under), at_min, null};
}
} // namespace astronomy::high_energy
