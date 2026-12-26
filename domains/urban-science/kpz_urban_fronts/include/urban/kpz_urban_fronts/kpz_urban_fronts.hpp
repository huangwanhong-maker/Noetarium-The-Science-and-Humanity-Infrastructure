#pragma once

// urban::kpz_urban_fronts — Cole-Hopf Linearization of Urban Sprawl & Arterial
// Traffic Shocks, Exact 1D KPZ Interface Scaling, Tropical Hopf-Lax Inviscid Limit,
// and Marchenko-Pastur / BBP Urban IoT Sensor Noise Filtering.
//
// Strictly pure header-only C++20: zero file/network/stdout I/O.

#include <cmath>
#include <cstddef>
#include <vector>

#include "klimax/cole_hopf_kpz.hpp"
#include "phainein/free_probability_rmt.hpp"

namespace urban::kpz_urban_fronts {

struct UrbanFrontReport {
  double viscosity{0.12};
  double shock_speed{0.0};
  double cole_hopf_match_err{0.0};
  double burgers_pde_max_res{0.0};
  double momentum_conservation_err{0.0};
  double max_congestion_gradient{0.0};
  double hopf_lax_inviscid_gap{0.0};
  double kpz_alpha{0.5};
  double kpz_z{1.5};
  double kpz_beta{1.0 / 3.0};
  double ew_beta{0.25};
  double galilean_residual{0.0};
  std::vector<double> x_grid;
  std::vector<double> u_initial;
  std::vector<double> u_evolved;
  std::vector<double> h_evolved;
  std::vector<double> h_hopf_lax;
};

struct UrbanSensorRMTReport {
  double sensor_aspect_q{0.36};
  double event_spike_theta{1.20};
  double mp_lambda_plus{0.0};
  double bbp_critical_theta{0.0};
  double bbp_top_eigenvalue{0.0};
  double signal_overlap_sq{0.0};
  bool event_detectable{false};
  std::vector<double> nu_sweep;
  std::vector<double> gradient_sweep;
  std::vector<double> hopf_lax_gap_sweep;
};

struct KPZUrbanFrontsReport {
  UrbanFrontReport front;
  UrbanSensorRMTReport sensor_rmt;
};

inline KPZUrbanFrontsReport analyze_kpz_urban_fronts(
    double viscosity = 0.12,
    double wave_amp = 0.60,
    double evolve_time = 2.00,
    double sensor_aspect_q = 0.36,
    double event_spike_theta = 1.20) {
  KPZUrbanFrontsReport rep;

  const std::size_t N = 48;
  const double L = 2.0 * klimax::cole_hopf_kpz::kPi;
  std::vector<double> h0(N);
  for (std::size_t j = 0; j < N; ++j) {
    const double x = L * static_cast<double>(j) / static_cast<double>(N);
    h0[j] = wave_amp * std::cos(x);
  }

  const auto per = klimax::cole_hopf_kpz::evolve_periodic_cole_hopf(h0, L, viscosity, evolve_time);
  const auto sh = klimax::cole_hopf_kpz::evaluate_exact_shock(0.5, 0.8, 2.0, 0.2, viscosity);
  const auto ex = klimax::cole_hopf_kpz::exact_1d_kpz_exponents();

  rep.front.viscosity = viscosity;
  rep.front.shock_speed = sh.shock_speed;
  rep.front.cole_hopf_match_err = sh.cole_hopf_match_err;
  rep.front.burgers_pde_max_res = per.burgers_pde_max_residual;
  rep.front.momentum_conservation_err = per.momentum_conservation_err;
  rep.front.max_congestion_gradient = per.max_shock_gradient;
  rep.front.hopf_lax_inviscid_gap = per.inviscid_hopf_lax_l2_gap;
  rep.front.kpz_alpha = ex.kpz_alpha;
  rep.front.kpz_z = ex.kpz_z;
  rep.front.kpz_beta = ex.kpz_beta;
  rep.front.ew_beta = ex.ew_beta;
  rep.front.galilean_residual = ex.galilean_residual;
  rep.front.x_grid = per.x_grid;
  rep.front.u_initial = per.u_initial;
  rep.front.u_evolved = per.u_evolved;
  rep.front.h_evolved = per.h_evolved;
  rep.front.h_hopf_lax = per.h_hopf_lax_inviscid;

  const auto rmt = phainein::free_probability_rmt::audit_free_probability_rmt(
      sensor_aspect_q, 1.0, event_spike_theta);
  rep.sensor_rmt.sensor_aspect_q = rmt.aspect_q;
  rep.sensor_rmt.event_spike_theta = rmt.spike_theta;
  rep.sensor_rmt.mp_lambda_plus = rmt.mp_lambda_plus;
  rep.sensor_rmt.bbp_critical_theta = rmt.bbp_threshold_theta_c;
  rep.sensor_rmt.bbp_top_eigenvalue = rmt.bbp_outlier_lambda;
  rep.sensor_rmt.signal_overlap_sq = rmt.bbp_eigenvector_overlap_sq;
  rep.sensor_rmt.event_detectable = rmt.spike_detached;

  for (double nu_v : {0.35, 0.25, 0.18, 0.12, 0.08, 0.05}) {
    const auto r_v = klimax::cole_hopf_kpz::evolve_periodic_cole_hopf(h0, L, nu_v, evolve_time);
    rep.sensor_rmt.nu_sweep.push_back(nu_v);
    rep.sensor_rmt.gradient_sweep.push_back(r_v.max_shock_gradient);
    rep.sensor_rmt.hopf_lax_gap_sweep.push_back(r_v.inviscid_hopf_lax_l2_gap);
  }

  return rep;
}

}  // namespace urban::kpz_urban_fronts
