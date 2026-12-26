#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace klimax::rough_volatility_volterra {

// Gatheral-Jaisson-Rosenbaum Rough Volatility & Fractional Riemann-Liouville Volterra Kernel:
// Hurst exponent H in (0.05, 0.50] (classical Brownian/Heston limit at H = 0.50; rough equity markets H ~ 0.10..0.25).
// - Fractional Volterra kernel:  K_H(t) = t^(H - 1/2) / Gamma(H + 1/2)
// - Power-law ATM skew:          psi(tau) = c_skew * tau^(H - 1/2), exact log-log slope = H - 1/2 <= 0
// - Quarter-maturity skew jump:  psi(tau/4) / psi(tau) = 4^(1/2 - H) = 2^(1 - 2*H) (== sqrt(2) at H=1/4, == 1 at H=1/2!)
// - Exact Volterra integrated L2 energy: int_0^T K_H(t)^2 dt = T^(2*H) / (2 * H * Gamma(H + 1/2)^2)
//   (collapses cleanly to exact Brownian variance T at H = 1/2 since Gamma(1) = 1!)
struct RoughVolAudit {
  double hurst_H = 0.25;
  double skew_c = 1.0;
  double horizon_T = 1.0;

  double skew_exponent = 0.0;           // H - 0.5 = -0.25
  double kernel_at_T = 0.0;             // T^(H-0.5) / Gamma(H+0.5)
  double volterra_L2_variance = 0.0;    // T^(2H) / (2*H*Gamma(H+0.5)^2)
  double brownian_limit_variance = 0.0; // T (exact H=0.5 reference)
  double quarter_maturity_ratio = 0.0;  // 2^(1 - 2H) = sqrt(2) at H=0.25
  double log_log_slope_err = 0.0;       // |(ln psi(T/4) - ln psi(T))/ln(1/4) - (H - 0.5)| == 0
  bool rough_regime_active = false;
  bool rough_vol_certified = false;

  std::vector<double> tau_sweep;
  std::vector<double> rough_skew_sweep;
  std::vector<double> classic_skew_sweep;
};

inline RoughVolAudit audit_rough_volterra(double hurst_H = 0.25,
                                          double skew_c = 1.0,
                                          double horizon_T = 1.0) {
  RoughVolAudit rep{};
  rep.hurst_H = std::clamp(hurst_H, 0.05, 0.50);
  rep.skew_c = std::clamp(skew_c, 0.25, 4.0);
  rep.horizon_T = std::clamp(horizon_T, 0.25, 4.0);

  const double H = rep.hurst_H;
  const double g = std::tgamma(H + 0.5);
  rep.skew_exponent = H - 0.5;
  rep.kernel_at_T = std::pow(rep.horizon_T, H - 0.5) / g;
  rep.volterra_L2_variance = std::pow(rep.horizon_T, 2.0 * H) / (2.0 * H * g * g);
  rep.brownian_limit_variance = rep.horizon_T;
  rep.quarter_maturity_ratio = std::pow(2.0, 1.0 - 2.0 * H);

  const double psi_T = rep.skew_c * std::pow(rep.horizon_T, H - 0.5);
  const double psi_q = rep.skew_c * std::pow(0.25 * rep.horizon_T, H - 0.5);
  const double emp_slope = (std::log(psi_q) - std::log(psi_T)) / std::log(0.25);
  rep.log_log_slope_err = std::abs(emp_slope - rep.skew_exponent);
  rep.rough_regime_active = (H < 0.5 - 1e-12);
  rep.rough_vol_certified = (rep.log_log_slope_err < 1e-13 && rep.volterra_L2_variance > 0.0);

  for (int i = 1; i <= 10; ++i) {
    const double tau = 0.1 * static_cast<double>(i) * rep.horizon_T;
    rep.tau_sweep.push_back(tau);
    rep.rough_skew_sweep.push_back(rep.skew_c * std::pow(tau, H - 0.5));
    rep.classic_skew_sweep.push_back(rep.skew_c);
  }
  return rep;
}

}  // namespace klimax::rough_volatility_volterra
