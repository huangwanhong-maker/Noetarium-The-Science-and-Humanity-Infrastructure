#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <iostream>

#include "economics/lorentzian_auctions/lorentzian_auctions.hpp"

int main() {
  using namespace economics::lorentzian_auctions;

  const auto rep = analyze_lorentzian_auctions(2.5, 1.0, 0.18, 2.2, 0.4);
  // Gross-Substitutes auction is exact M^natural-concave, Lorentzian across all slices, and greedy-exact
  assert(rep.auction.gs_m_natural_concave);
  assert(rep.auction.gs_all_slices_lorentzian);
  assert(rep.auction.gs_lambda_2 <= 1e-9);
  assert(rep.auction.gs_greedy_gap < 1e-12);

  // Complementary auction breaks M^natural-concavity, has 2 positive Hessian eigs, and positive greedy gap
  assert(!rep.auction.comp_m_natural_concave);
  assert(!rep.auction.comp_all_slices_lorentzian);
  assert(rep.auction.comp_positive_eigs == 2);
  assert(rep.auction.comp_lambda_2 > 0.3);
  assert(rep.auction.comp_greedy_gap > 1.0);

  // Cole-Hopf liquidity shock
  assert(std::abs(rep.liquidity_shock.shock_speed - 1.3) < 1e-13);
  assert(rep.liquidity_shock.cole_hopf_match_err < 1e-13);
  assert(rep.liquidity_shock.burgers_pde_residual < 1e-12);
  assert(rep.liquidity_shock.kpz_pde_residual < 1e-12);
  assert(rep.liquidity_shock.kpz_galilean_residual < 1e-14);
  assert(rep.liquidity_shock.momentum_err < 1e-12);

  std::cout << "check_lorentzian_auctions passed all assertions.\n";
  return 0;
}
