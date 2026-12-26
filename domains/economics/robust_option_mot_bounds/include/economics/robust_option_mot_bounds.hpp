#pragma once

#include <phainein/martingale_optimal_transport.hpp>

namespace economics::robust_option_mot_bounds {

struct RobustOptionMotReport {
  phainein::martingale_optimal_transport::MartingaleOTAudit mot{};
  bool mot_bounds_certified = false;
};

inline RobustOptionMotReport audit_robust_mot_bounds(double tail_weight = 0.125) {
  RobustOptionMotReport rep{};
  rep.mot = phainein::martingale_optimal_transport::audit_martingale_ot(tail_weight);
  rep.mot_bounds_certified =
      (rep.mot.convex_order_holds &&
       rep.mot.martingale_mean_err < 1e-13 &&
       rep.mot.variance_swap_invariance_err < 1e-13 &&
       rep.mot.straddle_mot_sup > rep.mot.straddle_mot_inf);
  return rep;
}

}  // namespace economics::robust_option_mot_bounds
