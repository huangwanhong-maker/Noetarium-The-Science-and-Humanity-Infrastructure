#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace klimax::feynman_kac_black_scholes {

struct BlackScholesParams {
  double spot_S{100.0};
  double strike_K{100.0};
  double rate_r{0.05};
  double vol_sigma{0.20};
  double maturity_T{1.0};
};

struct BlackScholesResult {
  double spot_S{0.0};
  double strike_K{0.0};
  double rate_r{0.0};
  double vol_sigma{0.0};
  double maturity_T{0.0};
  double d1{0.0};
  double d2{0.0};
  double call_price{0.0};
  double put_price{0.0};
  double delta_call{0.0};
  double delta_put{0.0};
  double gamma{0.0};
  double vega{0.0};
  double theta_call{0.0};
  double rho_call{0.0};
  double put_call_parity_err{0.0};
  double pde_residual{0.0};
  std::array<double, 9> S_sweep{};
  std::array<double, 9> call_sweep{};
  std::array<double, 9> delta_sweep{};
  bool certified{false};
};

inline double norm_pdf(double x) noexcept {
  constexpr double kInvSqrtTwoPi = 0.39894228040143267793994605993438;
  return kInvSqrtTwoPi * std::exp(-0.5 * x * x);
}

inline double norm_cdf(double x) noexcept {
  constexpr double kInvSqrtTwo = 0.70710678118654752440084436210485;
  return 0.5 * std::erfc(-x * kInvSqrtTwo);
}

inline BlackScholesResult analyze_black_scholes(const BlackScholesParams& p) noexcept {
  BlackScholesResult res{};
  const double S = std::clamp(p.spot_S, 10.0, 500.0);
  const double K = std::clamp(p.strike_K, 10.0, 500.0);
  const double r = std::clamp(p.rate_r, 0.0, 0.25);
  const double sig = std::clamp(p.vol_sigma, 0.02, 1.50);
  const double T = std::clamp(p.maturity_T, 0.05, 10.0);

  res.spot_S = S;
  res.strike_K = K;
  res.rate_r = r;
  res.vol_sigma = sig;
  res.maturity_T = T;

  const double sqrtT = std::sqrt(T);
  const double sigSqrtT = sig * sqrtT;
  const double disc = std::exp(-r * T);

  const double d1 = (std::log(S / K) + (r + 0.5 * sig * sig) * T) / sigSqrtT;
  const double d2 = d1 - sigSqrtT;
  const double Nd1 = norm_cdf(d1);
  const double Nd2 = norm_cdf(d2);
  const double pd1 = norm_pdf(d1);

  res.d1 = d1;
  res.d2 = d2;
  res.call_price = S * Nd1 - K * disc * Nd2;
  res.put_price = K * disc * norm_cdf(-d2) - S * norm_cdf(-d1);
  res.delta_call = Nd1;
  res.delta_put = Nd1 - 1.0;
  res.gamma = pd1 / (S * sigSqrtT);
  res.vega = S * pd1 * sqrtT;
  res.theta_call = -(S * pd1 * sig) / (2.0 * sqrtT) - r * K * disc * Nd2;
  res.rho_call = K * T * disc * Nd2;

  res.put_call_parity_err = std::abs((res.call_price - res.put_price) - (S - K * disc));
  const double pde_lhs = res.theta_call + 0.5 * sig * sig * S * S * res.gamma +
                         r * S * res.delta_call - r * res.call_price;
  res.pde_residual = std::abs(pde_lhs);

  for (std::size_t i = 0; i < 9; ++i) {
    const double si = K * (0.60 + 0.10 * static_cast<double>(i));
    const double d1i = (std::log(si / K) + (r + 0.5 * sig * sig) * T) / sigSqrtT;
    const double d2i = d1i - sigSqrtT;
    res.S_sweep[i] = si;
    res.call_sweep[i] = si * norm_cdf(d1i) - K * disc * norm_cdf(d2i);
    res.delta_sweep[i] = norm_cdf(d1i);
  }

  res.certified = (res.put_call_parity_err < 1e-11 && res.pde_residual < 1e-11 &&
                   res.gamma > 0.0 && res.vega > 0.0);
  return res;
}

}  // namespace klimax::feynman_kac_black_scholes
