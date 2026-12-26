#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace phainein::longitudinal_urban_scaling {

// Exact Reconciliation of Cross-Sectional vs Longitudinal Urban Scaling (2025-2026 Urban Physics Critique):
// 6 cities with initial log-populations x_i = ln(P_i(0)) = {0, 1, 2, 3, 4, 5}, growing over period dt by dx_i.
// True individual city longitudinal law: ln Y_i(t) = ln A_i + beta_long * ln P_i(t),
// where historical baseline endowment correlates with size: ln A_i = c0 + gamma_conf * x_i.
// - Exact Cross-Sectional OLS at t=0: beta_cross = beta_long + gamma_conf (spurious superlinearity if gamma_conf > 0!)
// - Exact Longitudinal Fixed-Effects (within-city difference): beta_fe = beta_long (exact unbiased recovery!)
// - Exact Omitted-Variable / Ergodicity-Breaking Bias Identity: beta_cross - beta_fe == Cov(ln A, x) / Var(x) == gamma_conf.
struct UrbanScalingAudit {
  double beta_long_true = 0.95;
  double gamma_confound = 0.20;
  double growth_shock = 0.25;

  double beta_cross_ols = 0.0;      // Exact beta_long + gamma_conf = 1.15
  double beta_long_fe = 0.0;        // Exact beta_long = 0.95
  double ergodicity_bias = 0.0;     // beta_cross - beta_long_fe = gamma_conf = 0.20
  double cov_var_ratio = 0.0;       // Exact Cov(ln A, ln P) / Var(ln P) = gamma_conf
  double bias_identity_err = 0.0;   // |(beta_cross - beta_fe) - cov_var_ratio| == 0
  double fe_recovery_err = 0.0;     // |beta_fe - beta_long_true| == 0
  bool spurious_superlinear_paradox = false;  // beta_long < 1 < beta_cross

  std::vector<double> gamma_sweep;
  std::vector<double> beta_cross_sweep;
  std::vector<double> beta_fe_sweep;
};

inline UrbanScalingAudit audit_longitudinal_scaling(double beta_long_true = 0.95,
                                                    double gamma_confound = 0.20,
                                                    double growth_shock = 0.25) {
  UrbanScalingAudit rep{};
  rep.beta_long_true = std::clamp(beta_long_true, 0.60, 1.30);
  rep.gamma_confound = std::clamp(gamma_confound, -0.30, 0.50);
  rep.growth_shock = std::clamp(growth_shock, 0.05, 0.60);

  constexpr int n = 6;
  const std::array<double, n> x0{0.0, 1.0, 2.0, 3.0, 4.0, 5.0};
  const std::array<double, n> dx{0.10, 0.15, 0.20, 0.25, 0.30, 0.35};
  const double c0 = 1.25;

  auto run_panel = [&](double bl, double gc) {
    std::array<double, n> lnA{}, y0{}, dy{}, dx_s{};
    double mx = 0.0, my = 0.0, mA = 0.0;
    for (int i = 0; i < n; ++i) {
      lnA[i] = c0 + gc * x0[i];
      y0[i] = lnA[i] + bl * x0[i];
      dx_s[i] = dx[i] * (rep.growth_shock / 0.25);
      dy[i] = bl * dx_s[i];
      mx += x0[i];
      my += y0[i];
      mA += lnA[i];
    }
    mx /= n;
    my /= n;
    mA /= n;

    double sxx = 0.0, sxy = 0.0, sxA = 0.0;
    double fe_num = 0.0, fe_den = 0.0;
    for (int i = 0; i < n; ++i) {
      const double cx = x0[i] - mx;
      sxx += cx * cx;
      sxy += cx * (y0[i] - my);
      sxA += cx * (lnA[i] - mA);
      fe_num += dx_s[i] * dy[i];
      fe_den += dx_s[i] * dx_s[i];
    }
    return std::array<double, 3>{sxy / sxx, fe_num / fe_den, sxA / sxx};
  };

  const auto res = run_panel(rep.beta_long_true, rep.gamma_confound);
  rep.beta_cross_ols = res[0];
  rep.beta_long_fe = res[1];
  rep.cov_var_ratio = res[2];
  rep.ergodicity_bias = rep.beta_cross_ols - rep.beta_long_fe;
  rep.bias_identity_err = std::abs(rep.ergodicity_bias - rep.cov_var_ratio);
  rep.fe_recovery_err = std::abs(rep.beta_long_fe - rep.beta_long_true);
  rep.spurious_superlinear_paradox = (rep.beta_long_true < 1.0 && rep.beta_cross_ols > 1.0);

  for (int k = 0; k <= 8; ++k) {
    const double gc = -0.20 + 0.075 * static_cast<double>(k);  // -0.20 .. +0.40
    const auto rk = run_panel(rep.beta_long_true, gc);
    rep.gamma_sweep.push_back(gc);
    rep.beta_cross_sweep.push_back(rk[0]);
    rep.beta_fe_sweep.push_back(rk[1]);
  }
  return rep;
}

}  // namespace phainein::longitudinal_urban_scaling
