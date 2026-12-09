// A thermal transistor: a node between a hot source and a cold drain whose drain current falls as the node warms
// (negative differential thermal resistance, NDTR), so that a small heat current into the node moves a larger one
// out of it (substrates/thermal/README.md, simulator 2; the monograph's ch. 13, the three-terminal transistor and
// its fold-bifurcation theorem; Li, Wang and Casati 2006, Appl. Phys. Lett. 88, 143501, for the scheme).
//
// The model (lumped). A node M of heat capacity C_M (J/K, or per unit area J/(m² K)) at temperature T_M receives
// J_S(T_M) from the source and gives J_D(T_M) to the drain; a gate injects J_G:
//
//   C_M dT_M/dt = J_S(T_M) − J_D(T_M) + J_G.
//
// With g_S = −dJ_S/dT_M and g_D = dJ_D/dT_M, the steady gate current is J_G = J_D − J_S, the amplification is
// α = |dJ_D/dJ_G| = |g_D/(g_D + g_S)|, α > 1 exactly when g_D < −g_S/2 (for g_S > 0), a point held by a fixed gate
// current is stable exactly when g_D + g_S > 0, the folds of J_G(T_M) lie where g_D + g_S = 0, and a gate clamped
// to a bath through g_ctrl relaxes at the rate (g_S + g_D + g_ctrl)/C_M. The node is integrated by calx's RK4.
//
// Two transistors are provided.
//  - The monograph's declared branches (EC1 in its verification engine): J_S = 1.2 (380 − T_M) and
//    J_D = (0.15 + 2.8 e^{−((T_M − 325)/14)²}) (T_M − 300), in its unstated units of heat current, T in K. These are
//    phenomenological curves, not a model of a material; they are kept so that the monograph's figures can be
//    tested against its own definitions (amplification, folds, latch states). C_M is declared 1.
//  - A far-field radiative transistor assembled here from physical laws: a base plate of switching emissivity
//    ε_B(T) (radiation.hpp; VO₂ losing emissivity on becoming metallic, a declared single-valued branch) facing a
//    black source at T_S and a black drain at T_D across vacuum gaps, J_S = ε_B σ(T_S⁴ − T⁴), J_D = ε_B σ(T⁴ − T_D⁴)
//    (black opposite plates make the gap factor exactly ε_B). Its zero-gate point is T⁴ = (T_S⁴ + T_D⁴)/2 whatever
//    ε_B; there g_D + g_S = 8 ε_B σ T³ > 0 (the ε′ terms cancel), so it is stable under a fixed gate current, and
//    α = |4ε_B σT³ + ε′_B σ(T⁴ − T_D⁴)|/(8 ε_B σT³), above 1 when the emissivity falls steeply enough. Choosing T_S
//    so that this point sits at the transition, T_S = (2T_c⁴ − T_D⁴)^{1/4}, gives the largest gain. With a constant
//    emissivity α = ½ exactly: a monotone conductor never amplifies. (The concept: Ben-Abdallah and Biehs 2014,
//    Phys. Rev. Lett. 112, 044301, in the near field; this far-field version is a declared model.)
//
// Logic. Biased at J_G between its folds, the declared transistor is bistable: a latch whose states are the two
// stable roots of J_D = J_S + J_G, set and reset by pulses of gate heat. A threshold gate holds a bias and adds
// input heat currents: OR when one input crosses the upper fold, AND when only both do; reading the drain current
// inverts (NOR, NAND). Cascading stages needs the output's coding to match the input's, which the declared curves
// do not give (they fix the drain's temperature), so no cascade is built.
//
// Noise: none (deterministic node equation); a temperature noise would make the folds' jumps stochastic (Kramers).
//
// Limits: one lumped node; branches that depend on T_M only (the drain's and source's temperatures fixed, no
// loading by what is downstream); the declared branches are curves, not materials; the radiative transistor is
// grey, far field, and its emissivity a declared logistic without hysteresis on the branch used.
//
// Checks: tests/check_thermal_transistor.cpp.
#pragma once

#include <array>
#include <cmath>
#include <functional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <calx/integrators/runge_kutta.hpp>
#include <calx/solvers/roots.hpp>

#include <physical_computing/runtime/backend.hpp>
#include <physical_computing/thermal/radiation.hpp>

namespace physical_computing::thermal {

class ThermalTransistor {
 public:
  // A branch: its current and the current's derivative with respect to T_M.
  struct Branch {
    std::function<double(double)> current, slope;
  };

  ThermalTransistor(Branch source, Branch drain, double node_capacity, std::string name, std::string units, computer::Marks marks = {})
      : s_(std::move(source)), d_(std::move(drain)), c_(node_capacity), name_(std::move(name)), units_(std::move(units)), marks_(std::move(marks)) {
    if (!(c_ > 0)) throw std::invalid_argument("physical_computing::thermal::ThermalTransistor: a positive node capacity");
  }

  double source_current(double T) const { return s_.current(T); }
  double drain_current(double T) const { return d_.current(T); }
  double gate_current(double T) const { return d_.current(T) - s_.current(T); }
  double source_conductance(double T) const { return -s_.slope(T); }  // g_S
  double drain_conductance(double T) const { return d_.slope(T); }    // g_D
  double amplification(double T) const { return std::fabs(drain_conductance(T) / (drain_conductance(T) + source_conductance(T))); }
  bool stable_under_gate_current(double T) const { return drain_conductance(T) + source_conductance(T) > 0; }
  // The relaxation rate of the node with the gate clamped through g_ctrl (positive: stable), 1/s.
  double clamped_rate(double T, double g_ctrl) const { return (source_conductance(T) + drain_conductance(T) + g_ctrl) / c_; }

  // Roots in [lo, hi] of a function, found by scanning `samples` intervals and refining each sign change by Brent.
  template <class F>
  static std::vector<double> roots(F f, double lo, double hi, int samples) {
    std::vector<double> r;
    double a = lo, fa = f(a);
    for (int i = 1; i <= samples; i++) {
      const double b = lo + (hi - lo) * i / samples, fb = f(b);
      if (fa == 0) r.push_back(a);
      else if (fa * fb < 0) r.push_back(calx::solvers::brent(f, a, b, 1e-12).x);
      a = b, fa = fb;
    }
    return r;
  }
  // The folds of J_G(T_M), where g_D + g_S = 0.
  std::vector<double> folds(double lo, double hi, int samples = 2000) const {
    return roots([&](double T) { return drain_conductance(T) + source_conductance(T); }, lo, hi, samples);
  }
  // The steady node temperatures under a fixed gate current.
  std::vector<double> equilibria(double J_G, double lo, double hi, int samples = 2000) const {
    return roots([&](double T) { return gate_current(T) - J_G; }, lo, hi, samples);
  }

  // Integrates the node from T0 for `duration` under the gate current J_G(t) by RK4 with step h; returns T_M.
  double evolve(double T0, const std::function<double(double)>& J_G, double duration, double h) const {
    std::array<double, 2> x{T0, 0.0};  // (T_M, t)
    auto f = [&](const std::array<double, 2>& y, std::array<double, 2>& dy) {
      dy[0] = (s_.current(y[0]) - d_.current(y[0]) + J_G(y[1])) / c_;
      dy[1] = 1;
    };
    const auto steps = static_cast<long>(std::ceil(duration / h - 1e-9));
    const double dt = duration / static_cast<double>(steps);
    for (long k = 0; k < steps; k++) calx::integrators::rk4<2>(f, x, dt);
    return x[0];
  }
  // A threshold gate: from the low state T_low, with the bias plus the inputs held, the state reached after
  // `duration` (true when the node has crossed to above the middle temperature T_mid).
  bool threshold(double T_low, double T_mid, double bias, const std::vector<double>& inputs, double duration, double h) const {
    double J = bias;
    for (double u : inputs) J += u;
    return evolve(T_low, [J](double) { return J; }, duration, h) > T_mid;
  }

  // The monograph's declared branches (EC1).
  static ThermalTransistor monograph() {
    Branch source{[](double T) { return 1.2 * (380 - T); }, [](double) { return -1.2; }};
    Branch drain{[](double T) {
                   const double u = (T - 325) / 14;
                   return (0.15 + 2.8 * std::exp(-u * u)) * (T - 300);
                 },
                 [](double T) {
                   const double u = (T - 325) / 14, g = std::exp(-u * u);
                   return 0.15 + 2.8 * g + 2.8 * g * (-2 * u / 14) * (T - 300);
                 }};
    return ThermalTransistor(source, drain, 1.0, "the monograph's declared NDTR branches (EC1)", "the monograph's units of heat current");
  }

  // The far-field radiative transistor: black source at T_S, black drain at T_D, a base of emissivity ε(T) on the
  // heating branch of `e`, per unit area (W/m²); C_M is the base's heat capacity per area, J/(m² K).
  static ThermalTransistor radiative(SwitchingEmissivity e, double T_source, double T_drain, double capacity_per_area) {
    e.validate();
    const double sigma = stefan_boltzmann();
    Branch source{[=](double T) { return e.on_branch(T, true) * sigma * (std::pow(T_source, 4) - std::pow(T, 4)); },
                  [=](double T) { return e.slope_on_branch(T, true) * sigma * (std::pow(T_source, 4) - std::pow(T, 4)) - 4 * e.on_branch(T, true) * sigma * T * T * T; }};
    Branch drain{[=](double T) { return e.on_branch(T, true) * sigma * (std::pow(T, 4) - std::pow(T_drain, 4)); },
                 [=](double T) { return e.slope_on_branch(T, true) * sigma * (std::pow(T, 4) - std::pow(T_drain, 4)) + 4 * e.on_branch(T, true) * sigma * T * T * T; }};
    computer::Marks marks;
    marks.materials = {{"vanadium", "the VO2 film of the base, whose emissivity switches"}, {"aluminium", "reflectors and spreaders"}};
    marks.hazards = {"vanadium pentoxide, to which VO2 oxidises, is possibly carcinogenic to humans (IARC Group 2B, Monographs vol. 86, 2006; from memory, to be checked)"};
    marks.vacuum = true;  // the gaps are evacuated so that heat crosses them by radiation alone
    marks.operating_temperature = 0.5 * (T_source + T_drain);
    marks.reuse = computer::Reuse::degrades_with_use;  // the film's switching fatigues
    return ThermalTransistor(source, drain, capacity_per_area, "far-field radiative transistor with a switching-emissivity base", "W/m^2", marks);
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "thermal", d.substrate = "three-terminal thermal transistor: " + name_;
    d.accepts = {tasks::Kind::function, tasks::Kind::phenomenon};
    d.inputs = {{"gate heat current", units_}};
    d.outputs = {{"drain heat current", units_}, {"node temperature", "K"}};
    d.materials = marks_;
    d.model = "lumped node between source and drain with an NDTR drain branch; α = |g_D/(g_D + g_S)|; RK4";
    d.limits = {"one lumped node", "branches of T_M only, no loading", "declared branches or a declared emissivity, not a measured device"};
    return d;
  }

 private:
  Branch s_, d_;
  double c_;
  std::string name_, units_;
  computer::Marks marks_;
};

}  // namespace physical_computing::thermal
