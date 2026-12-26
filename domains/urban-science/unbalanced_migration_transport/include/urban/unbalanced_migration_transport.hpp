#pragma once

#include <klimax/unbalanced_sinkhorn_hellinger.hpp>

namespace urban::unbalanced_migration_transport {

struct UnbalancedMigrationReport {
  klimax::unbalanced_sinkhorn_hellinger::UnbalancedOTAudit uot{};
  bool unbalanced_migration_certified = false;
};

inline UnbalancedMigrationReport audit_unbalanced_migration(double eps = 0.25,
                                                            double tau_kl = 1.00,
                                                            double growth_scale = 1.50) {
  UnbalancedMigrationReport rep{};
  rep.uot = klimax::unbalanced_sinkhorn_hellinger::audit_unbalanced_ot(eps, tau_kl, growth_scale);
  rep.unbalanced_migration_certified =
      (rep.uot.duality_gap < 1e-8 && rep.uot.kkt_marginal_residual < 1e-9 &&
       rep.uot.transported_mass > 0.0);
  return rep;
}

}  // namespace urban::unbalanced_migration_transport
