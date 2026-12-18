// Finite-window transition paths with a different propagator at each step.
// Paths in progress at either time boundary are excluded.
#pragma once

#include "reactive.hpp"

namespace molecular_science::kinetics {

struct Epoch {
  Vector marginal;
  Vector source_mass; // joint mass at state i last in A rather than B during the window
  Vector forward;     // conditional probability of hitting B before A by final time
  Vector reactive;    // probability of being inside a completed path
  double starts = 0, arrivals = 0;
};

struct Window {
  std::vector<Epoch> epochs;
  std::vector<Matrix> traffic;    // unconditional edge probabilities, including holding steps
  double completions;             // expected count, includes repeated transitions
  std::optional<double> duration; // completion-weighted mean time
};

inline Window finite_window(Vector initial, std::span<const Matrix> kernels, std::span<const double> durations,
                            const Basins& sets) {
  using detail::Side;
  const auto n = initial.size(), steps = kernels.size();
  detail::require(steps && steps == durations.size(), "expected one positive duration per transition");
  detail::probability(initial);
  const auto side = detail::labels(n, sets);
  std::vector<Epoch> epochs(steps + 1);
  std::vector<Matrix> traffic(kernels.begin(), kernels.end());
  for (std::size_t t = 0; t < steps; ++t) {
    detail::require(traffic[t].n == n && durations[t] > 0 && std::isfinite(durations[t]), "inconsistent driven protocol");
    detail::stochastic(traffic[t]);
  }
  // Propagate joint masses. This avoids dividing by unsupported marginals.
  epochs[0].marginal = std::move(initial);
  epochs[0].source_mass.resize(n);
  for (auto i : sets.source)
    epochs[0].source_mass[i] = epochs[0].marginal[i];
  for (std::size_t t = 0; t < steps; ++t) {
    const auto& now = epochs[t];
    auto& next = epochs[t + 1];
    next.marginal.resize(n);
    next.source_mass.resize(n);
    for (std::size_t j = 0; j < n; ++j) {
      for (std::size_t i = 0; i < n; ++i) {
        next.marginal[j] += now.marginal[i] * traffic[t](i, j);
        if (side[j] == Side::interior) next.source_mass[j] += now.source_mass[i] * traffic[t](i, j);
      }
      if (side[j] == Side::source) next.source_mass[j] = next.marginal[j];
    }
  }

  long double starts = 0, arrivals = 0, elapsed = 0;
  for (std::size_t cursor = steps + 1; cursor > 0; --cursor) {
    const auto t = cursor - 1;
    auto& now = epochs[t];
    now.forward.resize(n);
    now.reactive.resize(n);
    for (auto i : sets.target)
      now.forward[i] = 1;
    if (t == steps) continue;
    auto& next = epochs[t + 1];
    for (std::size_t i = 0; i < n; ++i) {
      for (std::size_t j = 0; j < n; ++j) {
        const auto future = traffic[t](i, j) * next.forward[j];
        if (side[i] == Side::interior) now.forward[i] += future;
        auto& flow = traffic[t](i, j);
        flow = now.source_mass[i] * future;
        if (side[i] == Side::source) now.starts += flow;
        if (side[j] == Side::target) next.arrivals += flow;
        elapsed += static_cast<long double>(flow) * durations[t];
      }
      now.reactive[i] = now.source_mass[i] * now.forward[i];
    }
    starts += now.starts;
    arrivals += next.arrivals;
  }
  if (std::abs(starts - arrivals) > 1.e-8L * std::max(starts, arrivals))
    throw std::runtime_error("inconsistent completed-path totals");
  std::optional<double> duration;
  if (arrivals > 0) duration = detail::finite(elapsed / arrivals);
  return {std::move(epochs), std::move(traffic), double(arrivals), duration};
}

} // namespace molecular_science::kinetics
