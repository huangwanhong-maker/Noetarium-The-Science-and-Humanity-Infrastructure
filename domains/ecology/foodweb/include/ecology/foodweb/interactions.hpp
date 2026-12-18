// Community matrices at a declared positive reference state. A food web
// alone does not specify a dynamical response. This file makes the needed
// local assumptions explicit.
#pragma once

#include <ecology/foodweb/network.hpp>
#include <ecology/communities/communities.hpp>

namespace ecology::foodweb {

struct FeedingModel {
  Matrix feeding; // baseline prey loss to each consumer in biomass per time
  Vector biomass;
  Matrix efficiency;  // consumer biomass gained per unit prey biomass lost
  Vector saturation;  // shared handling term at reference intake, by consumer
  Vector other_slope; // derivative of local net non-feeding production w.r.t. own biomass
};

struct Linearization {
  Matrix jacobian;  // (responding compartment, perturbed compartment)
  Vector other_net; // non-feeding biomass flux required for stationarity
};

// Relative biomasses x_i. Feeding flux F_ij x_i x_j /
// (1-s_j+s_j sum_k p_jk x_k) with p_jk the baseline diet share of prey k.
// The denominator accounts for competition for a consumer's handling time.
inline Linearization linearize(const FeedingModel& model) {
  using namespace detail;
  const auto& f = model.feeding;
  const auto n = f.n;
  validate(f);
  positive(model.biomass, n);
  validate(model.saturation, n);
  validate(model.other_slope, n, true);
  validate(model.efficiency);
  require(model.efficiency.n == n, "foodweb: efficiency dimensions");
  for (double e : model.efficiency.a)
    require(e <= 1, "foodweb: efficiency exceeds one");
  Linearization out{Matrix(n), Vector(n)};
  for (std::size_t j = 0; j < n; ++j) {
    const auto s = model.saturation[j];
    require(s <= 1, "foodweb: saturation exceeds one");
    out.jacobian(j, j) += model.other_slope[j];
    double intake = 0;
    for (std::size_t i = 0; i < n; ++i)
      intake += f(i, j);
    if (checked(intake) == 0) continue;
    for (std::size_t i = 0; i < n; ++i)
      if (f(i, j) > 0) {
        const auto e = model.efficiency(i, j);
        out.other_net[i] += f(i, j);
        out.other_net[j] -= e * f(i, j);
        for (std::size_t k = 0; k < n; ++k) {
          const double elasticity = double(k == i) + double(k == j) - s * (f(k, j) / intake);
          const auto derivative = checked(f(i, j) * elasticity / model.biomass[k]);
          out.jacobian(i, k) -= derivative;
          out.jacobian(j, k) += e * derivative;
        }
      }
  }
  for (double v : out.other_net)
    checked(v);
  for (double v : out.jacobian.a)
    checked(v);
  return out;
}

// GLV at an interior equilibrium gives J = diag(x*) A. Refuse a
// nonstationary state instead of silently dropping its per-capita term.
inline Matrix glv_jacobian(const communities::GlvSystem& system, const Vector& state, double tolerance = 1e-10) {
  using namespace detail;
  const auto n = system.S;
  require(n && n <= system.A.max_size() / n && system.A.size() == n * n, "foodweb: GLV dimensions");
  require(std::isfinite(tolerance) && tolerance >= 0 && tolerance < 1, "foodweb: invalid stationarity tolerance");
  validate(system.r, n, true);
  validate(system.A, n * n, true);
  positive(state, n);
  Matrix J(n);
  for (std::size_t i = 0; i < n; ++i) {
    double residual = system.r[i], scale = std::abs(residual);
    for (std::size_t j = 0; j < n; ++j) {
      const auto v = system.A[i * n + j] * state[j];
      residual += v;
      scale += std::abs(v);
      J(i, j) = checked(state[i] * system.A[i * n + j]);
    }
    require(std::abs(checked(residual)) <= tolerance * checked(scale), "foodweb: GLV state is not an equilibrium");
  }
  return J;
}

// Changing the units to fractional biomass deviations preserves
// eigenvalues, but generally changes reactivity and transient gain.
inline Matrix relative_jacobian(Matrix J, const Vector& biomass) {
  using namespace detail;
  validate(J, true);
  positive(biomass, J.n);
  for (std::size_t i = 0; i < J.n; ++i)
    for (std::size_t j = 0; j < J.n; ++j)
      if (i != j && J(i, j) != 0) J(i, j) = checked(J(i, j) * (biomass[j] / biomass[i]));
  return J;
}
} // namespace ecology::foodweb
