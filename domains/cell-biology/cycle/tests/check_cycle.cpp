// Checks of cell_biology::cycle: Tyson-Novák mitotic oscillator, DNA-damage G2 checkpoint arrest,
// and exact Sizer / Adder / Timer cell-size homeostasis convergence laws (Taheri-Araghi et al. 2015).

#include <cell_biology/cycle/cycle.hpp>
#include <calx/verification/check.hpp>

#include <cmath>

namespace cc = cell_biology::cycle;

int main() {
  calx::verification::Suite s;

  // ---- 1. Tyson-Novák Mitotic Oscillator & Mass Homeostasis
  const auto healthy = cc::simulate_cell_cycle(800.0);
  s.require("healthy eukaryotic cell completes multiple balanced mitotic divisions over 800 min",
            !healthy.arrested && healthy.division_times.size() >= 4);
  const double expected_doubling = std::log(2.0) / 0.005;  // ~ 138.63 min
  s.require("mean cell-cycle period matches mass doubling time ln(2)/mu within 10%",
            std::fabs(healthy.mean_cycle_period_min - expected_doubling) < 0.10 * expected_doubling);

  // DNA-damage checkpoint arrest: raising k_checkpoint prevents mitotic CDK1 trigger
  cc::CellCycleParams dmg;
  dmg.k_checkpoint = 1.5;
  const auto arrested = cc::simulate_cell_cycle(300.0, dmg);
  s.require("DNA-damage checkpoint inhibition arrests mitotic division", arrested.arrested && arrested.division_times.empty());

  // ---- 2. Cell-Size Homeostasis: Sizer vs. Adder vs. Timer
  const auto sizer = cc::simulate_size_homeostasis(cc::SizeControlLaw::Sizer, 2.6, 1.0, 10);
  const auto adder = cc::simulate_size_homeostasis(cc::SizeControlLaw::Adder, 2.6, 1.0, 10);
  const auto timer = cc::simulate_size_homeostasis(cc::SizeControlLaw::Timer, 2.6, 1.0, 10, 2.0);

  s.check("Sizer corrects initial size perturbation in 1 generation", sizer.birth_volumes[1] - 1.0, 1e-14);
  // Exact Adder geometric convergence theorem: |V_b(g) - Delta| = 2^-g * |V_b(0) - Delta|
  double max_adder_err = 0.0;
  for (std::size_t g = 0; g < adder.birth_volumes.size(); ++g) {
    const double exact = 1.0 + (2.6 - 1.0) * std::pow(0.5, static_cast<double>(g));
    max_adder_err = std::max(max_adder_err, std::fabs(adder.birth_volumes[g] - exact));
  }
  s.check("Adder obeys exact 2^-g geometric convergence to target Delta", max_adder_err, 1e-14);
  s.check("Timer (factor 2.0) preserves initial size error indefinitely (no homeostasis)",
          timer.final_deviation_from_target - 1.6, 1e-14);

  return s.done();
}
