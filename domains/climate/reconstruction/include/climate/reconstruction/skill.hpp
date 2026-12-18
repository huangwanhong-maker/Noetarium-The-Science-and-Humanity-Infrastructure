// Marginal predictive checks on a common set of targets.
#pragma once
#include <climate/reconstruction/archive.hpp>

namespace climate::reconstruction {

struct Forecast {
  double mean = 0, variance = 0;
};

inline std::vector<Forecast> moments(const Rectangular& x) {
  detail::layout(x);
  detail::require(x.cols >= 2, "reconstruction: fewer than two members");
  std::vector<Forecast> out;
  for (size_t i = 0; i < x.rows; ++i) {
    // Welford on differences from the first member.
    const long double origin = x(i, 0);
    long double m = 0, v = 0;
    for (size_t k = 0; k < x.cols; ++k) {
      detail::require(std::isfinite(x(i, k)), "reconstruction: nonfinite target");
      const long double a = x(i, k) - origin, d = a - m;
      m += d / (k + 1);
      v += d * (a - m);
    }
    out.push_back({detail::number(origin + m), detail::number(v / (x.cols - 1))});
  }
  return out;
}

inline double gaussian_crps(Forecast f, double observed) {
  detail::require(std::isfinite(f.mean) && std::isfinite(f.variance) && f.variance >= 0 && std::isfinite(observed),
                  "reconstruction: invalid score");
  const long double d = std::abs(static_cast<long double>(observed) - f.mean);
  if (f.variance == 0) return detail::number(d);
  const long double sd = std::sqrt(f.variance);
  const long double a = d / sd / std::numbers::sqrt2_v<long double>;
  return detail::number(d * std::erf(a) + sd * std::numbers::inv_sqrtpi_v<long double> *
                                              (std::numbers::sqrt2_v<long double> * std::exp(-a * a) - 1));
}

struct Scores {
  size_t count = 0;
  double weight = 0, bias = 0, rmse = 0, spread = 0, crps = 0, coverage = 0;
};

struct Evaluation {
  Scores forecast, baseline;
  std::optional<double> mse_skill, crps_skill;
};

class Verification {
  struct Totals {
    long double sum = 0, squares = 0, variances = 0, score = 0, in_band = 0;
    void add(Forecast f, double y, long double w, double z) {
      const long double e = static_cast<long double>(f.mean) - y;
      score += w * gaussian_crps(f, y);
      sum += w * e;
      squares += w * e * e;
      variances += w * f.variance;
      if (std::abs(e) <= z * std::sqrt(f.variance)) in_band += w;
    }
    Scores summarize(long double w, size_t n) const {
      using detail::number;
      return {n,
              number(w),
              number(sum / w),
              number(std::sqrt(squares / w)),
              number(std::sqrt(variances / w)),
              number(score / w),
              number(in_band / w)};
    }
  };
  Totals current_, reference_;
  long double weight_ = 0;
  size_t count_ = 0;
  double z_;

public:
  explicit Verification(double z = 1.959963984540054) : z_(z) {
    detail::require(z >= 0 && std::isfinite(z), "reconstruction: invalid band width");
  }

  // Skip missing truth jointly. Never improve a score by silently
  // dropping one of two forecasts when the target is available.
  void add(Forecast f, Forecast baseline, std::optional<double> truth, double weight = 1) {
    detail::require(weight >= 0 && std::isfinite(weight), "reconstruction: invalid score weight");
    if (!truth || weight == 0) return;
    auto a = current_, b = reference_;
    a.add(f, *truth, weight, z_);
    b.add(baseline, *truth, weight, z_);
    current_ = a;
    reference_ = b;
    ++count_;
    weight_ += weight;
  }
  Evaluation result() const {
    detail::require(weight_ > 0, "reconstruction: no paired measurements");
    auto skill = [](long double a, long double b) -> std::optional<double> {
      if (!(b > 0)) return std::nullopt;
      return detail::number(1 - a / b);
    };
    return {current_.summarize(weight_, count_), reference_.summarize(weight_, count_),
            skill(current_.squares, reference_.squares), skill(current_.score, reference_.score)};
  }
};
} // namespace climate::reconstruction
