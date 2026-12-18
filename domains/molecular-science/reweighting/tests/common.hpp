#pragma once

#include <molecular_science/reweighting/fit.hpp>
#include <calx/verification/check.hpp>
#include <array>

namespace {
using namespace molecular_science::reweighting;
using calx::verification::Suite;

inline double max_error(View x, View y) {
  if (x.size() != y.size()) return INFINITY;
  double worst = 0;
  for (std::size_t i = 0; i < x.size(); ++i) {
    if (!std::isfinite(x[i]) || !std::isfinite(y[i])) return INFINITY;
    worst = std::max(worst, std::abs(x[i] - y[i]));
  }
  return worst;
}
inline double sum(View x) { return std::accumulate(x.begin(), x.end(), 0.); }
inline double dot(View x, View y) { return std::inner_product(x.begin(), x.end(), y.begin(), 0.); }
template <class F> bool refused(F f) {
  try {
    f();
  } catch (const std::exception&) {
    return true;
  }
  return false;
}

// Two energy levels 0 and 1. Sample each state in its exact population
// ratio. Observed totals are 13 and 7 from two unequal trajectories.
struct Binary {
  Values y{0, 0, 1, 1, 1, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0};
  std::vector<Trajectory> runs{{8, {0}}, {12, {1}}};
  Values potential(double ratio) const {
    auto p = y;
    for (auto& v : p)
      v *= std::log(ratio);
    return p;
  }
  Rows energy() const { return {potential(1.), potential(3.)}; }

  // Independent perturbed solution. Shift epsilon samples from level
  // zero to one in a single run. Solve the scalar likelihood equation.
  std::array<double, 4> exact(double epsilon) const {
    double a = 0, b = 4;
    for (int i = 0; i < 80; ++i) {
      const auto z = .5 * (a + b);
      if ((13 - epsilon) * 12 * z / (8 + 12 * z) + (7 + epsilon) * 4 * z / (8 + 4 * z) > 12)
        b = z;
      else
        a = z;
    }
    const auto z = .5 * (a + b);
    const auto low = (13 - epsilon) / (8 + 12 * z), high = .5 * (7 + epsilon) / (8 + 4 * z);
    return {std::log(z), -std::log(low + high), high / (low + high), std::log(low / high)};
  }
};
} // namespace
