#include <calx/verification/check.hpp>
#include <meteorology/chemistry/chemistry.hpp>

#include <cmath>

int main() {
  using namespace meteorology::chemistry;
  calx::verification::Suite s;

  // 1. Chapman (1930) stratospheric ozone steady state: exact odd-oxygen production == loss
  const ChapmanParams cp{};
  const auto ch = chapman_steady_state(cp);
  s.require("Stratospheric Chapman [O3]* in realistic 10^12-10^13 cm^-3 range",
            ch.O3_cm3 > 1.0e12 && ch.O3_cm3 < 5.0e13);
  s.check("Chapman exact odd-oxygen steady-state balance 2 J2 [O2] == 2 k3 [O][O3]",
          std::abs(ch.odd_O_prod - ch.odd_O_loss) / ch.odd_O_prod, 1e-14);
  s.require("Ozone dominates odd oxygen in mid-stratosphere ([O]/[O3] << 1)", ch.O_to_O3 < 1.0e-2);

  // 2. Leighton (1961) NOx-O3 Photostationary State: exact NOx & Ox conservation and Phi == 1
  const double NO0 = 20.0, NO2_0 = 30.0, O3_0 = 50.0;  // ppb-scaled example
  const auto pss = solve_leighton_pss(NO0, NO2_0, O3_0, 8.0e-3, 4.0e-4);
  s.check("Leighton exact NOx conservation", std::abs(pss.NOx_total - (NO0 + NO2_0)), 1e-12);
  s.check("Leighton exact Ox conservation", std::abs(pss.Ox_total - (O3_0 + NO2_0)), 1e-12);
  s.check("Leighton ratio Phi == 1.0 identically", std::abs(pss.phi_ratio - 1.0), 1e-13);
  s.require("All equilibrium species strictly positive", pss.NO_eq > 0.0 && pss.NO2_eq > 0.0 && pss.O3_eq > 0.0);

  // 3. Arrhenius monotonicity & JPL-19 CH4 + OH tropospheric lifetime (~8.8 yr at 272 K, [OH]=1e6)
  const double k_250 = ch4_oh_rate_cm3_s(250.0);
  const double k_272 = ch4_oh_rate_cm3_s(272.0);
  const double k_298 = ch4_oh_rate_cm3_s(298.0);
  s.require("Arrhenius rate strictly increases with temperature", k_250 < k_272 && k_272 < k_298);
  const double tau_ch4 = ch4_oh_lifetime_yr(1.0e6, 272.0);
  s.require("Tropospheric CH4-OH chemical lifetime in [7.5, 11.0] yr", tau_ch4 > 7.5 && tau_ch4 < 11.0);
  s.check("Steady-state burden B* = E * tau",
          std::abs(steady_state_burden(570.0, tau_ch4) - 570.0 * tau_ch4), 1e-12);

  return s.done();
}
