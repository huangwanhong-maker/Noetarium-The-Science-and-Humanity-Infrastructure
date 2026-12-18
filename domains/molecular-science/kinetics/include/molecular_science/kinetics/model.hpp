// Discrete-time kinetic models. Rows are origins. The observed trajectory
// step is distinct from the lag time of a fitted Markov chain.
#pragma once

#include <calx/linalg/eigen.hpp>
#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace molecular_science::kinetics {
using calx::linalg::Matrix;
using Vector = std::vector<double>;
using Trace = std::vector<int>;
enum class Sampling { sliding, disjoint };
enum class Constraint { unrestricted, detailed_balance };

namespace detail {
inline void require(bool ok, const char* msg) {
  if (!ok) throw std::invalid_argument(msg);
}
inline void size(std::size_t n) { require(n && n <= Vector{}.max_size() / n, "invalid kinetic model dimension"); }
inline void weights(const Matrix& m) {
  size(m.n);
  require(m.a.size() == m.n * m.n, "matrix extent");
  for (auto v : m.a)
    require(std::isfinite(v) && v >= 0, "expected nonnegative finite weights");
}
inline double finite(long double x) {
  auto v = double(x);
  if (!std::isfinite(v)) throw std::overflow_error("kinetic quantity out of range");
  return v;
}
inline void probability(std::span<double> p) {
  long double total = 0;
  for (double v : p) {
    require(v >= 0 && std::isfinite(v), "invalid probability");
    total += v;
  }
  require(std::abs(total - 1) <= 1.e-11, "probabilities must sum to one");
  for (auto& v : p)
    v = double(v / total);
}
inline void stochastic(Matrix& p) {
  weights(p);
  for (std::size_t i = 0; i < p.n; ++i)
    probability(std::span<double>(p.a).subspan(i * p.n, p.n));
}
inline void connected(const Matrix& m) {
  for (bool reverse : {false, true}) {
    std::vector<bool> seen(m.n, false);
    std::vector<std::size_t> queue{0};
    seen[0] = true;
    for (std::size_t k = 0; k < queue.size(); ++k)
      for (std::size_t j = 0; j < m.n; ++j)
        if (!seen[j] && (reverse ? m(j, queue[k]) : m(queue[k], j)) > 0) {
          seen[j] = true;
          queue.push_back(j);
        }
    require(queue.size() == m.n, "transition support must be strongly connected");
  }
}
inline Vector stationary(const Matrix& p) {
  // Use the sum of outgoing off-diagonal terms in place of 1-p_ii.
  Matrix a(p.n);
  Vector b(p.n);
  for (std::size_t i = 0; i < p.n; ++i) {
    for (std::size_t j = 0; j < p.n; ++j)
      if (i != j) {
        a(j, i) = p(i, j);
        a(i, i) -= p(i, j);
      }
  }
  for (std::size_t i = 0; i < p.n; ++i)
    a(p.n - 1, i) = 1;
  b.back() = 1;
  return calx::linalg::solve(std::move(a), std::move(b));
}
} // namespace detail

inline Matrix counts(std::size_t n, std::span<const Trace> trajectories, std::size_t lag,
                     Sampling method = Sampling::sliding) {
  detail::size(n);
  detail::require(lag && (method == Sampling::sliding || method == Sampling::disjoint), "invalid lag or sampling scheme");
  Matrix c(n);
  for (const auto& run : trajectories) {
    std::size_t start = 0;
    for (std::size_t i = 0; i < run.size(); ++i) {
      if (run[i] == -1) {
        start = i + 1;
        continue;
      }
      detail::require(run[i] >= 0 && std::size_t(run[i]) < n, "kinetic state index out of range");
      if (i - start >= lag && (method == Sampling::sliding || (i - start) % lag == 0))
        c(std::size_t(run[i - lag]), std::size_t(run[i])) += 1;
    }
  }
  return c;
}

class Model {
  Matrix p_;
  Vector pi_;
  double interval_;

public:
  Model(Matrix transition, double interval, Vector stationary = {})
      : p_(std::move(transition)), pi_(std::move(stationary)), interval_(interval) {
    detail::require(interval_ > 0 && std::isfinite(interval_), "expected a positive lag duration");
    detail::stochastic(p_);
    detail::connected(p_);
    if (pi_.empty()) pi_ = detail::stationary(p_);
    detail::require(pi_.size() == p_.n, "stationary distribution dimension");
    detail::probability(pi_);
    for (std::size_t i = 0; i < p_.n; ++i) {
      detail::require(pi_[i] > 0, "unable to resolve positive state mass");
      long double enter = 0, leave = 0;
      for (std::size_t j = 0; j < p_.n; ++j)
        if (j != i) {
          enter += static_cast<long double>(pi_[j]) * p_(j, i);
          leave += static_cast<long double>(pi_[i]) * p_(i, j);
        }
      detail::require(std::abs(enter - leave) <= 1.e-8L * std::max(enter, leave),
                      "nonstationary or unresolved populations");
    }
  }
  std::size_t size() const { return p_.n; }
  const Matrix& transition() const { return p_; }
  const Vector& population() const { return pi_; }
  double interval() const { return interval_; }
  Matrix reverse() const {
    auto r = p_;
    for (std::size_t i = 0; i < size(); ++i)
      for (std::size_t j = 0; j < size(); ++j)
        r(i, j) = detail::finite(static_cast<long double>(pi_[j]) * p_(j, i) / pi_[i]);
    return r;
  }
  Matrix power(std::size_t steps) const {
    Matrix result = Matrix::identity(size()), base = p_;
    for (; steps; steps >>= 1) {
      if (steps & 1) {
        result = result * base;
        detail::stochastic(result);
      }
      if (steps > 1) {
        base = base * base;
        detail::stochastic(base);
      }
    }
    return result;
  }
};

struct Fit {
  Model model;
  double log_likelihood;
  std::size_t iterations;
  double relative_score; // maximum absolute dual gradient relative to exit counts
};

namespace detail {
// Minimize the convex dual over log row multipliers, fixing the last
// coordinate. The Hessian is a weighted graph Laplacian with one row removed.
struct Dual {
  long double value = 0;
  Vector gradient;
  Matrix hessian;
  double score = 0;
};
inline Dual evaluate(const Matrix& c, const Vector& x) {
  Dual d{0, Vector(c.n), Matrix(c.n - 1), 0};
  Vector exits(c.n);
  for (std::size_t i = 0; i < c.n; ++i)
    for (std::size_t j = i + 1; j < c.n; ++j) {
      const double a = c(i, j), b = c(j, i), sum = a + b;
      if (!sum) continue;
      const double gap = x[i] - x[j], e = std::exp(-std::abs(gap));
      const double g = gap >= 0 ? (b - a * e) / (1 + e) : (b * e - a) / (1 + e);
      const double h = sum * e / ((1 + e) * (1 + e));
      d.value += sum * std::log1p(static_cast<long double>(e)) + (gap >= 0 ? b * gap : -a * gap);
      d.gradient[i] += g;
      d.gradient[j] -= g;
      d.hessian(i, i) += h;
      if (j < c.n - 1) {
        d.hessian(j, j) += h;
        d.hessian(i, j) = d.hessian(j, i) = -h;
      }
      exits[i] += a;
      exits[j] += b;
    }
  for (std::size_t i = 0; i < c.n; ++i)
    if (exits[i]) d.score = std::max(d.score, std::abs(d.gradient[i]) / exits[i]);
  d.gradient.pop_back();
  return d;
}
inline std::pair<Vector, Dual> optimize(const Matrix& c, std::size_t& steps, double tolerance, std::size_t max_steps) {
  Vector x(c.n);
  auto d = evaluate(c, x);
  while (d.score > tolerance) {
    if (steps >= max_steps) throw std::runtime_error("reversible likelihood iteration limit");
    const auto delta = calx::linalg::solve(d.hessian, d.gradient);
    const auto descent = std::inner_product(delta.begin(), delta.end(), d.gradient.begin(), 0.L);
    if (!(descent > 0 && std::isfinite(descent))) throw std::runtime_error("unresolved reversible likelihood curvature");
    double scale = 1;
    for (;; scale *= .5) {
      if (scale < 1e-12) throw std::runtime_error("reversible likelihood line search failed");
      auto trial = x;
      for (std::size_t i = 0; i < delta.size(); ++i)
        trial[i] -= scale * delta[i];
      auto candidate = evaluate(c, trial);
      if (candidate.value <= d.value - 1e-4L * scale * descent ||
          (candidate.value <= d.value + 1e-14L * std::abs(d.value) && candidate.score < d.score * .8)) {
        x = std::move(trial);
        d = std::move(candidate);
        break;
      }
    }
    ++steps;
  }
  return {std::move(x), std::move(d)};
}
} // namespace detail

inline Fit fit(const Matrix& counts, double interval, Constraint kind = Constraint::detailed_balance,
               double tolerance = 1.e-11, std::size_t max_steps = 100) {
  detail::weights(counts);
  detail::connected(counts);
  detail::require(kind == Constraint::detailed_balance || kind == Constraint::unrestricted, "invalid constraint");
  detail::require(interval > 0 && std::isfinite(interval) && tolerance > 0 && tolerance < 1 && max_steps,
                  "invalid estimation settings");
  const double largest = *std::max_element(counts.a.begin(), counts.a.end());
  detail::require(largest > 0, "no kinetic observations");
  auto c = counts;
  for (auto& v : c.a)
    v /= largest;
  std::size_t steps = 0;
  double score = 0;
  Matrix p = c;
  Vector stationary;
  if (kind == Constraint::detailed_balance) {
    const auto [log_lambda, dual] = detail::optimize(c, steps, tolerance, max_steps);
    score = dual.score;
    const auto offset = *std::min_element(log_lambda.begin(), log_lambda.end());
    for (std::size_t i = 0; i < p.n; ++i)
      for (std::size_t j = i; j < p.n; ++j) {
        const double factor = std::exp(offset - std::max(log_lambda[i], log_lambda[j]));
        const double divisor = 1 + std::exp(-std::abs(log_lambda[i] - log_lambda[j]));
        p(i, j) = p(j, i) = (c(i, j) + c(j, i)) * factor / divisor;
      }
  }
  Vector totals(p.n);
  for (std::size_t i = 0; i < p.n; ++i) {
    for (std::size_t j = 0; j < p.n; ++j)
      totals[i] += p(i, j);
    if (!(totals[i] > 0)) throw std::runtime_error("unresolved kinetic flux");
    for (std::size_t j = 0; j < p.n; ++j)
      p(i, j) /= totals[i];
  }
  if (kind == Constraint::detailed_balance) {
    const double norm = std::accumulate(totals.begin(), totals.end(), 0.);
    for (auto& v : totals)
      v /= norm;
    stationary = std::move(totals);
  }
  Model model(std::move(p), interval, std::move(stationary));
  long double ll = 0;
  for (std::size_t k = 0; k < counts.a.size(); ++k)
    if (counts.a[k] > 0) ll += static_cast<long double>(counts.a[k]) * std::log(model.transition().a[k]);
  return {std::move(model), detail::finite(ll), steps, score};
}

struct Mode {
  double eigenvalue;
  double decay_time; // Decay of magnitude. A negative eigenvalue alternates signs.
};

inline std::vector<Mode> relaxation(const Model& model) {
  const auto& p = model.transition();
  const auto& pi = model.population();
  auto symmetric = p;
  for (std::size_t i = 0; i < p.n; ++i)
    for (std::size_t j = 0; j < i; ++j) {
      const auto a = static_cast<long double>(pi[i]) * p(i, j);
      const auto b = static_cast<long double>(pi[j]) * p(j, i);
      detail::require(std::abs(a - b) <= 1.e-9L * std::max(a, b), "relaxation spectrum requires detailed balance");
      symmetric(i, j) = symmetric(j, i) = std::sqrt(p(i, j)) * std::sqrt(p(j, i));
    }
  auto e = calx::linalg::symmetric_eigen(symmetric);
  std::vector<Mode> modes;
  // Omit exactly one stationary mode. A second unit magnitude indicates
  // periodicity or a gap below the eigenproblem's working resolution.
  for (std::size_t i = 0; i + 1 < p.n; ++i) {
    const double v = e.values[i], r = std::abs(v);
    detail::require(std::isfinite(v) && r <= 1 + 1e-9, "invalid kinetic eigenvalue");
    const auto time = r >= 1 - 32 * std::numeric_limits<double>::epsilon()
                          ? std::numeric_limits<double>::infinity()
                          : (r == 0 ? 0. : detail::finite(-model.interval() / std::log(r)));
    modes.push_back({v, time});
  }
  std::sort(modes.begin(), modes.end(), [](auto a, auto b) { return std::abs(a.eigenvalue) > std::abs(b.eigenvalue); });
  return modes;
}

struct Prediction {
  double mean_total_variation; // Row distances weighted by observed origins.
  std::vector<std::optional<double>> by_origin;
  double unsupported_fraction; // mass observed at a zero-probability destination
  std::optional<double> mean_log_probability;
};

inline Prediction validate(const Model& model, const Matrix& observations, std::size_t steps = 1) {
  detail::weights(observations);
  const auto n = model.size();
  detail::require(steps > 0 && observations.n == n, "prediction horizon or dimension");
  const auto p = model.power(steps);
  long double total = 0, diff = 0, unsupported = 0, ll = 0;
  Prediction out{};
  out.by_origin.resize(n);
  for (std::size_t i = 0; i < n; ++i) {
    long double row = 0, error = 0;
    for (std::size_t j = 0; j < n; ++j)
      row += observations(i, j);
    if (!row) continue;
    total += row;
    for (std::size_t j = 0; j < n; ++j) {
      const auto c = observations(i, j);
      error += std::abs(c - row * p(i, j));
      if (p(i, j) > 0)
        ll += static_cast<long double>(c) * std::log(p(i, j));
      else
        unsupported += c;
    }
    out.by_origin[i] = double(error / (2 * row));
    diff += error;
  }
  detail::require(total > 0 && std::isfinite(total), "insufficient validation counts");
  out.mean_total_variation = detail::finite(diff / (2 * total));
  out.unsupported_fraction = detail::finite(unsupported / total);
  if (!unsupported) out.mean_log_probability = detail::finite(ll / total);
  return out;
}
} // namespace molecular_science::kinetics
