#pragma once
// physical_computing::memristive: the Mott oscillator, a threshold switch that turns a steady supply into a clock.
//
// The substrate. A film of vanadium dioxide changes from insulator to metal when Joule heating brings it to its
// transition temperature T_MIT ≈ 341 K (68 °C, the monograph's ch. 37) and back on cooling, with hysteresis. Placed
// across a capacitor C charged through a series resistor R_s from a supply V_s, it switches on when the capacitor
// reaches V_th, discharges it, switches off at V_hold, and repeats: a relaxation oscillator (Pearson and Anson's
// circuit with a Mott switch in place of the neon lamp), which the monograph tables among oscillator Ising machines
// (ch. 37: 0.1–10 MHz, 2–30 µW) and warns is acutely sensitive to the ambient temperature near T_MIT.
//
// The models.
// 1. The threshold switch: insulating (R_off) until the capacitor reaches V_th, metallic (R_on) until it falls to
//    V_hold. In each phase the node relaxes exponentially towards the Thévenin voltage V∞ = V_s R/(R_s + R) with
//    τ = C R_s R/(R_s + R), so the period is, in closed form,
//      T = τ_off ln[(V∞,off − V_hold)/(V∞,off − V_th)] + τ_on ln[(V_th − V∞,on)/(V_hold − V∞,on)],
//    oscillating exactly when V∞,on < V_hold < V_th < V∞,off; and the energy drawn per cycle is
//      E = (V_s/R_s) {(V_s − V∞,off) t_off + τ_off (V_th − V_hold) + (V_s − V∞,on) t_on − τ_on (V_th − V_hold)}.
// 2. The electrothermal switch: the film's temperature obeys C_th Ṫ = V²/R − (T − T_amb)/R_th and the phase
//    changes at T_MIT on heating and at T_MIT − ΔT on cooling. When the thermal time R_th C_th is short the
//    thresholds follow from the heat balance, V_th = √((T_MIT − T_amb) R_off/R_th) and
//    V_hold = √((T_MIT − ΔT − T_amb) R_on/R_th), so the clock depends on the ambient temperature and stops (the
//    film stays metallic) above T_amb* = T_MIT − ΔT − V∞,on² R_th/R_on, and below the temperature at which
//    V_th reaches V∞,off.
// 3. Two oscillators coupled through a capacitor C_c or a resistor R_c between their nodes.
// Integrator: the classical Runge–Kutta method at a fixed step (the energy drawn advanced with the node), each
// switching instant located by bisection on the step (to 1e-15 of the step); thresholds are crossed exactly.
// Defaults (declared, illustrative): R_on = 1 kΩ, R_off = 100 kΩ, R_s = 50 kΩ, C = 100 pF, V_s = 2 V, T_MIT =
// 341 K (the monograph), ΔT = 5 K, R_th = 4 × 10⁶ K/W, T_amb = 298.15 K.
// Limits: two resistances (no gradual percolation), a lumped temperature, no noise, no device-to-device spread.
// Checks: tests/check_mott_oscillator.cpp.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <vector>

#include "physical_computing/runtime/backend.hpp"

namespace physical_computing::memristive {

struct MottParameters {
  double r_on = 1e3, r_off = 1e5;       // Ω (declared)
  double r_series = 5e4;                // R_s, Ω (declared)
  double capacitance = 100e-12;         // C, F (declared)
  double supply = 2.0;                  // V_s, V (declared)
  double t_mit = 341.15;                // K, the monograph's 68 °C
  double hysteresis = 5;                // ΔT, K (declared)
  double thermal_resistance = 4e6;      // R_th, K/W (declared)
  double ambient = 298.15;              // K
};

// Thresholds of the quasi-static heat balance at an ambient temperature (NaN where none exists).
struct Thresholds {
  double v_th = 0, v_hold = 0;
};
inline Thresholds electrothermal_thresholds(const MottParameters& p, double ambient) {
  const double up = p.t_mit - ambient, down = p.t_mit - p.hysteresis - ambient;
  return {up > 0 ? std::sqrt(up * p.r_off / p.thermal_resistance) : NAN, down > 0 ? std::sqrt(down * p.r_on / p.thermal_resistance) : NAN};
}

class MottOscillator {
 public:
  explicit MottOscillator(MottParameters p = {}) : p_(p) {
    if (!(p_.r_on > 0 && p_.r_off > p_.r_on && p_.r_series > 0 && p_.capacitance > 0 && p_.thermal_resistance > 0))
      throw std::invalid_argument("physical_computing::memristive::MottOscillator: 0 < R_on < R_off, positive R_s, C and R_th");
  }
  const MottParameters& parameters() const { return p_; }

  double thevenin(bool metallic) const {
    const double r = metallic ? p_.r_on : p_.r_off;
    return p_.supply * r / (p_.r_series + r);
  }
  double time_constant(bool metallic) const {
    const double r = metallic ? p_.r_on : p_.r_off;
    return p_.capacitance * p_.r_series * r / (p_.r_series + r);
  }
  bool oscillates(Thresholds th) const {
    return thevenin(true) < th.v_hold && th.v_hold < th.v_th && th.v_th < thevenin(false);
  }
  // The two phases' durations (insulating, metallic) and the period, in closed form.
  std::array<double, 2> phase_times(Thresholds th) const {
    if (!oscillates(th)) return {NAN, NAN};
    const double voff = thevenin(false), von = thevenin(true);
    return {time_constant(false) * std::log((voff - th.v_hold) / (voff - th.v_th)), time_constant(true) * std::log((th.v_th - von) / (th.v_hold - von))};
  }
  double period(Thresholds th) const {
    const auto t = phase_times(th);
    return t[0] + t[1];
  }
  double cycle_energy(Thresholds th) const {
    const auto t = phase_times(th);
    const double voff = thevenin(false), von = thevenin(true), dv = th.v_th - th.v_hold;
    return p_.supply / p_.r_series * ((p_.supply - voff) * t[0] + time_constant(false) * dv + (p_.supply - von) * t[1] - time_constant(true) * dv);
  }
  Thresholds thresholds() const { return electrothermal_thresholds(p_, p_.ambient); }
  // The ambient temperatures between which the quasi-static clock runs.
  double highest_ambient() const { return p_.t_mit - p_.hysteresis - thevenin(true) * thevenin(true) * p_.thermal_resistance / p_.r_on; }
  double lowest_ambient() const { return p_.t_mit - thevenin(false) * thevenin(false) * p_.thermal_resistance / p_.r_off; }

  // Simulation of the threshold switch: the node's voltage, the phase, the energy drawn from the supply, and the
  // instants at which it switched on.
  struct Run {
    std::vector<double> on_times, on_energies;  // the instants of switching on, and the energy drawn by then
    double energy = 0, end_voltage = 0;
    bool end_metallic = false;
  };
  // From the node at v0 (V_hold if NaN) in the given phase.
  Run simulate_threshold(Thresholds th, double duration, double step, double v0 = NAN, bool metallic0 = false) const {
    double v = std::isnan(v0) ? th.v_hold : v0, t = 0, e = 0;
    bool metallic = metallic0;
    Run out;
    auto deriv = [&](double x, bool m) { return ((p_.supply - x) / p_.r_series - x / (m ? p_.r_on : p_.r_off)) / p_.capacitance; };
    // The node's voltage and the supply's energy, dE/dt = V_s (V_s − V)/R_s, advanced together.
    auto rk4 = [&](double x, bool m, double h, double& de) {
      const double x2 = x + h / 2 * deriv(x, m), x3 = x + h / 2 * deriv(x2, m), x4 = x + h * deriv(x3, m);
      const double xn = x + h / 6 * (deriv(x, m) + 2 * deriv(x2, m) + 2 * deriv(x3, m) + deriv(x4, m));
      de = p_.supply / p_.r_series * h / 6 * ((p_.supply - x) + 2 * (p_.supply - x2) + 2 * (p_.supply - x3) + (p_.supply - x4));
      return xn;
    };
    while (t < duration) {
      const double h = std::min(step, duration - t);
      double de = 0;
      const double vn = rk4(v, metallic, h, de);
      const bool crossed = metallic ? vn <= th.v_hold : vn >= th.v_th;
      if (!crossed) {
        v = vn, t += h, e += de;
        continue;
      }
      // Bisect for the crossing within the step.
      double lo = 0, hi = h;
      const double target = metallic ? th.v_hold : th.v_th;
      for (int it = 0; it < 200 && hi - lo > 1e-15 * h; it++) {
        const double mid = 0.5 * (lo + hi);
        double tmp = 0;
        const double vm = rk4(v, metallic, mid, tmp);
        ((metallic ? vm <= target : vm >= target) ? hi : lo) = mid;
      }
      double de2 = 0;
      rk4(v, metallic, hi, de2);
      v = target, t += hi, e += de2;
      metallic = !metallic;
      if (metallic) out.on_times.push_back(t), out.on_energies.push_back(e);
    }
    out.energy = e, out.end_voltage = v, out.end_metallic = metallic;
    return out;
  }

  // Simulation of the electrothermal switch from the cold insulating state at V = 0, T = T_amb, with thermal time
  // τ_th = R_th C_th; returns the on instants (the oscillation's period from their differences).
  Run simulate_electrothermal(double thermal_time, double duration, double step) const {
    const double cth = thermal_time / p_.thermal_resistance;
    std::array<double, 2> y{0.0, p_.ambient};  // V, T
    bool metallic = false;
    double t = 0;
    Run out;
    auto deriv = [&](const std::array<double, 2>& s, bool m) {
      const double r = m ? p_.r_on : p_.r_off;
      return std::array<double, 2>{((p_.supply - s[0]) / p_.r_series - s[0] / r) / p_.capacitance,
                                   (s[0] * s[0] / r - (s[1] - p_.ambient) / p_.thermal_resistance) / cth};
    };
    auto rk4 = [&](const std::array<double, 2>& s, bool m, double h) {
      auto add = [](const std::array<double, 2>& a, const std::array<double, 2>& b, double c) { return std::array<double, 2>{a[0] + c * b[0], a[1] + c * b[1]}; };
      const auto k1 = deriv(s, m), k2 = deriv(add(s, k1, h / 2), m), k3 = deriv(add(s, k2, h / 2), m), k4 = deriv(add(s, k3, h), m);
      return std::array<double, 2>{s[0] + h / 6 * (k1[0] + 2 * k2[0] + 2 * k3[0] + k4[0]), s[1] + h / 6 * (k1[1] + 2 * k2[1] + 2 * k3[1] + k4[1])};
    };
    while (t < duration) {
      const double h = std::min(step, duration - t);
      const auto yn = rk4(y, metallic, h);
      const double target = metallic ? p_.t_mit - p_.hysteresis : p_.t_mit;
      const bool crossed = metallic ? yn[1] <= target : yn[1] >= target;
      if (!crossed) {
        y = yn, t += h;
        continue;
      }
      double lo = 0, hi = h;
      for (int it = 0; it < 200 && hi - lo > 1e-15 * h; it++) {
        const double mid = 0.5 * (lo + hi);
        const auto ym = rk4(y, metallic, mid);
        ((metallic ? ym[1] <= target : ym[1] >= target) ? hi : lo) = mid;
      }
      y = rk4(y, metallic, hi), y[1] = target, t += hi;
      metallic = !metallic;
      if (metallic) out.on_times.push_back(t);
    }
    out.end_voltage = y[0];
    return out;
  }

 private:
  MottParameters p_;
};

// Two identical threshold oscillators coupled between their nodes by a capacitor (c_couple > 0) or a resistor
// (r_couple > 0). Returns the on instants of each.
struct CoupledRun {
  std::vector<double> on_times[2];
};
inline CoupledRun simulate_coupled(const MottParameters& p, Thresholds th, double c_couple, double r_couple, std::array<double, 2> v0,
                                   double duration, double step) {
  std::array<double, 2> v = v0;
  std::array<bool, 2> metallic{false, false};
  CoupledRun out;
  const double c = p.capacitance, cc = c_couple, det = (c + cc) * (c + cc) - cc * cc;
  auto deriv = [&](const std::array<double, 2>& x, const std::array<bool, 2>& m) {
    std::array<double, 2> i{};
    for (int k = 0; k < 2; k++) i[k] = (p.supply - x[k]) / p.r_series - x[k] / (m[k] ? p.r_on : p.r_off);
    if (r_couple > 0) i[0] += (x[1] - x[0]) / r_couple, i[1] += (x[0] - x[1]) / r_couple;
    return std::array<double, 2>{((c + cc) * i[0] + cc * i[1]) / det, (cc * i[0] + (c + cc) * i[1]) / det};
  };
  auto rk4 = [&](const std::array<double, 2>& s, const std::array<bool, 2>& m, double h) {
    auto add = [](const std::array<double, 2>& a, const std::array<double, 2>& b, double k) { return std::array<double, 2>{a[0] + k * b[0], a[1] + k * b[1]}; };
    const auto k1 = deriv(s, m), k2 = deriv(add(s, k1, h / 2), m), k3 = deriv(add(s, k2, h / 2), m), k4 = deriv(add(s, k3, h), m);
    return std::array<double, 2>{s[0] + h / 6 * (k1[0] + 2 * k2[0] + 2 * k3[0] + k4[0]), s[1] + h / 6 * (k1[1] + 2 * k2[1] + 2 * k3[1] + k4[1])};
  };
  auto crossed = [&](const std::array<double, 2>& x, int k) { return metallic[k] ? x[k] <= th.v_hold : x[k] >= th.v_th; };
  double t = 0;
  while (t < duration) {
    const double h = std::min(step, duration - t);
    const auto vn = rk4(v, metallic, h);
    if (!crossed(vn, 0) && !crossed(vn, 1)) {
      v = vn, t += h;
      continue;
    }
    // The first crossing within the step.
    double lo = 0, hi = h;
    for (int it = 0; it < 200 && hi - lo > 1e-15 * h; it++) {
      const double mid = 0.5 * (lo + hi);
      const auto vm = rk4(v, metallic, mid);
      ((crossed(vm, 0) || crossed(vm, 1)) ? hi : lo) = mid;
    }
    v = rk4(v, metallic, hi), t += hi;
    for (int k = 0; k < 2; k++)
      if (crossed(v, k)) {
        v[k] = metallic[k] ? th.v_hold : th.v_th;
        metallic[k] = !metallic[k];
        if (metallic[k]) out.on_times[k].push_back(t);
      }
  }
  return out;
}

// The oscillator as a backend: the input is the supply voltage, the output the node's voltage, run as the
// threshold switch at the electrothermal thresholds of its ambient temperature.
class MottBackend final : public runtime::Backend {
 public:
  explicit MottBackend(MottParameters p = {}) : osc_(p) {}
  runtime::TargetDescription describe() const override {
    runtime::TargetDescription d;
    d.family = "memristive", d.substrate = "VO2 Mott relaxation oscillator";
    d.accepts = {tasks::Kind::phenomenon, tasks::Kind::flow};
    d.inputs = {{"supply", "V"}};
    d.outputs = {{"node voltage", "V"}};
    d.time_scale = osc_.time_constant(false);
    d.materials.materials = {{"vanadium", "the VO2 film"}, {"titanium metal", "electrodes (declared)"}, {"silicon metal", "the substrate"}};
    d.materials.reuse = computer::Reuse::reusable;
    d.materials.operating_temperature = osc_.parameters().ambient;
    d.model = "threshold switch in an RC relaxation circuit, thresholds from a quasi-static heat balance";
    d.limits = {"two resistances", "lumped temperature", "no noise", "no device spread"};
    return d;
  }
  void reset(std::uint64_t seed) override { seed_ = seed, t_ = 0, v_ = osc_.thresholds().v_hold, metallic_ = false; }
  void apply(std::span<const double> inputs, double duration) override {
    if (inputs.size() != 1) throw std::invalid_argument("physical_computing::memristive::MottBackend::apply: one input, the supply");
    MottParameters q = osc_.parameters();
    q.supply = inputs[0];
    const MottOscillator o(q);
    const auto run = o.simulate_threshold(o.thresholds(), duration, o.time_constant(true) / 50, v_, metallic_);
    v_ = run.end_voltage, metallic_ = run.end_metallic, t_ += duration;
  }
  std::vector<double> read() const override { return {v_}; }
  double time() const override { return t_; }
  runtime::Provenance provenance() const override {
    runtime::Provenance pr;
    pr.kind = runtime::BackendKind::simulator, pr.family = "memristive", pr.substrate = "VO2 Mott relaxation oscillator";
    pr.model = "threshold switch, RK4 with located switching", pr.version = "0.1 (ADR 0076)", pr.seed = seed_;
    pr.conditions = {{"ambient (K)", osc_.parameters().ambient}, {"supply (V)", osc_.parameters().supply}};
    return pr;
  }

 private:
  MottOscillator osc_;
  double t_ = 0, v_ = 0;
  bool metallic_ = false;
  std::uint64_t seed_ = 0;
};

}  // namespace physical_computing::memristive
