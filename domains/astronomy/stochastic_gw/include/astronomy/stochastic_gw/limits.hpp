// Bayesian upper limits from independent baseline statistics. A gain
// multiplies the predicted amplitude, with unity location and Gaussian
// uncertainty truncated to positive gains. Integrate the gain analytically.
#pragma once
#include "spectra.hpp"
#include <calx/quadrature/gauss.hpp>

namespace astronomy::stochastic_gw {
struct Group {
  Statistic statistic;
  double gain_sd = 0.;
};

namespace detail {
inline long double log_cdf(long double z) { return std::log(.5L * std::erfc(-z / std::sqrt(2.L))); }
// log[exp(z^2/2) Phi(z)] for negative z, using the tail expansion
// beyond 24 sigma. This combination avoids subtracting two large terms.
inline long double scaled_log_cdf(long double z) {
  if (z >= -24) return z * z / 2 + log_cdf(z);
  long double sum = 1., term = 1.;
  for (int j = 1; j <= 10; ++j) {
    term *= -(2 * j - 1) / (z * z);
    sum += term;
  }
  return std::log(sum) - std::log(-z) - .5L * std::log(2 * std::numbers::pi_v<long double>);
}
inline double add_logs(double a, double b) {
  if (a < b) std::swap(a, b);
  return std::isinf(b) && b < 0 ? a : a + std::log1p(std::exp(b - a));
}
} // namespace detail

inline double log_ratio(Group g, double amplitude) {
  g.statistic.validate();
  detail::require(std::isfinite(amplitude) && amplitude >= 0 && std::isfinite(g.gain_sd) && g.gain_sd >= 0,
                  "stochastic GW: invalid amplitude or calibration");
  if (amplitude == 0) return 0.;
  const long double a = amplitude, k = g.gain_sd;
  const auto r = a * g.statistic.score, q = a * a * g.statistic.information;
  if (k == 0) return detail::number(r - .5L * q);
  const long double d = 1 + k * k * q, z = (1 / k + k * r) / std::sqrt(d);
  const auto common = -.5L * std::log(d) - detail::log_cdf(1 / k);
  if (z < 0) return detail::number(common - .5L / (k * k) + detail::scaled_log_cdf(z));
  return detail::number(common + detail::log_cdf(z) + (r - .5L * q + .5L * k * k * r * r) / d);
}

// Alternative spectral shapes carry normalized prior masses after
// division by the sum of prior_weight. Each shape has its own vector
// of statistically independent groups. A group shares a single gain.
struct Hypothesis {
  std::vector<Group> groups;
  double prior_weight = 1.;
};
enum class Prior { uniform, log_uniform };
struct Range {
  double lower, upper;
  Prior prior;
};
struct Limit {
  double upper, log_bayes_factor; // signal/noise at a fixed model or mixture
  Values model_probability;
  std::size_t panels;
};
struct Accuracy {
  double tolerance = 1.e-8; // log evidence, log quantile, model probabilities
  std::size_t max_panels = 512;
};

namespace detail {
class Integral {
  std::span<const Hypothesis> hypotheses_;
  Values log_mass_;
  calx::quadrature::Rule rule_ = calx::quadrature::gauss_legendre(12);
  double lo_, hi_, log_scale_;
  bool uniform_;
  double shift_ = 0.;
  double amplitude_at(double x) const {
    if (shift_ == 0.) return positive_number(std::exp(x));
    return positive_number(shift_ * std::expm1(static_cast<long double>(x)));
  }
  static constexpr double zero = -std::numeric_limits<double>::infinity();
  double segment(double a, double b, Values* parts = nullptr) const {
    if (!(b > a)) return zero;
    const auto h = .5 * (b - a), c = std::midpoint(a, b);
    double total = zero;
    for (std::size_t j = 0; j < rule_.x.size(); ++j) {
      const auto x = c + h * rule_.x[j], amplitude = amplitude_at(x);
      const auto base = std::log(h) + std::log(rule_.w[j]) + log_scale_ + (uniform_ ? x : 0.);
      for (std::size_t i = 0; i < hypotheses_.size(); ++i) {
        long double y = base + log_mass_[i];
        for (const auto& g : hypotheses_[i].groups)
          y += log_ratio(g, amplitude);
        const auto v = number(y);
        if (parts) (*parts)[i] = add_logs((*parts)[i], v);
        total = add_logs(total, v);
      }
    }
    return total;
  }

public:
  Integral(std::span<const Hypothesis> hypotheses, Range range) : hypotheses_(hypotheses) {
    require(!hypotheses.empty() && range.lower >= 0 && positive(range.upper) && range.lower < range.upper &&
                (range.prior == Prior::uniform || range.prior == Prior::log_uniform),
            "stochastic GW: invalid amplitude range, prior or mixture");
    uniform_ = range.prior == Prior::uniform;
    require(uniform_ || range.lower > 0, "stochastic GW: log prior requires a positive lower bound");
    double norm = zero;
    for (const auto& h : hypotheses) {
      require(positive(h.prior_weight) && !h.groups.empty(), "stochastic GW: invalid prior or missing likelihood");
      for (const auto& g : h.groups)
        log_ratio(g, 0.);
      log_mass_.push_back(std::log(h.prior_weight));
      norm = add_logs(norm, log_mass_.back());
    }
    for (auto& v : log_mass_)
      v -= norm;
    if (range.lower > 0) {
      lo_ = std::log(range.lower);
      hi_ = std::log(range.upper);
      log_scale_ = -std::log(uniform_ ? range.upper - range.lower : hi_ - lo_);
    } else {
      // For a flat prior touching zero, use x=log(1+A/s). A transition
      // scale near one sigma resolves the boundary even for wide priors.
      shift_ = range.upper;
      for (const auto& h : hypotheses) {
        long double information = 0;
        for (const auto& g : h.groups)
          information += g.statistic.information;
        shift_ = std::min(shift_, positive_number(1.L / std::sqrt(information)));
      }
      lo_ = 0.;
      hi_ = number(std::log1p(static_cast<long double>(range.upper) / shift_));
      log_scale_ = std::log(shift_) - std::log(range.upper);
    }
    require(hi_ > lo_, "stochastic GW: amplitude range below numerical resolution");
  }
  Limit solve(double probability, std::size_t panels) const {
    Values parts(hypotheses_.size(), zero), cumulative{zero}, edge{lo_};
    for (std::size_t j = 0; j < panels; ++j) {
      const auto b = std::lerp(lo_, hi_, double(j + 1) / panels);
      const auto v = segment(edge.back(), b, &parts);
      cumulative.push_back(add_logs(cumulative.back(), v));
      edge.push_back(b);
    }
    const auto log_z = cumulative.back(), target = std::log(probability) + log_z;
    if (!std::isfinite(log_z) || target >= log_z) throw std::runtime_error("stochastic GW: unresolved posterior mass");
    for (auto& v : parts)
      v = std::exp(v - log_z);
    const auto j = std::size_t(std::lower_bound(cumulative.begin() + 1, cumulative.end(), target) - cumulative.begin());
    auto a = edge[j - 1], b = edge[j];
    for (int k = 0; k < 60; ++k) {
      const double x = std::midpoint(a, b);
      if (x == a || x == b) break;
      if (add_logs(cumulative[j - 1], segment(edge[j - 1], x)) < target)
        a = x;
      else
        b = x;
    }
    return {amplitude_at(std::midpoint(a, b)), log_z, std::move(parts), panels};
  }
};
} // namespace detail

inline Limit credible(std::span<const Hypothesis> shapes, Range support, double probability = .95,
                      Accuracy accuracy = {}) {
  detail::require(probability > 0 && probability < 1 && accuracy.max_panels >= 16 && accuracy.max_panels <= 1048576 &&
                      accuracy.tolerance > 0 && accuracy.tolerance < .1,
                  "stochastic GW: invalid quadrature controls");
  const detail::Integral integral(shapes, support);
  auto last = integral.solve(probability, 4);
  int successive = 0;
  for (std::size_t n = 8; n <= accuracy.max_panels; n *= 2) {
    auto next = integral.solve(probability, n);
    double change = std::max(std::abs(std::log(next.upper) - std::log(last.upper)),
                             std::abs(next.log_bayes_factor - last.log_bayes_factor));
    for (std::size_t i = 0; i < next.model_probability.size(); ++i)
      change = std::max(change, std::abs(next.model_probability[i] - last.model_probability[i]));
    successive = change <= accuracy.tolerance ? successive + 1 : 0;
    if (successive == 2) return next;
    last = std::move(next);
  }
  throw std::runtime_error("stochastic GW: refine amplitude quadrature");
}
} // namespace astronomy::stochastic_gw
