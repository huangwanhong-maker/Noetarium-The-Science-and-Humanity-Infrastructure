// Aggregated gamma-Poisson counts with optional finer calibration splits.
#pragma once

#include <calx/special_functions/gamma.hpp>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace geography::disaggregation {

using Vector = std::vector<double>;
using Count = std::int64_t;

struct Parameters {
  Vector rates;                   // per unit of each additive exposure
  double precision;               // source negative-binomial shape per expected count
  std::optional<double> within{}; // optional separate allocation precision
  double allocation_precision() const { return within.value_or(precision); }
};

struct Observation {
  Vector exposure;
  Count total;
};

struct Record {
  Observation source;
  std::vector<Observation> children{}; // optional complete finer partition
};

namespace detail {
inline constexpr Count max_exact = (Count{1} << 53) - 1;
inline constexpr double impossible = -std::numeric_limits<double>::infinity();
inline bool positive(double x) { return x > 0 && std::isfinite(x); }
inline void check_count(Count n) {
  if (n < 0 || n > max_exact) throw std::invalid_argument("disaggregation: count outside the exact nonnegative range");
}
inline void add(Count& sum, Count value) {
  if (value < 0 || value > max_exact - sum) throw std::overflow_error("disaggregation: count overflow");
  sum += value;
}

inline bool check(std::span<const double> x, std::size_t d) {
  if (!d || x.size() != d) throw std::invalid_argument("disaggregation: inconsistent exposure dimension");
  bool available = false;
  for (double v : x) {
    if (!(v >= 0 && std::isfinite(v))) throw std::invalid_argument("disaggregation: invalid exposure");
    available = available || v > 0;
  }
  return available;
}

inline void check(const Parameters& p, std::size_t d) {
  if (!d || p.rates.size() != d || !std::all_of(p.rates.begin(), p.rates.end(), positive) || !positive(p.precision) ||
      !positive(p.allocation_precision()))
    throw std::invalid_argument("disaggregation: expected finite positive rates and precisions");
}

inline void check(const Observation& obs, std::size_t d) {
  check_count(obs.total);
  if (!check(obs.exposure, d) && obs.total)
    throw std::invalid_argument("disaggregation: positive count with no supporting exposure");
}

inline void closure(std::span<const double> expected, std::span<const long double> actual) {
  for (std::size_t j = 0; j < expected.size(); ++j)
    if (!std::isfinite(actual[j]) || std::abs(expected[j] - actual[j]) > 1.e-10L * expected[j])
      throw std::invalid_argument("disaggregation: parts do not close the source exposure ledger");
}

inline void validate(const Record& r, std::size_t d) {
  check(r.source, d);
  if (r.children.empty()) return;
  Count count = 0;
  std::vector<long double> totals(d);
  for (const auto& child : r.children) {
    check(child, d);
    add(count, child.total);
    for (std::size_t j = 0; j < d; ++j)
      totals[j] += child.exposure[j];
  }
  if (count != r.source.total) throw std::invalid_argument("disaggregation: child counts must sum to the source count");
  closure(r.source.exposure, totals);
}

inline double mean(std::span<const double> x, const Parameters& p) {
  return std::inner_product(x.begin(), x.end(), p.rates.begin(), 0.);
}

inline double stirling_remainder(double x) {
  const double z = 1 / (x * x);
  return (1. / 12 + z * (-1. / 360 + z * (1. / 1260 + z * (-1. / 1680 + z / 1188)))) / x;
}

// log Gamma(shape+n) - log Gamma(shape). Avoid subtracting nearly
// equal log-gammas when the prior shape dwarfs the observed count.
inline double log_rising(double shape, Count n) {
  if (!n) return 0;
  if (!positive(shape)) return impossible;
  if (shape < 16) {
    using calx::special_functions::log_gamma;
    const double base = shape < .5 ? log_gamma(1 + shape) - std::log(shape) : log_gamma(shape);
    return log_gamma(shape + n) - base;
  }
  return n * std::log(shape) + (shape + n - .5) * std::log1p(n / shape) - n +
         (stirling_remainder(shape + n) - stirling_remainder(shape));
}

inline double log_factorial(Count n) { return n < 2 ? 0 : calx::special_functions::log_gamma(static_cast<double>(n) + 1); }

inline double log_nb(Count n, double mu, double precision) {
  if (mu == 0) return n == 0 ? 0 : impossible;
  const double shape = mu * precision;
  if (!positive(shape)) return impossible;
  const double loss = precision >= 1 ? std::log1p(1 / precision) : std::log1p(precision) - std::log(precision);
  return log_rising(shape, n) - log_factorial(n) - shape * loss - n * std::log1p(precision);
}

// Conditional Dirichlet-multinomial log mass of a complete partition.
// Zero-exposure children are structural zeros and are omitted.
inline double log_split(const Record& r, const Parameters& p) {
  if (r.children.empty() || r.source.total == 0) return 0;
  double constant = log_factorial(r.source.total), shape = 0;
  for (const auto& child : r.children) {
    const double a = p.allocation_precision() * mean(child.exposure, p);
    shape += a;
    if (!child.total) continue;
    if (!positive(a)) return impossible;
    constant += log_rising(a, child.total) - log_factorial(child.total);
  }
  return positive(shape) ? constant - log_rising(shape, r.source.total) : impossible;
}

inline double log_mass(const Record& r, const Parameters& p) {
  const double aggregate = log_nb(r.source.total, mean(r.source.exposure, p), p.precision);
  if (!std::isfinite(aggregate)) return impossible;
  return aggregate + log_split(r, p);
}
} // namespace detail

inline double log_count_probability(Count n, double mean, double precision) {
  detail::check_count(n);
  if (!(mean >= 0 && std::isfinite(mean) && detail::positive(precision)))
    throw std::invalid_argument("disaggregation: invalid negative-binomial mean or precision");
  return detail::log_nb(n, mean, precision);
}

inline double log_probability(const Record& r, const Parameters& p) {
  detail::check(p, p.rates.size());
  detail::validate(r, p.rates.size());
  return detail::log_mass(r, p);
}

inline double log_split_probability(const Record& r, const Parameters& p) {
  detail::check(p, p.rates.size());
  detail::validate(r, p.rates.size());
  if (r.children.empty()) throw std::invalid_argument("disaggregation: no finer partition");
  return detail::log_split(r, p);
}

struct Draw {
  Parameters parameters;
  double weight = 1;
};

// A posterior sample, a quadrature rule or a user-supplied weighted
// collection of parameter states. Weights are normalized on construction.
class Ensemble {
  std::vector<Draw> draws_;
  Vector cdf_;

public:
  explicit Ensemble(std::vector<Draw> draws) : draws_(std::move(draws)) {
    if (draws_.empty()) throw std::invalid_argument("disaggregation: empty ensemble");
    long double sum = 0;
    for (const auto& d : draws_) {
      detail::check(d.parameters, dimension());
      if (!(std::isfinite(d.weight) && d.weight >= 0)) throw std::invalid_argument("disaggregation: invalid weight");
      sum += d.weight;
    }
    if (!(sum > 0 && std::isfinite(sum))) throw std::invalid_argument("disaggregation: invalid total weight");
    long double cumulative = 0;
    for (auto& d : draws_) {
      cumulative += d.weight;
      cdf_.push_back(static_cast<double>(cumulative / sum));
      d.weight = static_cast<double>(d.weight / sum);
    }
    cdf_.back() = 1;
  }

  explicit Ensemble(Parameters fixed) : Ensemble(std::vector<Draw>{{std::move(fixed)}}) {}
  std::size_t dimension() const { return draws_.front().parameters.rates.size(); }
  const std::vector<Draw>& draws() const { return draws_; }
  const Parameters& quantile(double u) const {
    if (!(u >= 0 && u < 1)) throw std::invalid_argument("disaggregation: probability outside [0,1)");
    return draws_[std::upper_bound(cdf_.begin(), cdf_.end(), u) - cdf_.begin()].parameters;
  }
  // Measures weight concentration only. Autocorrelation requires the
  // separate chain diagnostics from the sampler.
  double weight_ess() const {
    double squares = 0;
    for (const auto& d : draws_)
      squares += d.weight * d.weight;
    return 1 / squares;
  }
};

struct Update {
  Ensemble posterior;
  double log_predictive;
};

// Update with fresh independent source records. This also yields their
// joint log predictive mass given the original ensemble.
inline Update condition(const Ensemble& old, std::span<const Record> records) {
  if (records.empty()) throw std::invalid_argument("disaggregation: empty update");
  for (const auto& r : records)
    detail::validate(r, old.dimension());
  auto draws = old.draws();
  double peak = detail::impossible;
  for (auto& d : draws) {
    double score = d.weight == 0 ? detail::impossible : std::log(d.weight);
    for (const auto& r : records)
      score += detail::log_mass(r, d.parameters);
    peak = std::max(peak, score);
    d.weight = score;
  }
  if (!std::isfinite(peak)) throw std::domain_error("disaggregation: no supported posterior state");
  double sum = 0;
  for (auto& d : draws) {
    d.weight = std::exp(d.weight - peak);
    sum += d.weight;
  }
  return {Ensemble(std::move(draws)), peak + std::log(sum)};
}

} // namespace geography::disaggregation
