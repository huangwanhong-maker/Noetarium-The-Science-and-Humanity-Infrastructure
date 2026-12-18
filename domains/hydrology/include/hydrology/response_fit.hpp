#pragma once
// Nonnegative, unit-volume hydrograph identification with an exact
// active-set sensitivity interval. See response.md.
#include <hydrology/response.hpp>

#include <calx/linalg/qr.hpp>

namespace hydrology::response {

// Measure the average amount per interval in [first,end). Finite
// negative readings are permitted. Exclude missing windows explicitly.
struct Measurement {
  std::size_t first, end;
  double value, weight = 1;
};
struct Experiment {
  Vector source;
  std::vector<Measurement> readings;
};

struct Estimate {
  Kernel kernel;
  std::size_t observations = 0, rank = 0, iterations = 0;
  double weighted_error = 0, penalty = 0, gap = 0;
  Vector slack; // nonnegative reduced costs of inactive bins, zero at support
};

struct Change {
  Vector derivative;
  double lower = -std::numeric_limits<double>::infinity();
  double upper = std::numeric_limits<double>::infinity();
};

class Identification {
  using Matrix = calx::linalg::Rectangular;
  using Set = std::vector<std::size_t>;
  Matrix design_;
  Vector y_, scales_;
  Estimate fit_;
  Set active_;
  double scale_ = 0, column_scale_ = 0;

  static Matrix allocate(std::size_t m, std::size_t n) {
    if (n && m > Vector{}.max_size() / n) throw std::length_error("response design too large");
    return Matrix(m, n);
  }

  // Anchor the simplex at the last coordinate of this support. QR
  // works on column contrasts, avoiding the normal equations.
  calx::linalg::Qr basis(const Set& support, std::size_t rows) const {
    auto a = allocate(rows, support.size() - 1);
    for (std::size_t i = 0; i < rows; ++i)
      for (std::size_t j = 0; j + 1 < support.size(); ++j)
        a(i, j) = design_(i, support[j]) - design_(i, support.back());
    return calx::linalg::qr(std::move(a));
  }

  Vector restricted(const Set& support, Vector rhs, double sum) const {
    Vector candidate(design_.cols);
    auto anchor = support.back();
    if (support.size() == 1) {
      candidate[anchor] = sum;
      return candidate;
    }
    for (std::size_t i = 0; i < rhs.size(); ++i)
      rhs[i] -= sum * design_(i, anchor);
    auto qr = basis(support, design_.rows);
    if (qr.rank + 1 < support.size()) throw std::runtime_error("rank deficient response support");
    auto beta = calx::linalg::least_squares(qr, rhs);
    long double remainder = sum;
    for (std::size_t j = 0; j < beta.size(); ++j) {
      candidate[support[j]] = detail::finite(beta[j]);
      remainder -= beta[j];
    }
    candidate[anchor] = detail::finite(static_cast<double>(remainder));
    return candidate;
  }

  Vector residual(const Vector& w, const Vector& rhs) const {
    Vector r(design_.rows);
    for (std::size_t i = 0; i < r.size(); ++i) {
      long double v = -rhs[i];
      for (std::size_t j = 0; j < w.size(); ++j)
        v += static_cast<long double>(w[j]) * design_(i, j);
      r[i] = detail::finite(static_cast<double>(v));
    }
    return r;
  }

  Vector gradient(const Vector& r) const {
    Vector g(design_.cols);
    for (std::size_t j = 0; j < g.size(); ++j) {
      long double v = 0;
      for (std::size_t i = 0; i < r.size(); ++i)
        v += static_cast<long double>(r[i]) * design_(i, j);
      g[j] = detail::finite(static_cast<double>(v));
    }
    return g;
  }

  void solve(std::size_t budget) {
    const auto n = design_.cols;
    auto& w = fit_.kernel.fraction;
    w.assign(n, 1. / n);
    active_.resize(n);
    std::iota(active_.begin(), active_.end(), 0);
    fit_.rank = basis(active_, fit_.observations).rank;
    if (basis(active_, design_.rows).rank + 1 < n)
      throw std::invalid_argument("unresolved travel times: reduce support or add smoothing");
    // Walk from a feasible simplex point to the affine least-squares
    // minimizer. Drop the first blocking bin, or add a violating bin.
    for (std::size_t k = 0; k < budget; ++k) {
      fit_.iterations = k + 1;
      Vector candidate = restricted(active_, y_, 1.);
      double alpha = 1;
      std::size_t block = n;
      for (auto j : active_) {
        if (candidate[j] >= 0) continue;
        double a = w[j] / (w[j] - candidate[j]);
        if (a <= alpha) {
          alpha = a;
          block = j;
        }
      }
      if (block != n) {
        for (auto j : active_)
          w[j] = std::max(0., std::lerp(w[j], candidate[j], alpha));
        w[block] = 0;
        active_.erase(std::find(active_.begin(), active_.end(), block));
        continue;
      }
      w = std::move(candidate);
      auto r = residual(w, y_), g = gradient(r);
      double lambda = std::inner_product(w.begin(), w.end(), g.begin(), 0.);
      double tolerance =
          128 * std::numeric_limits<double>::epsilon() * static_cast<double>(design_.rows) * (column_scale_ / scale_);
      std::size_t enter = n;
      double slope = -tolerance;
      for (std::size_t j = 0; j < n; ++j)
        if (g[j] - lambda < slope && std::find(active_.begin(), active_.end(), j) == active_.end()) {
          slope = g[j] - lambda;
          enter = j;
        }
      if (enter != n) {
        active_.push_back(enter);
        continue;
      }
      fit_.kernel.validate();
      double gap = std::max(0., lambda - *std::min_element(g.begin(), g.end()));
      if (gap > 10 * tolerance) throw std::runtime_error("response optimality check failed");
      fit_.gap = detail::finite(gap * scale_ * scale_);
      fit_.slack.resize(n);
      for (std::size_t j = 0; j < n; ++j)
        fit_.slack[j] = detail::finite(std::max(0., g[j] - lambda) * scale_ * scale_);
      for (auto j : active_)
        fit_.slack[j] = 0;
      for (std::size_t i = 0; i < r.size(); ++i) {
        double e = scale_ * r[i];
        auto& sum = i < fit_.observations ? fit_.weighted_error : fit_.penalty;
        sum = detail::finite(sum + e * e);
      }
      return;
    }
    throw std::runtime_error("response active-set budget exhausted");
  }

public:
  Identification(std::span<const Experiment> events, std::size_t bins, double smooth = 0, std::size_t budget = 10000) {
    if (events.empty() || !bins || !detail::nonnegative(smooth)) throw std::invalid_argument("invalid response fit");
    for (const auto& e : events) {
      if (e.source.empty() || e.readings.empty()) throw std::invalid_argument("empty response experiment");
      for (double v : e.source)
        if (!detail::nonnegative(v)) throw std::invalid_argument("invalid response input");
      if (e.readings.size() > Vector{}.max_size() - fit_.observations) throw std::length_error("response data too large");
      fit_.observations += e.readings.size();
    }
    const auto extra = smooth > 0 ? bins - 1 : 0;
    if (extra > Vector{}.max_size() - fit_.observations) throw std::length_error("response support too large");
    design_ = allocate(fit_.observations + extra, bins);
    y_.resize(design_.rows);
    std::size_t row = 0;
    bool excitation = false;
    for (const auto& e : events) {
      for (auto q : e.readings) {
        if (q.end <= q.first || !detail::positive(q.weight) || !std::isfinite(q.value))
          throw std::invalid_argument("invalid response observation");
        double root = std::sqrt(q.weight);
        scales_.push_back(root);
        y_[row] = detail::finite(q.value * root);
        for (std::size_t j = 0; j < bins && j < q.end; ++j) {
          auto start = q.first > j ? q.first - j : 0;
          auto end = std::min(q.end - j, e.source.size());
          long double total = 0;
          for (std::size_t i = start; i < end; ++i)
            total += e.source[i];
          design_(row, j) = detail::finite(static_cast<double>(root * (total / (q.end - q.first))));
          excitation |= design_(row, j) > 0;
        }
        ++row;
      }
    }
    if (!excitation) throw std::invalid_argument("no supplied water reaches an observed interval");
    for (std::size_t i = 0; i < extra; ++i) {
      design_(row + i, i) = -std::sqrt(smooth);
      design_(row + i, i + 1) = std::sqrt(smooth);
    }
    for (double v : design_.a)
      scale_ = std::max(scale_, std::abs(v));
    column_scale_ = scale_;
    for (double v : y_)
      scale_ = std::max(scale_, std::abs(v));
    for (double& v : design_.a)
      v /= scale_;
    for (double& v : y_)
      v /= scale_;
    solve(budget);
  }

  [[nodiscard]] const Estimate& estimate() const& { return fit_; }
  [[nodiscard]] Estimate estimate() && { return std::move(fit_); }

  // Perturb raw observations by t*direction. On the returned interval,
  // k(t)=k(0)+t*derivative satisfies primal feasibility and the dual
  // inequalities. At an endpoint an active bin may hit zero or enter.
  [[nodiscard]] Change response(std::span<const double> direction) const {
    if (direction.size() != fit_.observations) throw std::invalid_argument("wrong response perturbation size");
    Vector dy(y_.size());
    for (std::size_t i = 0; i < direction.size(); ++i)
      dy[i] = detail::finite(direction[i] * scales_[i] / scale_);
    Change change{restricted(active_, dy, 0.)};
    auto dg = gradient(residual(change.derivative, dy));
    auto bound = [&](double a, double b) {
      if (b > 0) change.lower = std::max(change.lower, -a / b);
      if (b < 0) change.upper = std::min(change.upper, -a / b);
    };
    for (std::size_t j = 0; j < design_.cols; ++j) {
      if (std::find(active_.begin(), active_.end(), j) != active_.end())
        bound(fit_.kernel.fraction[j], change.derivative[j]);
      else
        bound(fit_.slack[j], detail::finite((dg[j] - dg[active_.back()]) * scale_ * scale_));
    }
    return change;
  }
};
} // namespace hydrology::response
