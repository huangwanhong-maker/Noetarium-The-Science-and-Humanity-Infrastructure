#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace klimax::boltzmann_kinetic_h_theorem {

// Discrete 4-level Boltzmann kinetic collision model on energy/wealth states k in {0, 1, 2, 3}:
//   Exact mass & energy conserving binary collisions:
//     (0,2) <-> (1,1): J1 = f1^2 - f0*f2
//     (1,3) <-> (2,2): J2 = f2^2 - f1*f3
//     (0,3) <-> (1,2): J3 = f1*f2 - f0*f3
//   Exact dH/dt = - [ J1*ln(f1^2/(f0*f2)) + J2*ln(f2^2/(f1*f3)) + J3*ln(f1*f2/(f0*f3)) ] <= 0
//   Exact Gibbs equilibrium f_eq[k] = r^k / Z matching exact conserved mean wealth U,
//   with exact relative-entropy Lyapunov identity H(f) - H(f_eq) = D_KL(f || f_eq) >= 0!

struct BoltzmannHParams {
  double polarization_p{0.6}; // initial departure from Gibbs toward bimodal extremes (0..0.85)
  double horizon_T{6.0};      // collision relaxation horizon T > 0
};

struct BoltzmannHResult {
  double mean_energy_U{0.0};
  double gibbs_ratio_r{0.0};
  std::array<double, 4> f_init{0.0, 0.0, 0.0, 0.0};
  std::array<double, 4> f_final{0.0, 0.0, 0.0, 0.0};
  std::array<double, 4> f_gibbs{0.0, 0.0, 0.0, 0.0};
  double H_init{0.0};
  double H_final{0.0};
  double H_gibbs{0.0};
  double dH_dt_init{0.0};         // <= 0 exact analytical Boltzmann dissipation rate
  double kl_init{0.0};            // D_KL(f_init || f_gibbs)
  double kl_final{0.0};           // D_KL(f_final || f_gibbs)
  double kl_lyapunov_err{0.0};    // |(H_init - H_gibbs) - D_KL(f_init || f_gibbs)|
  double mass_conservation_err{0.0};
  double energy_conservation_err{0.0};
  double gibbs_detailed_balance_err{0.0};
  bool H_monotone_decreasing{false};
  std::vector<double> t_sweep;
  std::vector<double> H_sweep;
  std::vector<double> kl_sweep;
  bool certified{false};
};

namespace detail {

using Vec4 = std::array<double, 4>;

inline Vec4 collision_rhs(const Vec4& f) noexcept {
  const double j1 = f[1] * f[1] - f[0] * f[2];
  const double j2 = f[2] * f[2] - f[1] * f[3];
  const double j3 = f[1] * f[2] - f[0] * f[3];
  return {
      j1 + j3,
      -2.0 * j1 + j2 - j3,
      j1 - 2.0 * j2 - j3,
      j2 + j3,
  };
}

inline double boltzmann_H(const Vec4& f) noexcept {
  double h = 0.0;
  for (double x : f) {
    if (x > 1e-15) h += x * std::log(x);
  }
  return h;
}

inline double exact_dH_dt(const Vec4& f) noexcept {
  const double j1 = f[1] * f[1] - f[0] * f[2];
  const double j2 = f[2] * f[2] - f[1] * f[3];
  const double j3 = f[1] * f[2] - f[0] * f[3];
  const double t1 = j1 * std::log((f[1] * f[1]) / (f[0] * f[2]));
  const double t2 = j2 * std::log((f[2] * f[2]) / (f[1] * f[3]));
  const double t3 = j3 * std::log((f[1] * f[2]) / (f[0] * f[3]));
  return -(t1 + t2 + t3);
}

inline double kl_div(const Vec4& f, const Vec4& g) noexcept {
  double s = 0.0;
  for (std::size_t i = 0; i < 4; ++i) {
    if (f[i] > 1e-15) s += f[i] * std::log(f[i] / g[i]);
  }
  return s;
}

} // namespace detail

inline BoltzmannHResult analyze_boltzmann_h(const BoltzmannHParams& p) {
  BoltzmannHResult r{};
  const double pol = std::clamp(p.polarization_p, 0.0, 0.85);
  const double T = std::clamp(p.horizon_T, 0.5, 20.0);

  // Symmetric conserved mean energy U = 1.5!
  // Wait: at U = 1.5, the exact Maxwell-Boltzmann-Gibbs equilibrium on {0,1,2,3} has r = 1 -> UNIFORM (1/4, 1/4, 1/4, 1/4)!
  // Let's use an ASYMMETRIC conserved mean energy U = 1.0 where Gibbs is NON-UNIFORM geometric!
  // Let f_gibbs have exact ratio r = 1/2: Z = 1 + 1/2 + 1/4 + 1/8 = 15/8 => f_gibbs = (8/15, 4/15, 2/15, 1/15)!
  // Exact conserved mean wealth U = (0*8 + 1*4 + 2*2 + 3*1)/15 = 11/15!
  // Conservation-preserving perturbation along the nullspace of mass & energy:
  //   delta_v = (+1, -2, +1, 0) has sum = 0 and sum(k*delta_v) = 0 - 2 + 2 + 0 = 0!
  //   Add pol * (2/15) * (+1, -2, +1, 0): at pol=0.6, f_init = (9.2, 1.6, 3.2, 1.0)/15 > 0 strictly!
  constexpr double inv15 = 1.0 / 15.0;
  r.gibbs_ratio_r = 0.5;
  r.f_gibbs = {8.0 * inv15, 4.0 * inv15, 2.0 * inv15, 1.0 * inv15};
  r.mean_energy_U = 11.0 * inv15;

  const double amp = pol * (1.8 * inv15); // keeps f[1] = (4 - 3.6*pol)/15 >= 0.94/15 > 0
  r.f_init = {
      r.f_gibbs[0] + amp,
      r.f_gibbs[1] - 2.0 * amp,
      r.f_gibbs[2] + amp,
      r.f_gibbs[3],
  };

  r.H_gibbs = detail::boltzmann_H(r.f_gibbs);
  r.H_init = detail::boltzmann_H(r.f_init);
  r.dH_dt_init = detail::exact_dH_dt(r.f_init);
  r.kl_init = detail::kl_div(r.f_init, r.f_gibbs);
  r.kl_lyapunov_err = std::abs((r.H_init - r.H_gibbs) - r.kl_init);

  // Verify exact detailed balance of f_gibbs
  const auto rhs_eq = detail::collision_rhs(r.f_gibbs);
  r.gibbs_detailed_balance_err = std::max({std::abs(rhs_eq[0]), std::abs(rhs_eq[1]),
                                           std::abs(rhs_eq[2]), std::abs(rhs_eq[3])});

  // RK4 integration over [0, T] with 120 steps, sampling 13 points cleanly
  constexpr int steps = 120;
  const double dt = T / static_cast<double>(steps);
  auto f = r.f_init;
  double prev_H = r.H_init;
  bool mono = true;

  r.t_sweep.reserve(13);
  r.H_sweep.reserve(13);
  r.kl_sweep.reserve(13);
  r.t_sweep.push_back(0.0);
  r.H_sweep.push_back(r.H_init);
  r.kl_sweep.push_back(r.kl_init);

  for (int s = 1; s <= steps; ++s) {
    const auto k1 = detail::collision_rhs(f);
    detail::Vec4 f2{}, f3{}, f4{};
    for (std::size_t i = 0; i < 4; ++i) f2[i] = f[i] + 0.5 * dt * k1[i];
    const auto k2 = detail::collision_rhs(f2);
    for (std::size_t i = 0; i < 4; ++i) f3[i] = f[i] + 0.5 * dt * k2[i];
    const auto k3 = detail::collision_rhs(f3);
    for (std::size_t i = 0; i < 4; ++i) f4[i] = f[i] + dt * k3[i];
    const auto k4 = detail::collision_rhs(f4);
    for (std::size_t i = 0; i < 4; ++i) {
      f[i] += (dt / 6.0) * (k1[i] + 2.0 * k2[i] + 2.0 * k3[i] + k4[i]);
    }
    const double cur_H = detail::boltzmann_H(f);
    if (cur_H > prev_H + 1e-12) mono = false;
    prev_H = cur_H;
    if (s % 10 == 0) {
      r.t_sweep.push_back(dt * static_cast<double>(s));
      r.H_sweep.push_back(cur_H);
      r.kl_sweep.push_back(detail::kl_div(f, r.f_gibbs));
    }
  }

  r.f_final = f;
  r.H_final = detail::boltzmann_H(f);
  r.kl_final = detail::kl_div(f, r.f_gibbs);
  r.H_monotone_decreasing = mono;

  const double final_mass = f[0] + f[1] + f[2] + f[3];
  const double final_U = f[1] + 2.0 * f[2] + 3.0 * f[3];
  r.mass_conservation_err = std::abs(final_mass - 1.0);
  r.energy_conservation_err = std::abs(final_U - r.mean_energy_U);

  r.certified = r.H_monotone_decreasing &&
                (r.dH_dt_init <= 1e-12) &&
                (r.kl_lyapunov_err < 1e-12) &&
                (r.mass_conservation_err < 1e-12) &&
                (r.energy_conservation_err < 1e-12) &&
                (r.gibbs_detailed_balance_err < 1e-14) &&
                (r.kl_final <= r.kl_init + 1e-12);
  return r;
}

} // namespace klimax::boltzmann_kinetic_h_theorem
