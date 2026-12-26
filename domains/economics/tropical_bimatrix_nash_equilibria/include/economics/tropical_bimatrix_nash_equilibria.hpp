#pragma once

#include <ploke/tropical_lcp_lemke.hpp>

namespace economics::tropical_bimatrix_nash_equilibria {

struct BimatrixNashReport {
  ploke::tropical_lcp_lemke::LcpLemkeAudit lcp{};
  bool nash_lcp_certified = false;
};

inline BimatrixNashReport audit_bimatrix_nash(double synergy_s = 3.0) {
  BimatrixNashReport rep{};
  rep.lcp = ploke::tropical_lcp_lemke::audit_bimatrix_lcp_lemke(synergy_s);
  rep.nash_lcp_certified =
      (rep.lcp.nash_count_odd && rep.lcp.index_sum == 1 &&
       rep.lcp.lcp_complementarity_err < 1e-13 && rep.lcp.indifference_err < 1e-13);
  return rep;
}

}  // namespace economics::tropical_bimatrix_nash_equilibria
