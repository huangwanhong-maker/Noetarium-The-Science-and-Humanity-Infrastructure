// Finite-resolution mass channels and statistical separation of two known source profiles.
#pragma once

#include <chemistry/isotopes/patterns.hpp>

#include <numeric>
#include <optional>

namespace chemistry::isotopes {

enum class Resolution { constant, orbitrap };
struct Instrument {
  double resolving_power; // m/z divided by FWHM at reference_mz
  double reference_mz = 200;
  Resolution law = Resolution::constant;
  double offset_ppm = 0; // common mass-axis calibration
};

inline double fwhm(const Instrument& instrument, double x) {
  if (!detail::positive(instrument.resolving_power) || !detail::positive(instrument.reference_mz) || !detail::positive(x))
    throw std::invalid_argument("isotopes: invalid resolution, reference or m/z");
  const double width = x / instrument.resolving_power *
                       (instrument.law == Resolution::constant ? 1. : std::sqrt(x / instrument.reference_mz));
  if (!detail::positive(width)) throw std::range_error("isotopes: unrepresentable linewidth");
  return width;
}

struct Profile {
  std::vector<double> probabilities; // absolute, integrated over adjacent channels
  double captured;
  double outside; // modeled tails and lines beyond the detector
  double omitted; // omitted configurations from enumeration
};

namespace detail {
// Evaluate the tail on its own side. erf differences protect narrow bins near zero.
inline double gaussian_bin(double a, double b) {
  if (a > .5) return .5 * (std::erfc(a) - std::erfc(b));
  if (b < -.5) return .5 * (std::erfc(-b) - std::erfc(-a));
  return .5 * (std::erf(b) - std::erf(a));
}
} // namespace detail

inline Profile observe(const FinePattern& pattern, std::span<const double> edges, const Instrument& instrument) {
  if (edges.size() < 2 || pattern.peaks.empty() || !detail::nonnegative(pattern.retained) || pattern.retained > 1 ||
      !std::isfinite(instrument.offset_ppm) || instrument.offset_ppm <= -1e6)
    throw std::invalid_argument("isotopes: invalid detector or fine pattern");
  for (std::size_t j = 0; j < edges.size(); ++j)
    if (!detail::nonnegative(edges[j]) || (j && edges[j] <= edges[j - 1]))
      throw std::invalid_argument("isotopes: detector edges must be nonnegative and strictly increasing");
  std::vector<long double> bin(edges.size() - 1);
  long double included = 0;
  for (const auto& peak : pattern.peaks) {
    if (!detail::nonnegative(peak.probability) || peak.probability > 1)
      throw std::invalid_argument("isotopes: invalid peak probability");
    const double x = detail::finite(mz(peak.mass, pattern.charge) * (1 + instrument.offset_ppm * 1e-6));
    // exp[-4 ln 2 ((m-x)/FWHM)^2] gives (m-x)/(sqrt(2)*sigma).
    const double scale = 2 * std::sqrt(std::log(2.)) / fwhm(instrument, x);
    if (!detail::positive(scale)) throw std::range_error("isotopes: unrepresentable response scale");
    included += peak.probability;
    double a = (edges[0] - x) * scale;
    for (std::size_t j = 0; j < bin.size(); ++j) {
      const double b = (edges[j + 1] - x) * scale;
      bin[j] += static_cast<long double>(peak.probability) * detail::gaussian_bin(a, b);
      a = b;
    }
  }
  if (std::abs(included - pattern.retained) > 1.e-10L)
    throw std::invalid_argument("isotopes: inconsistent retained probability");
  Profile out{{}, 0, 0, 1 - pattern.retained};
  out.probabilities.assign(bin.begin(), bin.end());
  out.captured = detail::finite(std::accumulate(bin.begin(), bin.end(), 0.L));
  out.outside = std::max(0., pattern.retained - out.captured);
  return out;
}

enum class MixtureStatus { interior, first_only, second_only, same_shape, flat_likelihood };

struct Mixture {
  MixtureStatus status;
  std::optional<double> second;         // second source fraction before detection
  std::optional<double> detected;       // fraction among captured ions
  double lower = 0, upper = 1;          // profile interval on the original fraction
  double total_variation = 0;           // separation of normalized detected shapes
  std::optional<double> standard_error; // local information, interior fits only
};

// Known, possibly unequal, nonnegative responses per incoming source ion. Conditional on the total
// detected count, the log likelihood is concave in the fraction *among detected ions*.
inline Mixture mixture(std::span<const double> first, std::span<const double> second,
                       std::span<const std::uint64_t> counts, double deviance = 3.841458820694124) {
  if (first.empty() || first.size() != second.size() || counts.size() != first.size() || !detail::positive(deviance))
    throw std::invalid_argument("isotopes: incompatible mixture rows or likelihood threshold");
  long double a = 0, b = 0, n = 0;
  for (std::size_t i = 0; i < first.size(); ++i) {
    if (!detail::nonnegative(first[i]) || !detail::nonnegative(second[i]))
      throw std::invalid_argument("isotopes: invalid channel sensitivity");
    if (counts[i] > 0 && first[i] == 0 && second[i] == 0)
      throw std::invalid_argument("isotopes: observed counts outside both response supports");
    a += first[i];
    b += second[i];
    n += counts[i];
  }
  if (!(a > 0 && b > 0 && n > 0 && std::isfinite(a) && std::isfinite(b)))
    throw std::invalid_argument("isotopes: zero counts or unavailable source");
  std::vector<long double> p(first.size()), q(first.size());
  long double tv = 0, used = 0, difference = 0;
  for (std::size_t i = 0; i < p.size(); ++i) {
    p[i] = first[i] / a;
    q[i] = second[i] / b;
    tv += std::abs(p[i] - q[i]) / 2;
    if (p[i] + q[i] > 0) {
      const long double relative = std::abs(p[i] - q[i]) / (p[i] + q[i]);
      difference = std::max(difference, relative);
      if (counts[i]) used = std::max(used, relative);
    }
  }
  constexpr long double tol = 32 * std::numeric_limits<double>::epsilon();
  Mixture out{MixtureStatus::interior, {}, {}, 0, 1, static_cast<double>(tv), {}};
  if (used <= tol) {
    out.status = difference <= tol ? MixtureStatus::same_shape : MixtureStatus::flat_likelihood;
    return out;
  }
  const auto density = [&](std::size_t i, long double eta) { return (1 - eta) * p[i] + eta * q[i]; };
  const auto source = [&](long double eta) { return detail::finite(eta * a / ((1 - eta) * b + eta * a)); };
  const auto score = [&](long double eta) {
    long double sum = 0;
    for (std::size_t i = 0; i < p.size(); ++i)
      if (counts[i]) {
        const long double v = density(i, eta);
        if (v == 0) return std::copysign(std::numeric_limits<long double>::infinity(), q[i] - p[i]);
        sum += counts[i] * (q[i] - p[i]) / v;
      }
    return sum;
  };
  const auto root = [](long double lo, long double hi, auto move_low) {
    for (int it = 0; it < 128; ++it) {
      const long double m = std::midpoint(lo, hi);
      if (m == lo || m == hi) break;
      if (move_low(m))
        lo = m;
      else
        hi = m;
    }
    return std::midpoint(lo, hi);
  };
  long double best = 0;
  if (score(0) <= 0)
    out.status = MixtureStatus::first_only;
  else if (score(1) >= 0) {
    best = 1;
    out.status = MixtureStatus::second_only;
  } else
    best = root(0, 1, [&](auto t) { return score(t) > 0; });
  out.detected = detail::finite(best);
  out.second = source(best);
  const auto loss = [&](long double eta) {
    long double sum = 0;
    for (std::size_t i = 0; i < p.size(); ++i)
      if (counts[i]) {
        const long double v = density(i, eta);
        if (v == 0) return std::numeric_limits<long double>::infinity();
        const long double base = density(i, best);
        const long double relative = (base - v) / v;
        sum += counts[i] * (std::abs(relative) < .5L ? std::log1p(relative) : std::log(base) - std::log(v));
      }
    return 2 * sum;
  };
  if (loss(0) > deviance) out.lower = source(root(0, best, [&](auto t) { return loss(t) > deviance; }));
  if (loss(1) > deviance) out.upper = source(root(best, 1, [&](auto t) { return loss(t) < deviance; }));
  if (out.status == MixtureStatus::interior) {
    long double information = 0;
    for (std::size_t i = 0; i < p.size(); ++i) {
      const long double d = q[i] - p[i], mean = density(i, best);
      if (mean > 0) information += d * d / mean;
    }
    const long double denom = (1 - best) * b + best * a;
    out.standard_error = detail::finite((a / denom) * (b / denom) / std::sqrt(n * information));
  }
  return out;
}
} // namespace chemistry::isotopes
