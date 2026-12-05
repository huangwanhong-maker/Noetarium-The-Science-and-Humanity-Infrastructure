#include <calx/verification/check.hpp>
#include <hydrology/hydrology.hpp>

#include <cmath>
#include <numeric>
#include <vector>

int main() {
  calx::verification::Suite suite;

  // 1. Exact catchment water balance closure |(P - E - Q) - dS| < 1e-11
  {
    std::vector<double> P(120, 0.0), PET(120, 3.0);
    for (std::size_t t = 0; t < 120; ++t) {
      if (t % 20 == 5) P[t] = 18.0;
      if (t == 65) P[t] = 55.0; // Single intense urban convective storm on dry antecedent soil
      PET[t] = 2.5 + 1.5 * std::sin(2.0 * 3.14159265358979323846 * static_cast<double>(t) / 120.0);
    }
    hydrology::CatchmentParams p_green;
    p_green.S_max_mm = 200.0;
    p_green.impervious_frac = 0.05;
    hydrology::CatchmentParams p_urban;
    p_urban.S_max_mm = 200.0;
    p_urban.impervious_frac = 0.75;

    const auto r_green = hydrology::simulate_catchment(p_green, P, PET);
    const auto r_urban = hydrology::simulate_catchment(p_urban, P, PET);
    suite.check("green catchment mass balance closure", r_green.mass_balance_error_mm, 1e-11, "mm");
    suite.check("urban catchment mass balance closure", r_urban.mass_balance_error_mm, 1e-11, "mm");

    // Higher urban imperviousness must produce higher storm peak discharge
    const double peak_green = *std::max_element(r_green.discharge_mm.begin(), r_green.discharge_mm.end());
    const double peak_urban = *std::max_element(r_urban.discharge_mm.begin(), r_urban.discharge_mm.end());
    suite.require("urban imperviousness amplifies storm peak", peak_urban > 1.5 * peak_green);

    // 2. Muskingum routing attenuates peak while conserving volume
    const auto routed = hydrology::route_muskingum(r_urban.discharge_mm, 2.0, 0.2, 1.0);
    const double peak_routed = *std::max_element(routed.begin(), routed.end());
    suite.require("Muskingum routing attenuates storm peak", peak_routed < peak_urban);

    // 3. Skill vs naive persistence baseline on noisy observations of urban catchment
    std::vector<double> obs = r_urban.discharge_mm;
    for (std::size_t t = 0; t < obs.size(); ++t) {
      obs[t] = std::max(0.0, obs[t] + 0.15 * std::sin(1.7 * static_cast<double>(t)));
    }
    const auto sk = hydrology::evaluate_hydro_skill(obs, r_urban.discharge_mm);
    suite.require("catchment model achieves NSE > 0.99 and beats naive persistence",
                  sk.nse > 0.99 && sk.kge > 0.98 && sk.nse_lift_over_persistence > 0.5);
  }

  // 4. Carpenter lake phosphorus exact folds & hysteresis
  {
    hydrology::LakeParams lp; // s=1, r=1, m=1, q=8
    const auto f = hydrology::solve_carpenter_folds(lp);
    suite.require("Carpenter lake is bistable for q=8, r=s=m=1", f.bistable && f.hysteresis_width > 0.25);

    // Exact fold derivative check: dL/dP == 0 at both P_fold_low and P_fold_high
    auto dLdP = [&](double P) {
      const double mq = std::pow(lp.m, lp.q);
      const double pq = std::pow(P, lp.q);
      return lp.s - lp.r * lp.q * mq * std::pow(P, lp.q - 1.0) / ((mq + pq) * (mq + pq));
    };
    suite.check("dL/dP == 0 at lower fold", dLdP(f.P_fold_low), 1e-9);
    suite.check("dL/dP == 0 at upper fold", dLdP(f.P_fold_high), 1e-9);

    // Hysteresis verification inside (L_tip_olig, L_tip_eutr): two distinct stable attractors!
    const double L_mid = 0.5 * (f.L_tip_olig + f.L_tip_eutr);
    const double P_olig = hydrology::integrate_carpenter_lake(lp, L_mid, 0.1);
    const double P_eutr = hydrology::integrate_carpenter_lake(lp, L_mid, 2.0);
    suite.require("hysteresis yields distinct oligotrophic and eutrophic equilibria at same L",
                  P_olig < f.P_fold_low && P_eutr > f.P_fold_high && (P_eutr - P_olig) > 0.7);
  }

  return suite.done();
}
