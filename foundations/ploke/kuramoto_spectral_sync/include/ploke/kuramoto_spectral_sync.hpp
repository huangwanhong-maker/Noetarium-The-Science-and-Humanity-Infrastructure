#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace ploke::kuramoto_spectral_sync {

struct KuramotoParams {
  double coupling_K{3.0};
  double detuning_omega{1.0};
};

struct KuramotoResult {
  double coupling_K{0.0};
  double detuning_omega{0.0};
  double critical_Kc{0.0};
  double locked_phase_lag{0.0};
  double order_param_r{0.0};
  double stability_eig{0.0};
  double rk4_final_r{0.0};
  double rk4_lock_err{0.0};
  bool phase_locked{false};
  std::array<double, 9> K_sweep{};
  std::array<double, 9> r_sweep{};
  std::array<double, 9> lag_sweep{};
  bool certified{false};
};

inline double kuramoto_order_param(const std::array<double, 4>& th) noexcept {
  double cx = 0.0;
  double sy = 0.0;
  for (double t : th) {
    cx += std::cos(t);
    sy += std::sin(t);
  }
  return 0.25 * std::sqrt(cx * cx + sy * sy);
}

inline KuramotoResult analyze_kuramoto_sync(const KuramotoParams& p) noexcept {
  KuramotoResult res{};
  const double K = std::clamp(p.coupling_K, 0.2, 12.0);
  const double w = std::clamp(p.detuning_omega, 0.2, 4.0);
  const double Kc = 2.0 * w;

  res.coupling_K = K;
  res.detuning_omega = w;
  res.critical_Kc = Kc;
  res.phase_locked = (K >= Kc);

  if (res.phase_locked) {
    const double ratio = std::clamp(Kc / K, 0.0, 1.0);
    const double psi = std::asin(ratio);
    const double cpsi = std::sqrt(std::max(0.0, 1.0 - ratio * ratio));
    res.locked_phase_lag = psi;
    res.order_param_r = std::sqrt(0.5 * (1.0 + cpsi));
    res.stability_eig = -K * cpsi;
  } else {
    res.locked_phase_lag = 1.5707963267948966;
    res.order_param_r = 0.0;
    res.stability_eig = 0.0;
  }

  // Live 4-oscillator RK4 integration of exact all-to-all bimodal microgrid
  const std::array<double, 4> om = {w, w, -w, -w};
  std::array<double, 4> th = {0.15, 0.05, -0.15, -0.05};
  auto rhs = [&](const std::array<double, 4>& x) noexcept {
    std::array<double, 4> dx{};
    for (std::size_t i = 0; i < 4; ++i) {
      double s = 0.0;
      for (std::size_t j = 0; j < 4; ++j) {
        s += std::sin(x[j] - x[i]);
      }
      dx[i] = om[i] + 0.25 * K * s;
    }
    return dx;
  };
  const double dt = 0.02;
  for (int step = 0; step < 1200; ++step) {
    const auto k1 = rhs(th);
    std::array<double, 4> t2{};
    for (std::size_t i = 0; i < 4; ++i) t2[i] = th[i] + 0.5 * dt * k1[i];
    const auto k2 = rhs(t2);
    std::array<double, 4> t3{};
    for (std::size_t i = 0; i < 4; ++i) t3[i] = th[i] + 0.5 * dt * k2[i];
    const auto k3 = rhs(t3);
    std::array<double, 4> t4{};
    for (std::size_t i = 0; i < 4; ++i) t4[i] = th[i] + dt * k3[i];
    const auto k4 = rhs(t4);
    for (std::size_t i = 0; i < 4; ++i) {
      th[i] += (dt / 6.0) * (k1[i] + 2.0 * k2[i] + 2.0 * k3[i] + k4[i]);
    }
  }
  res.rk4_final_r = kuramoto_order_param(th);
  res.rk4_lock_err = res.phase_locked ? std::abs(res.rk4_final_r - res.order_param_r) : 0.0;

  for (std::size_t i = 0; i < 9; ++i) {
    const double Ki = Kc * (0.5 + 0.25 * static_cast<double>(i));
    res.K_sweep[i] = Ki;
    if (Ki >= Kc) {
      const double rat = std::clamp(Kc / Ki, 0.0, 1.0);
      const double cp = std::sqrt(std::max(0.0, 1.0 - rat * rat));
      res.r_sweep[i] = std::sqrt(0.5 * (1.0 + cp));
      res.lag_sweep[i] = std::asin(rat);
    } else {
      res.r_sweep[i] = 0.0;
      res.lag_sweep[i] = 1.5707963267948966;
    }
  }

  res.certified = (!res.phase_locked) || (res.rk4_lock_err < 1e-5 && res.stability_eig <= 1e-12);
  return res;
}

}  // namespace ploke::kuramoto_spectral_sync
