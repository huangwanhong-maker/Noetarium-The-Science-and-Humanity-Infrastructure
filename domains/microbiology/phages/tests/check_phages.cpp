// Checks of microbiology::phages: Levin-Stewart-Chao (1977) chemostat bacteria-phage R0 invasion threshold,
// MOI-dependent phage lambda CI-Cro lysis-lysogeny switch coupled directly to cell_biology::regulation::ToggleSwitch,
// and CRISPR-Cas adaptive herd-immunity eradication threshold.

#include <microbiology/phages/phages.hpp>
#include <calx/verification/check.hpp>

#include <cmath>

namespace mp = microbiology::phages;

int main() {
  calx::verification::Suite s;

  // ---- 1. Levin-Stewart-Chao (1977) Bacteria-Phage Chemostat Invasion Threshold (R0 > 1 vs R0 < 1)
  mp::PhageChemostatParams virulent;
  const double r0_vir = mp::phage_invasion_R0(virulent);
  const auto run_vir = mp::simulate_phage_chemostat(virulent, 100.0, 1e8, 0.0, 1e4, 60.0, 0.02);
  s.require("virulent phage with R0_phage > 1 invades host chemostat, amplifies > 10^5x, and crashes host",
            r0_vir > 10.0 && run_vir.peak_phage > 1e9 && run_vir.min_susceptible < 1e4);

  mp::PhageChemostatParams weak = virulent;
  weak.burst_beta = 1.5;
  weak.phage_decay = 1.5;
  const double r0_weak = mp::phage_invasion_R0(weak);
  const auto run_weak = mp::simulate_phage_chemostat(weak, 100.0, 1e8, 0.0, 1e4, 60.0, 0.02);
  s.require("sub-threshold phage (R0_phage < 1) washes out from host chemostat",
            r0_weak < 1.0 && run_weak.final_phage < 1.0);

  // ---- 2. Phage Lambda CI-Cro Lysis-Lysogeny Decision Switch (MOI dependence via cell_biology::regulation)
  const auto moi1 = mp::evaluate_lambda_decision(1, 1.0);
  const auto moi3 = mp::evaluate_lambda_decision(3, 1.0);
  s.require("single phage lambda infection (MOI = 1) enters lytic Cro-dominant state", !moi1.lysogenic && moi1.final_Cro > moi1.final_cI);
  s.require("co-infection (MOI = 3) tips CII-CI toggle switch into lysogenic CI-dominant state",
            moi3.lysogenic && moi3.final_cI > moi3.final_Cro);

  // ---- 3. CRISPR-Cas Adaptive Immunity Herd-Immunity Threshold
  const double f_crit = mp::crispr_critical_immune_fraction(10.0, 0.98);
  s.check("CRISPR critical immune fraction yields R0_eff == 1 exactly",
          mp::crispr_effective_R0(10.0, f_crit, 0.98) - 1.0, 1e-13);
  s.require("above critical CRISPR immune fraction, wild-type phage is blocked (R0_eff < 1)",
            mp::crispr_effective_R0(10.0, f_crit + 0.03, 0.98) < 1.0);

  return s.done();
}
