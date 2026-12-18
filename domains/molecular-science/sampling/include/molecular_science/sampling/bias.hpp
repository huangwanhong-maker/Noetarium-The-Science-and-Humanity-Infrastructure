#pragma once
#include <molecular_science/geometry/geometry.hpp>
#include <utility>

namespace molecular_science::sampling {
// A differentiable scalar collective variable and derivatives with respect to Cartesian positions.
struct Variable {
  double value;
  geometry::Positions gradient;
};
inline Variable distance(std::span<const geometry::Vec3> x, std::size_t a, std::size_t b) {
  if (a >= x.size() || b >= x.size() || a == b) throw std::invalid_argument("invalid atom pair");
  auto d = x[b] - x[a];
  Variable r{norm(d), geometry::Positions(x.size())};
  r.gradient[b] = unit(d);
  r.gradient[a] = -r.gradient[b];
  return r;
}
struct Bias {
  double energy, derivative;
};
inline Bias harmonic(double x, double centre, double stiffness) {
  if (!(stiffness >= 0 && std::isfinite(stiffness) && std::isfinite(x - centre)))
    throw std::invalid_argument("invalid umbrella");
  double slope = stiffness * (x - centre);
  return {.5 * (x - centre) * slope, slope};
}
inline geometry::Evaluation biased(geometry::Evaluation e, std::span<const geometry::Vec3> x, const Variable& cv, Bias b) {
  if (cv.gradient.size() != x.size()) throw std::invalid_argument("gradient size");
  check(e, x.size());
  e.energy += b.energy;
  for (std::size_t i = 0; i < x.size(); ++i) {
    const auto f = -b.derivative * cv.gradient[i];
    e.forces[i] += f;
    e.virial += dot(x[i], f);
  }
  check(e, x.size());
  return e;
}
// A history on an unbounded, non-periodic scalar coordinate. Depositions are explicit.
class WellTempered {
  struct Hill {
    double centre, height;
  };
  std::vector<Hill> hills;
  double sigma, initial, thermal;

public:
  WellTempered(double width, double height, double temperature, double bias_factor)
      : sigma(width), initial(height), thermal(geometry::gas_constant * temperature * (bias_factor - 1)) {
    if (!(width > 0 && height > 0 && temperature > 0 && bias_factor > 1 && std::isfinite(width + height + thermal)))
      throw std::invalid_argument("invalid metadynamics parameters");
  }
  Bias operator()(double x) const {
    if (!std::isfinite(x)) throw std::invalid_argument("nonfinite collective variable");
    Bias sum{};
    for (auto h : hills) {
      double a = (x - h.centre) / sigma;
      if (std::abs(a) > 40) continue;
      double energy = h.height * std::exp(-.5 * a * a);
      sum.energy += energy;
      sum.derivative -= a * energy / sigma;
    }
    return sum;
  }
  double deposit(double x) {
    double height = initial * std::exp(-(*this)(x).energy / thermal);
    hills.push_back({x, height});
    return height;
  }
};
} // namespace molecular_science::sampling
