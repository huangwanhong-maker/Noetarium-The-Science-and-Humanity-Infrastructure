#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <iostream>

#include "economics/hodge_optimistic_markets/hodge_optimistic_markets.hpp"

int main() {
  using namespace economics::hodge_optimistic_markets;
  const auto aud = audit_hodge_optimistic_markets(0.50, 0.25, 1.0);
  assert(aud.hodge_market_certified);
  assert(aud.potential_oligopoly.harmonic_norm_sq < 1e-13);
  assert(aud.harmonic_market_making.potential_norm_sq < 1e-13);
  assert(aud.mixed_strategic_market.orthogonality_err < 1e-13);
  assert(aud.saddle_dynamics.gda_diverges);
  assert(aud.saddle_dynamics.symplectic_conserves_H);
  assert(aud.saddle_dynamics.ogda_last_iterate_converges);
  assert(aud.clearing_bochner.bochner_vanishing_verified);
  std::cout << "[PASS] check_hodge_optimistic_markets (gda=" << aud.saddle_dynamics.gda_final_radius
            << ", ogda=" << aud.saddle_dynamics.ogda_final_radius << ")\n";
  return 0;
}
