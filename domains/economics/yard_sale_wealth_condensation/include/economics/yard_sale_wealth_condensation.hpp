#pragma once

#include <klimax/nonequilibrium_wealth_condensation.hpp>

namespace economics::yard_sale_wealth_condensation {

struct YardSaleReport {
  klimax::nonequilibrium_wealth_condensation::WealthCondensationAudit condensation{};
  bool wealth_condensation_certified = false;
};

inline YardSaleReport audit_yard_sale_condensation(double tax_tau = 0.50,
                                                   double sigma_sq = 0.50,
                                                   double oligarchy_zeta = 0.25) {
  YardSaleReport rep{};
  rep.condensation = klimax::nonequilibrium_wealth_condensation::audit_wealth_condensation(
      tax_tau, sigma_sq, oligarchy_zeta);
  rep.wealth_condensation_certified =
      (rep.condensation.total_wealth_conservation_err < 1e-13 &&
       rep.condensation.supercritical_phase_verified &&
       rep.condensation.pareto_alpha > 1.0);
  return rep;
}

}  // namespace economics::yard_sale_wealth_condensation
