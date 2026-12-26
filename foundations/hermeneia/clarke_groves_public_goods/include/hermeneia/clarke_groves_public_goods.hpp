#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace hermeneia::clarke_groves_public_goods {

struct ClarkeGrovesParams {
  double project_cost_C{100.0};
  double val_v0{45.0};
  double val_v1{30.0};
  double val_v2{20.0};
  double val_v3{15.0};
};

struct ClarkeGrovesResult {
  double project_cost_C{0.0};
  double cost_share_ci{0.0};
  std::array<double, 4> vals{};
  std::array<double, 4> net_vals{};
  std::array<double, 4> pivot_taxes{};
  std::array<double, 4> net_utilities{};
  double total_valuation{0.0};
  double total_net_surplus{0.0};
  double total_pivot_revenue{0.0};
  int pivotal_count{0};
  double max_misreport_gain{0.0};
  bool project_built{false};
  bool dsic_verified{false};
  bool no_deficit_verified{false};
  std::array<double, 9> cost_sweep{};
  std::array<double, 9> surplus_sweep{};
  std::array<double, 9> tax_sweep{};
  bool certified{false};
};

inline ClarkeGrovesResult analyze_clarke_groves(const ClarkeGrovesParams& p) noexcept {
  ClarkeGrovesResult res{};
  const double C = std::clamp(p.project_cost_C, 20.0, 240.0);
  const double ci = 0.25 * C;
  const std::array<double, 4> v = {
      std::max(0.0, p.val_v0),
      std::max(0.0, p.val_v1),
      std::max(0.0, p.val_v2),
      std::max(0.0, p.val_v3),
  };

  res.project_cost_C = C;
  res.cost_share_ci = ci;
  res.vals = v;

  double sum_v = 0.0;
  for (std::size_t i = 0; i < 4; ++i) {
    sum_v += v[i];
    res.net_vals[i] = v[i] - ci;
  }
  res.total_valuation = sum_v;
  res.total_net_surplus = sum_v - C;
  res.project_built = (res.total_net_surplus >= 0.0);

  double sum_tax = 0.0;
  int piv_cnt = 0;
  for (std::size_t i = 0; i < 4; ++i) {
    const double n_minus_i = res.total_net_surplus - res.net_vals[i];
    double ti = 0.0;
    if (res.project_built && n_minus_i < 0.0) {
      ti = -n_minus_i;
    } else if (!res.project_built && n_minus_i >= 0.0) {
      ti = n_minus_i;
    }
    res.pivot_taxes[i] = ti;
    if (ti > 1e-12) ++piv_cnt;
    sum_tax += ti;
    res.net_utilities[i] = (res.project_built ? res.net_vals[i] : 0.0) - ti;
  }
  res.total_pivot_revenue = sum_tax;
  res.pivotal_count = piv_cnt;
  res.no_deficit_verified = (sum_tax >= -1e-12);

  // Exhaustive unilateral misreport DSIC verification across all 4 agents
  double max_gain = 0.0;
  for (std::size_t i = 0; i < 4; ++i) {
    const double u_truth = res.net_utilities[i];
    const double n_minus_i = res.total_net_surplus - res.net_vals[i];
    for (int k = 0; k <= 24; ++k) {
      const double v_hat = (2.0 * C) * (static_cast<double>(k) / 24.0);
      const double n_hat = v_hat - ci;
      const bool build_hat = (n_minus_i + n_hat >= 0.0);
      double t_hat = 0.0;
      if (build_hat && n_minus_i < 0.0) t_hat = -n_minus_i;
      else if (!build_hat && n_minus_i >= 0.0) t_hat = n_minus_i;
      const double u_hat = (build_hat ? res.net_vals[i] : 0.0) - t_hat;
      max_gain = std::max(max_gain, u_hat - u_truth);
    }
  }
  res.max_misreport_gain = max_gain;
  res.dsic_verified = (max_gain <= 1e-11);

  for (std::size_t s = 0; s < 9; ++s) {
    const double Cs = 60.0 + 10.0 * static_cast<double>(s);
    const double cis = 0.25 * Cs;
    const double Ns = sum_v - Cs;
    const bool built_s = (Ns >= 0.0);
    double ts = 0.0;
    for (std::size_t i = 0; i < 4; ++i) {
      const double nm = Ns - (v[i] - cis);
      if (built_s && nm < 0.0) ts += -nm;
      else if (!built_s && nm >= 0.0) ts += nm;
    }
    res.cost_sweep[s] = Cs;
    res.surplus_sweep[s] = Ns;
    res.tax_sweep[s] = ts;
  }

  res.certified = (res.dsic_verified && res.no_deficit_verified);
  return res;
}

}  // namespace hermeneia::clarke_groves_public_goods
