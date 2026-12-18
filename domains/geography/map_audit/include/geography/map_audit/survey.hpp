// Finite-population estimation on a common set of pixels at two dates.
// Sampling strata need not be the mapped classes or reporting domains.
#pragma once
#include <calx/linalg/dense.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <set>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace geography::map_audit {
using Vector = std::vector<double>;
using Matrix = calx::linalg::Matrix;

struct Transition {
  std::size_t before, after;
  bool operator==(const Transition&) const = default;
};
struct Label {
  Transition pair;
  double probability; // optional model, use 1 for primary and 0 for other possibilities without one
};
struct Pixel {
  std::uint64_t id;
  Transition map;
  std::vector<Label> labels;                      // primary first, each candidate is a coherent two-date interpretation
  std::optional<Transition> audit = std::nullopt; // higher-quality interpretation in the random subsample
};
struct Stratum {
  std::uint64_t population;
  double pixel_area;
  std::vector<Pixel> sample;
};

namespace detail {
inline double finite(double v) {
  if (!std::isfinite(v)) throw std::range_error("map_audit: nonfinite arithmetic");
  return v;
}
inline std::size_t square(std::size_t n) {
  if (!n || n > Vector().max_size() / n) throw std::length_error("map_audit: invalid dense dimension");
  return n * n;
}
inline double area(const Stratum& s) { return finite(s.pixel_area * s.population); }
} // namespace detail

class Survey {
  std::size_t classes_;
  std::vector<Stratum> strata_;
  double area_;

public:
  Survey(std::size_t classes, std::vector<Stratum> strata) : classes_(classes), strata_(std::move(strata)) {
    if (!classes || strata_.empty()) throw std::invalid_argument("map_audit: empty frame or legend");
    auto check = [&](Transition x) {
      if (x.before >= classes || x.after >= classes) throw std::invalid_argument("map_audit: class outside legend");
    };
    long double total = 0;
    std::set<std::uint64_t> ids;
    for (auto& s : strata_) {
      const auto n = s.sample.size();
      if (!(s.pixel_area > 0 && std::isfinite(s.pixel_area)) || !s.population || n > s.population ||
          (n < 2 && n != s.population))
        throw std::invalid_argument("map_audit: invalid area or inadequate stratum sample");
      total += detail::area(s);
      for (auto& p : s.sample) {
        if (!ids.insert(p.id).second) throw std::invalid_argument("map_audit: repeated pixel ID");
        check(p.map);
        if (p.audit) check(*p.audit);
        long double sum = 0;
        for (auto label : p.labels) {
          check(label.pair);
          if (!(label.probability >= 0 && label.probability <= 1))
            throw std::invalid_argument("map_audit: invalid label probability");
          sum += label.probability;
        }
        if (std::abs(sum - 1) > 32 * std::numeric_limits<double>::epsilon())
          throw std::invalid_argument("map_audit: labels must have unit total probability");
        for (auto& x : p.labels)
          x.probability = double(x.probability / sum);
      }
    }
    area_ = detail::finite(double(total));
  }
  double area() const { return area_; }
  std::size_t classes() const { return classes_; }
  const std::vector<Stratum>& strata() const { return strata_; }
};

enum class Method {
  primary, // first supplied transition is the fixed reference
  model,   // calibrated conditional law over the candidate pairs
  audited  // nested random sample with a second reference
};

struct Estimate {
  double value = 0;
  double sampling = 0, review = 0, prediction = 0; // variance contributions
  double variance() const { return detail::finite(sampling + review + prediction); }
  double se() const { return std::sqrt(variance()); }
};

struct Ratio {
  Estimate numerator, denominator;
  std::optional<Estimate> result; // empty at a nonpositive estimated denominator
};

namespace detail {
inline double dot(std::span<const double> x, std::span<const double> a) {
  if (a.size() != x.size()) throw std::invalid_argument("map_audit: wrong contrast length");
  long double s = 0;
  for (std::size_t j = 0; j < x.size(); ++j)
    s += static_cast<long double>(x[j]) * a[j];
  return finite(double(s));
}
inline double quadratic(const Matrix& a, std::span<const double> v) {
  if (v.size() != a.n) throw std::invalid_argument("map_audit: covariance dimension mismatch");
  long double s = 0, scale = 0;
  for (std::size_t j = 0; j < a.n; ++j)
    for (std::size_t k = 0; k < a.n; ++k) {
      const auto term = static_cast<long double>(v[j]) * v[k] * a(j, k);
      s += term;
      scale += std::abs(term);
    }
  if (s < -128 * std::numeric_limits<double>::epsilon() * scale)
    throw std::domain_error("map_audit: negative variance beyond roundoff");
  return std::max(0., finite(double(s)));
}
} // namespace detail

struct Joint {
  Vector totals;
  Matrix sampling, review, prediction;
  Matrix covariance() const {
    Matrix m = sampling + review + prediction;
    for (double x : m.a)
      detail::finite(x);
    return m;
  }
  Estimate contrast(std::span<const double> c) const {
    return {detail::dot(totals, c), detail::quadratic(sampling, c), detail::quadratic(review, c),
            detail::quadratic(prediction, c)};
  }
  Ratio ratio(std::span<const double> a, std::span<const double> b) const {
    Ratio r{contrast(a), contrast(b), {}};
    const auto d = r.denominator.value;
    if (!(d > 0)) return r;
    const auto p = detail::finite(r.numerator.value / d);
    Vector gradient(totals.size());
    for (std::size_t j = 0; j < gradient.size(); ++j)
      gradient[j] = detail::finite(std::fma(-p, b[j], a[j]) / d);
    // The variance uses the gradient, the point estimate uses the ratio.
    r.result = Estimate{p, detail::quadratic(sampling, gradient), detail::quadratic(review, gradient),
                        detail::quadratic(prediction, gradient)};
    return r;
  }
};

namespace detail {
// Multivariate Welford update. Keep only the lower triangle while
// accumulating, then mirror exactly for conservation contrasts.
struct Moments {
  std::size_t count = 0;
  std::vector<long double> mean, scatter, delta;
  explicit Moments(std::size_t d) : mean(d), scatter(square(d)), delta(d) {}
  void add(std::span<const double> values) {
    ++count;
    const auto d = mean.size();
    const long double scale = static_cast<long double>(count - 1) / count;
    for (std::size_t j = 0; j < d; ++j) {
      delta[j] = values[j] - mean[j];
      mean[j] += delta[j] / count;
      if (!delta[j]) continue;
      for (std::size_t k = 0; k <= j; ++k)
        scatter[j * d + k] += scale * delta[j] * delta[k];
    }
  }
  // The m observed outcomes here need not have the same size as the
  // first phase. The sample covariance always has divisor m - 1.
  void contribute(Matrix& a, long double coefficient) const {
    if (!coefficient) return;
    if (count < 2) throw std::invalid_argument("map_audit: covariance requires two measured units");
    coefficient /= count - 1;
    for (std::size_t j = 0; j < a.n; ++j)
      for (std::size_t k = 0; k <= j; ++k)
        a(j, k) = a(k, j) = finite(double(a(j, k) + coefficient * scatter[j * a.n + k]));
  }
};

inline long double factor(std::uint64_t population, std::size_t sample, double area) {
  if (population == sample) return 0;
  return static_cast<long double>(area) * area * ((population - sample) / static_cast<long double>(population)) / sample;
}
} // namespace detail

// score(mapped pair, reference pair, zeroed output span) writes values
// per unit area. The reported vector and covariance use area totals.
template <class F> Joint estimate(const Survey& design, std::size_t d, F score, Method method = Method::primary) {
  detail::square(d);
  if (method != Method::primary && method != Method::model && method != Method::audited)
    throw std::invalid_argument("map_audit: unsupported estimator");
  Joint result{Vector(d), Matrix(d), Matrix(d), Matrix(d)};
  std::vector<long double> total(d);
  Vector y(d), aux(d), residual(d);
  for (const auto& s : design.strata()) {
    const auto n = s.sample.size();
    const auto area = detail::area(s);
    detail::Moments reference(d), correction(d);
    std::vector<long double> labels(detail::square(d)), sum_aux(d);
    for (const auto& p : s.sample) {
      auto evaluate = [&](Transition label) {
        std::fill(y.begin(), y.end(), 0.);
        score(p.map, label, std::span<double>(y));
        for (double v : y)
          detail::finite(v);
      };
      if (method == Method::primary) {
        evaluate(p.labels.front().pair);
        reference.add(y);
        continue;
      }
      std::fill(aux.begin(), aux.end(), 0.);
      for (const auto& c : p.labels)
        if (c.probability) {
          evaluate(c.pair);
          for (std::size_t j = 0; j < d; ++j)
            aux[j] = detail::finite(std::fma(c.probability, y[j], aux[j]));
        }
      if (method == Method::model) {
        reference.add(aux);
        if (p.labels.size() > 1)
          for (const auto& c : p.labels)
            if (c.probability) {
              evaluate(c.pair);
              for (std::size_t j = 0; j < d; ++j) {
                const auto diff = static_cast<long double>(y[j]) - aux[j];
                if (!diff) continue;
                for (std::size_t k = 0; k <= j; ++k)
                  labels[j * d + k] += c.probability * diff * (static_cast<long double>(y[k]) - aux[k]);
              }
            }
      } else {
        for (std::size_t j = 0; j < d; ++j)
          sum_aux[j] += aux[j];
        if (!p.audit) continue;
        evaluate(*p.audit);
        reference.add(y);
        for (std::size_t j = 0; j < d; ++j)
          residual[j] = detail::finite(y[j] - aux[j]);
        correction.add(residual);
      }
    }

    if (method == Method::audited) {
      const auto m = reference.count;
      if (!m || (m < 2 && m != s.population))
        throw std::invalid_argument("map_audit: inadequate random audit per stratum");
      for (std::size_t j = 0; j < d; ++j)
        total[j] += area * (m == n ? reference.mean[j] : sum_aux[j] / n + correction.mean[j]);
      correction.contribute(result.review, detail::factor(n, m, area));
    } else {
      for (std::size_t j = 0; j < d; ++j)
        total[j] += area * reference.mean[j];
      if (method == Method::model) {
        // Predicting the realized population total. Its conditional
        // label variance is the SUM over the population, estimated by
        // expanding the observed variances once, not by squared weights.
        const long double coefficient = static_cast<long double>(s.pixel_area) * area / n;
        auto& v = result.prediction;
        for (std::size_t j = 0; j < d; ++j)
          for (std::size_t k = 0; k <= j; ++k)
            v(j, k) = v(k, j) = detail::finite(double(v(j, k) + coefficient * labels[j * d + k]));
      }
    }
    reference.contribute(result.sampling, detail::factor(s.population, n, area));
  }
  for (std::size_t j = 0; j < d; ++j)
    result.totals[j] = detail::finite(double(total[j]));
  return result;
}

} // namespace geography::map_audit
