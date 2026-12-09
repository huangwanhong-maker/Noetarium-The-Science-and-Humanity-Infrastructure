// Checks of the phase-change latch (phase_change_cell.hpp), on the monograph's paraffin cell (d = 2 mm,
// T_m = 315 K, written at 330 K).
//
// - The monograph's closed forms: t_qs = ρLd²/(2k_lΔT) = 103.0303 s and ρL = 170 J/cm³ (relative 1e−12).
// - Neumann's exact time at the material's Ste = 0.185294 (the monograph's "0.1853", from ρc_l = 2.1 J/(cm³ K))
//   reproduces five rows of the monograph's thickness table within half a unit of their last printed digit
//   (d = 0.1, 0.5, 1, 2 and 10 mm: 0.2731, 6.8279, 27.3117, 109.2469, 2731.17 s). The sixth row is a misprint:
//   at 5 mm Neumann gives 682.79322 s (exactly 25 times the 1 mm row, since t ∝ d²), so it should read 682.7932;
//   the printed 682.7931 is 1.15 units of its last digit low, and the check keeps that finding.
// - The Stefan correction: t_exact/t_qs = Ste/(2λ²) = 1.06034 agrees with 1 + Ste/3 − 2Ste²/45 within Ste³/30 (its
//   O(Ste³) remainder; measured 1.0e−4), and 1 + Ste/3 overstates it by 0.13%, as the monograph says ("within 0.14%").
// - The monograph's series λ = √(Ste/2)(1 − Ste/6 + 7Ste²/180) is wrong in its third coefficient: its error against
//   Neumann's root falls only fourfold as Ste halves (second order; ratio within 4 ± 0.3), where the correct
//   23/360 gives eightfold (physis's check_stefan holds that one).
// - Writing by the enthalpy method (200 cells): the melted fraction reaches 0.95 at Neumann's time for the front
//   to reach 0.95 d (relative 1e−3).
// - The heat drawn from the write reservoir by then is Neumann's heat through the face (relative 1e−3); the latent
//   part ρL·0.95d is 92% of it.
// - Erasing (the melt at T_m, the face at 300 K): the frozen fraction reaches 0.95 at Neumann's freezing time
//   (relative 1e−3).
// - Energy is conserved through a write and an erase: enthalpy gained = heat through the face (relative 1e−12).
// - Three cells melting at 310, 315 and 320 K, starting solid at 305 K, held at 318 K for 1200 s (50 cells each):
//   the bits read 1, 1, 0, a thermometer code of the peak temperature, as the monograph's graded cells propose.

#include <physical_computing/thermal/phase_change_cell.hpp>

#include <calx/verification/check.hpp>

#include <cmath>
#include <cstdio>
#include <vector>

using namespace physical_computing::thermal;
using physis::continuum::NeumannSolution;

int main() {
  calx::verification::Suite s;
  const auto m = PhaseChangeCell::monograph_paraffin();
  const double d = 2e-3, Tw = 330;

  {
    const PhaseChangeCell cell(m, d, 50, 315);
    const double defect = std::fmax(std::fabs(cell.quasi_steady_time(Tw) / (850.0 * 2e5 * d * d / (2 * 0.22 * 15)) - 1), std::fabs(cell.latent_energy_density() / 1.7e8 - 1));
    s.check("closed forms: t_qs = 103.0303 s and ρL = 170 J/cm³ (relative)", std::fmax(defect, std::fabs(cell.quasi_steady_time(Tw) / 103.03030303030303 - 1)), 1e-12);
    // Each row: thickness, the printed time, half a unit of its last printed digit.
    const double rows[5][3] = {{0.1e-3, 0.2731, 5e-5}, {0.5e-3, 6.8279, 5e-5}, {1e-3, 27.3117, 5e-5}, {2e-3, 109.2469, 5e-5}, {10e-3, 2731.17, 5e-3}};
    double worst = 0;
    for (const auto& r : rows) worst = std::fmax(worst, std::fabs(PhaseChangeCell(m, r[0], 4, 315).exact_time(Tw) - r[1]) / r[2]);
    s.check("Neumann's t_exact reproduces five rows of the monograph's thickness table: |error| ÷ half its last printed digit", worst, 1.0);
    const double t5 = PhaseChangeCell(m, 5e-3, 4, 315).exact_time(Tw), t1 = PhaseChangeCell(m, 1e-3, 4, 315).exact_time(Tw);
    char misprint[160];
    std::snprintf(misprint, sizeof misprint, "Neumann %.6f s, 25 t(1 mm) = %.6f s, printed 682.7931", t5, 25 * t1);
    s.require("finding: the table's 5 mm row should read 682.7932 (Neumann rounds to it; the printed 682.7931 is over one unit low)", std::fabs(t5 - 682.7932) < 5e-5 && std::fabs(t5 - 682.7931) > 1e-4 && std::fabs(t5 / (25 * t1) - 1) < 1e-12, misprint);
    const double ste = cell.stefan_number(Tw), ratio = cell.exact_time(Tw) / cell.quasi_steady_time(Tw);
    const double series = 1 + ste / 3 - 2 * ste * ste / 45, crude = (1 + ste / 3) / ratio - 1;
    s.require("t_exact/t_qs within Ste³/30 of 1 + Ste/3 − 2Ste²/45, and 1 + Ste/3 above it by 0.13% to 0.14%", std::fabs(ratio - series) < ste * ste * ste / 30 && crude > 0.0013 && crude < 0.0014);
  }
  {
    auto monograph = [](double ste) { return std::sqrt(ste / 2) * (1 - ste / 6 + 7 * ste * ste / 180); };
    const double e1 = monograph(0.01) / physis::continuum::neumann_one_phase_lambda(0.01) - 1, e2 = monograph(0.02) / physis::continuum::neumann_one_phase_lambda(0.02) - 1;
    s.check("the monograph's λ series (7/180) errs at second order: error(0.02)/error(0.01) − 4", e2 / e1 - 4, 0.3);
  }

  double conservation = 0;
  {
    const NeumannSolution write(m, Tw, m.melting_temperature);
    PhaseChangeCell cell(m, d, 200, m.melting_temperature);
    const double e0 = cell.enthalpy_per_area();
    const double t = cell.hold_until(Tw, 0.95, 1e4);
    s.check("write: melted fraction 0.95 at Neumann's time (relative, 200 cells)", t / write.time_to_reach(0.95 * d) - 1, 1e-3);
    s.check("write: heat drawn = Neumann's heat through the face at that time (relative)", cell.heat_through_face() / write.heat_through_wall(t) - 1, 1e-3);
    conservation = std::fabs((cell.enthalpy_per_area() - e0 - cell.heat_through_face()) / cell.heat_through_face());
  }
  {
    const NeumannSolution erase(m, 300, m.melting_temperature);
    PhaseChangeCell cell(m, d, 200, m.melting_temperature, true);
    const double e0 = cell.enthalpy_per_area();
    const double t = cell.hold_until(300, 0.95, 1e4, true);
    s.check("erase: frozen fraction 0.95 at Neumann's freezing time (relative, 200 cells)", t / erase.time_to_reach(0.95 * d) - 1, 1e-3);
    cell.hold(Tw, 50);  // and partly written again
    conservation = std::fmax(conservation, std::fabs((cell.enthalpy_per_area() - e0 - cell.heat_through_face()) / (m.density * m.latent_heat * d)));
  }
  s.check("energy conserved through writes and an erase: enthalpy gained − heat through the face (relative)", conservation, 1e-12);
  {
    std::vector<bool> bits;
    for (double Tm : {310.0, 315.0, 320.0}) {
      auto mat = m;
      mat.melting_temperature = Tm;
      PhaseChangeCell cell(mat, d, 50, 305);
      cell.hold(318, 1200);
      bits.push_back(cell.bit());
    }
    s.require("graded cells (T_m = 310, 315, 320 K) held at 318 K: bits 1, 1, 0", bits == std::vector<bool>{true, true, false});
  }
  return s.done();
}
