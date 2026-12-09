// Bistable chemical compartments joined by a bridge whose permeability the background sets: the same input stored
// locally or spread to the neighbours, by the geography of the coupling alone (class C3 of the chemistry
// manuscripts, spatial and background-dependent computing; engine CC6, part C3).
//
// Each compartment holds Schlögl's bistable network (Schlögl 1972, *Z. Physik* 253, 147): A + 2X ⇌ 3X, X ⇌ B with
// A and B buffered, whose mass-action rate is a cubic,
//
//   f(x) = k₁a x² − k₂ x³ − k₃ x + k₄b = −k₂ (x − x₁)(x − x₂)(x − x₃),
//
// the constants chosen from the declared roots x₁ < x₂ < x₃ (stable, threshold, stable): k₁a = k₂(x₁ + x₂ + x₃),
// k₃ = k₂(x₁x₂ + x₁x₃ + x₂x₃), k₄b = k₂ x₁x₂x₃. Compartments exchange X through a bridge of permeability D (a
// hydrogel whose swelling, the "geography", sets D):
//
//   x_i' = f(x_i) + D Σ_j (x_j − x_i).
//
// Two compartments. With D = 0 the state (x₃, x₁), one compartment written and the other not, is stable; it persists
// as D grows until it meets the threshold state at a fold D_c, beyond which writing one compartment recruits the
// other. D_c is found by physis's continuation and, independently, by Newton's method on the equilibrium equations
// with det J = 0, J = [[f′(x₁) − D, D], [D, f′(x₂) − D]].
//
// A chain. On a chain of compartments a front between the two states moves (the state with the larger basin, in
// the sense of ∫f > 0, invading) only when the coupling exceeds a pinning threshold (propagation failure, Keener
// 1987, SIAM J. Appl. Math. 47, 556); for strong coupling the chain approaches the continuum, whose front speed is
// Huxley's c = √(k₂/2)(x₁ + x₃ − 2x₂) in units where the diffusion coefficient is one, so √D c sites per unit time
// (McKean 1970; the cubic's travelling front). physis holds the pinning of McKean's caricature in closed form; the
// cubic's threshold is found here by bisection on the simulated front.
//
// State: the concentrations x_i (scaled), time in units of 1/k₂ for x of order one. Noise: none (the copy numbers
// are taken large; the stochastic Schlögl model is early_warning.hpp's). Integrator: physis::chemistry::FieldKinetics
// (classical Runge–Kutta) on the graph of compartments. Limits: well-mixed compartments; the bridge passes X alone
// and responds instantly to its background; no volume differences. Checks: tests/check_compartments.cpp.
#pragma once

#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <tuple>
#include <vector>

#include <calx/linalg/dense.hpp>
#include <morphe/arithmetic/rational.hpp>
#include <physis/chemistry/field_kinetics.hpp>
#include <physis/chemistry/kinetics.hpp>

#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::chemical {

struct SchloglCell {
  double low = 0.05, threshold = 0.4, high = 1.0;  // x₁, x₂, x₃
  double k2 = 1;                                   // k₂ (sets the time scale)

  double f(double x) const { return -k2 * (x - low) * (x - threshold) * (x - high); }
  double df(double x) const {
    return -k2 * ((x - threshold) * (x - high) + (x - low) * (x - high) + (x - low) * (x - threshold));
  }
  // The network A + 2X ⇌ 3X, X ⇌ B with A and B absorbed into the constants (species X only), for physis.
  physis::chemistry::Network network(long long denominator = 1000000) const {
    using morphe::arithmetic::Rational;
    auto r = [&](double v) { return Rational(static_cast<long long>(std::llround(v * denominator)), denominator); };
    physis::chemistry::Network net;
    net.species = {"X"};
    net.add("A + 2X → 3X", {{"X", 2}}, {{"X", 3}}, r(k2 * (low + threshold + high)));
    net.add("3X → A + 2X", {{"X", 3}}, {{"X", 2}}, r(k2));
    net.add("X → B", {{"X", 1}}, {}, r(k2 * (low * threshold + low * high + threshold * high)));
    net.add("B → X", {}, {{"X", 1}}, r(k2 * low * threshold * high));
    return net;
  }
  // Huxley's front speed in units of unit diffusion: positive when the high state invades.
  double front_speed() const { return std::sqrt(k2 / 2) * (low + high - 2 * threshold); }
};

// Two compartments: the fold D_c of the written state (x₃, x₁), by Newton's method on (f(x) + D(y − x), f(y) + D(x − y),
// det J) from a guess.
struct TwoCompartments {
  SchloglCell cell;

  std::vector<double> rate(double x, double y, double D) const { return {cell.f(x) + D * (y - x), cell.f(y) + D * (x - y)}; }
  double det(double x, double y, double D) const { return (cell.df(x) - D) * (cell.df(y) - D) - D * D; }
  // Returns (x, y, D_c).
  std::vector<double> fold(std::vector<double> guess) const {
    for (int it = 0; it < 100; it++) {
      const double x = guess[0], y = guess[1], D = guess[2];
      const auto r = rate(x, y, D);
      const double F[3] = {r[0], r[1], det(x, y, D)};
      if (std::fabs(F[0]) + std::fabs(F[1]) + std::fabs(F[2]) < 1e-14) return guess;
      calx::linalg::Matrix J(3), B(3);
      for (int j = 0; j < 3; j++) {
        std::vector<double> p = guess, m = guess;
        const double h = 1e-7;
        p[j] += h, m[j] -= h;
        const auto rp = rate(p[0], p[1], p[2]), rm = rate(m[0], m[1], m[2]);
        J(0, j) = (rp[0] - rm[0]) / (2 * h), J(1, j) = (rp[1] - rm[1]) / (2 * h);
        J(2, j) = (det(p[0], p[1], p[2]) - det(m[0], m[1], m[2])) / (2 * h);
      }
      for (int i = 0; i < 3; i++) B(i, 0) = F[i];
      const auto d = calx::linalg::solve(J, B);
      for (int i = 0; i < 3; i++) guess[i] -= d(i, 0);
    }
    throw std::runtime_error("TwoCompartments::fold: Newton's method did not converge");
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "chemical", d.substrate = "bistable compartments with a responsive bridge";
    d.accepts = {tasks::Kind::function, tasks::Kind::phenomenon};
    d.inputs = {{"pulse into a compartment", "1"}, {"bridge permeability D (the background)", "1/s (scaled)"}};
    d.outputs = {{"state of each compartment", "1"}};
    d.time_scale = 1 / cell.k2;
    d.materials.materials = {{"an autocatalytic bistable reaction (Schlögl type)", "each compartment's memory"},
                             {"stimuli-responsive hydrogel", "the bridge"}};
    d.materials.reuse = computer::Reuse::consumed_per_run;
    d.materials.end_of_life = computer::EndOfLife::unknown;
    d.model = "Schlögl's bistable network (1972) in compartments coupled by diffusion (physis FieldKinetics)";
    d.limits = {"well-mixed compartments", "the bridge passes X only, instantly", "deterministic (large copy numbers)"};
    return d;
  }
};

// A chain of n compartments coupled with permeability D: physis's FieldKinetics with the cell's kinetics.
inline physis::chemistry::FieldKinetics compartment_chain(const SchloglCell& cell, std::size_t n, double D) {
  std::vector<std::tuple<std::size_t, std::size_t, double>> edges;
  for (std::size_t i = 0; i + 1 < n; i++) edges.push_back({i, i + 1, D});
  return physis::chemistry::FieldKinetics(1, [cell](const double* c, double* dc) { dc[0] = cell.f(c[0]); }, physis::chemistry::SparseLaplacian::graph(n, edges), {1.0});
}

// The speed of a front on a chain of n compartments (sites per unit time; positive when the high state invades),
// from the high state on the first quarter, measured over the time it takes to move a quarter of the chain (or
// over `duration`, if it moves less).
inline double chain_front_speed(const SchloglCell& cell, double D, std::size_t n = 200, double duration = 400) {
  auto field = compartment_chain(cell, n, D);
  for (std::size_t i = 0; i < n; i++) field.state()[i] = i < n / 4 ? cell.high : cell.low;
  auto position = [&] {
    double p = 0;
    for (std::size_t i = 0; i < n; i++) p += (field.state()[i] - cell.low) / (cell.high - cell.low);
    return p;
  };
  const double h = std::min(0.05, 0.4 / (4 * D + 1));
  field.run(20, h);  // let the front form
  const double p0 = position(), t0 = field.time();
  while (field.time() - t0 < duration && std::fabs(position() - p0) < static_cast<double>(n) / 4) field.run(1, h);
  return (position() - p0) / (field.time() - t0);
}

}  // namespace physical_computing::chemical
