// MacKenzie et al. (2003) multi-season site occupancy, colonization,
// local extinction and detection. See occupancy/README.md for assumptions.
#pragma once

#include <calx/linalg/cholesky.hpp>
#include <calx/optimisation/quasi_newton.hpp>
#include <peira/detection/common.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace ecology::occupancy {
using peira::detection::FitOptions;
using peira::detection::intercept;
using peira::detection::Matrix;
using peira::detection::Rectangular;
using peira::detection::SiteVisits;

struct Design {
  Rectangular initial;      // one row per site
  Rectangular colonization; // one row per interval and site, interval first
  Rectangular extinction;   // same order
  Rectangular detection;    // season, site, visit, including missing slots
};

struct Season {
  std::size_t surveyed = 0, detected = 0;
  double naive = std::numeric_limits<double>::quiet_NaN(); // share among surveyed sites
  std::vector<double> unconditional, filtered, smoothed;   // all sites
  // P(0 -> 1 | all data) and P(1 -> 0 | all data) from previous season.
  // Both vectors are empty in the first season.
  std::vector<double> gains, losses;
  double predicted = 0, filtered_mean = 0, smoothed_mean = 0;
  // Central 95% conditional interval for the realized fraction of occupied sites.
  // NaN if the optional count distribution was skipped.
  double lower = std::numeric_limits<double>::quiet_NaN(), upper = lower;
};

struct Fit {
  std::vector<double> theta; // logits, in Design block order
  Matrix covariance;         // inverse observed information if available, otherwise empty
  double log_likelihood = 0, aic = 0, gradient_norm = 0;
  int iterations = 0;
  bool converged = false, information_positive = false;
};

struct Likelihood {
  double value = 0;
  std::vector<double> gradient;
  Matrix hessian;
};

inline double probability(double logit) {
  if (!std::isfinite(logit)) throw std::invalid_argument("occupancy: finite logit required");
  const double x = std::exp(-std::abs(logit));
  return logit >= 0 ? 1 / (1 + x) : x / (1 + x);
}

// Marginal occupancy in a subsequent period, before any observations.
inline double propagate(double current, double colonization, double extinction) {
  for (double x : {current, colonization, extinction})
    if (!(x >= 0 && x <= 1)) throw std::invalid_argument("occupancy: probability outside [0,1]");
  return std::lerp(colonization, 1 - extinction, current);
}

// Independent sites conditional on coefficients. Entry k is Pr(count=k).
inline std::vector<double> occupied_count(std::span<const double> probabilities) {
  std::vector<double> mass(probabilities.size() + 1);
  mass[0] = 1;
  std::size_t n = 0;
  for (double p : probabilities) {
    if (!(p >= 0 && p <= 1)) throw std::invalid_argument("occupancy: invalid site probability");
    for (std::size_t i = ++n; i > 0; --i)
      mass[i] = mass[i] * (1 - p) + mass[i - 1] * p;
    mass[0] *= 1 - p;
  }
  return mass;
}

namespace detail {
inline std::size_t product(std::size_t a, std::size_t b) {
  if (b && a > std::numeric_limits<std::size_t>::max() / b)
    throw std::invalid_argument("occupancy: overflowing table size");
  return a * b;
}

inline bool finite(std::span<const double> row) {
  return std::all_of(row.begin(), row.end(), [](double v) { return std::isfinite(v); });
}

inline void check_matrix(const Rectangular& x, std::size_t rows) {
  if (x.rows != rows || x.cols == 0 || x.a.size() != product(rows, x.cols) || !finite(x.a))
    throw std::invalid_argument("occupancy: invalid design matrix");
}

// Log weights and their derivatives. Multiplication of weights adds log
// derivatives. Addition is a log-sum-exp with a score covariance term.
inline Likelihood combine(const Likelihood& a, const Likelihood& b) {
  if (a.value < b.value) return combine(b, a);
  if (std::isinf(b.value)) return a;
  const double r = std::exp(b.value - a.value), wb = r / (1 + r), wa = 1 / (1 + r);
  Likelihood out = a;
  out.value += std::log1p(r);
  for (std::size_t j = 0; j < out.gradient.size(); ++j) {
    out.gradient[j] = wa * a.gradient[j] + wb * b.gradient[j];
    for (std::size_t k = 0; k < out.hessian.n; ++k)
      out.hessian(j, k) = wa * a.hessian(j, k) + wb * b.hessian(j, k) +
                          wa * wb * (a.gradient[j] - b.gradient[j]) * (a.gradient[k] - b.gradient[k]);
  }
  return out;
}

struct Logit {
  const Rectangular& x;
  std::size_t row, offset;
  double eta = 0;
  Logit(const Rectangular& m, std::size_t i, std::size_t start, std::span<const double> theta)
      : x(m), row(i), offset(start) {
    for (std::size_t k = 0; k < x.cols; ++k)
      eta += x(row, k) * theta[offset + k];
    if (!std::isfinite(eta)) throw std::overflow_error("occupancy: predictor overflow");
  }
  void observe(Likelihood& term, bool yes) const {
    const double signed_eta = yes ? eta : -eta;
    term.value += std::min(0., signed_eta) - std::log1p(std::exp(-std::abs(eta)));
    if (term.gradient.empty()) return;
    const double residual = yes ? probability(-eta) : -probability(eta);
    const double variance = probability(eta) * probability(-eta);
    for (std::size_t j = 0; j < x.cols; ++j) {
      term.gradient[offset + j] += x(row, j) * residual;
      if (term.hessian.n)
        for (std::size_t k = 0; k < x.cols; ++k)
          term.hessian(offset + j, offset + k) -= x(row, j) * x(row, k) * variance;
    }
  }
};

inline double norm(const Likelihood& result) {
  double max = 0;
  for (double x : result.gradient)
    max = std::max(max, std::abs(x));
  return max;
}

inline void summarize(Season& state, bool interval) {
  const double n = static_cast<double>(state.smoothed.size());
  if (state.surveyed) state.naive = static_cast<double>(state.detected) / state.surveyed;
  state.predicted = std::accumulate(state.unconditional.begin(), state.unconditional.end(), 0.) / n;
  state.filtered_mean = std::accumulate(state.filtered.begin(), state.filtered.end(), 0.) / n;
  state.smoothed_mean = std::accumulate(state.smoothed.begin(), state.smoothed.end(), 0.) / n;
  if (!interval) return;
  const auto mass = occupied_count(state.smoothed);
  auto quantile = [&](double p) {
    double sum = 0;
    for (std::size_t j = 0; j < mass.size(); ++j) {
      sum += mass[j];
      if (sum >= p) return j / n;
    }
    return 1.;
  };
  state.lower = quantile(.025);
  state.upper = quantile(.975);
}

} // namespace detail

class Survey {
public:
  // The number of visits per site may change between seasons. At each
  // season all site rows have the same length, padded with -1 where needed.
  explicit Survey(std::vector<SiteVisits> observations) : y_(std::move(observations)) {
    inspect();
    const auto n = y_[0].sites, intervals = detail::product(n, y_.size() - 1);
    design_ = {intercept(n), intercept(intervals), intercept(intervals), intercept(visit_offsets_.back())};
    check_design();
  }
  Survey(std::vector<SiteVisits> observations, Design design) : y_(std::move(observations)), design_(std::move(design)) {
    inspect();
    check_design();
  }

  std::size_t parameters() const { return offsets_[4]; }
  std::size_t sites_surveyed() const { return used_; }
  const Design& design() const { return design_; }

  Likelihood likelihood(std::span<const double> theta) const { return evaluate(theta, 2); }
  double log_likelihood(std::span<const double> theta) const { return evaluate(theta, 0).value; }

  std::vector<Season> smooth(std::span<const double> theta, bool intervals = true) const {
    std::vector<Season> states(y_.size());
    evaluate(theta, 0, &states);
    for (auto& s : states)
      detail::summarize(s, intervals);
    return states;
  }

  // A local optimum. Compare starts for weak or multimodal designs.
  Fit fit(const FitOptions& o = {}) const {
    if (visited_seasons_ < 2 || !has_detection_ || !has_miss_ ||
        !(o.gradient_tolerance > 0 && std::isfinite(o.gradient_tolerance)) || o.max_iterations < 0)
      throw std::invalid_argument("occupancy: fit needs both outcomes, two surveyed seasons and valid optimizer options");
    std::vector<double> start = o.start;
    if (start.empty()) start.assign(parameters(), 0.);
    check_theta(start);
    const double scale = 1. / used_;
    auto f = [&](std::span<const double> theta) {
      if (!detail::finite(theta)) return std::numeric_limits<double>::infinity();
      try {
        return -evaluate(theta, 0).value * scale;
      } catch (const std::overflow_error&) {
        return std::numeric_limits<double>::infinity();
      }
    };
    auto g = [&](std::span<const double> theta) {
      auto out = evaluate(theta, 1);
      for (auto& x : out.gradient)
        x *= -scale;
      return out.gradient;
    };
    calx::optimisation::BfgsOptions options;
    options.gradient_tolerance = o.gradient_tolerance;
    options.max_iterations = o.max_iterations;
    const auto result = calx::optimisation::bfgs(f, g, std::move(start), options);
    Fit fit;
    fit.iterations = result.iterations;
    fit.theta = result.x;
    auto e = likelihood(fit.theta);
    // At machine precision a line search can no longer distinguish values.
    // Polish in the local concave region, accepting only improving Newton steps.
    const auto information = [&]() {
      auto info = e.hessian;
      for (auto& a : info.a)
        a = -a;
      return calx::linalg::cholesky(info);
    };
    auto factor = information();
    for (int j = 0; j < 6 && factor.positive_definite && scale * detail::norm(e) > 1e-13; ++j) {
      if (o.max_iterations > 0 && fit.iterations >= o.max_iterations) break;
      const auto step = calx::linalg::cholesky_solve(factor, e.gradient);
      auto next = fit.theta;
      for (std::size_t k = 0; k < step.size(); ++k)
        next[k] += step[k];
      if (!detail::finite(next)) break;
      auto trial = likelihood(next);
      if (trial.value < e.value - 1e-12 * (1 + std::abs(e.value)) || detail::norm(trial) >= detail::norm(e)) break;
      e = std::move(trial);
      fit.theta = std::move(next);
      ++fit.iterations;
      factor = information();
    }
    if (factor.positive_definite) {
      Matrix inverse(parameters());
      std::vector<double> unit(parameters());
      for (std::size_t k = 0; k < parameters(); ++k) {
        unit[k] = 1.;
        const auto col = calx::linalg::cholesky_solve(factor, unit);
        unit[k] = 0.;
        for (std::size_t i = 0; i < parameters(); ++i)
          inverse(i, k) = col[i];
      }
      fit.information_positive = detail::finite(inverse.a);
      if (fit.information_positive) fit.covariance = std::move(inverse);
    }
    fit.log_likelihood = e.value;
    fit.aic = 2 * (parameters() - e.value);
    fit.gradient_norm = scale * detail::norm(e);
    fit.converged = fit.gradient_norm <= o.gradient_tolerance;
    return fit;
  }

private:
  std::vector<SiteVisits> y_;
  Design design_;
  std::vector<std::size_t> visit_offsets_;
  std::array<std::size_t, 5> offsets_{};
  std::size_t used_ = 0, visited_seasons_ = 0;
  bool has_detection_ = false, has_miss_ = false;

  void inspect() {
    if (y_.empty() || y_[0].sites == 0) throw std::invalid_argument("occupancy: supply one or more sites and seasons");
    std::vector<bool> visited(y_[0].sites);
    visit_offsets_.push_back(0);
    for (const auto& season : y_) {
      if (season.sites != y_[0].sites || season.y.size() != detail::product(season.sites, season.visits))
        throw std::invalid_argument("occupancy: inconsistent site or visit table");
      bool surveyed = false;
      for (std::size_t pos = 0; pos < season.y.size(); ++pos) {
        const int v = season.y[pos];
        if (v < -1 || v > 1) throw std::invalid_argument("occupancy: visits are -1, 0 or 1");
        if (v != -1) {
          visited[pos / season.visits] = true;
          surveyed = true;
          has_detection_ |= v == 1;
          has_miss_ |= v == 0;
        }
      }
      visited_seasons_ += surveyed;
      if (visit_offsets_.back() > std::numeric_limits<std::size_t>::max() - season.y.size())
        throw std::invalid_argument("occupancy: too many observations");
      visit_offsets_.push_back(visit_offsets_.back() + season.y.size());
    }
    used_ = std::count(visited.begin(), visited.end(), true);
  }
  void check_design() {
    auto n = y_[0].sites, m = detail::product(n, y_.size() - 1);
    detail::check_matrix(design_.initial, n);
    detail::check_matrix(design_.colonization, m);
    detail::check_matrix(design_.extinction, m);
    detail::check_matrix(design_.detection, visit_offsets_.back());
    std::size_t k = 0;
    for (auto p : {design_.initial.cols, design_.colonization.cols, design_.extinction.cols, design_.detection.cols}) {
      if (p > std::numeric_limits<std::size_t>::max() - offsets_[k])
        throw std::invalid_argument("occupancy: too many columns");
      offsets_[k + 1] = offsets_[k] + p;
      ++k;
    }
    detail::product(parameters(), parameters());
  }
  void check_theta(std::span<const double> theta) const {
    if (theta.size() != parameters() || !detail::finite(theta))
      throw std::invalid_argument("occupancy: one finite coefficient per design column");
  }

  Likelihood evaluate(std::span<const double> theta, int order, std::vector<Season>* output = nullptr) const {
    check_theta(theta);
    const std::size_t T = y_.size(), n = y_[0].sites;
    const Likelihood zero{0, std::vector<double>(order ? parameters() : 0), Matrix(order == 2 ? parameters() : 0)};
    Likelihood total = zero;
    std::vector<std::array<double, 2>> previous(output ? T : 0);
    for (std::size_t i = 0; i < n; ++i) {
      Likelihood empty = zero, occupied = zero;
      const detail::Logit initial(design_.initial, i, 0, theta);
      initial.observe(empty, false);
      initial.observe(occupied, true);
      double marginal = probability(initial.eta);
      bool any = false;
      double shift = 0;
      for (std::size_t t = 0; t < T; ++t) {
        const auto& y = y_[t];
        if (t > 0) {
          const std::size_t row = (t - 1) * n + i;
          const detail::Logit colonize(design_.colonization, row, offsets_[1], theta);
          const detail::Logit extinct(design_.extinction, row, offsets_[2], theta);
          auto gain = empty, loss = occupied;
          colonize.observe(gain, true);
          colonize.observe(empty, false);
          extinct.observe(loss, true);
          extinct.observe(occupied, false);
          if (output) {
            // Conditional on each possible next state and all observations up to t-1.
            if (std::isinf(loss.value))
              previous[t] = {0., 0.};
            else if (std::isinf(empty.value))
              previous[t] = {1., 1.};
            else
              previous[t] = {probability(loss.value - empty.value), probability(occupied.value - gain.value)};
            marginal = propagate(marginal, probability(colonize.eta), probability(extinct.eta));
          }
          empty = detail::combine(empty, loss);
          occupied = detail::combine(occupied, gain);
        }
        bool detected = false, surveyed = false;
        for (std::size_t v = 0; v < y.visits; ++v) {
          const int obs = y(i, v);
          if (obs == -1) continue;
          surveyed = true;
          detected |= obs == 1;
          detail::Logit(design_.detection, visit_offsets_[t] + i * y.visits + v, offsets_[3], theta)
              .observe(occupied, obs == 1);
        }
        any |= surveyed;
        if (detected) empty.value = -std::numeric_limits<double>::infinity();
        // A common scale cancels from all mixture weights. Leave derivatives
        // of the original log weights intact and add the scale back at the end.
        const double center = std::max(empty.value, occupied.value);
        shift += center;
        empty.value -= center;
        occupied.value -= center;
        if (output) {
          auto& s = (*output)[t];
          s.surveyed += surveyed;
          s.detected += detected;
          s.unconditional.push_back(marginal);
          s.filtered.push_back(detected ? 1. : probability(occupied.value - empty.value));
        }
      }
      if (any) {
        const auto term = detail::combine(empty, occupied);
        total.value += shift + term.value;
        for (std::size_t k = 0; k < total.gradient.size(); ++k)
          total.gradient[k] += term.gradient[k];
        for (std::size_t k = 0; k < total.hessian.a.size(); ++k)
          total.hessian.a[k] += term.hessian.a[k];
      }
      if (output) {
        double p = output->back().filtered[i];
        for (std::size_t t = T; t-- > 0;) {
          auto& s = (*output)[t];
          s.smoothed.push_back(p);
          if (t > 0) {
            const auto [from_empty, from_occupied] = previous[t];
            s.gains.push_back(p * (1 - from_occupied));
            s.losses.push_back((1 - p) * from_empty);
            p = std::lerp(from_empty, from_occupied, p);
          }
        }
      }
    }
    if (!(std::isfinite(total.value) && detail::finite(total.gradient) && detail::finite(total.hessian.a)))
      throw std::overflow_error("occupancy: nonfinite likelihood or derivatives");
    return total;
  }
};
} // namespace ecology::occupancy
