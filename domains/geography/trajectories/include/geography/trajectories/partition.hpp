// Exact inference over legal partitions of the retained observation dates.
#pragma once

#include "regression.hpp"
#include <algorithm>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace geography::trajectories {

struct Gap {
  Day left, right;    // A boundary can lie in (left, right].
  std::size_t masked; // Screened records explicitly supplied within this interval.
  double probability;
};

struct Terminal {
  Segment segment;
  double probability;
};

namespace detail {
using Table = std::vector<Vector>;
struct Messages {
  Table forward, backward;
  Vector odds;
  double total;
};
} // namespace detail

struct Model {
  Day start, through; // Include leading and trailing masks in the training period.
  Prior prior;
  Options options;
  std::vector<Observation> clear;
  std::size_t masked = 0;
  std::vector<Gap> gaps;
  Vector prior_count, posterior_count; // Indexed by number of breaks.
  double log_evidence = 0, map_probability = 0;
  std::vector<Segment> map;
  std::vector<Terminal> terminal;
  detail::Messages messages;
};

namespace detail {
inline void validate(std::span<const Observation> records) {
  for (std::size_t i = 0; i < records.size(); ++i) {
    date(records[i].date);
    if (std::isinf(records[i].value) || (i && records[i].date <= records[i - 1].date))
      throw std::invalid_argument("trajectories: need ordered unique dates and finite values or NaN");
  }
}

// All fits use identical time coordinates in the scoring and smoothing passes.
template <class Visitor> inline void each_segment(const Model& fit, Visitor visit) {
  const auto& o = fit.options;
  const auto& x = fit.clear;
  const auto n = x.size();
  for (std::size_t i = 0; i <= n - o.min_clear; ++i) {
    Regression reg(fit.prior, o.harmonics);
    unsigned months = 0;
    for (std::size_t t = i; t < n; ++t) {
      const auto day = x[t].date;
      reg.update(design(day, x[i].date), x[t].value);
      months |= 1u << (unsigned(std::chrono::year_month_day{day}.month()) - 1);
      if (t + 1 - i >= o.min_clear && day - x[i].date >= o.min_span && unsigned(std::popcount(months)) >= o.min_months)
        visit(i, t + 1, reg);
    }
  }
}

inline Segment refit(const Model& fit, std::size_t start, std::size_t end) {
  Regression reg(fit.prior, fit.options.harmonics);
  const auto first = fit.clear[start].date;
  for (std::size_t t = start; t < end; ++t)
    reg.update(design(fit.clear[t].date, first), fit.clear[t].value);
  return reg.summary(start, first, fit.clear[end - 1].date);
}
inline double normalize(Vector& values) {
  double sum = impossible;
  for (auto x : values)
    sum = add(sum, x);
  check(sum);
  for (auto& x : values)
    x = std::exp(x - sum);
  return sum;
}

inline void partition(Model& fit) {
  auto& msg = fit.messages;
  const auto n = fit.clear.size(), segments = 1 + std::min(fit.options.max_breaks, n / fit.options.min_clear - 1);
  if (n + 1 > Vector().max_size() / (n + 1)) throw std::length_error("trajectories: likelihood table too large");
  Table evidence(n + 1, Vector(n + 1, impossible));
  each_segment(fit, [&](auto i, auto j, const Regression& reg) { evidence[i][j] = reg.evidence(); });
  if (evidence[0][n] == impossible) throw std::invalid_argument("trajectories: inadequate calendar coverage");
  // An independent Poisson process on elapsed time induces odds
  // exp(rate * gap) - 1 for a nonempty gap. A gap permits one split.
  msg.odds.resize(n + 1);
  for (std::size_t i = 1; i < n; ++i) {
    const double t =
        check(fit.options.hazard_per_year * ((fit.clear[i].date - fit.clear[i - 1].date).count() / year_days));
    msg.odds[i] = t == 0 ? impossible : t + std::log(-std::expm1(-t));
  }
  auto& f = msg.forward;
  auto& b = msg.backward;
  f.assign(segments + 1, Vector(n + 1, impossible));
  b = f;
  Table best = f, prior = f;
  std::vector<std::vector<std::size_t>> previous(segments + 1, std::vector<std::size_t>(n + 1));
  f[0][0] = prior[0][0] = best[0][0] = b[0][n] = 0.;
  double top = impossible;
  std::size_t map_count = 0;
  for (std::size_t k = 1; k <= segments; ++k) {
    for (std::size_t i = 0; i < n; ++i) {
      for (std::size_t j = i + fit.options.min_clear; j <= n; ++j) {
        const auto ell = evidence[i][j];
        if (ell == impossible) continue;
        const auto left = msg.odds[i] + ell;
        f[k][j] = add(f[k][j], f[k - 1][i] + left);
        prior[k][j] = add(prior[k][j], prior[k - 1][i] + msg.odds[i]);
        const double score = best[k - 1][i] + left;
        if (score > best[k][j]) {
          best[k][j] = score;
          previous[k][j] = i;
        }
        b[k][i] = add(b[k][i], ell + msg.odds[j] + b[k - 1][j]);
      }
    }
    fit.prior_count.push_back(prior[k][n]);
    fit.posterior_count.push_back(f[k][n]);
    if (best[k][n] > top) {
      top = best[k][n];
      map_count = k;
    }
  }
  msg.total = normalize(fit.posterior_count);
  fit.log_evidence = check(msg.total - normalize(fit.prior_count));
  fit.map_probability = std::exp(top - msg.total);
  std::size_t end = n;
  for (std::size_t k = map_count; k > 0; --k) {
    const auto start = previous[k][end];
    fit.map.push_back(refit(fit, start, end));
    end = start;
  }
  std::reverse(fit.map.begin(), fit.map.end());

  // Prefix/suffix pairs meeting at a boundary. Prefix and suffix
  // messages do not include the weight at the meeting point.
  for (std::size_t i = 1; i < n; ++i) {
    double score = impossible, cumulative = impossible;
    for (std::size_t q = 1; q < segments; ++q) {
      cumulative = add(cumulative, b[q][i]);
      score = add(score, f[segments - q][i] + cumulative);
    }
    fit.gaps[i - 1].probability = std::exp(score + msg.odds[i] - msg.total);
  }

  for (std::size_t i = 0; i < n; ++i) {
    double prefix = impossible;
    for (std::size_t k = 0; k < segments; ++k)
      prefix = add(prefix, f[k][i]);
    const double weight = std::exp(prefix + msg.odds[i] + evidence[i][n] - msg.total);
    if (weight > 0) fit.terminal.push_back({refit(fit, i, n), weight});
  }
}
} // namespace detail

inline Model fit(std::span<const Observation> observations, Prior prior, Options options = {}) {
  if (!std::isfinite(prior.level) || !detail::positive(prior.noise_rms) || !detail::positive(prior.level_scale) ||
      !detail::positive(prior.trend_scale) || !detail::positive(prior.season_scale) || !detail::positive(prior.shape) ||
      prior.shape <= 1 || options.harmonics > 2 || options.min_clear == 0 || options.min_months == 0 ||
      options.min_months > 12 || options.min_span.count() < 0 ||
      !(options.hazard_per_year >= 0 && std::isfinite(options.hazard_per_year)))
    throw std::invalid_argument("trajectories: invalid prior or segmentation controls");
  detail::validate(observations);
  Model result{};
  result.options = options;
  result.prior = prior;
  std::size_t masked = 0;
  for (const auto& x : observations) {
    if (std::isnan(x.value)) {
      ++masked;
      ++result.masked;
      continue;
    }
    if (!result.clear.empty()) result.gaps.push_back({result.clear.back().date, x.date, masked, 0.});
    result.clear.push_back(x);
    masked = 0;
  }
  if (result.clear.size() < options.min_clear) throw std::invalid_argument("trajectories: too few retained observations");
  result.start = observations.front().date;
  result.through = observations.back().date;
  detail::partition(result);
  return result;
}

// Conditional posterior for one ordered break. The first break is number 1.
inline Vector timing(const Model& fit, std::size_t breaks, std::size_t number) {
  if (!number || number > breaks || breaks >= fit.posterior_count.size() ||
      !std::isfinite(fit.messages.forward[breaks + 1].back()))
    throw std::invalid_argument("trajectories: impossible break order or count");
  const auto& m = fit.messages;
  Vector weights;
  for (std::size_t i = 1; i < fit.clear.size(); ++i)
    weights.push_back(m.forward[number][i] + m.odds[i] + m.backward[breaks + 1 - number][i]);
  detail::normalize(weights);
  return weights;
}

struct Bracket {
  Day left, right; // Open on the left, closed on the right, retaining the complete gaps.
  double mass;
};
inline Bracket credible(const Model& model, std::size_t breaks, std::size_t number, double level = .95) {
  if (!(level > 0 && level < 1)) throw std::invalid_argument("trajectories: invalid credible mass");
  const auto w = timing(model, breaks, number);
  const double tail = (1 - level) / 2;
  std::size_t first = 0, last = w.size() - 1;
  double left = 0, right = 0;
  while (first < last && left + w[first] <= tail)
    left += w[first++];
  while (last > first && right + w[last] <= tail)
    right += w[last--];
  return {model.gaps[first].left, model.gaps[last].right, 1 - left - right};
}

} // namespace geography::trajectories
