// Checks of physical_computing::memristive::MottOscillator (mott_oscillator.hpp).
//
// - The threshold switch, simulated by RK4 with located switching: its period equals the closed form
//   τ_off ln[(V∞,off − V_hold)/(V∞,off − V_th)] + τ_on ln[(V_th − V∞,on)/(V_hold − V∞,on)] (relative 1e-10) and the
//   energy it draws per cycle the closed form (relative 1e-9).
// - The electrothermal switch tends to it as its thermal time τ_th → 0: the period's error is first order in τ_th
//   (halving τ_th halves it, within 3 %), and the extrapolation 2T(τ_th/2) − T(τ_th) meets the closed form at the
//   thresholds of the quasi-static heat balance (relative 1e-4).
// - The clock stops above T_amb* = T_MIT − ΔT − V∞,on² R_th/R_on: the electrothermal switch oscillates half a kelvin
//   below it and latches metallic half a kelvin above it.
// - Two identical oscillators coupled through a capacitor lock in anti-phase (offset T/2 within 1e-6 of the period);
//   through a resistor, in phase (offset 0 within 1e-6).
// Printed: the free-running frequency and power against the monograph's 0.1–10 MHz and 2–30 µW (ch. 37), and the
// clock's sensitivity to the ambient temperature at 25 °C and 40 °C.

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "calx/verification/check.hpp"
#include "physical_computing/memristive/mott_oscillator.hpp"

using namespace physical_computing;
using memristive::MottOscillator;
using memristive::MottParameters;

int main() {
  calx::verification::Suite s;
  const MottParameters p;
  const MottOscillator o(p);
  const auto th = o.thresholds();
  const double period = o.period(th);
  std::printf("      V_th %.4f V, V_hold %.4f V; free-running %.4e Hz, %.3e W (the monograph's 0.1–10 MHz, 2–30 µW)\n", th.v_th, th.v_hold, 1 / period,
              o.cycle_energy(th) / period);
  {
    const auto r = o.simulate_threshold(th, 20 * period, o.time_constant(true) / 100);
    const auto n = r.on_times.size();
    const double t = (r.on_times[n - 1] - r.on_times[1]) / static_cast<double>(n - 2);
    const double e = (r.on_energies[n - 1] - r.on_energies[1]) / static_cast<double>(n - 2);
    s.check("threshold switch: the simulated period equals the closed form", t / period - 1, 1e-10);
    s.check("threshold switch: the energy drawn per cycle equals the closed form", e / o.cycle_energy(th) - 1, 1e-9);
  }
  {
    auto measured = [&](double thermal_time) {
      const auto r = o.simulate_electrothermal(thermal_time, 30 * period, thermal_time / 20);
      const auto n = r.on_times.size();
      return (r.on_times[n - 1] - r.on_times[n - 11]) / 10;
    };
    const double tth = o.time_constant(true) / 20, t1 = measured(tth), t2 = measured(tth / 2);
    const double ratio = (t1 - period) / (t2 - period);
    std::printf("      electrothermal: period errors %.3e and %.3e at τ_th = τ_on/20 and τ_on/40\n", t1 / period - 1, t2 / period - 1);
    s.check("electrothermal: the period's error is first order in the thermal time (ratio 2)", ratio / 2 - 1, 0.03);
    s.check("electrothermal: extrapolated to τ_th → 0 it meets the closed form at the heat balance's thresholds", (2 * t2 - t1) / period - 1, 1e-4);
  }
  {
    const double hot = o.highest_ambient();
    std::printf("      the clock runs between %.2f K and %.2f K ambient (%.2f °C at the top)\n", o.lowest_ambient(), hot, hot - 273.15);
    auto ons = [&](double ambient) {
      MottParameters q = p;
      q.ambient = ambient;
      const MottOscillator oq(q);
      const double tth = o.time_constant(true) / 40;
      return oq.simulate_electrothermal(tth, 40 * period, tth / 20).on_times.size();
    };
    const auto below = ons(hot - 0.5), above = ons(hot + 0.5);
    std::printf("      switchings in 40 periods: %zu at T_amb* − 0.5 K, %zu at T_amb* + 0.5 K\n", below, above);
    s.require("ambient: the clock runs below T_amb* and latches metallic above it", below > 30 && above == 1);
    for (double ambient : {298.15, 313.15}) {
      MottParameters a = p, b = p;
      a.ambient = ambient - 0.05, b.ambient = ambient + 0.05;
      const MottOscillator oa(a), ob(b);
      std::printf("      at %.0f °C the clock runs at %.4e Hz and moves by %.2f %% per kelvin\n", ambient - 273.15,
                  2 / (oa.period(oa.thresholds()) + ob.period(ob.thresholds())),
                  100 * (std::log(oa.period(oa.thresholds())) - std::log(ob.period(ob.thresholds()))) / 0.1);
    }
  }
  {
    auto offset = [&](double c_couple, double r_couple, double& coupled_period) {
      const auto r = memristive::simulate_coupled(p, th, c_couple, r_couple, {th.v_hold, th.v_hold + 0.05 * (th.v_th - th.v_hold)}, 200 * period,
                                                  o.time_constant(true) / 100);
      const auto a = r.on_times[0].size(), b = r.on_times[1].size();
      coupled_period = (r.on_times[0][a - 1] - r.on_times[0][a - 11]) / 10;
      double off = std::fmod(r.on_times[1][b - 1] - r.on_times[0][a - 1], coupled_period) / coupled_period;
      return off < 0 ? off + 1 : off;
    };
    double tc = 0, tr = 0;
    const double anti = offset(0.2 * p.capacitance, 0, tc), in = offset(0, 10 * p.r_series, tr);
    std::printf("      capacitive coupling (C_c = C/5): offset %.6f of the period %.4e s (free %.4e s); resistive (R_c = 10 R_s): offset %.6f\n", anti, tc,
                period, in);
    s.check("coupled through a capacitor: anti-phase", anti - 0.5, 1e-6);
    s.check("coupled through a resistor: in phase", std::min(in, 1 - in), 1e-6);
  }
  return s.done();
}
