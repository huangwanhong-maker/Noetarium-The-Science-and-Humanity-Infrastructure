#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace klimax::ergodicity_time_average {

// Ole Peters Ergodicity Economics: Multiplicative Gamble Non-Ergodicity & Exact Kelly Optimal Leverage:
// Fair coin toss multiplies wealth by (1 + f * r_up) with prob 1/2 and (1 - f * r_dn) with prob 1/2,
// where full-stake r_up = 0.50 (+50% gain), r_dn = 0.40 (-40% loss), leverage f in [0, 1].
// - Full-stake (f = 1):
//   Ensemble-average growth rate: g_ens(1) = ln((1.5 + 0.6) / 2) = ln(1.05) > 0 (positive expected gain!)
//   Time-average growth rate:     g_time(1) = (1/2) * ln(1.5 * 0.6) = (1/2) * ln(0.90) < 0 (almost sure RUIN!)
// - Exact Kelly optimal leverage maximizing g_time(f) = (1/2) * ln((1 + f*r_up)*(1 - f*r_dn)):
//   f* = (r_up - r_dn) / (2 * r_up * r_dn)  (= 0.10 / 0.40 = 1/4 = 0.25 at r_up=0.5, r_dn=0.4!)
//   At f* = 1/4: (1 + 1/8)*(1 - 1/10) = (9/8)*(9/10) = 81/80 > 1 => g_time(f*) = (1/2)*ln(81/80) > 0!
struct ErgodicityAudit {
  double r_up = 0.50;
  double r_dn = 0.40;
  double leverage_f = 0.25;

  double full_ensemble_growth = 0.0;   // ln(1.05) > 0
  double full_time_growth = 0.0;       // (1/2)*ln(0.90) < 0
  double kelly_f_star = 0.0;           // 1/4 = 0.25
  double kelly_time_growth = 0.0;      // (1/2)*ln(81/80) > 0
  double current_time_growth = 0.0;
  double current_ensemble_growth = 0.0;
  double ergodicity_wedge = 0.0;       // g_ens(1) - g_time(1) > 0
  bool non_ergodic_ruin_paradox = false;
  bool kelly_recovers_positive_growth = false;

  std::vector<double> f_sweep;
  std::vector<double> time_growth_sweep;
  std::vector<double> ens_growth_sweep;
};

inline double time_growth(double f, double ru, double rd) noexcept {
  return 0.5 * std::log((1.0 + f * ru) * (1.0 - f * rd));
}

inline double ens_growth(double f, double ru, double rd) noexcept {
  return std::log(1.0 + 0.5 * f * (ru - rd));
}

inline ErgodicityAudit audit_ergodicity_growth(double r_up = 0.50,
                                               double r_dn = 0.40,
                                               double leverage_f = 0.25) {
  ErgodicityAudit rep{};
  rep.r_up = std::clamp(r_up, 0.25, 0.90);
  rep.r_dn = std::clamp(r_dn, 0.15, rep.r_up - 0.02);
  rep.leverage_f = std::clamp(leverage_f, 0.0, 1.0);

  rep.full_ensemble_growth = ens_growth(1.0, rep.r_up, rep.r_dn);
  rep.full_time_growth = time_growth(1.0, rep.r_up, rep.r_dn);
  rep.kelly_f_star = std::clamp((rep.r_up - rep.r_dn) / (2.0 * rep.r_up * rep.r_dn), 0.0, 1.0);
  rep.kelly_time_growth = time_growth(rep.kelly_f_star, rep.r_up, rep.r_dn);
  rep.current_time_growth = time_growth(rep.leverage_f, rep.r_up, rep.r_dn);
  rep.current_ensemble_growth = ens_growth(rep.leverage_f, rep.r_up, rep.r_dn);
  rep.ergodicity_wedge = rep.full_ensemble_growth - rep.full_time_growth;
  rep.non_ergodic_ruin_paradox = (rep.full_ensemble_growth > 0.0 && rep.full_time_growth < 0.0);
  rep.kelly_recovers_positive_growth = (rep.kelly_time_growth > 0.0 && rep.kelly_time_growth >= rep.current_time_growth - 1e-14);

  for (int i = 0; i <= 10; ++i) {
    const double fi = 0.1 * static_cast<double>(i);
    rep.f_sweep.push_back(fi);
    rep.time_growth_sweep.push_back(time_growth(fi, rep.r_up, rep.r_dn));
    rep.ens_growth_sweep.push_back(ens_growth(fi, rep.r_up, rep.r_dn));
  }
  return rep;
}

}  // namespace klimax::ergodicity_time_average
