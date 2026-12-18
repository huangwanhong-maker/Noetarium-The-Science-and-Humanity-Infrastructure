// Conditional likelihood for multiple thermodynamic states, with a
// frame-dependent energy zero and first-order empirical derivatives.
// All energies are dimensionless, per state, on the same configurations.
#pragma once
#include <calx/linalg/cholesky.hpp>
#include <calx/linalg/eigen.hpp>
#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace molecular_science::reweighting {
using Values = std::vector<double>;
using View = std::span<const double>;
using Rows = std::vector<Values>;
using calx::linalg::Matrix;

struct Trajectory {
  std::size_t frames;
  std::vector<std::size_t> slots; // sampled state of each slot in a saved frame
};
struct Options {
  double tolerance = 1.e-12; // fractional residual and scaled Newton step
  double minimum_gap = 1.e-10;
  std::size_t iterations = 100, halvings = 30;
};
struct Estimate {
  double value;
  Values influence; // derivative w.r.t. frame-slot sample mass at unit mass
};
struct Support {
  double effective_count, largest_weight;
  Values fraction; // mass from each sampled state
};
struct Target {
  Estimate free_energy;
  Values probability, log_probability;
  Support support;
};

namespace detail {
inline void require(bool ok, const char* why) {
  if (!ok) throw std::invalid_argument(why);
}
inline void check(View a, std::size_t n) {
  require(n && a.size() == n, "reweighting: inconsistent samples");
  for (double x : a)
    require(std::isfinite(x), "reweighting: nonfinite input");
}
inline double number(long double v) {
  if (!std::isfinite(v) || std::abs(v) > std::numeric_limits<double>::max())
    throw std::overflow_error("reweighting: numerical range exceeded");
  return static_cast<double>(v);
}
inline double dot(View a, View b) {
  long double z = 0;
  for (std::size_t i = 0; i < a.size(); ++i)
    z += static_cast<long double>(a[i]) * b[i];
  return number(z);
}
inline double normalize(Values& log_p, Values& p) {
  const auto top = *std::max_element(log_p.begin(), log_p.end());
  long double sum = 0;
  p.resize(log_p.size());
  for (std::size_t i = 0; i < p.size(); ++i)
    sum += (p[i] = std::exp(log_p[i] - top));
  const auto log_sum = std::log(sum);
  for (std::size_t i = 0; i < p.size(); ++i) {
    p[i] = static_cast<double>(p[i] / sum);
    log_p[i] = number(static_cast<long double>(log_p[i]) - top - log_sum);
  }
  return number(top + log_sum);
}
struct Iteration {
  Values f, log_d, gradient;
  Rows q; // probabilities of origin conditional on the configuration
  double error = 0.;
};

inline Iteration evaluate(const Rows& reduced, const Values& counts, Values f) {
  const auto k = counts.size(), n = reduced.front().size();
  Iteration p{std::move(f), Values(n), Values(k - 1), Rows(k, Values(n))};
  Values terms(k), shift(k);
  std::vector<long double> totals(k);
  for (std::size_t i = 0; i < k; ++i)
    shift[i] = std::log(counts[i]) + p.f[i];
  for (std::size_t j = 0; j < n; ++j) {
    for (std::size_t i = 0; i < k; ++i)
      terms[i] = shift[i] - reduced[i][j];
    const auto max = *std::max_element(terms.begin(), terms.end());
    double sum = 0.;
    for (auto& v : terms)
      sum += (v = std::exp(v - max));
    p.log_d[j] = number(max + std::log(sum));
    for (std::size_t i = 0; i < k; ++i)
      totals[i] += (p.q[i][j] = terms[i] / sum);
  }
  for (std::size_t i = 0; i < k; ++i) {
    const auto residual = number(totals[i] - counts[i]);
    if (i) p.gradient[i - 1] = residual;
    p.error = std::max(p.error, std::abs(residual) / counts[i]);
  }
  return p;
}

// Form H as an overlap graph Laplacian. Summing positive edge weights
// on each diagonal avoids cancellation when a state is nearly isolated.
inline Matrix curvature(const Iteration& p) {
  Matrix h(p.q.size() - 1);
  for (std::size_t i = 1; i < p.q.size(); ++i)
    for (std::size_t j = 0; j < i; ++j) {
      const double v = dot(p.q[i], p.q[j]);
      h(i - 1, i - 1) += v;
      if (j) {
        h(j - 1, j - 1) += v;
        h(i - 1, j - 1) = h(j - 1, i - 1) = -v;
      }
    }
  return h;
}

inline bool improves(const Iteration& current, const Iteration& next, const Values& counts, long double descent) {
  long double change = 0;
  for (std::size_t i = 0; i < next.log_d.size(); ++i)
    change += static_cast<long double>(next.log_d[i]) - current.log_d[i];
  for (std::size_t i = 1; i < counts.size(); ++i)
    change -= static_cast<long double>(counts[i]) * (next.f[i] - current.f[i]);
  // Near the solution the change can fall below rounding in log_d.
  // Require a substantial gradient reduction in that regime.
  return change <= -1.e-4L * descent || (current.error < 1.e-6 && next.error <= .5 * current.error);
}
} // namespace detail

inline Estimate difference(const Estimate& a, const Estimate& b) {
  detail::check(a.influence, b.influence.size());
  detail::check(b.influence, a.influence.size());
  Estimate result{detail::number(static_cast<long double>(a.value) - b.value), a.influence};
  for (std::size_t i = 0; i < result.influence.size(); ++i)
    result.influence[i] = detail::number(static_cast<long double>(a.influence[i]) - b.influence[i]);
  return result;
}

// Use independent runs of arbitrary lengths. Within each run the
// configurations are in frame-major order, with the same slots throughout.
class Ensemble {
  std::vector<Trajectory> runs_;
  std::vector<std::size_t> origin_;
  Values counts_, base_, offset_, f_;
  Rows overlap_;
  detail::Iteration final_;
  calx::linalg::Cholesky factor_;
  double gap_ = 1.;
  std::size_t iterations_ = 0;

  void layout(std::size_t k, std::size_t n) {
    detail::require(k && n && k <= n && k <= std::numeric_limits<std::size_t>::max() / k,
                    "reweighting: invalid dimensions");
    counts_.resize(k);
    for (const auto& r : runs_) {
      detail::require(!r.slots.empty() && r.frames && r.frames <= (n - origin_.size()) / r.slots.size(),
                      "reweighting: invalid trajectory length");
      for (auto i : r.slots) {
        detail::require(i < k, "reweighting: unknown sampled state");
        counts_[i] += r.frames;
      }
      for (std::size_t t = 0; t < r.frames; ++t)
        origin_.insert(origin_.end(), r.slots.begin(), r.slots.end());
    }
    detail::require(origin_.size() == n && *std::min_element(counts_.begin(), counts_.end()) > 0,
                    "reweighting: every row must be sampled, all samples assigned");
  }
  void center(Rows& reduced) {
    const auto n = origin_.size();
    base_ = reduced.front();
    for (const auto& row : reduced) {
      detail::check(row, n);
      for (std::size_t j = 0; j < n; ++j)
        base_[j] = std::min(base_[j], row[j]);
    }
    for (auto& row : reduced) {
      for (std::size_t j = 0; j < n; ++j)
        row[j] = detail::number(static_cast<long double>(row[j]) - base_[j]);
      const auto z = *std::min_element(row.begin(), row.end());
      offset_.push_back(z);
      for (auto& v : row)
        v -= z;
    }
  }
  void optimize(const Rows& reduced, Options o) {
    auto p = detail::evaluate(reduced, counts_, Values(counts_.size()));
    for (;;) {
      auto factor = calx::linalg::cholesky(detail::curvature(p));
      if (!factor.positive_definite)
        throw std::domain_error("reweighting: singular overlap Laplacian, check intermediate states");
      const auto direction = calx::linalg::cholesky_solve(factor, p.gradient);
      if (!direction.empty()) detail::check(direction, p.gradient.size());
      double max_step = 0, relative_step = 0;
      for (std::size_t i = 0; i < direction.size(); ++i) {
        max_step = std::max(max_step, std::abs(direction[i]));
        relative_step = std::max(relative_step, std::abs(direction[i]) / (1. + std::abs(p.f[i + 1])));
      }
      if (p.error <= o.tolerance && relative_step <= o.tolerance) {
        final_ = std::move(p);
        factor_ = std::move(factor);
        break;
      }
      if (iterations_ == o.iterations) throw std::runtime_error("reweighting: Newton iteration limit");
      const double descent = detail::dot(direction, p.gradient);
      if (!(descent > 0 && max_step > 0)) throw std::runtime_error("reweighting: unresolved Newton direction");
      bool accepted = false;
      double a = std::min(1., 50. / max_step);
      for (std::size_t b = 0; b <= o.halvings; ++b, a *= .5) {
        auto trial = p.f;
        for (std::size_t i = 1; i < trial.size(); ++i)
          trial[i] -= a * direction[i - 1];
        auto candidate = detail::evaluate(reduced, counts_, std::move(trial));
        if (detail::improves(p, candidate, counts_, static_cast<long double>(a) * descent)) {
          p = std::move(candidate);
          accepted = true;
          break;
        }
      }
      if (!accepted) throw std::runtime_error("reweighting: line search stalled");
      ++iterations_;
    }
    for (std::size_t i = 0; i < counts_.size(); ++i)
      f_.push_back(detail::number((static_cast<long double>(offset_[i]) - offset_[0]) + final_.f[i]));
  }
  void diagnose(double minimum_gap) {
    const auto k = counts_.size();
    overlap_.assign(k, Values(k));
    Matrix gram(k);
    for (std::size_t i = 0; i < k; ++i)
      for (std::size_t j = 0; j <= i; ++j) {
        const auto joint = detail::dot(final_.q[i], final_.q[j]);
        gram(i, j) = gram(j, i) = joint / std::sqrt(counts_[i] * counts_[j]);
        overlap_[i][j] = joint / counts_[i];
        overlap_[j][i] = joint / counts_[j];
      }
    if (k > 1) gap_ = 1. - calx::linalg::symmetric_eigen(gram).values[k - 2];
    if (!(gap_ > minimum_gap)) throw std::domain_error("reweighting: insufficient overlap");
  }

  // Q^T H^{-1} rhs, with row zero removed to anchor the free energy.
  Values project(const Values& rhs) const {
    Values v(origin_.size());
    if (!rhs.empty()) {
      const auto a = calx::linalg::cholesky_solve(factor_, rhs);
      for (std::size_t j = 0; j < v.size(); ++j) {
        long double z = 0;
        for (std::size_t i = 0; i < a.size(); ++i)
          z += static_cast<long double>(a[i]) * final_.q[i + 1][j];
        v[j] = detail::number(z);
      }
    }
    return v;
  }

public:
  Ensemble(Rows reduced, std::vector<Trajectory> trajectories, Options options = {}) : runs_(std::move(trajectories)) {
    detail::require(!reduced.empty() && options.iterations && options.halvings <= 60 && options.tolerance > 0 &&
                        options.tolerance < 1.e-3 && options.minimum_gap >= 0 && options.minimum_gap < 1,
                    "reweighting: invalid states or solver controls");
    layout(reduced.size(), reduced.front().size());
    center(reduced);
    optimize(reduced, options);
    diagnose(options.minimum_gap);
  }

  const auto& trajectories() const { return runs_; }
  const auto& origin() const { return origin_; }
  const auto& free_energies() const { return f_; }
  const auto& overlap() const { return overlap_; }
  double gap() const { return gap_; }
  std::size_t iterations() const { return iterations_; }
  double error() const { return final_.error; }

  // Sensitivities are only identifiable for redistributions of mass
  // that preserve counts. Center by trajectory when estimating variance.
  Estimate state(std::size_t i) const {
    detail::require(i < f_.size(), "reweighting: unknown thermodynamic state");
    Values rhs(f_.size() - 1);
    if (i) rhs[i - 1] = -1.;
    return {f_[i], project(rhs)};
  }
  // Chain rule for a functional of the unnormalized target weights.
  // Supply its fixed-normalizer derivative with respect to sample mass,
  // including the functional's own ratio normalization where applicable.
  Estimate propagate(double value, Values direct) const {
    detail::check(direct, origin_.size());
    Values rhs(f_.size() - 1);
    for (std::size_t i = 1; i < f_.size(); ++i)
      rhs[i - 1] = detail::dot(final_.q[i], direct);
    auto row = project(rhs);
    for (std::size_t i = 0; i < row.size(); ++i)
      row[i] = detail::number(static_cast<long double>(row[i]) + direct[i]);
    return {detail::number(value), std::move(row)};
  }
  Support support(View probability) const {
    detail::check(probability, origin_.size());
    Support out{0., 0., Values(f_.size())};
    long double sum = 0;
    for (std::size_t j = 0; j < probability.size(); ++j) {
      const auto p = probability[j];
      detail::require(p >= 0, "reweighting: negative probability");
      sum += p;
      out.fraction[origin_[j]] += p;
      out.largest_weight = std::max(out.largest_weight, p);
    }
    detail::require(std::abs(sum - 1.) < 1.e-8, "reweighting: weights must sum to one");
    out.effective_count = 1. / detail::dot(probability, probability);
    return out;
  }
  Target target(View reduced) const {
    detail::check(reduced, origin_.size());
    Target out;
    auto& logs = out.log_probability;
    for (std::size_t j = 0; j < origin_.size(); ++j)
      logs.push_back(detail::number(static_cast<long double>(reduced[j]) - base_[j]));
    const auto shift = *std::min_element(logs.begin(), logs.end());
    for (std::size_t j = 0; j < logs.size(); ++j)
      logs[j] = detail::number((static_cast<long double>(shift) - logs[j]) - final_.log_d[j]);
    const auto logz = detail::normalize(logs, out.probability);
    out.support = support(out.probability);
    auto derivative = out.probability;
    for (auto& v : derivative)
      v = -v;
    out.free_energy =
        propagate(detail::number((static_cast<long double>(shift) - offset_[0]) - logz), std::move(derivative));
    return out;
  }
  Estimate mean(View reduced, View observable) const {
    detail::check(observable, origin_.size());
    auto p = target(reduced).probability;
    const auto mean = detail::dot(p, observable);
    for (std::size_t j = 0; j < p.size(); ++j)
      p[j] = detail::number(p[j] * (static_cast<long double>(observable[j]) - mean));
    return propagate(mean, std::move(p));
  }
};
} // namespace molecular_science::reweighting
