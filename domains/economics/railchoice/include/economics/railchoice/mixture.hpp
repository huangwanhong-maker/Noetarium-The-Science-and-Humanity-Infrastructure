#pragma once

#include <economics/railchoice/panel.hpp>
#include <calx/linalg/cholesky.hpp>

namespace economics::railchoice {
struct Estimate {
  double value, standard_error;
  Vector influence; // derivative for contamination by each training respondent
};
struct Extreme {
  Vector mass;
  double value, loss, gap; // feasible value, objective drop, certified outer distance
};
struct Profile {
  Extreme lower, upper;
};

// One arbitrary finite mixture per population, a fixed collection of
// within-person likelihoods, and a strictly positive reference measure.
class Mixture {
  using Matrix = calx::linalg::Matrix;
  using Cholesky = calx::linalg::Cholesky;
  struct State {
    Vector mass;
    double objective = 0, ll = 0, gap = 0;
    std::size_t iterations = 0;
    Rectangular posterior;
    Cholesky information;
  };

  Rectangular kernel_; // shifted likelihoods, each row has maximum one
  Vector prior_;
  double strength_, offset_ = 0;
  State best_;

  static double dot(const Vector& a, const Vector& b) {
    return std::inner_product(a.begin(), a.end(), b.begin(), 0.);
  }
  void check_score(const Vector& score) const {
    if (score.size() != prior_.size() || !std::ranges::all_of(score, [](double x) { return std::isfinite(x); }))
      throw std::invalid_argument("one finite payoff per grid point");
  }

  // Solve Bz = g - alpha*w with w'z = 0. The actual probability
  // perturbation is diag(w) z. Relative coordinates avoid dividing
  // the Hessian by tiny masses.
  static Vector tangent(const State& s, const Vector& g) {
    auto v = calx::linalg::cholesky_solve(s.information, g);
    const auto u = calx::linalg::cholesky_solve(s.information, s.mass);
    const double alpha = dot(s.mass, v) / dot(s.mass, u);
    for (std::size_t j = 0; j < v.size(); ++j) v[j] -= alpha * u[j];
    return v;
  }

  // Evaluate the un-tilted objective apart from the common row offset.
  double objective(const Vector& w, Rectangular* probabilities, double& ll) const {
    const auto k = w.size();
    long double value = 0;
    for (std::size_t i = 0; i < kernel_.rows; ++i) {
      const double* row = kernel_.a.data() + i * k;
      const double f = std::inner_product(w.begin(), w.end(), row, 0.);
      if (!(f > 0 && std::isfinite(f))) throw std::runtime_error("lost likelihood precision");
      value += std::log(f);
      if (probabilities)
        for (std::size_t j = 0; j < k; ++j) (*probabilities)(i,j) = w[j] * row[j] / f;
    }
    ll = static_cast<double>(value / kernel_.rows);
    long double penalty = 0;
    for (std::size_t j = 0; j < k; ++j) penalty += prior_[j] * (std::log(w[j]) - std::log(prior_[j]));
    const double total = ll + strength_ * static_cast<double>(penalty);
    if (!std::isfinite(total)) throw std::runtime_error("nonfinite penalized log likelihood");
    return total;
  }

  State solve(const Vector& tilt, Vector initial) const {
    const auto n = kernel_.rows, k = kernel_.cols;
    const double inv = 1. / static_cast<double>(n);
    State s;
    s.mass = std::move(initial);
    s.posterior = Rectangular(n,k);
    Vector weighted_gradient(k), trial(k);
    for (; s.iterations < 100; ++s.iterations) {
      s.objective = objective(s.mass, &s.posterior, s.ll);
      Matrix b(k);
      for (std::size_t j = 0; j < k; ++j) {
        b(j,j) = strength_ * prior_[j];
        weighted_gradient[j] = b(j,j) + s.mass[j] * tilt[j];
      }
      for (std::size_t i = 0; i < n; ++i) {
        const double* row = s.posterior.a.data() + i * k;
        for (std::size_t j = 0; j < k; ++j) {
          const double term = inv * row[j];
          weighted_gradient[j] += term;
          for (std::size_t l = 0; l <= j; ++l) b(j,l) += term * row[l];
        }
      }
      s.information = calx::linalg::cholesky(b);
      if (!s.information.positive_definite) throw std::runtime_error("ill-conditioned mixture information");
      const double linear = dot(s.mass, tilt);
      const double center = 1 + strength_ + linear;
      s.gap = 0;
      double tolerance = 0;
      for (std::size_t j = 0; j < k; ++j) {
        const double g = weighted_gradient[j] / s.mass[j];
        if (!std::isfinite(g)) throw std::runtime_error("nonfinite mixture gradient");
        s.gap = std::max(s.gap, g - center);
        tolerance = std::max(tolerance, 1e-10 * (1 + strength_ + std::abs(tilt[j])));
        weighted_gradient[j] -= center * s.mass[j];
      }
      if (s.gap <= tolerance) return s;
      const auto step = tangent(s, weighted_gradient);
      const double gain = dot(weighted_gradient, step);
      if (!(gain > 0 && std::isfinite(gain))) throw std::runtime_error("lost Newton direction");
      double alpha = 1;
      for (double v : step)
        if (v < 0) alpha = std::min(alpha, -.995 / v);
      for (int attempt = 0;; ++attempt) {
        if (attempt == 50) throw std::runtime_error("mixture line search failed");
        for (std::size_t j = 0; j < k; ++j) trial[j] = s.mass[j] * (1 + alpha * step[j]);
        const double total = std::accumulate(trial.begin(), trial.end(), 0.);
        for (double& value : trial) value /= total;
        double unused;
        const double changed = objective(trial, nullptr, unused) - s.objective + (dot(trial, tilt) - linear);
        const double slack = 8 * std::numeric_limits<double>::epsilon() * (1 + std::abs(linear) + std::abs(s.objective));
        if (changed + slack >= .01 * alpha * gain) {
          s.mass.swap(trial);
          break;
        }
        alpha *= .5;
      }
    }
    throw std::runtime_error("mixture did not reach gradient tolerance");
  }

  // Maximize a linear score under an objective floor by varying its
  // multiplier. Each tilted maximum gives a valid Lagrange upper bound.
  Extreme maximize(const Vector& score, double allowance, double accuracy) const {
    const auto [lo, hi] = std::minmax_element(score.begin(), score.end());
    const double span = *hi - *lo;
    if (!std::isfinite(span)) throw std::overflow_error("rescale profile payoff");
    Extreme best{best_.mass, dot(best_.mass,score), 0., 0.};
    if (span == 0) return best;
    Vector normalized(score.size()), tilt(score.size()), initial = best_.mass;
    for (std::size_t j = 0; j < score.size(); ++j) normalized[j] = (score[j] - *lo) / span;
    double inner = dot(best_.mass, normalized), outer = 1;
    double left = 0, right = 0, multiplier = 1;
    for (int iter = 0; iter < 90; ++iter) {
      for (std::size_t j = 0; j < score.size(); ++j) tilt[j] = multiplier * normalized[j];
      auto state = solve(tilt, initial);
      const double value = dot(state.mass, normalized);
      const double loss = best_.objective - state.objective;
      outer = std::min(outer, value + (allowance - loss + state.gap) / multiplier);
      if (loss <= allowance) {
        left = multiplier;
        if (value > inner) {
          best = {state.mass, dot(state.mass,score), std::max(0.,loss), 0.};
          inner = value;
        }
      } else {
        right = multiplier;
      }
      if (outer < inner - 1e-9) throw std::runtime_error("inconsistent profile bounds");
      if (outer - inner <= accuracy) {
        best.gap = std::max(0.,outer-inner) * span;
        return best;
      }
      initial = std::move(state.mass);
      multiplier = right ? std::midpoint(left, right) : 2 * left;
    }
    throw std::runtime_error("profile tolerance not achieved");
  }

public:
  // Natural log probabilities, one row per panel. Negative infinity
  // denotes an impossible observation under a particular type.
  Mixture(Rectangular log_probabilities, Vector prior, double strength)
      : kernel_(std::move(log_probabilities)), prior_(std::move(prior)), strength_(strength) {
    const auto n = kernel_.rows, k = kernel_.cols;
    if (n < 2 || k == 0 || k > 512 || kernel_.a.size() / k != n || kernel_.a.size() % k != 0 ||
        !(strength > 0 && std::isfinite(strength)))
      throw std::invalid_argument("need multiple respondents, 1-512 types and positive penalty");
    detail::simplex(prior_, k);
    const double total = std::accumulate(prior_.begin(), prior_.end(), 0.);
    for (double& w : prior_) w /= total;
    for (std::size_t i = 0; i < n; ++i) {
      double high = -std::numeric_limits<double>::infinity();
      for (std::size_t j = 0; j < k; ++j) {
        const auto l = kernel_(i,j);
        if (!(l <= 0)) throw std::invalid_argument("invalid panel log probability");
        high = std::max(high,l);
      }
      if (!std::isfinite(high)) throw std::domain_error("panel impossible on all taste points");
      offset_ += high / static_cast<double>(n);
      for (std::size_t j = 0; j < k; ++j) kernel_(i,j) = std::exp(kernel_(i,j) - high);
    }
    best_ = solve(Vector(k), prior_);
    if (!std::isfinite(mean_log_likelihood())) throw std::overflow_error("log-likelihood overflow");
  }

  const Vector& mass() const { return best_.mass; }
  const Rectangular& posterior() const { return best_.posterior; }
  double mean_log_likelihood() const { return best_.ll + offset_; }
  double objective() const { return best_.objective + offset_; }
  double gap() const { return best_.gap; }
  std::size_t iterations() const { return best_.iterations; }

  double drop(const Vector& mass) const {
    detail::simplex(mass, prior_.size());
    double unused;
    return best_.objective - objective(mass, nullptr, unused);
  }

  // Equal-weight independent respondents. The regularization strength is
  // held fixed relative to the mean likelihood, including on refitting.
  Estimate estimate(const Vector& payoff) const {
    check_score(payoff);
    Vector score(payoff.size());
    const double value = dot(payoff,best_.mass);
    for (std::size_t j = 0; j < score.size(); ++j) score[j] = best_.mass[j] * (payoff[j] - value);
    const Vector direction = tangent(best_, score);
    auto influence = calx::linalg::multiply(best_.posterior, direction);
    const double n = static_cast<double>(influence.size());
    const double center = std::accumulate(influence.begin(), influence.end(), 0.) / n;
    for (double& v : influence) v -= center;
    const double se = std::sqrt(dot(influence,influence) / (n * (n - 1)));
    if (!(std::isfinite(value) && std::isfinite(se))) throw std::overflow_error("nonfinite summary");
    return {value, se, std::move(influence)};
  }

  // Mean penalized log-likelihood loss in nats per respondent.
  // Accuracy is a fraction of the full payoff span.
  Profile profile(const Vector& payoff, double allowance, double accuracy = 1e-6) const {
    check_score(payoff);
    if (!(allowance > 0 && std::isfinite(allowance) && accuracy > 0 && accuracy < 1))
      throw std::invalid_argument("positive finite loss and fractional accuracy required");
    auto high = maximize(payoff, allowance, accuracy);
    Vector opposite = payoff;
    for (double& x : opposite) x *= -1;
    auto low = maximize(opposite, allowance, accuracy);
    low.value *= -1;
    return {std::move(low), std::move(high)};
  }
};
} // namespace economics::railchoice
