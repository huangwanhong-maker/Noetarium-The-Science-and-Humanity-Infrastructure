#pragma once

#include <klimax/ergodicity_time_average.hpp>

namespace economics::ergodicity_kelly_growth {

struct ErgodicityKellyReport {
  klimax::ergodicity_time_average::ErgodicityAudit ergodicity{};
  bool ergodicity_kelly_certified = false;
};

inline ErgodicityKellyReport audit_ergodicity_kelly(double r_up = 0.50,
                                                    double r_dn = 0.40,
                                                    double leverage_f = 0.25) {
  ErgodicityKellyReport rep{};
  rep.ergodicity = klimax::ergodicity_time_average::audit_ergodicity_growth(r_up, r_dn, leverage_f);
  rep.ergodicity_kelly_certified =
      (rep.ergodicity.kelly_recovers_positive_growth && rep.ergodicity.ergodicity_wedge > 0.0);
  return rep;
}

}  // namespace economics::ergodicity_kelly_growth
