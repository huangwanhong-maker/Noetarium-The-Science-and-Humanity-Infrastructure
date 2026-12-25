// Checks of microbiology::growth: Monod chemostat steady state, washout bifurcation & optimal productivity,
// Scott-Hwa (2010) dual linear proteome allocation laws, Balaban (2004) biphasic persistence, and exact
// Ma-Sandri-Sarkar (1992) Luria-Delbruck (1943) super-Poisson fluctuation distribution.

#include <microbiology/growth/growth.hpp>
#include <calx/verification/check.hpp>

#include <cmath>

namespace mg = microbiology::growth;

int main() {
  calx::verification::Suite s;

  // ---- 1. Monod Chemostat Steady State, Dynamic Convergence, Washout, & Optimal Productivity
  mg::ChemostatParams cp{1.0, 0.05, 0.5, 2.0, 0.4};
  const auto eq = mg::chemostat_steady_state(cp);
  s.require("chemostat below D_critical is active with positive biomass and productivity", !eq.washed_out && eq.x_star > 0.9);
  const auto traj = mg::simulate_chemostat(cp, 1.5, 0.1, 50.0, 0.05);
  s.check("chemostat ODE converges to analytical s*", std::fabs(traj.substrate.back() - eq.s_star), 1e-4);
  s.check("chemostat ODE converges to analytical x*", std::fabs(traj.biomass.back() - eq.x_star), 1e-4);

  // Productivity optimum at D_opt beats neighboring dilution rates D_opt +/- 0.05
  mg::ChemostatParams cp_opt = cp; cp_opt.dilution_D_per_hr = eq.D_optimal;
  mg::ChemostatParams cp_lo  = cp; cp_lo.dilution_D_per_hr  = eq.D_optimal - 0.05;
  mg::ChemostatParams cp_hi  = cp; cp_hi.dilution_D_per_hr  = eq.D_optimal + 0.05;
  const double prod_opt = mg::chemostat_steady_state(cp_opt).productivity;
  s.require("analytical D_optimal strictly maximizes biomass productivity D * x*",
            prod_opt > mg::chemostat_steady_state(cp_lo).productivity &&
                prod_opt > mg::chemostat_steady_state(cp_hi).productivity);

  // Above washout D > D_critical: biomass washes out to zero
  mg::ChemostatParams cp_wash = cp; cp_wash.dilution_D_per_hr = eq.D_critical + 0.15;
  const auto wash_eq = mg::chemostat_steady_state(cp_wash);
  const auto wash_traj = mg::simulate_chemostat(cp_wash, 0.5, 0.8, 80.0, 0.05);
  s.require("dilution above D_critical causes chemostat washout (x -> 0, s -> s_in)",
            wash_eq.washed_out && wash_traj.biomass.back() < 1e-4 &&
                std::fabs(wash_traj.substrate.back() - cp.s_in_g_L) < 1e-3);

  // ---- 2. Scott-Hwa (2010) Bacterial Proteome Allocation Growth Laws
  const auto poor = mg::scott_hwa_growth_law({0.066, 0.484, 4.5, 1.5});
  const auto rich = mg::scott_hwa_growth_law({0.066, 0.484, 4.5, 6.0});
  // Nutrient modulation (fixed kappa_t = 4.5): slope d(phi_R)/d(lambda) == +1 / kappa_t exactly
  const double slope_nutr = (rich.phi_R - poor.phi_R) / (rich.growth_rate_per_hr - poor.growth_rate_per_hr);
  s.check("Scott-Hwa nutrient law: d(phi_R)/d(lambda) == +1/kappa_t exactly", slope_nutr - 1.0 / 4.5, 1e-12);
  // Chloramphenicol translational inhibition (fixed kappa_n = 6.0, reducing kappa_t 4.5 -> 1.5): slope == -1/kappa_n!
  const auto cm_treat = mg::scott_hwa_growth_law({0.066, 0.484, 1.5, 6.0});
  const double slope_cm = (cm_treat.phi_R - rich.phi_R) / (cm_treat.growth_rate_per_hr - rich.growth_rate_per_hr);
  s.check("Scott-Hwa translational-inhibition law: d(phi_R)/d(lambda) == -1/kappa_n exactly", slope_cm + 1.0 / 6.0, 1e-12);
  s.check("proteome budget conservation phi_R + phi_P + phi_Q == 1", rich.phi_R + rich.phi_P + rich.phi_Q - 1.0, 1e-14);

  // ---- 3. Balaban (2004) Biphasic Persistence Killing Curve
  mg::PersistenceParams pp;
  const auto t0 = mg::persistence_survival(pp, 0.0);
  const auto t2 = mg::persistence_survival(pp, 2.0);
  const auto t6 = mg::persistence_survival(pp, 6.0);
  const auto t12 = mg::persistence_survival(pp, 12.0);
  const double rate_early = -std::log(t2.total_survival / t0.total_survival) / 2.0;
  const double rate_late  = -std::log(t12.total_survival / t6.total_survival) / 6.0;
  s.require("biphasic persistence shows fast initial killing (> 1.5/h) followed by slow persister tail (< 0.2/h)",
            rate_early > 1.5 && rate_late < 0.2 && t12.persister_frac > t12.normal_frac);

  // ---- 4. Exact Luria-Delbruck (1943) / Ma-Sandri-Sarkar (1992) Fluctuation Distribution
  const auto ld = mg::luria_delbruck_distribution(1.5, 200);
  s.check("Luria-Delbruck p_0 == exp(-m)", ld.prob[0] - std::exp(-1.5), 1e-14);
  s.check("Luria-Delbruck p_1 == (m/2) * exp(-m) exactly", ld.prob[1] - 0.5 * 1.5 * std::exp(-1.5), 1e-14);
  s.check("Luria-Delbruck p_2 == (m/2) * (p_0/3 + p_1/2) exactly",
          ld.prob[2] - 0.75 * (ld.prob[0] / 3.0 + ld.prob[1] / 2.0), 1e-14);
  s.require("Luria-Delbruck jackpot distribution is strongly super-Poisson (Fano factor >> 1)", ld.fano_factor > 5.0);
  s.check("p_0 estimator recovers exact m from exp(-m)", mg::p0_mutation_estimator(10, 100) - std::log(10.0), 1e-14);

  return s.done();
}
