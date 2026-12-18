// Design a network on the historical ensemble alone. Outcomes and
// observed target values do not enter the decision rule.
#pragma once
#include <climate/reconstruction/archive.hpp>

namespace climate::reconstruction {

// A weighted A-criterion. One case may represent one season, one choice
// of ensemble, one noise model or one exogenous availability pattern.
class NetworkCase {
  Vector weights_, sd_;
  Matrix joint_;      // forecast measurement correlation, including noise
  Rectangular cross_; // target covariances with standardized measurements
  std::vector<bool> available_;
  double prior_ = 0;

public:
  NetworkCase(const Trajectories& t, Matrix error, Vector target_weights, std::vector<bool> available = {},
              double inflation = 1)
      : weights_(std::move(target_weights)), available_(std::move(available)) {
    const auto& x = t.targets;
    const auto& y = t.predictions;
    detail::layout(x);
    detail::layout(y);
    const size_t m = y.rows, n = x.cols, p = x.rows;
    detail::require(y.cols == n && n >= 2 && weights_.size() == p && error.n == m && error.a.size() % m == 0 &&
                        error.a.size() / m == m,
                    "network: inconsistent covariance dimensions");
    detail::require(inflation > 0 && std::isfinite(inflation), "network: positive covariance inflation");
    if (available_.empty()) available_.assign(m, true);
    detail::require(available_.size() == m, "network: availability mask");
    for (size_t i = 0; i < m; ++i)
      for (size_t j = 0; j <= i; ++j) {
        detail::require(std::isfinite(error(i, j)) && error(i, j) == error(j, i),
                        "network: finite symmetric errors required");
      }
    detail::require(calx::linalg::cholesky(error).positive_definite,
                    "network: error covariance must be positive definite");
    auto center = [&](Rectangular z) {
      for (size_t i = 0; i < z.rows; ++i) {
        const auto anchor = z(i, 0);
        long double offset = 0;
        for (size_t k = 0; k < n; ++k) {
          detail::require(std::isfinite(z(i, k)), "network: nonfinite member");
          offset += static_cast<long double>(z(i, k)) - anchor;
        }
        for (size_t k = 0; k < n; ++k)
          z(i, k) = detail::number((static_cast<long double>(z(i, k)) - anchor) - offset / n);
      }
      return z;
    };
    const auto a = center(x), b = center(y);
    auto cov = [&](const Rectangular& u, size_t i, const Rectangular& v, size_t j) {
      long double sum = 0;
      for (size_t k = 0; k < n; ++k)
        sum += static_cast<long double>(u(i, k)) * v(j, k);
      return detail::number(sum * inflation / (n - 1));
    };
    sd_.resize(m);
    auto& sd = sd_;
    joint_ = Matrix::identity(m);
    cross_ = Rectangular(p, m);
    for (size_t i = 0; i < m; ++i) {
      sd[i] = std::sqrt(detail::number(static_cast<long double>(error(i, i)) + cov(b, i, b, i)));
      for (size_t j = 0; j < i; ++j)
        joint_(i, j) = joint_(j, i) =
            detail::number((static_cast<long double>(error(i, j)) + cov(b, i, b, j)) / sd[i] / sd[j]);
    }
    long double initial = 0;
    bool weighted = false;
    for (size_t i = 0; i < p; ++i) {
      detail::require(weights_[i] >= 0 && std::isfinite(weights_[i]), "network: invalid target weight");
      weighted |= weights_[i] > 0;
      initial += static_cast<long double>(cov(a, i, a, i)) * weights_[i];
      for (size_t j = 0; j < m; ++j)
        cross_(i, j) = detail::number(static_cast<long double>(cov(a, i, b, j)) / sd[j]);
    }
    detail::require(weighted, "network: no positive target weights");
    prior_ = detail::number(initial);
  }

  size_t candidates() const { return joint_.n; }
  double prior() const { return prior_; }

private:
  std::pair<std::vector<size_t>, calx::linalg::Cholesky> factor(std::span<const size_t> selected) const {
    std::vector<bool> seen(candidates());
    std::vector<size_t> use;
    for (size_t i : selected) {
      detail::require(i < candidates() && !seen[i], "network: invalid sensor subset");
      seen[i] = true;
      if (available_[i]) use.push_back(i);
    }
    const size_t m = use.size();
    std::sort(use.begin(), use.end());
    Matrix s(m);
    for (size_t i = 0; i < m; ++i)
      for (size_t j = 0; j <= i; ++j)
        s(i, j) = joint_(use[i], use[j]);
    auto f = calx::linalg::cholesky(s);
    if (!f.positive_definite) throw std::runtime_error("network: unresolved joint covariance");
    return {std::move(use), std::move(f)};
  }

public:
  // Derivative of the target posterior means with respect to readings
  // in their original units. Undeployed or failed channels have zeros.
  Rectangular gain(std::span<const size_t> selected) const {
    const auto [use, f] = factor(selected);
    Rectangular g(cross_.rows, candidates());
    if (use.empty()) return g;
    Vector rhs(use.size());
    for (size_t k = 0; k < cross_.rows; ++k) {
      for (size_t j = 0; j < use.size(); ++j)
        rhs[j] = cross_(k, use[j]);
      const auto response = calx::linalg::cholesky_solve(f, rhs);
      for (size_t j = 0; j < use.size(); ++j)
        g(k, use[j]) = detail::number(response[j] / sd_[use[j]]);
    }
    return g;
  }

  // Sum of weighted marginal posterior variances on the active subset.
  double remaining(std::span<const size_t> selected) const {
    const auto [use, f] = factor(selected);
    const size_t m = use.size();
    if (!m) return prior_;
    std::vector<long double> z(m);
    long double gain = 0;
    for (size_t k = 0; k < cross_.rows; ++k) {
      if (weights_[k] == 0) continue;
      for (size_t i = 0; i < m; ++i) {
        long double v = cross_(k, use[i]);
        for (size_t j = 0; j < i; ++j)
          v -= f.l(i, j) * z[j];
        z[i] = v / f.l(i, i);
        gain += weights_[k] * z[i] * z[i];
      }
    }
    const double value = detail::number(prior_ - gain);
    if (value < -512. * m * std::numeric_limits<double>::epsilon() * prior_)
      throw std::runtime_error("network: unresolved posterior variance");
    return std::max(0., value);
  }
};

struct ErrorBudget {
  double noiseless;   // squared error with noiseless readings
  double measurement; // added MSE from the supplied random perturbations
  double expected() const { return detail::number(static_cast<long double>(noiseless) + measurement); }
};

// True readings may have a different covariance from that assumed in the
// design. A factor B represents zero-mean error with covariance B B'.
inline std::vector<ErrorBudget> replay_error(const Rectangular& gain, std::span<const double> prior,
                                             std::span<const double> innovation, std::span<const double> truth,
                                             const Rectangular& factor) {
  detail::layout(gain);
  detail::layout(factor);
  detail::require(prior.size() == gain.rows && truth.size() == gain.rows && innovation.size() == gain.cols &&
                      factor.rows == gain.cols,
                  "network: inconsistent replay dimensions");
  std::vector<ErrorBudget> out;
  for (size_t i = 0; i < gain.rows; ++i) {
    long double d = static_cast<long double>(prior[i]) - truth[i];
    long double variance = 0;
    for (size_t j = 0; j < gain.cols; ++j)
      d += static_cast<long double>(gain(i, j)) * innovation[j];
    for (size_t k = 0; k < factor.cols; ++k) {
      long double v = 0;
      for (size_t j = 0; j < gain.cols; ++j)
        v += static_cast<long double>(gain(i, j)) * factor(j, k);
      variance += v * v;
    }
    out.push_back({detail::number(d * d), detail::number(variance)});
  }
  return out;
}

enum class Objective { mean, worst };
struct Plan {
  std::vector<size_t> sensors;
  uint64_t spent = 0;
  double loss = 0;
  Vector by_case;
};

struct Search {
  Plan greedy, best;
  size_t evaluated = 0;
  bool exhaustive = false;
  double lower = 0;
};

class Design {
  std::vector<NetworkCase> cases_;
  std::vector<uint64_t> costs_;
  Objective mode_;
  Vector probabilities_;

public:
  Design(std::vector<NetworkCase> cases, std::vector<uint64_t> costs, Objective mode = Objective::mean,
         Vector probabilities = {})
      : cases_(std::move(cases)), costs_(std::move(costs)), mode_(mode), probabilities_(std::move(probabilities)) {
    detail::require(!cases_.empty() && !costs_.empty(), "network: empty design");
    for (auto c : costs_)
      detail::require(c != 0, "network: costs are positive integer units");
    for (const auto& c : cases_)
      detail::require(c.candidates() == costs_.size(), "network: inconsistent candidate lists");
    detail::require(mode_ == Objective::mean || mode_ == Objective::worst, "network: unknown objective");
    detail::require(probabilities_.empty() || mode_ == Objective::mean, "network: worst case has no probabilities");
    if (probabilities_.empty()) probabilities_.assign(cases_.size(), 1.);
    detail::require(probabilities_.size() == cases_.size(), "network: case weights");
    long double sum = 0;
    for (double w : probabilities_) {
      detail::require(std::isfinite(w) && w >= 0, "network: invalid case weight");
      sum += w;
    }
    detail::require(sum > 0 && std::isfinite(sum), "network: case weight total");
    for (double& w : probabilities_)
      w = double(w / sum);
  }

  Plan evaluate(std::vector<size_t> selected) const {
    std::sort(selected.begin(), selected.end());
    Plan a;
    a.sensors = std::move(selected);
    for (auto i : a.sensors) {
      detail::require(i < costs_.size(), "network: sensor index");
      if (costs_[i] > std::numeric_limits<uint64_t>::max() - a.spent)
        throw std::overflow_error("network: investment overflows");
      a.spent += costs_[i];
    }
    long double loss = 0;
    for (size_t j = 0; j < cases_.size(); ++j) {
      const double v = cases_[j].remaining(a.sensors);
      a.by_case.push_back(v);
      if (mode_ == Objective::mean)
        loss += probabilities_[j] * static_cast<long double>(v);
      else
        loss = std::max(loss, static_cast<long double>(v));
    }
    a.loss = detail::number(loss);
    return a;
  }

  // Greedy improvement per unit cost can miss complementarities. Compare
  // against all affordable sets for small problems. With a finite cap the
  // free, fully instrumented network supplies a lower bound.
  Search solve(uint64_t budget, size_t max_evaluations = 100000) const {
    Search result;
    const size_t n = costs_.size();
    auto better = [](const Plan& a, const Plan& b) {
      if (a.loss != b.loss) return a.loss < b.loss;
      if (a.spent != b.spent) return a.spent < b.spent;
      return a.sensors < b.sensors;
    };
    result.greedy = evaluate({});
    for (;;) {
      auto next = result.greedy;
      double ratio = 0;
      for (size_t i = 0; i < n; ++i) {
        auto selected = result.greedy.sensors;
        if (costs_[i] > budget - result.greedy.spent || std::binary_search(selected.begin(), selected.end(), i)) continue;
        selected.push_back(i);
        auto p = evaluate(std::move(selected));
        const double r = (result.greedy.loss - p.loss) / costs_[i];
        if (r > ratio || (r == ratio && better(p, next))) {
          next = std::move(p);
          ratio = r;
        }
      }
      if (ratio <= 0) break;
      result.greedy = std::move(next);
    }
    result.best = result.greedy;
    std::vector<size_t> subset;
    // Lexicographic depth-first traversal with an explicit stack.
    size_t start = 0;
    uint64_t spent = 0;
    bool visit = true;
    while (true) {
      if (visit) {
        if (result.evaluated == max_evaluations) break;
        auto trial = evaluate(subset);
        ++result.evaluated;
        if (better(trial, result.best)) result.best = std::move(trial);
      }
      while (start < n && costs_[start] > budget - spent)
        ++start;
      if (start < n) {
        subset.push_back(start);
        spent += costs_[start++];
        visit = true;
      } else if (subset.empty()) {
        result.exhaustive = true;
        break;
      } else {
        start = subset.back() + 1;
        spent -= costs_[subset.back()];
        subset.pop_back();
        visit = false;
      }
    }
    if (result.exhaustive)
      result.lower = result.best.loss;
    else {
      std::vector<size_t> all;
      for (size_t i = 0; i < n; ++i)
        if (costs_[i] <= budget) all.push_back(i);
      // No need to sum the (potentially overflowing) total purchase cost.
      long double lower = 0;
      for (size_t j = 0; j < cases_.size(); ++j) {
        const long double v = cases_[j].remaining(all);
        if (mode_ == Objective::mean)
          lower += probabilities_[j] * v;
        else
          lower = std::max(lower, v);
      }
      result.lower = std::min(detail::number(lower), result.best.loss);
    }
    return result;
  }
};
} // namespace climate::reconstruction
