#pragma once

#include <klimax/kramers_moyal_fpt.hpp>

namespace economics::first_passage_default_barrier {

struct DefaultBarrierParams {
  double equity_cushion_a{4.0}; // distance to default barrier a > 0
  double erosion_drift_mu{1.0}; // net distress drift toward barrier mu > 0
  double asset_vol_sigma{2.0};  // asset volatility sigma > 0
  double risk_free_r{0.25};     // risk-free discount rate r >= 0
  double recap_ceiling_L{8.0};  // solvent recapitalization threshold L > a
};

struct DefaultBarrierReport {
  klimax::kramers_moyal_fpt::FptResult fpt;
  double default_arrow_debreu_price{0.0}; // E[exp(-r tau)]
  double implied_hazard_rate{0.0};        // 1 / E[tau]
  double credit_tail_skewness{0.0};       // 3 / sqrt(Pe)
  double early_default_prob{0.0};         // P(tau <= E[tau])
  bool default_barrier_certified{false};
};

inline DefaultBarrierReport analyze_default_barrier(const DefaultBarrierParams& p) {
  DefaultBarrierReport rep{};
  klimax::kramers_moyal_fpt::FptParams fp{};
  fp.barrier_a = p.equity_cushion_a;
  fp.drift_mu = p.erosion_drift_mu;
  fp.sigma = p.asset_vol_sigma;
  fp.discount_s = p.risk_free_r;
  fp.corridor_L = p.recap_ceiling_L;

  rep.fpt = klimax::kramers_moyal_fpt::analyze_first_passage(fp);
  rep.default_arrow_debreu_price = rep.fpt.laplace_transform;
  rep.implied_hazard_rate = 1.0 / rep.fpt.mean_tau;
  rep.credit_tail_skewness = rep.fpt.skewness;
  rep.early_default_prob = rep.fpt.cdf_at_mean;
  rep.default_barrier_certified = rep.fpt.certified &&
      rep.default_arrow_debreu_price > 0.0 && rep.default_arrow_debreu_price <= 1.0;
  return rep;
}

} // namespace economics::first_passage_default_barrier
