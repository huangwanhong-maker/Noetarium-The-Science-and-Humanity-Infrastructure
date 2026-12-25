// Checks of cell_biology::metabolism: stoichiometric conservation laws ker(S^T), two-phase Simplex Flux Balance Analysis
// (Pasteur/Warburg aerobic vs. anaerobic ATP yields), and live ADR 0279 coupling from pyrimidine/DHODH metabolism into
// genomics::regulation::five_prime_expansion.

#include <cell_biology/metabolism/metabolism.hpp>
#include <calx/verification/check.hpp>

#include <cmath>

namespace cm = cell_biology::metabolism;

int main() {
  calx::verification::Suite s;

  // ---- 1. Stoichiometric Conservation Laws ker(S^T)
  const auto aerobic = cm::core_bioenergetics_network(1.0, 6.0);
  const auto laws = cm::conservation_laws(aerobic);
  s.require("core bioenergetics network has exact 1-dimensional conservation law ([ATP] + [ADP] = const)",
            laws.size() == 1);
  // Verify c^T S == 0 identically!
  double max_cs = 0.0;
  for (std::size_t j = 0; j < aerobic.num_reactions(); ++j) {
    double dot = 0.0;
    for (std::size_t i = 0; i < aerobic.num_metabolites(); ++i) dot += laws[0][i] * aerobic.S[i][j];
    max_cs = std::max(max_cs, std::fabs(dot));
  }
  s.check("conservation law satisfies c^T S = 0 to machine precision", max_cs, 1e-14);
  s.check("ATP and ADP carry equal conservation weight", laws[0][3] - laws[0][4], 1e-14);

  // ---- 2. Exact Flux Balance Analysis: Aerobic (32 ATP/Glc) vs. Anaerobic (2 ATP/Glc) vs. Hypoxic Intermediate
  const auto fba_aer = cm::solve_fba(aerobic);
  s.require("aerobic FBA is feasible, bounded, and mass-balanced",
            fba_aer.feasible && fba_aer.bounded && fba_aer.max_balance_residual < 1e-12);
  s.check("aerobic FBA maximizes ATP yield at exact 32.0 ATP / glucose", fba_aer.objective_value - 32.0, 1e-9);
  s.check("aerobic FBA routes zero flux to fermentation", fba_aer.fluxes[3], 1e-9);

  const auto anaerobic = cm::core_bioenergetics_network(1.0, 0.0);
  const auto fba_ana = cm::solve_fba(anaerobic);
  s.require("anaerobic FBA is feasible and mass-balanced", fba_ana.feasible && fba_ana.max_balance_residual < 1e-12);
  s.check("anaerobic fermentation FBA yields exact 2.0 ATP / glucose", fba_ana.objective_value - 2.0, 1e-9);
  s.check("anaerobic FBA routes all 2.0 pyruvate to fermentation", fba_ana.fluxes[3] - 2.0, 1e-9);

  // Hypoxic intermediate: O2 cap = 3.0 => 1.0 Pyr -> OXPHOS (15 ATP) + 1.0 Pyr -> fermentation + 2 ATP glycolysis = 17 ATP!
  const auto hypoxic = cm::core_bioenergetics_network(1.0, 3.0);
  const auto fba_hyp = cm::solve_fba(hypoxic);
  s.check("hypoxic O2=3.0 FBA yields exact 17.0 ATP / glucose", fba_hyp.objective_value - 17.0, 1e-9);

  // ---- 3. Live Bridge into genomics::regulation::five_prime_expansion (ADR 0279)
  const auto healthy = cm::couple_pyrimidine_to_five_prime_expansion(1.0, 0.0);
  const auto dhodh_inhibited = cm::couple_pyrimidine_to_five_prime_expansion(0.05, 0.0);
  const auto uridine_rescued = cm::couple_pyrimidine_to_five_prime_expansion(0.05, 0.456);
  s.require("DHODH inhibition drops [UTP], mean 5' expansion E[M], and promoter escape P_esc",
            dhodh_inhibited.steady_utp_mM < healthy.steady_utp_mM * 0.1 &&
                dhodh_inhibited.expansion.mean_expansion < healthy.expansion.mean_expansion &&
                dhodh_inhibited.expansion.p_escape < healthy.expansion.p_escape);
  s.check("exogenous uridine salvage restores [UTP] and 5' expansion rescue exactly",
          uridine_rescued.expansion.p_escape - healthy.expansion.p_escape, 1e-12);
  s.require("coupled 5' expansion obeys Barato-Seifert TUR floor >= 2.0",
            healthy.expansion.tur_product >= 2.0 - 1e-9);

  return s.done();
}
