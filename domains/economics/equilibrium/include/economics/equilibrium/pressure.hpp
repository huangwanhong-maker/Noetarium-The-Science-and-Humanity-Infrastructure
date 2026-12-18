// Attribute a change in a single production pressure to the scale and
// composition of constant-price output and changing physical intensities.
#pragma once

#include <economics/equilibrium/counterfactual.hpp>
#include <nomos/games/claims.hpp>

#include <cstdint>

namespace economics::equilibrium {

struct Pressure {
  Rectangular after; // production at origin, in the same unit as the benchmark inventory
  double baseline = 0, scenario = 0;
  double scale = 0, geography = 0, sectors = 0, technique = 0; // Shapley contributions in physical units
};

// Given physical use or emissions by producing region and sector, and
// an exogenous change in physical use per unit of real gross output,
// evaluate all 16 factor combinations. The four Shapley effects add to
// the global change, even for a zero inventory cell or zero new intensity.
inline Pressure pressure(const Benchmark& b, const Rectangular& output_hat, const Rectangular& inventory,
                         const Rectangular& intensity_hat) {
  using namespace detail;
  const auto q = calibrate(b);
  const auto n = b.regions(), k = b.sectors();
  require(shape(output_hat, n, k) && shape(inventory, n, k) && shape(intensity_hat, n, k),
          "equilibrium: pressure dimensions");
  Pressure p;
  p.after = Rectangular(n, k);
  Vector start(n), end(n);
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t s = 0; s < k; ++s) {
      require(positive(output_hat(i, s)) && nonnegative(inventory(i, s)) && nonnegative(intensity_hat(i, s)),
              "equilibrium: invalid pressure entry");
      start[i] += q.sales(i, s);
      end[i] += checked(q.sales(i, s) * output_hat(i, s));
      p.after(i, s) = inventory(i, s) * output_hat(i, s) * intensity_hat(i, s);
      p.baseline += inventory(i, s);
      p.scenario += p.after(i, s);
    }
  if (!nonnegative(p.scenario) || !nonnegative(p.baseline)) throw std::overflow_error("equilibrium: inventory overflow");
  const double growth =
      checked(std::accumulate(end.begin(), end.end(), 0.) / std::accumulate(start.begin(), start.end(), 0.));
  // Q_is = Q_world * region share * within-region sector share.
  // Work in ratios to avoid dividing the physical amounts by tiny sales.
  const auto phi = nomos::games::shapley(4, [&](std::uint32_t mask) {
    double amount = 0;
    for (std::size_t i = 0; i < n; ++i) {
      const auto local = end[i] / start[i];
      const double scale = (mask & 1 ? growth : 1) * (mask & 2 ? local / growth : 1);
      for (std::size_t s = 0; s < k; ++s) {
        const double mix = mask & 4 ? output_hat(i, s) / local : 1;
        const double intensity = mask & 8 ? intensity_hat(i, s) : 1;
        amount += inventory(i, s) * scale * mix * intensity;
      }
    }
    if (!nonnegative(amount)) throw std::overflow_error("equilibrium: pressure overflow");
    return amount - p.baseline;
  });
  p.scale = phi[0];
  p.geography = phi[1];
  p.sectors = phi[2];
  p.technique = phi[3];
  return p;
}

} // namespace economics::equilibrium
