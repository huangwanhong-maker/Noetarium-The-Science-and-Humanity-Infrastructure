#pragma once

#include <calx/linalg/rectangular.hpp>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <span>
#include <stdexcept>
#include <vector>

namespace economics::railchoice {
using Vector = std::vector<double>;
using calx::linalg::Rectangular;

// Coefficients are in money units per hour or per interchange. The scale
// converts generalized cost to utility units and must be strictly positive.
struct Taste {
  double scale, time, headway, interchange;
};
struct Route {
  double minutes, fare, headway, interchanges;
};
using Menu = std::vector<Route>;
struct Observation {
  Menu routes;
  std::size_t chosen; // zero-based within this menu
};
using Panel = std::vector<Observation>;

namespace detail {
inline void check(const Taste& t) {
  if (!(t.scale > 0 && std::isfinite(t.scale) && t.time >= 0 && std::isfinite(t.time) && t.headway >= 0 &&
        std::isfinite(t.headway) && t.interchange >= 0 && std::isfinite(t.interchange)))
    throw std::invalid_argument("positive scale and finite nonnegative values required");
}
inline void check(const Route& x) {
  if (!(x.minutes >= 0 && x.headway >= 0 && x.interchanges >= 0 && std::isfinite(x.minutes) &&
        std::isfinite(x.headway) && std::isfinite(x.interchanges) && std::isfinite(x.fare)))
    throw std::invalid_argument("invalid travel attributes");
}
inline void simplex(const Vector& x, std::size_t size) {
  if (!size || x.size() != size || !std::ranges::all_of(x, [](double v) { return v > 0 && v <= 1; }) ||
      std::abs(std::accumulate(x.begin(), x.end(), 0.) - 1) > 1e-12)
    throw std::invalid_argument("strictly positive shares summing to one required");
}
inline double log_sum(const Vector& v) {
  const double top = *std::max_element(v.begin(), v.end());
  if (!std::isfinite(top)) throw std::domain_error("no finite alternative or latent likelihood");
  double z = 0;
  for (double x : v) z += std::exp(x - top);
  return top + std::log(z);
}
} // namespace detail

struct Logit {
  Vector log_probabilities;
  double surplus; // inclusive value divided by scale, common additive constant omitted
};

// Center on the first route before computing probabilities. A surcharge
// common to all alternatives then drops out of every log odds ratio.
inline Logit evaluate(std::span<const Route> routes, Taste t) {
  if (routes.empty()) throw std::invalid_argument("empty choice set");
  detail::check(t);
  const Route ref = routes.front();
  detail::check(ref);
  const double base = ref.fare + t.time * (ref.minutes / 60) + t.headway * (ref.headway / 60) +
                      t.interchange * ref.interchanges;
  Vector v;
  v.reserve(routes.size());
  for (const auto& x : routes) {
    detail::check(x);
    const double cost = (x.fare - ref.fare) + t.time * ((x.minutes - ref.minutes) / 60) +
                        t.headway * ((x.headway - ref.headway) / 60) + t.interchange * (x.interchanges - ref.interchanges);
    const double utility = -t.scale * cost;
    if (!std::isfinite(utility)) throw std::overflow_error("rescale travel utilities");
    v.push_back(utility);
  }
  const double top = *std::max_element(v.begin(), v.end());
  for (double& value : v) value -= top;
  const double z = detail::log_sum(v);
  for (double& value : v) {
    value -= z;
    if (!std::isfinite(value)) throw std::overflow_error("rescale log odds");
  }
  const double surplus = top / t.scale - base + z / t.scale;
  if (!std::isfinite(surplus)) throw std::overflow_error("unrepresentable surplus");
  return {std::move(v), surplus};
}

inline Vector panel_log_likelihood(std::span<const Observation> panel, std::span<const Taste> grid) {
  if (panel.empty() || grid.empty()) throw std::invalid_argument("panel and support required");
  Vector value(grid.size());
  for (const auto& task : panel) {
    if (task.chosen >= task.routes.size()) throw std::invalid_argument("chosen route unavailable");
    for (std::size_t j = 0; j < grid.size(); ++j) {
      value[j] += evaluate(task.routes, grid[j]).log_probabilities[task.chosen];
      if (!std::isfinite(value[j])) throw std::overflow_error("unrepresentable panel log likelihood");
    }
  }
  return value;
}

// One row per independent respondent. The grid point is persistent
// across their entire history. Menu lengths may differ by task.
inline Rectangular histories(std::span<const Panel> people, std::span<const Taste> grid) {
  if (people.empty()) throw std::invalid_argument("no respondents");
  Rectangular result(people.size(), grid.size());
  for (std::size_t i = 0; i < people.size(); ++i) {
    const auto row = panel_log_likelihood(people[i], grid);
    for (std::size_t j = 0; j < grid.size(); ++j) result(i, j) = row[j];
  }
  return result;
}

struct Forecast {
  double log_evidence = 0; // joint log probability of the sequence
  double brier = 0;        // mean over tasks of sum over alternatives
  Vector posterior;
  std::vector<Vector> predictions; // before observing the corresponding answer
};

// Online updating in log space. Finite log probabilities are retained
// internally even when a reported predictive probability rounds to zero.
inline Forecast forecast(std::span<const Observation> panel, std::span<const Taste> grid, const Vector& mass) {
  if (panel.empty()) throw std::invalid_argument("empty panel");
  detail::simplex(mass, grid.size());
  Vector log_mass;
  for (double w : mass) log_mass.push_back(std::log(w));
  Forecast result;
  for (const auto& task : panel) {
    const auto n = task.routes.size();
    if (task.chosen >= n) throw std::invalid_argument("chosen route unavailable");
    Vector prediction(n);
    for (std::size_t j = 0; j < grid.size(); ++j) {
      const auto l = evaluate(task.routes, grid[j]);
      for (std::size_t k = 0; k < n; ++k)
        prediction[k] += std::exp(log_mass[j] + l.log_probabilities[k]);
      log_mass[j] += l.log_probabilities[task.chosen];
      if (!std::isfinite(log_mass[j])) throw std::overflow_error("unrepresentable posterior log weight");
    }
    for (std::size_t k = 0; k < n; ++k)
      result.brier += std::pow(prediction[k] - static_cast<double>(k == task.chosen), 2);
    result.predictions.push_back(std::move(prediction));
    // Subtract the largest term separately to preserve posterior odds
    // even when all latent probabilities for an observation are tiny.
    const double top = *std::max_element(log_mass.begin(), log_mass.end());
    for (double& value : log_mass) value -= top;
    const double normalizer = detail::log_sum(log_mass);
    result.log_evidence += top + normalizer;
    for (double& value : log_mass) value -= normalizer;
  }
  if (!std::isfinite(result.log_evidence)) throw std::overflow_error("unrepresentable evidence");
  for (double w : log_mass) result.posterior.push_back(std::exp(w));
  result.brier /= static_cast<double>(panel.size());
  return result;
}
} // namespace economics::railchoice
