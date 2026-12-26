#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace klimax::ornstein_uhlenbeck_spectral {

// Exact Ornstein-Uhlenbeck (1930) & Vasicek (1977) Affine Term-Structure Spectral Engine:
//   d r_t = theta * (r_bar - r_t) dt + sigma d W_t   (theta > 0, sigma > 0)
//   - Stationary Gaussian distribution: N(r_bar, sigma^2 / (2 theta))
//   - Exact Fokker-Planck Hermite eigen-spectrum: lambda_n = n * theta (n = 0, 1, 2, ...)
//   - Exact Vasicek Zero-Coupon Bond Price P(0, T) = A(T) * exp(-B(T) * r_0):
//       B(T) = (1 - exp(-theta * T)) / theta
//       ln A(T) = (R_inf) * (B(T) - T) - (sigma^2 / (4 theta)) * B(T)^2
//       R_inf = r_bar - sigma^2 / (2 theta^2)   (exact infinite-maturity yield asymptote!)
//   - Certifies exact Riccati ODE residuals:
//       B'(T) + theta * B(T) - 1 == 0
//       (ln A)'(T) + theta * r_bar * B(T) - 0.5 * sigma^2 * B(T)^2 == 0!

struct OuVasicekParams {
  double r0{0.03};       // current short rate r_0
  double r_bar{0.06};    // long-run mean reversion target
  double theta{0.5};     // mean-reversion speed theta > 0
  double sigma{0.04};    // volatility sigma > 0
  double horizon_T{10.0};// bond maturity T > 0
};

struct OuVasicekResult {
  double r0{0.0};
  double r_bar{0.0};
  double theta{0.0};
  double sigma{0.0};
  double horizon_T{0.0};
  double stationary_var{0.0};    // sigma^2 / (2 * theta)
  double trans_mean_T{0.0};      // r_bar + (r0 - r_bar)*exp(-theta*T)
  double trans_var_T{0.0};       // (sigma^2/(2*theta))*(1 - exp(-2*theta*T))
  double spectral_gap_lam1{0.0}; // theta
  double B_T{0.0};               // (1 - exp(-theta*T)) / theta
  double bond_price_P{0.0};      // A(T) * exp(-B(T) * r0)
  double spot_yield_Y{0.0};      // -ln(P(0,T)) / T
  double long_rate_R_inf{0.0};   // r_bar - sigma^2 / (2 * theta^2)
  double convexity_adj{0.0};     // sigma^2 / (2 * theta^2) >= 0
  double riccati_B_ode_err{0.0}; // |B'(T) + theta*B(T) - 1|
  double riccati_A_ode_err{0.0}; // |(ln A)'(T) + theta*r_bar*B(T) - 0.5*sigma^2*B(T)^2|
  std::vector<double> T_sweep;
  std::vector<double> yield_sweep;
  std::vector<double> trans_mean_sweep;
  bool certified{false};
};

inline double vasicek_B(double theta, double T) noexcept {
  return (1.0 - std::exp(-theta * T)) / theta;
}

inline double vasicek_logA(double r_bar, double theta, double sigma, double T) noexcept {
  const double B = vasicek_B(theta, T);
  const double R_inf = r_bar - (sigma * sigma) / (2.0 * theta * theta);
  return R_inf * (B - T) - (sigma * sigma / (4.0 * theta)) * B * B;
}

inline OuVasicekResult analyze_ou_vasicek(const OuVasicekParams& p) {
  OuVasicekResult r{};
  const double r0 = std::clamp(p.r0, 0.0, 0.25);
  const double rbar = std::clamp(p.r_bar, 0.005, 0.25);
  const double th = std::clamp(p.theta, 0.05, 4.0);
  const double sig = std::clamp(p.sigma, 0.002, 0.25);
  const double T = std::clamp(p.horizon_T, 0.5, 40.0);

  r.r0 = r0;
  r.r_bar = rbar;
  r.theta = th;
  r.sigma = sig;
  r.horizon_T = T;

  const double sig2 = sig * sig;
  r.stationary_var = sig2 / (2.0 * th);
  const double eT = std::exp(-th * T);
  r.trans_mean_T = rbar + (r0 - rbar) * eT;
  r.trans_var_T = r.stationary_var * (1.0 - eT * eT);
  r.spectral_gap_lam1 = th;

  r.convexity_adj = sig2 / (2.0 * th * th);
  r.long_rate_R_inf = rbar - r.convexity_adj;

  r.B_T = vasicek_B(th, T);
  const double logA = vasicek_logA(rbar, th, sig, T);
  const double logP = logA - r.B_T * r0;
  r.bond_price_P = std::exp(logP);
  r.spot_yield_Y = -logP / T;

  // Exact analytical derivatives of B(T) and ln A(T) to verify affine Riccati ODEs identically:
  //   B'(T) = exp(-theta * T)
  //   (ln A)'(T) = R_inf * (B'(T) - 1) - (sig^2 / (2*theta)) * B(T) * B'(T)
  const double dB = eT;
  const double dlogA = r.long_rate_R_inf * (dB - 1.0) - (sig2 / (2.0 * th)) * r.B_T * dB;
  r.riccati_B_ode_err = std::abs(dB + th * r.B_T - 1.0);
  r.riccati_A_ode_err = std::abs(dlogA + th * rbar * r.B_T - 0.5 * sig2 * r.B_T * r.B_T);

  // 14-point maturity yield-curve sweep T in [0.5, 20.0]
  r.T_sweep.reserve(14);
  r.yield_sweep.reserve(14);
  r.trans_mean_sweep.reserve(14);
  for (int i = 0; i < 14; ++i) {
    const double ti = 0.5 + 1.5 * static_cast<double>(i);
    const double lp = vasicek_logA(rbar, th, sig, ti) - vasicek_B(th, ti) * r0;
    r.T_sweep.push_back(ti);
    r.yield_sweep.push_back(-lp / ti);
    r.trans_mean_sweep.push_back(rbar + (r0 - rbar) * std::exp(-th * ti));
  }

  r.certified = (r.riccati_B_ode_err < 1e-13) &&
                (r.riccati_A_ode_err < 1e-13) &&
                (r.trans_var_T < r.stationary_var) &&
                (r.bond_price_P > 0.0 && r.bond_price_P <= 1.5);
  return r;
}

} // namespace klimax::ornstein_uhlenbeck_spectral
