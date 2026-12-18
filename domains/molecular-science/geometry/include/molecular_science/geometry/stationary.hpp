#pragma once
#include <molecular_science/geometry/structure.hpp>
#include <calx/optimisation/quasi_newton.hpp>
#include <numbers>
#include <numeric>

namespace molecular_science::geometry {
struct Minimum {
  Positions positions;
  double energy, max_force; // largest absolute Cartesian component
  int iterations;
  bool converged;
};

// Coordinate scaling sets a useful initial physical step on stiff bond potentials.
template <class Potential>
Minimum minimise(Potential&& potential, Positions x, double tolerance = 1e-5, int limit = 500, double scale = 0.003) {
  if (x.empty() || !(scale > 0 && tolerance > 0 && std::isfinite(scale + tolerance)) || limit < 1)
    throw std::invalid_argument("invalid minimisation options");
  const auto origin = x;
  for (auto p : x)
    if (!finite(p)) throw std::invalid_argument("invalid molecular coordinate");
  auto at = [&](std::span<const double> u) {
    for (std::size_t i = 0; i < u.size(); ++i)
      x[i / 3][i % 3] = origin[i / 3][i % 3] + scale * u[i];
    auto e = potential(x);
    check(e, x.size());
    return e;
  };
  auto gradient = [&](std::span<const double> u) {
    std::vector<double> g;
    for (auto f : at(u).forces)
      for (int k = 0; k < 3; ++k)
        g.push_back(-scale * f[k]);
    return g;
  };
  const auto r = calx::optimisation::bfgs([&](auto u) { return at(u).energy; }, gradient,
                                          std::vector<double>(3 * x.size()), {tolerance * scale, limit});
  at(r.x);
  return {x, r.value, r.gradient_norm / scale, r.iterations, r.converged};
}

struct Mode {
  double wavenumber;      // cm^-1, negative indicates imaginary frequency
  Positions displacement; // mass normalised
};
struct Vibrations {
  std::vector<Mode> modes;
  double zpe = 0; // kJ/mol, real frequencies only
  double max_force = 0;
  double hessian_asymmetry = 0;
};

template <class Potential>
Vibrations vibrations(Potential&& potential, Positions x, std::span<const double> masses, double step = 1e-5,
                      bool remove_rigid = true) {
  const auto c = centre(x, masses);
  if (!(step > 0 && std::isfinite(step))) throw std::invalid_argument("invalid Hessian step");
  using Array = std::vector<double>;
  const auto n = x.size() * 3;
  Vibrations result;
  auto eval = [&] {
    auto e = potential(x);
    check(e, x.size());
    return e;
  };
  for (auto f : eval().forces)
    result.max_force = std::max(result.max_force, norm(f));
  calx::linalg::Matrix h(n);
  for (std::size_t i = 0; i < n; ++i) {
    auto& q = x[i / 3][i % 3];
    const auto q0 = q;
    if (!(q0 + step > q0 && q0 - step < q0 && std::isfinite(q0 + step) && std::isfinite(q0 - step)))
      throw std::invalid_argument("unresolved Hessian step");
    q = q0 + step;
    const auto plus = eval();
    q = q0 - step;
    const auto minus = eval();
    q = q0;
    for (std::size_t j = 0; j < n; ++j)
      h(j, i) = (minus.forces[j / 3][j % 3] - plus.forces[j / 3][j % 3]) / ((q0 + step) - (q0 - step));
  }
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j <= i; ++j) {
      result.hessian_asymmetry = std::max(result.hessian_asymmetry, std::abs(h(i, j) - h(j, i)));
      h(i, j) = h(j, i) = 0.5 * (h(i, j) + h(j, i)) / std::sqrt(masses[i / 3] * masses[j / 3]);
    }
  // Construct a complement to translations and rotations in mass-weighted coordinates.
  // Rank detection naturally removes five external modes for a linear molecule.
  std::vector<Array> basis;
  auto product = [](const Array& a, const Array& b) { return std::inner_product(a.begin(), a.end(), b.begin(), 0.0); };
  auto extend = [&](Array u) {
    double init = product(u, u);
    for (int pass = 0; pass < 2; ++pass)
      for (auto& b : basis) {
        double d = product(b, u);
        for (std::size_t i = 0; i < n; ++i)
          u[i] -= d * b[i];
      }
    double len = std::sqrt(product(u, u));
    if (len <= 1e-10 * std::sqrt(init)) return;
    for (auto& a : u)
      a /= len;
    basis.push_back(std::move(u));
  };
  if (remove_rigid)
    for (int k = 0; k < 6; ++k) {
      Vec3 axis;
      axis[k % 3] = 1;
      Array u(n);
      for (std::size_t j = 0; j < x.size(); ++j) {
        auto d = std::sqrt(masses[j]) * (k < 3 ? axis : cross(axis, x[j] - c));
        for (int i = 0; i < 3; ++i)
          u[3 * j + i] = d[i];
      }
      extend(std::move(u));
    }
  auto off = basis.size();
  for (std::size_t i = 0; i < n && basis.size() < n; ++i) {
    Array u(n);
    u[i] = 1;
    extend(std::move(u));
  }
  if (basis.size() != n) throw std::runtime_error("failed to span internal coordinates");
  calx::linalg::Matrix reduced(n - off);
  for (std::size_t j = off; j < n; ++j) {
    Array hb(n);
    for (std::size_t k = 0; k < n; ++k)
      for (std::size_t l = 0; l < n; ++l)
        hb[k] += h(k, l) * basis[j][l];
    for (std::size_t i = j; i < n; ++i)
      reduced(i - off, j - off) = product(basis[i], hb);
  }
  const auto eigen = calx::linalg::symmetric_eigen(reduced);
  for (std::size_t i = 0; i < eigen.values.size(); ++i) {
    double v = eigen.values[i];
    const double nu = std::copysign(std::sqrt(std::abs(v)), v) / (2 * std::numbers::pi * 0.0299792458);
    Positions u(x.size());
    for (std::size_t j = off; j < n; ++j)
      for (std::size_t k = 0; k < n; ++k)
        u[k / 3][k % 3] += basis[j][k] * eigen.vectors(j - off, i) / std::sqrt(masses[k / 3]);
    if (nu > 0) result.zpe += 0.5 * nu * 0.0119626565638697;
    result.modes.push_back({nu, std::move(u)});
  }
  return result;
}
} // namespace molecular_science::geometry
