// Closed finite frame. Uniform samples of distinct plots within each
// stratum. Independent repeat visits within a sampled plot. Conditional
// on a usable visit the taxon observations are independent.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

namespace ecology::survey {

struct Plot {
  std::vector<double> detection; // given a usable visit, zero for an absent taxon
  double availability = 1;       // probability the whole visit is usable
};
using Stratum = std::vector<Plot>;
using Frame = std::vector<Stratum>;
struct Feature {
  std::vector<std::size_t> taxa; // any member records this feature
  double weight = 1;
};
struct Effort {
  std::size_t plots;
  std::size_t visits = 1; // attempts per selected plot
};
using Plan = std::vector<Effort>;

inline std::vector<Feature> species(std::size_t count) {
  std::vector<Feature> f;
  for (std::size_t j = 0; j < count; ++j)
    f.push_back({{j}});
  return f;
}

namespace detail {
using Real = long double;
using Vector = std::vector<Real>;
inline double finite(Real value) {
  if (!(std::isfinite(value) && std::abs(value) <= std::numeric_limits<double>::max()))
    throw std::overflow_error("survey: rescale feature weights");
  return static_cast<double>(value);
}
inline void probability(double value) {
  if (!(value >= 0 && value <= 1)) throw std::invalid_argument("survey: expected probability in [0,1]");
}
inline std::size_t validate(const Frame& frame, const std::vector<Feature>& features) {
  if (frame.empty() || frame[0].empty() || features.empty())
    throw std::invalid_argument("survey: need strata, plots and features");
  const auto columns = frame[0][0].detection.size();
  for (const auto& group : frame) {
    if (group.empty()) throw std::invalid_argument("survey: empty stratum");
    for (const auto& p : group) {
      if (p.detection.size() != columns) throw std::invalid_argument("survey: taxon alignment");
      probability(p.availability);
      for (double v : p.detection)
        probability(v);
    }
  }
  for (const auto& f : features) {
    if (f.taxa.empty() || !(f.weight > 0 && std::isfinite(f.weight)))
      throw std::invalid_argument("survey: need a nonempty feature with positive weight");
    auto copy = f.taxa;
    std::sort(copy.begin(), copy.end());
    if (copy.back() >= columns || std::adjacent_find(copy.begin(), copy.end()) != copy.end())
      throw std::invalid_argument("survey: repeated or missing taxon");
  }
  return columns;
}
inline void validate(const Stratum& h, Effort e) {
  if (e.plots > h.size() || !e.visits) throw std::invalid_argument("survey: infeasible plot count or zero visits");
}
inline void validate(const Frame& frame, const Plan& plan) {
  if (frame.size() != plan.size()) throw std::invalid_argument("survey: need an effort per stratum");
  for (std::size_t h = 0; h < frame.size(); ++h)
    validate(frame[h], plan[h]);
}
// Probability of a union of independent events. Preserve small terms.
inline Real either(Real a, Real b) { return std::max(a, b) + (1 - std::max(a, b)) * std::min(a, b); }
inline Real hit(const Plot& p, const Feature& f, std::size_t visits) {
  Real a = 0;
  for (auto j : f.taxa)
    a = either(a, p.detection[j]);
  a *= p.availability;
  if (!a || a >= 1 || visits == 1) return a;
  return -std::expm1(visits * std::log1p(-a));
}
inline Feature combine(const Feature& a, const Feature& b) {
  Feature c = a;
  c.taxa.insert(c.taxa.end(), b.taxa.begin(), b.taxa.end());
  std::sort(c.taxa.begin(), c.taxa.end());
  c.taxa.erase(std::unique(c.taxa.begin(), c.taxa.end()), c.taxa.end());
  return c;
}
// All subset sizes to k. Among j-subsets of the first i plots, j/i
// include plot i. Given inclusion, the remaining j-1 form a uniform
// subset. Updating in descending order avoids large binomial coefficients.
template <class Get> inline Vector accumulation(std::size_t n, std::size_t k, Get hit_at) {
  Vector hit(k + 1);
  for (std::size_t i = 1; i <= n; ++i) {
    const Real p = hit_at(i - 1);
    for (std::size_t j = std::min(k, i); j > 0; --j) {
      const Real included = either(hit[j - 1], p);
      hit[j] += Real(j) / i * (included - hit[j]);
    }
  }
  return hit;
}
inline Vector marginal(const Stratum& group, const std::vector<Feature>& features, Effort e) {
  Vector p;
  for (const auto& f : features)
    p.push_back(accumulation(group.size(), e.plots, [&](auto i) { return hit(group[i], f, e.visits); }).back());
  return p;
}
inline Real at_least_one(const Frame& frame, const Plan& plan, const Feature& f) {
  Real result = 0;
  for (std::size_t h = 0; h < plan.size(); ++h) {
    const auto& group = frame[h];
    const auto e = plan[h];
    result =
        either(result, accumulation(group.size(), e.plots, [&](auto i) { return hit(group[i], f, e.visits); }).back());
  }
  return result;
}
} // namespace detail

struct Moments {
  std::vector<double> probability;
  std::vector<std::vector<double>> covariance;
  double mean, site_variance, observation_variance;
  double variance() const { return detail::finite(detail::Real(site_variance) + observation_variance); }
};

// Annualized costs, habitat suitability and unseen species are outside
// this finite-frame calculation. One feature receives its weight once.
inline Moments assess(const Frame& frame, const std::vector<Feature>& features, const Plan& plan) {
  detail::validate(frame, features);
  detail::validate(frame, plan);
  using detail::Real;
  const auto n = features.size();
  Moments result{};
  std::vector<Real> probability;
  Real mass = 0, total = 0;
  result.covariance.resize(n, std::vector<double>(n));
  for (const auto& f : features) {
    const Real p = detail::at_least_one(frame, plan, f);
    probability.push_back(p);
    result.probability.push_back(detail::finite(p));
    mass += p * f.weight;
    total += f.weight;
  }
  Real site = 0, observation = 0;
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j <= i; ++j) {
      // Two independent observation campaigns on the SAME selected plots
      // give the between-sample component via total covariance. For actual
      // joint detections a single visit and any shared taxa count only once.
      const auto& a = features[i];
      const auto& b = features[j];
      Real independent = 0;
      for (std::size_t h = 0; h < frame.size(); ++h) {
        const auto& group = frame[h];
        const auto e = plan[h];
        const auto values = detail::accumulation(group.size(), e.plots, [&](auto k) {
          return detail::either(detail::hit(group[k], a, e.visits), detail::hit(group[k], b, e.visits));
        });
        independent = detail::either(independent, values.back());
      }
      const auto paired = i == j ? probability[i] : detail::at_least_one(frame, plan, detail::combine(a, b));
      const auto marginal_union = detail::either(probability[i], probability[j]);
      const Real weight = Real(a.weight) * b.weight * (i == j ? 1 : 2);
      site += weight * (marginal_union - independent);
      observation += weight * (independent - paired);
      result.covariance[i][j] = result.covariance[j][i] = detail::finite(marginal_union - paired);
    }
  const auto positive = [total](Real v) {
    if (v < -512 * total * total * std::numeric_limits<double>::epsilon())
      throw std::runtime_error("survey: unresolved negative variance");
    return detail::finite(std::max(0.L, v));
  };
  result.mean = detail::finite(mass);
  result.site_variance = positive(site);
  result.observation_variance = positive(observation);
  return result;
}

} // namespace ecology::survey
