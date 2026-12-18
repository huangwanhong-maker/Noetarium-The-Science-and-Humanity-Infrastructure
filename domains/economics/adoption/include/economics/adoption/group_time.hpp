// Weighted two-period comparisons inside a staggered policy rollout.
// A row is one unit's full history. See adoption/README.md for assumptions.
#pragma once

#include <tyche/regression/glm.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <map>
#include <numeric>
#include <optional>
#include <set>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace economics::adoption {
using Series = std::vector<double>;
using Cluster = std::int64_t;

struct Unit {
  Cluster cluster = 0;
  std::optional<int> first; // nominal first adoption index, nullopt for never
  Series outcome;
  Series covariates{}; // fixed pre-policy characteristics, no intercept
  double weight = 1;
  std::optional<int> donor_stop{}; // ineligible as a comparison from here
};
using Panel = std::vector<Unit>;

enum class Method { unadjusted, regression, odds, doubly_robust };
enum class Controls { never, not_yet };
struct Design {
  Method method = Method::doubly_robust;
  Controls controls = Controls::never;
  int anticipation = 0;        // e=0 is first potentially affected date
  double overlap_floor = 1e-8; // reject, never silently truncate
};

struct Estimate {
  double value = 0;
  Series score; // derivative with respect to log unit weight
};
struct Support {
  std::size_t treated = 0, controls = 0;
  std::size_t treated_clusters = 0, control_clusters = 0;
  double treated_mass = 0;
  double effective_treated = 0, effective_controls = 0;
  double largest_treated_cluster = 0, largest_control_cluster = 0;
  double negative_control_mass = 0; // linear outcome representation
  double min_propensity = 0, max_propensity = 0;
  Series imbalance_before, imbalance_after; // contrasts in within-sample SD units
};
struct Cell {
  int group = 0, period = 0, base = 0, donor_through = 0;
  Estimate effect;
  Support support;
  Series treated_weights, control_weights; // normalized separately, in panel order
  Series outcome_loading;                  // signed loading on (Y_period - Y_base)
};

namespace detail {
inline void require(bool ok, const char* message) {
  if (!ok) throw std::invalid_argument(std::string("adoption: ") + message);
}
inline double number(long double x) {
  if (!std::isfinite(x) || std::abs(x) > std::numeric_limits<double>::max())
    throw std::overflow_error("adoption: nonfinite result");
  return static_cast<double>(x);
}
inline void finite(std::span<const double> x) {
  for (double y : x)
    require(std::isfinite(y), "nonfinite observation");
}
inline int validate(const Panel& p, Design o) {
  require(!p.empty(), "empty panel");
  auto n = p.front().outcome.size();
  require(n >= 2 && n <= static_cast<std::size_t>(std::numeric_limits<int>::max()), "invalid number of periods");
  require(o.anticipation >= 0 && o.anticipation < static_cast<int>(n) - 1, "invalid anticipation window");
  require(o.overlap_floor > 0 && o.overlap_floor < .5, "invalid overlap threshold");
  require(o.method == Method::unadjusted || o.method == Method::odds || o.method == Method::regression ||
              o.method == Method::doubly_robust,
          "unknown estimator");
  require(o.controls == Controls::never || o.controls == Controls::not_yet, "unknown comparison group");
  for (const auto& u : p) {
    require(u.outcome.size() == n && u.covariates.size() == p.front().covariates.size(),
            "unbalanced panel or inconsistent covariates");
    require(!u.first || (*u.first > o.anticipation && *u.first < static_cast<int>(n)),
            "adoption needs an observed clean base");
    require(!u.donor_stop || (*u.donor_stop >= 0 && *u.donor_stop <= static_cast<int>(n)), "invalid donor cutoff");
    require(u.weight > 0 && std::isfinite(u.weight), "invalid population weight");
    finite(u.outcome);
    finite(u.covariates);
  }
  return static_cast<int>(n);
}

inline bool donor(const Unit& u, int group, int end, Design o) {
  if (u.first == group || (u.donor_stop && *u.donor_stop <= end)) return false;
  return !u.first || (o.controls == Controls::not_yet && *u.first - o.anticipation > end);
}

inline double inner(std::span<const double> a, std::span<const double> b) {
  long double sum = 0;
  for (std::size_t j = 0; j < a.size(); ++j)
    sum += static_cast<long double>(a[j]) * b[j];
  return number(sum);
}
inline Series multiply(const calx::linalg::Matrix& a, const Series& b) {
  Series out(b.size());
  for (std::size_t i = 0; i < b.size(); ++i)
    out[i] = inner(std::span(a.a).subspan(i * a.n, a.n), b);
  return out;
}
inline double effective(const Series& q) { return number(1.L / inner(q, q)); }
inline double maximum(const std::map<Cluster, double>& weights) {
  double a = 0;
  for (auto [id, w] : weights)
    a = std::max(a, w);
  return a;
}

inline Cell fit(const Panel& p, int g, int t, int through, Design o) {
  Cell r;
  r.group = g;
  r.period = t;
  r.base = g - o.anticipation - 1;
  r.donor_through = through;
  auto& s = r.support;
  std::vector<std::size_t> rows;
  long double treated_sum = 0;
  double max_weight = 0;
  for (std::size_t i = 0; i < p.size(); ++i) {
    const auto& u = p[i];
    if (u.first == g) {
      ++s.treated;
      treated_sum += u.weight;
    } else if (donor(u, g, through, o))
      ++s.controls;
    else
      continue;
    rows.push_back(i);
    max_weight = std::max(max_weight, u.weight);
  }
  if (!s.treated || !s.controls) throw std::domain_error("adoption: empty cohort or comparison group");
  s.treated_mass = number(treated_sum);
  auto n = rows.size();
  auto k = p.front().covariates.size() + 1;
  bool odds = k > 1 && (o.method == Method::odds || o.method == Method::doubly_robust);
  bool regression = k > 1 && (o.method == Method::regression || o.method == Method::doubly_robust);
  require(n <= std::numeric_limits<std::size_t>::max() / k, "design matrix too large");
  require(!odds || n > k, "propensity model needs residual degrees of freedom");
  require(!regression || s.controls > k, "comparison regression needs residual degrees of freedom");

  // Recenter and scale without population weights. This leaves the fitted
  // column space fixed under log-weight perturbations.
  using calx::linalg::Rectangular;
  Rectangular X(n, k);
  for (std::size_t i = 0; i < n; ++i)
    X(i, 0) = 1;
  for (std::size_t j = 1; j < k; ++j) {
    long double mean = 0, sd = 0;
    for (auto i : rows)
      mean += p[i].covariates[j - 1];
    mean /= n;
    for (auto i : rows)
      sd = std::hypot(sd, p[i].covariates[j - 1] - mean);
    sd /= std::sqrt(static_cast<long double>(n));
    if ((odds || regression) && !(sd > 0 && std::isfinite(sd)))
      throw std::domain_error("adoption: constant or unresolved covariate");
    for (std::size_t i = 0; i < n; ++i)
      X(i, j) = sd > 0 ? number((p[rows[i]].covariates[j - 1] - mean) / sd) : 0;
  }
  auto x = [&](std::size_t i) { return std::span<const double>(X.a).subspan(i * k, k); };
  Series w(n), d(n), delta(n);
  double sum_t = 0, sum_c = 0;
  for (std::size_t i = 0; i < n; ++i) {
    const auto& u = p[rows[i]];
    d[i] = u.first == g;
    w[i] = u.weight / max_weight;
    require(w[i] > 0, "unresolved weight ratio");
    (d[i] ? sum_t : sum_c) += w[i];
    delta[i] = number(static_cast<long double>(u.outcome[t]) - u.outcome[r.base]);
  }

  Series ps(n, sum_t / (sum_t + sum_c)), residual = delta;
  calx::linalg::Matrix information, gram;
  if (odds) {
    tyche::regression::GlmOptions opt;
    opt.family = tyche::regression::Family::binomial;
    opt.weights = w;
    auto model = tyche::regression::glm(X, d, opt);
    if (!model.converged || model.rank != k) throw std::domain_error("adoption: propensity fit failed");
    ps = std::move(model.fitted);
    information = std::move(model.xtx_inverse);
  }
  auto [minp, maxp] = std::minmax_element(ps.begin(), ps.end());
  s.min_propensity = *minp;
  s.max_propensity = *maxp;
  if (regression) {
    Rectangular control(s.controls, k);
    Series change;
    tyche::regression::OlsOptions opt;
    for (std::size_t i = 0; i < n; ++i)
      if (!d[i]) {
        for (std::size_t j = 0; j < k; ++j)
          control(change.size(), j) = X(i, j);
        change.push_back(delta[i]);
        opt.weights.push_back(w[i]);
      }
    auto model = tyche::regression::ols(control, change, opt);
    if (model.rank != k) throw std::domain_error("adoption: deficient outcome regression");
    gram = std::move(model.xtx_inverse);
    for (std::size_t i = 0; i < n; ++i)
      residual[i] = number(delta[i] - inner(x(i), model.beta));
  }

  // Normalized control odds and treated population weights.
  Series a(n), b(n);
  long double total = 0;
  for (std::size_t i = 0; i < n; ++i) {
    if ((odds || (k == 1 && (o.method == Method::odds || o.method == Method::doubly_robust))) &&
        !(ps[i] > o.overlap_floor && ps[i] < 1 - o.overlap_floor))
      throw std::domain_error("adoption: inadequate overlap");
    if (d[i])
      a[i] = w[i] / sum_t;
    else {
      b[i] = odds ? w[i] * ps[i] / (1 - ps[i]) : w[i];
      total += b[i];
    }
  }
  if (!(total > 0 && std::isfinite(total))) throw std::domain_error("adoption: unresolved control weights");
  for (auto& v : b)
    v = number(v / total);
  double treated = inner(a, residual), comparison = inner(b, residual);
  r.effect.value = number(static_cast<long double>(treated) - comparison);
  s.effective_treated = effective(a);
  s.effective_controls = effective(b);
  s.imbalance_before.assign(k - 1, 0);
  s.imbalance_after.assign(k - 1, 0);

  // Derivatives of the scalar contrast with respect to the two nuisance fits.
  Series dc(k), dp(k);
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j < k; ++j) {
      double balance = (a[i] - b[i]) * X(i, j);
      dc[j] -= balance;
      dp[j] -= b[i] * (residual[i] - comparison) * X(i, j);
      if (j) {
        s.imbalance_before[j - 1] += (a[i] - (1 - d[i]) * w[i] / sum_c) * X(i, j);
        s.imbalance_after[j - 1] += balance;
      }
    }
  if (regression) dc = multiply(gram, dc);
  if (odds) dp = multiply(information, dp);

  r.treated_weights.assign(p.size(), 0);
  r.control_weights.assign(p.size(), 0);
  r.outcome_loading.assign(p.size(), 0);
  r.effect.score.assign(p.size(), 0);
  std::map<Cluster, double> tc, cc;
  for (std::size_t i = 0; i < n; ++i) {
    auto h = rows[i];
    r.treated_weights[h] = a[i];
    r.control_weights[h] = b[i];
    (d[i] ? tc : cc)[p[h].cluster] += a[i] + b[i];
    // Implicit differentiation of weighted least squares and logit scores.
    double y = regression && !d[i] ? w[i] * inner(x(i), dc) : 0;
    double z = odds ? w[i] * (d[i] - ps[i]) * inner(x(i), dp) : 0;
    r.outcome_loading[h] = number(a[i] - b[i] + y);
    if (!d[i]) s.negative_control_mass += std::max(0., r.outcome_loading[h]);
    r.effect.score[h] = number(a[i] * (residual[i] - treated) - b[i] * (residual[i] - comparison) + y * residual[i] + z);
  }
  s.treated_clusters = tc.size();
  s.control_clusters = cc.size();
  s.largest_treated_cluster = maximum(tc);
  s.largest_control_cluster = maximum(cc);
  return r;
}
} // namespace detail

inline Cell group_time(const Panel& p, int group, int period, Design design = {}) {
  int n = detail::validate(p, design);
  detail::require(group > design.anticipation && group < n && period >= 0 && period < n, "invalid cohort or period");
  int base = group - design.anticipation - 1;
  detail::require(period != base, "the reference period is normalized to zero");
  return detail::fit(p, group, period, std::max(period, base), design);
}
} // namespace economics::adoption
