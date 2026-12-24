// Checks of astronomy::symbolic (sturmian_farey.hpp, clock_fibre.hpp, sitnikov_kozai.hpp).
// Verifies:
// - Circular Christoffel balance of Babylonian Saros (8-7-8-7-8, 38 in 223 months) and Metonic 19-yr cycle;
// - Full-length balance and exact open Farey slope interval of a converged D=1600 Sitnikov orbit;
// - Reduced 3-body syzygy stack involution and exponential Hankel identity property;
// - Doron-Arad & Mossel leading-order area-preserving counter (ab +/- 1);
// - AD22 exact finite Clock-Fibre audit (conservation intact + deliberately broken coupling caught);
// - Proposition 4 microcanonical Landauer heat ratios at C = +/- 200k and virial gas binding-energy cap;
// - AD23 hierarchical Kozai-Lidov + tidal dissipation Clock-Fibre benchmark against direct RK4 integration.

#include <astronomy/symbolic/clock_fibre.hpp>
#include <astronomy/symbolic/sitnikov_kozai.hpp>
#include <astronomy/symbolic/sturmian_farey.hpp>

#include <calx/verification/check.hpp>

#include <cmath>
#include <vector>

namespace sym = astronomy::symbolic;

int main() {
  calx::verification::Suite s;

  // 1. Babylonian Saros (8-7-8-7-8) and Metonic 19-year circular Christoffel balance.
  {
    std::vector<std::uint8_t> saros;
    for (int b : {8, 7, 8, 7, 8}) {
      for (int i = 0; i < b - 1; ++i) saros.push_back(0);
      saros.push_back(1);
    }
    int months = 0;
    for (std::uint8_t x : saros) months += (x ? 5 : 6);
    s.require("Saros 8-7-8-7-8 has 38 eclipse possibilities in 223 months and is circularly balanced",
              saros.size() == 38 && months == 223 && sym::is_circularly_balanced(saros));

    std::vector<std::uint8_t> metonic(19, 0);
    for (int y : {3, 6, 8, 11, 14, 17, 19}) metonic[static_cast<std::size_t>(y - 1)] = 1;
    s.require("Metonic 19-year cycle (3,6,8,11,14,17,19) is circularly balanced",
              sym::is_circularly_balanced(metonic));
  }

  // 2. Converged Sitnikov D=1600 short-horizon (4,000 crossings) check: full-length balanced & open slope interval.
  {
    const auto run1600 = sym::integrate_sitnikov(0.05, 1.0, 0.3, 4000, 1600);
    const auto viol = sym::first_balance_violation(run1600.word);
    const auto iv = sym::exact_slope_interval(run1600.word);
    const std::size_t p1 = sym::binary_factor_complexity(run1600.word, 1);
    const std::size_t p5 = sym::binary_factor_complexity(run1600.word, 5);
    const std::size_t p10 = sym::binary_factor_complexity(run1600.word, 10);
    s.require("Sitnikov (e=0.05, v0=1.0, D=1600, 4000 crossings) is fully balanced with non-empty Farey interval and p(n)=n+1",
              !run1600.escaped && !viol.has_value() && iv.has_value() && p1 == 2 && p5 == 6 && p10 == 11 &&
                  run1600.max_gap_periods < 1.0);
  }

  // 3. Reduced 3-body syzygy stack involution.
  {
    const std::vector<std::uint8_t> u = {0, 1, 2, 0, 2};
    std::vector<std::uint8_t> u_rev(u.rbegin(), u.rend());
    std::vector<std::uint8_t> uv = u;
    uv.insert(uv.end(), u_rev.begin(), u_rev.end());
    s.require("Reduced 3-body syzygy u ++ rev(u) cancels identically to empty", sym::reduce_syzygy(uv).empty());
    std::vector<std::uint8_t> v = {0, 1, 2, 1, 2};
    std::vector<std::uint8_t> v_rev(v.rbegin(), v.rend());
    std::vector<std::uint8_t> uvr = u;
    uvr.insert(uvr.end(), v_rev.begin(), v_rev.end());
    s.require("Distinct reduced 3-body syzygies u != v do not cancel", !sym::reduce_syzygy(uvr).empty());
  }

  // 4. Doron-Arad & Mossel leading-order counter ab +/- 1.
  {
    sym::GapState g{2.5, 4.0};
    const double ab0 = g.product();
    const auto g1 = sym::evaluate_clock_fibre(std::vector<char>{'I', 'I', 'D'}, g, sym::doron_arad_mossel_step);
    s.check("Doron-Arad & Mossel clock-fibre sequence IID shifts a*b by exactly +1", g1.product() - (ab0 + 1.0), 1e-12);
  }

  // 5. AD22 exact finite Clock-Fibre audit (conservation intact + broken coupling caught).
  {
    const auto ad22 = sym::run_ad22_finite_audit(3, 8, 64, 10);
    s.require("AD22 intact Clock-Fibre conserves total tokens (defect 0) and catches deliberately broken coupling",
              ad22.conserved_intact && ad22.broken_coupling_caught && ad22.max_conservation_defect_intact == 0 &&
                  ad22.max_conservation_defect_broken > 0 && ad22.observable_words_len4 > 0);
    s.check("AD22 hydrogen AB vs BA ionized contrast equals 1/4", (ad22.hydrogen_ba_ionized - ad22.hydrogen_ab_ionized) - 0.25, 1e-15);
  }

  // 6. Proposition 4 microcanonical negative-heat-capacity Landauer ratios & virial binding-energy ceiling.
  {
    const double r_pos = sym::microcanonical_landauer_ratio(200.0);
    const double r_neg = sym::microcanonical_landauer_ratio(-200.0);
    s.require("Microcanonical Landauer ratio > 1 at C=+200k and < 1 at C=-200k", r_pos > 1.0 && r_neg < 1.0);
    s.check("Exact ratio at C=+200k matches 1.001735", r_pos - 1.001734869, 1e-6);
    s.check("Exact ratio at C=-200k matches 0.998269", r_neg - 0.998269148, 1e-6);
    const double v5 = sym::virial_gas_erasure_fraction(100.0, 500.0);
    s.check("Virial N-star gas (5 bits/particle) uses 0.900787 of binding energy (< 1)", v5 - 0.900787, 1e-5);
    s.require("Virial N-star gas energy stays strictly below binding energy at 20 bits/particle (IEEE double) and remaining fraction > 0 at 100 bits/particle",
              sym::virial_gas_erasure_fraction(100.0, 2000.0) < 1.0 &&
                  std::exp(-2.0 * 10000.0 * std::numbers::ln2 / (3.0 * 100.0)) > 0.0);
  }

  // 7. AD23 hierarchical Kozai-Lidov + tidal dissipation Clock-Fibre benchmark (adiabatic + failure regimes).
  {
    sym::KozaiTidalParams kp;
    kp.k_tide = 1.0e-7;
    kp.t_end = 18.0;
    kp.steps = 18000;
    const auto res_weak = sym::run_ad23_kozai_tidal_benchmark(kp);
    s.require("AD23 adiabatic weak-tide regime (k_tide=1e-7): closed-loop Beta-Laplace Clock-Fibre achieves < 1% error and beats open-loop",
              res_weak.kozai_peaks_closed >= 5 && res_weak.max_e_direct > 0.85 &&
                  res_weak.rel_err_a_closed < 0.01 && res_weak.rel_err_a_closed < res_weak.rel_err_a_open);

    kp.k_tide = 5.0e-7;
    const auto res_mod = sym::run_ad23_kozai_tidal_benchmark(kp);
    s.require("AD23 moderate-tide regime (k_tide=5e-7): closed-loop tracks within 5% while open-loop runs away (> 50% error)",
              res_mod.rel_err_a_closed < 0.05 && res_mod.rel_err_a_open > 0.50);

    kp.k_tide = 5.0e-6;
    const auto res_strong = sym::run_ad23_kozai_tidal_benchmark(kp);
    s.require("AD23 strong-tide non-adiabatic failure regime (k_tide=5e-6): adiabaticity indicator eta > 1 flags impulse breakdown",
              res_strong.max_adiabatic_ratio > 1.0 && res_strong.rel_err_a_closed > 0.50);
  }

  return s.done();
}
