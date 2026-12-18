// Fixed-menu comparison, exact conditional Poisson null and finite-window
// immigrant/offspring simulation. Randomness comes only from the caller.
#pragma once

#include "likelihood.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace klimax::triggering {

struct Selection {
  std::size_t index = 0;
  Profile best;
  double statistic() const { return detail::finite(2.L * std::max(0., best.gain)); }
};

inline Selection select(const Catalogue& data, std::span<const Kernel> candidates) {
  if (candidates.empty()) throw std::invalid_argument("triggering: empty kernel menu");
  Selection result;
  for (std::size_t j = 0; j < candidates.size(); j++) {
    auto f = Likelihood(data, candidates[j]).fit();
    if (!j || f.gain > result.best.gain) result = {j, std::move(f)};
  }
  return result;
}

namespace detail {
template <class Stream> double uniform(Stream& rng) {
  const double u = rng.uniform();
  if (!(0 < u && u < 1)) throw std::domain_error("triggering: random draw outside open unit interval");
  return u;
}
} // namespace detail

// Condition on the number in every segment, including repeated groups.
// Given these counts Poisson event positions are independent draws from
// the normalized forcing in each segment. The preceding history is fixed.
template <class Stream> Catalogue conditional_null(const Catalogue& data, Stream& rng) {
  const auto& w = data.window();
  Values times;
  times.reserve(data.times().size());
  double a = w.start();
  for (const auto& b : w.segments()) {
    while (times.size() < data.times().size() && data.times()[times.size()] < b.until)
      times.push_back(b.shape.quantile(a, b.until, detail::uniform(rng)));
    a = b.until;
  }
  std::sort(times.begin(), times.end());
  return Catalogue(w, std::move(times), data.past());
}

struct Calibration {
  Selection observed;
  Values null_statistics;
  std::size_t exceedances = 0;
  double probability() const {
    return (1. + static_cast<double>(exceedances)) / (1. + static_cast<double>(null_statistics.size()));
  }
};

template <class Stream>
Calibration calibrate(const Catalogue& data, std::span<const Kernel> candidates, std::size_t repetitions, Stream& rng) {
  if (!repetitions || repetitions > Values().max_size())
    throw std::invalid_argument("triggering: invalid repetition count");
  Calibration result;
  result.observed = select(data, candidates);
  result.null_statistics.reserve(repetitions);
  for (std::size_t i = 0; i < repetitions; ++i) {
    const auto null = conditional_null(data, rng);
    const auto d = select(null, candidates).statistic();
    result.null_statistics.push_back(d);
    if (d >= result.observed.statistic()) ++result.exceedances;
  }
  return result;
}

// Generate immigrants and then offspring by superposition of independent
// finite Poisson processes. No stationary burn-in is assumed. Conditional
// on the supplied past, only offspring inside the window are simulated.
template <class Stream>
Catalogue simulate(const Window& window, const Kernel& kernel, const Model& model, Stream& rng, Values past = {},
                   std::size_t event_budget = 100000) {
  window.check(model.rates);
  detail::nonnegative(model.mass);
  const Catalogue history(window, {}, std::move(past));
  Values events;
  auto arrivals = [&](long double mean, auto quantile) {
    if (!mean) return;
    if (!(mean > 0 && std::isfinite(mean))) throw std::overflow_error("triggering: invalid arrival mean");
    long double total = 0;
    for (;;) {
      const auto next = total - std::log(detail::uniform(rng));
      if (next >= mean) break;
      if (next <= total) throw std::domain_error("triggering: cannot resolve cumulative intensity");
      total = next;
      if (events.size() >= event_budget) throw std::length_error("triggering: simulation event budget exceeded");
      events.push_back(quantile(detail::finite(total / mean)));
    }
  };
  double a = window.start();
  for (const auto& b : window.segments()) {
    arrivals(static_cast<long double>(model.rates[b.group]) * b.shape.integral(a, b.until),
             [&](double u) { return b.shape.quantile(a, b.until, u); });
    a = b.until;
  }
  auto offspring = [&](double t) {
    const double start = std::max(window.start(), t);
    for (const auto& m : kernel.modes()) {
      const double fraction = -std::expm1(-(window.stop() - start) / m.scale);
      const long double expected =
          static_cast<long double>(model.mass) * m.weight * std::exp(-(start - t) / m.scale) * fraction;
      arrivals(expected, [&](double u) {
        const double child = start - m.scale * std::log1p(-u * fraction);
        if (!(start < child && child < window.stop()))
          throw std::domain_error("triggering: cannot resolve offspring time");
        return child;
      });
    }
  };
  if (model.mass > 0) {
    for (double t : history.past())
      offspring(t);
    for (std::size_t i = 0; i < events.size(); ++i)
      offspring(events[i]);
  }
  std::sort(events.begin(), events.end());
  return Catalogue(window, std::move(events), history.past());
}

} // namespace klimax::triggering
