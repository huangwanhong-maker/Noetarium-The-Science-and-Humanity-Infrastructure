// An exothermic stirred reactor as a latch: ignited or extinguished, the bit set by the coolant's temperature and
// held by the heat of reaction (class C2 of the chemistry manuscripts, multi-physics chemo-thermal hysteresis;
// engine CC6, part C2).
//
// The substrate is a continuous stirred tank reactor (CSTR) running a first-order exothermic reaction A → B, fed
// with A and cooled through its wall. Its dimensionless model is the standard one of Uppal, Ray and Poore (1974,
// *Chem. Eng. Sci.* 29, 967), after Semenov's thermal explosion and the analysis of van Heerden (1953):
//
//   x' = −x + Da (1 − x) k(θ),
//   θ' = −θ + B Da (1 − x) k(θ) − β (θ − θ_c),    k(θ) = exp(θ / (1 + θ/γ)),
//
// with x the conversion, θ the scaled temperature rise, time in residence times, Da the Damköhler number, B the
// adiabatic temperature rise, β the scaled heat transfer coefficient, γ the scaled activation energy and θ_c the
// coolant's scaled temperature, the input. The manuscripts' engine uses this model with Da = 0.065, B = 15, β = 1,
// γ = 20, the defaults here.
//
// Steady states in closed form. At a steady state x = Da k/(1 + Da k), and the energy balance gives the coolant
// temperature as an explicit function of the reactor's:
//
//   θ_c(θ) = [(1 + β) θ − B Da k(θ)/(1 + Da k(θ))] / β,
//
// so the whole S-shaped curve of steady states is parametrised by θ. Its folds (ignition and extinction) are the
// zeros of dθ_c/dθ, and the Jacobian's determinant is exactly det J = β (1 + Da k) dθ_c/dθ: the branch between the
// folds, where θ_c falls as θ rises, is a saddle. The ignited branch can lose stability before its fold, at a
// Hopf point where the trace −2 − Da k − β + B Da (1 − x) k′ vanishes with det J > 0 (with the defaults it does, so
// the window of two stable states is narrower than the window between the folds: the check reports both). Inside
// that window the reactor is a latch whose state is set by a transient of θ_c beyond a fold and held after the
// coolant returns. With β = 0
// (adiabatic) z = θ − B x obeys z' = −z exactly, a check on any integrator.
//
// State (x, θ), dimensionless; parameters Da, B, β, γ; input θ_c. Noise: none. Integrator: classical Runge–Kutta
// (physis::dynamics::rk4_step). Limits: a single first-order reaction; a perfectly stirred tank; constant physical
// properties; the coolant's temperature imposed (its own dynamics left out); no runaway beyond the model (the
// reactor's safety is not modelled). Checks: tests/check_thermochemical.cpp.
#pragma once

#include <cmath>
#include <functional>
#include <stdexcept>
#include <utility>
#include <vector>

#include <calx/solvers/roots.hpp>
#include <physis/dynamics/flows.hpp>

#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::chemical {

struct ExothermicReactor {
  double damkohler = 0.065, heat = 15, cooling = 1, activation = 20;  // Da, B, β, γ
  double step = 0.01;

  double k(double theta) const { return std::exp(theta / (1 + theta / activation)); }
  double dk(double theta) const {
    const double d = 1 + theta / activation;
    return k(theta) / (d * d);
  }
  void rate(const physis::dynamics::State& z, double coolant, physis::dynamics::State& dz) const {
    const double r = damkohler * (1 - z[0]) * k(z[1]);
    dz[0] = -z[0] + r;
    dz[1] = -z[1] + heat * r - cooling * (z[1] - coolant);
  }
  // The steady state with reactor temperature θ: its conversion, and the coolant temperature that holds it.
  double steady_conversion(double theta) const { return damkohler * k(theta) / (1 + damkohler * k(theta)); }
  double coolant_for(double theta) const { return ((1 + cooling) * theta - heat * steady_conversion(theta)) / cooling; }
  double dcoolant(double theta) const {
    const double D = 1 + damkohler * k(theta);
    return ((1 + cooling) - heat * damkohler * dk(theta) / (D * D)) / cooling;
  }
  // The Jacobian's determinant at a steady state (x, θ).
  double determinant(double theta) const {
    const double x = steady_conversion(theta), kk = k(theta), kp = dk(theta);
    const double a11 = -1 - damkohler * kk, a12 = damkohler * (1 - x) * kp;
    const double a21 = -heat * damkohler * kk, a22 = -1 - cooling + heat * damkohler * (1 - x) * kp;
    return a11 * a22 - a12 * a21;
  }
  // The Jacobian's trace at a steady state (x, θ).
  double trace(double theta) const {
    const double x = steady_conversion(theta);
    return -2 - damkohler * k(theta) - cooling + heat * damkohler * (1 - x) * dk(theta);
  }
  // The Hopf points: zeros of the trace where the determinant is positive; each as (θ, θ_c).
  std::vector<std::pair<double, double>> hopf_points(double lo = -2, double hi = 15, int scan = 4000) const {
    std::vector<std::pair<double, double>> out;
    const auto g = [&](double t) { return trace(t); };
    double a = lo, ga = g(a);
    for (int i = 1; i <= scan; i++) {
      const double b = lo + (hi - lo) * i / scan, gb = g(b);
      if ((ga < 0) != (gb < 0)) {
        const double t = calx::solvers::brent(g, a, b, 1e-14).x;
        if (determinant(t) > 0) out.push_back({t, coolant_for(t)});
      }
      a = b, ga = gb;
    }
    return out;
  }
  // The folds: the zeros of dθ_c/dθ on [lo, hi], by a scan and Brent's method; each as (θ, θ_c).
  std::vector<std::pair<double, double>> folds(double lo = -2, double hi = 15, int scan = 4000) const {
    std::vector<std::pair<double, double>> out;
    const auto g = [&](double t) { return dcoolant(t); };
    double a = lo, ga = g(a);
    for (int i = 1; i <= scan; i++) {
      const double b = lo + (hi - lo) * i / scan, gb = g(b);
      if ((ga < 0) != (gb < 0)) {
        const double t = calx::solvers::brent(g, a, b, 1e-14).x;
        out.push_back({t, coolant_for(t)});
      }
      a = b, ga = gb;
    }
    return out;
  }
  // Runs from z for `duration` under the coolant temperature θ_c(t).
  void run(physis::dynamics::State& z, double duration, const std::function<double(double)>& coolant) const {
    const auto f = [&](double t, const physis::dynamics::State& w, physis::dynamics::State& dw) { rate(w, coolant(t), dw); };
    double t = 0;
    const auto steps = static_cast<std::size_t>(std::llround(duration / step));
    for (std::size_t i = 0; i < steps; i++) {
      physis::dynamics::rk4_step(f, t, z, step);
      t += step;
    }
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "chemical", d.substrate = "exothermic CSTR latch";
    d.accepts = {tasks::Kind::function, tasks::Kind::phenomenon};
    d.inputs = {{"coolant temperature θ_c (scaled)", "1"}};
    d.outputs = {{"conversion x", "1"}, {"temperature rise θ (scaled)", "1"}};
    d.time_scale = 1;  // the residence time
    d.materials.materials = {{"the reactants of an exothermic first-order reaction", "fuel of the latch"}, {"stainless steel", "the reactor and its jacket"},
                             {"water", "the coolant"}};
    d.materials.hazards = {"thermal runaway of an exothermic reactor (the ignited branch)"};
    d.materials.reuse = computer::Reuse::consumed_per_run;
    d.materials.end_of_life = computer::EndOfLife::recyclable;
    d.model = "the dimensionless exothermic CSTR (Uppal, Ray and Poore 1974); steady states parametrised by the temperature";
    d.limits = {"one first-order reaction", "perfect mixing", "constant properties", "coolant temperature imposed"};
    return d;
  }
};

}  // namespace physical_computing::chemical
