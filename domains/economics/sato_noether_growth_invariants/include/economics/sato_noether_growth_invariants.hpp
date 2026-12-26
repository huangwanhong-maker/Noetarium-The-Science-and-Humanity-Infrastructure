#pragma once

#include <klimax/noether_growth_conservation.hpp>

namespace economics::sato_noether_growth_invariants {

struct SatoNoetherReport {
  klimax::noether_growth_conservation::NoetherGrowthAudit noether{};
  bool sato_noether_certified = false;
};

inline SatoNoetherReport audit_sato_noether(double productivity_A = 0.08,
                                            double discount_rho = 0.04,
                                            double init_k0 = 10.0) {
  SatoNoetherReport rep{};
  rep.noether = klimax::noether_growth_conservation::audit_noether_growth(productivity_A, discount_rho, init_k0);
  rep.sato_noether_certified = rep.noether.noether_growth_certified;
  return rep;
}

}  // namespace economics::sato_noether_growth_invariants
