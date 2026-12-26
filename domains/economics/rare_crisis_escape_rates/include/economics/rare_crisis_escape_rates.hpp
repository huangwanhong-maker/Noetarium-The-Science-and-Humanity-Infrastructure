#pragma once

#include <klimax/freidlin_wentzell_quasipotential.hpp>

namespace economics::rare_crisis_escape_rates {

struct CrisisEscapeReport {
  klimax::freidlin_wentzell_quasipotential::FreidlinWentzellAudit fw{};
  bool crisis_escape_certified = false;
};

inline CrisisEscapeReport audit_crisis_escape(double stiffness_a = 4.0, double noise_eps = 1.0) {
  CrisisEscapeReport rep{};
  rep.fw = klimax::freidlin_wentzell_quasipotential::audit_freidlin_wentzell(stiffness_a, noise_eps);
  rep.crisis_escape_certified =
      (rep.fw.instanton_action_exact && rep.fw.arrhenius_slope_err < 1e-12 &&
       rep.fw.kramers_escape_time > 0.0);
  return rep;
}

}  // namespace economics::rare_crisis_escape_rates
