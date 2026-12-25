#include <calx/verification/check.hpp>
#include <economics/prices/prices.hpp>

#include <cmath>
#include <vector>

int main() {
  using namespace economics::prices;
  calx::verification::Suite s;

  // 1. Rational Cobb-Douglas choices satisfy both WARP and GARP with exact Afriat CCEI == 1.0
  const std::vector<ChoiceObservation> rational = {
      {{2.0, 1.0}, {10.0, 20.0}},  // w=40, alpha=(0.5,0.5)
      {{1.0, 2.0}, {20.0, 10.0}},
      {{4.0, 1.0}, {5.0, 20.0}},
  };
  const auto rp_ok = test_revealed_preference(rational);
  s.require("Cobb-Douglas observations satisfy WARP", rp_ok.satisfies_warp);
  s.require("Cobb-Douglas observations satisfy GARP", rp_ok.satisfies_garp);
  s.check("Rational observations Afriat CCEI == 1.0", std::abs(afriat_ccei(rational) - 1.0), 1e-12);

  // 2. Classic 2-observation WARP/GARP violation: p1=(2,1), x1=(1,2) [budget=4]; p2=(1,2), x2=(2,1) [budget=4]
  //    Wait: p1.x2 = 5 > 4 (not affordable!). For violation: p1=(2,1), x1=(3,1) [b=7], p2=(1,2), x2=(1,3) [b=7]
  //    p1.x2 = 2*1 + 1*3 = 5 < 7 (x1 P^D x2) AND p2.x1 = 1*3 + 2*1 = 5 < 7 (x2 P^D x1)! Exact CCEI = 5/7!
  const std::vector<ChoiceObservation> viol = {
      {{2.0, 1.0}, {3.0, 1.0}},
      {{1.0, 2.0}, {1.0, 3.0}},
  };
  const auto rp_bad = test_revealed_preference(viol);
  s.require("Cyclic choice violates WARP", !rp_bad.satisfies_warp);
  s.require("Cyclic choice violates GARP", !rp_bad.satisfies_garp);
  s.check("Exact Afriat CCEI == 5/7", std::abs(afriat_ccei(viol) - (5.0 / 7.0)), 1e-10);

  // 3. Exact 3-good Cobb-Douglas duality & Slutsky symmetry/homogeneity/NSD
  const auto dual = cobb_douglas_duality({0.2, 0.3, 0.5}, {2.0, 3.0, 5.0}, 100.0);
  s.check("Expenditure-indirect utility duality e(p, v(p,w)) == w", std::abs(dual.expenditure_e - 100.0), 1e-12);
  s.check("Slutsky symmetry S_ij == S_ji", dual.max_asymmetry, 1e-13);
  s.check("Slutsky homogeneity S * p == 0", dual.max_homogeneity_err, 1e-13);
  // Check negative semidefiniteness v^T S v <= 0 on test direction v = (1, -2, 0.5)
  const std::vector<double> v = {1.0, -2.0, 0.5};
  double qf = 0.0;
  for (std::size_t i = 0; i < 3; ++i)
    for (std::size_t j = 0; j < 3; ++j) qf += v[i] * dual.slutsky[i][j] * v[j];
  s.require("Slutsky matrix negative semidefinite (v^T S v < 0)", qf < 0.0);

  // 4. Pure-exchange Edgeworth box: exact Walras' Law at arbitrary prices + exact clearing at p1*/p2*
  const std::vector<ExchangeAgent> box = {
      {0.4, 10.0, 2.0},
      {0.7, 4.0, 12.0},
  };
  const auto ed_arb = excess_demand_2good(box, 3.7, 1.9);
  s.check("Walras' Law p . z(p) == 0 at non-equilibrium prices", std::abs(ed_arb.walras_value), 1e-12);

  const double p_star = walrasian_equilibrium_price_ratio(box);
  const auto ed_eq = excess_demand_2good(box, p_star, 1.0);
  s.check("Walrasian equilibrium clears good 1 (z1 == 0)", std::abs(ed_eq.z1), 1e-12);
  s.check("Walrasian equilibrium clears good 2 (z2 == 0)", std::abs(ed_eq.z2), 1e-12);

  return s.done();
}
