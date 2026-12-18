// A finite prior for effective pickup and return rates given panel counts.
// Condition on observed starts. Unrecorded attempts can occur at a boundary,
// and a pair of unchanged counts need not mean no activity in between.
#pragma once
#include "station.hpp"
#include <tyche/processes/panel_markov.hpp>
#include <array>
#include <map>

namespace urban::bikeshare {
using Observation = tyche::processes::PanelObservation; // from, to, interval (hours), weight
struct Hypothesis {
  Rates rate;
  double mass = 1;
};
struct Belief {
  std::size_t capacity;
  double contamination_per_hour = 0;
  std::vector<Hypothesis> posterior;
  Rates mean{};
  double log_evidence = 0, effective_support = 0;
};

namespace detail {
inline void observation(std::size_t capacity, const Observation& r) {
  require(r.from <= capacity && r.to <= capacity && r.interval > 0 && std::isfinite(r.interval) && r.weight > 0 &&
              std::isfinite(r.weight),
          "bikeshare: invalid observed count, duration or weight");
}
inline void belief(const Belief& b) {
  capacity(b.capacity);
  require(std::isfinite(b.contamination_per_hour) && b.contamination_per_hour >= 0,
          "bikeshare: invalid interval contamination rate");
  Real mass = 0;
  for (const auto& h : b.posterior) {
    rates(h.rate);
    require(std::isfinite(h.mass) && h.mass >= 0, "bikeshare: invalid posterior");
    mass += h.mass;
  }
  require(std::abs(mass - 1) < 1e-10L, "bikeshare: posterior probabilities must sum to one");
}
// Per reporting interval, a nuisance component allows large unexplained
// changes. Its terminal count is uniform. No truck movement is inferred.
inline Matrix kernel(std::size_t c, Rates r, double hours, double contamination) {
  auto m = transition(c, period(hours, r));
  double shock = -std::expm1(-contamination * hours);
  for (auto& x : m.a)
    x = (1 - shock) * x + shock / m.n;
  return m;
}
} // namespace detail

inline Belief calibrate(std::size_t capacity, std::span<const Observation> panel, std::span<const Hypothesis> prior,
                        double contamination_per_hour = 0) {
  using namespace detail;
  detail::capacity(capacity);
  require(!panel.empty() && !prior.empty(), "bikeshare: data and rate hypotheses required");
  require(contamination_per_hour >= 0 && std::isfinite(contamination_per_hour),
          "bikeshare: contamination must be nonnegative and finite");
  std::map<double, std::vector<Observation>> grouped;
  for (auto obs : panel) {
    observation(capacity, obs);
    grouped[obs.interval].push_back(obs);
  }
  std::vector<Real> ll;
  Real total = 0;
  for (const auto& h : prior) {
    rates(h.rate);
    require(h.mass > 0 && std::isfinite(h.mass), "bikeshare: prior masses must be finite and positive");
    total += h.mass;
    Real value = std::log(Real(h.mass));
    for (const auto& [duration, rows] : grouped) {
      auto m = kernel(capacity, h.rate, duration, contamination_per_hour);
      for (auto r : rows) {
        const auto p = m(r.from, r.to);
        if (p == 0) {
          value = -std::numeric_limits<Real>::infinity();
          break;
        }
        value += Real(r.weight) * std::log(Real(p));
      }
    }
    ll.push_back(value);
  }
  Real maximum = *std::max_element(ll.begin(), ll.end());
  if (!std::isfinite(maximum))
    throw std::domain_error("bikeshare: panel has zero representable likelihood under the prior");
  Real z = 0;
  for (auto& v : ll) {
    v = std::exp(v - maximum);
    z += v;
  }
  Belief b;
  b.capacity = capacity;
  b.contamination_per_hour = contamination_per_hour;
  b.log_evidence = number(maximum + std::log(z) - std::log(total));
  Real a = 0, r = 0, concentration = 0;
  for (std::size_t j = 0; j < prior.size(); ++j) {
    auto p = ll[j] / z;
    const auto& rate = prior[j].rate;
    b.posterior.push_back({rate, number(p)});
    concentration += p * p;
    a += p * rate.pickups;
    r += p * rate.returns;
  }
  b.mean = {number(a), number(r)};
  b.effective_support = number(1 / concentration);
  return b;
}

// Predict a snapshot, including the interval contamination convention used
// in the fit. Reusing the same posterior for successive holdout rows gives
// one-step predictive scores conditional on each observed initial count.
inline Matrix predictive(const Belief& b, double hours) {
  using namespace detail;
  belief(b);
  Matrix result(b.capacity + 1);
  for (const auto& h : b.posterior) {
    if (!h.mass) continue;
    auto m = kernel(b.capacity, h.rate, hours, b.contamination_per_hour);
    for (std::size_t i = 0; i < m.a.size(); ++i)
      result.a[i] += h.mass * m.a[i];
  }
  normalize(result);
  return result;
}

// For planning, only demand is simulated. Draw rates once for the whole
// horizon and mix the resulting curves. In particular do not count the
// contamination term as customer demand or as scheduled redistribution.
inline Curve service(const Belief& b, double hours, double batched_share = 0, std::size_t size = 3) {
  detail::belief(b);
  std::vector<Curve> alternatives;
  Series masses;
  for (const auto& h : b.posterior)
    if (h.mass > 0) {
      std::array<Period, 1> forecast_period{period(hours, h.rate, batched_share, size)};
      alternatives.push_back(forecast(b.capacity, forecast_period));
      masses.push_back(h.mass);
    }
  return mixture(alternatives, masses);
}

struct Scores {
  double weight = 0;
  double log_loss = 0, ranked = 0, empty_brier = 0, full_brier = 0;
  double persistence_ranked = 0;
};
inline Scores score(const Matrix& prediction, std::span<const Observation> holdout) {
  using namespace detail;
  require(prediction.n > 1 && !holdout.empty(), "bikeshare: nontrivial transition matrix and holdout required");
  const auto c = prediction.n - 1;
  capacity(c);
  require(prediction.a.size() == prediction.n * prediction.n, "bikeshare: malformed transition matrix");
  for (std::size_t i = 0; i <= c; ++i) {
    Real sum = 0;
    for (std::size_t j = 0; j <= c; ++j) {
      double p = prediction(i, j);
      require(p >= 0 && p <= 1, "bikeshare: invalid prediction probability");
      sum += p;
    }
    require(std::abs(sum - 1) < 1e-10L, "bikeshare: prediction rows must sum to one");
  }
  Real total = 0, ll = 0, rps = 0, empty = 0, full = 0, persistence = 0;
  bool impossible = false;
  for (const auto& row : holdout) {
    observation(c, row);
    require(same_horizon(row.interval, holdout.front().interval), "bikeshare: score equal reporting horizons separately");
    const Real w = row.weight;
    const auto a = row.from, b = row.to;
    const double p = prediction(a, b);
    if (p == 0)
      impossible = true;
    else
      ll -= w * std::log(Real(p));
    total += w;
    auto square = [](Real v) { return v * v; };
    empty += w * square(prediction(a, 0) - (b == 0));
    full += w * square(prediction(a, c) - (b == c));
    Real cdf = 0;
    for (std::size_t j = 0; j < c; ++j) {
      cdf += prediction(a, j);
      rps += w * square(cdf - (b <= j)) / c;
    }
    persistence += w * std::abs(Real(a) - b) / c;
  }
  return {number(total),        impossible ? std::numeric_limits<double>::infinity() : number(ll / total),
          number(rps / total),  number(empty / total),
          number(full / total), number(persistence / total)};
}
} // namespace urban::bikeshare
