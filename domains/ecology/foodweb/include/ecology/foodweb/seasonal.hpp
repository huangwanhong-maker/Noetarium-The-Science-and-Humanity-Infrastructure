// A repeating sequence of local community matrices with additive forcing.
// Exact linear propagation within each piece and Floquet stability of the
// ordered product. All stages use one coordinate system and node order.
#pragma once

#include <ecology/foodweb/stability.hpp>

namespace ecology::foodweb {

struct Season {
  Matrix jacobian;
  double duration = 0;
  Vector forcing{}; // constant additive perturbation per unit time, empty means zero
};

struct Cycle {
  Matrix monodromy;
  Vector offset; // state after one period from zero, including seasonal forcing
  double duration = 0;
  double multiplier = 0, growth_rate = 0; // spectral radius, log(radius)/duration
  Regime regime = Regime::unresolved;
  std::vector<Vector> periodic;        // stable forced response at each season's start
  std::optional<double> closure_error; // absolute maximum difference after one cycle
};

// For season k the exponential of [J_k u_k; 0 0] dt_k advances the
// augmented state [x;1]. Multiplying on the left preserves chronology.
// A stable cycle has a unique attracting response to the repeating press.
inline Cycle seasonal(const std::vector<Season>& seasons, double tolerance = 1e-10) {
  using namespace detail;
  require(!seasons.empty() && std::isfinite(tolerance) && tolerance >= 0 && tolerance < 1,
          "foodweb: invalid seasonal settings");
  const auto n = seasons.front().jacobian.n;
  validate(seasons.front().jacobian, true);
  std::vector<Matrix> pieces;
  auto product = Matrix::identity(n + 1);
  Cycle c;
  for (const auto& stage : seasons) {
    validate(stage.jacobian, true);
    require(stage.jacobian.n == n && std::isfinite(stage.duration) && stage.duration > 0,
            "foodweb: inconsistent seasonal dimensions or duration");
    if (!stage.forcing.empty()) validate(stage.forcing, n, true);
    c.duration = checked(c.duration + stage.duration);
    Matrix generator(n + 1);
    for (std::size_t i = 0; i < n; ++i) {
      for (std::size_t j = 0; j < n; ++j)
        generator(i, j) = stage.jacobian(i, j) * stage.duration;
      if (!stage.forcing.empty()) generator(i, n) = stage.forcing[i] * stage.duration;
    }
    checked(calx::linalg::norm1(generator));
    pieces.push_back(checked_matrix(calx::linalg::expm(generator)));
    product = checked_matrix(pieces.back() * product);
  }
  c.monodromy = Matrix(n);
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = 0; j < n; ++j)
      c.monodromy(i, j) = product(i, j);
    c.offset.push_back(product(i, n));
  }
  const auto scale = scale_of(c.monodromy);
  if (scale == 0) throw std::runtime_error("foodweb: seasonal propagator underflow");
  auto unit = c.monodromy;
  for (auto& v : unit.a)
    v /= scale;
  c.multiplier = checked(scale * calx::linalg::spectral_radius(unit));
  if (c.multiplier == 0) throw std::runtime_error("foodweb: unresolved seasonal multiplier");
  c.growth_rate = checked(std::log(c.multiplier) / c.duration);
  if (c.multiplier < 1 - tolerance) {
    c.regime = Regime::stable;
    auto state = calx::linalg::solve(Matrix::identity(n) - c.monodromy, c.offset);
    for (const auto& a : pieces) {
      c.periodic.push_back(state);
      state.push_back(1);
      state = calx::linalg::multiply(a, state);
      state.pop_back();
      for (double x : state)
        checked(x);
    }
    double error = 0;
    for (std::size_t i = 0; i < n; ++i)
      error = std::max(error, std::abs(checked(state[i] - c.periodic.front()[i])));
    c.closure_error = error;
  } else if (c.multiplier > 1 + tolerance)
    c.regime = Regime::unstable;
  return c;
}
} // namespace ecology::foodweb
