// Climate-Geometry-Chemistry-Memory-Renormalization & Weather Predictability
// for the Noetarium API (Wave 2, ADR 0195).
//
// Composes `foundations/klimax/memory` and all five Wave 2 `domains/climate`
// header-only C++20 modules (`landscape`, `geochem_sphere`, `memory_lag`,
// `renormalization`, `predictability`) behind one strictly validated,
// NaN/Inf-sanitized JSON request/response interface
// (`science::climate_dynamics::answer`), driven from Python by
// `api/python/science/climate_dynamics.py`:
//
//   1. solve_dde_memory                    (klimax::memory)
//   2. extract_mori_zwanzig_kernel         (klimax::memory)
//   3. reconstruct_climate_potential       (climate::landscape)
//   4. compute_thermodynamic_metric        (climate::landscape)
//   5. analyze_tipping_and_basins          (climate::landscape)
//   6. simulate_spherical_geochem_climate  (climate::geochem_sphere)
//   7. analyze_spherical_turing_patterns   (climate::geochem_sphere)
//   8. simulate_multiscale_climate_memory  (climate::memory_lag)
//   9. analyze_climate_masking_and_dde     (climate::memory_lag)
//  10. analyze_field_spatial_rg            (climate::renormalization)
//  11. analyze_spectral_climate_rg         (climate::renormalization)
//  12. evaluate_predictability_and_subgrid (climate::predictability)

#pragma once

#include "json.hpp"

#include <climate/geochem_sphere/geochem_sphere.hpp>
#include <climate/landscape/landscape.hpp>
#include <climate/memory_lag/memory_lag.hpp>
#include <climate/predictability/predictability.hpp>
#include <climate/renormalization/renormalization.hpp>
#include <klimax/memory.hpp>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace science::climate_dynamics {

namespace detail {

inline std::string lower_copy(std::string s) {
  for (char& ch : s) {
    ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  }
  return s;
}

inline double require_finite(double v, const char* field_name) {
  if (!std::isfinite(v)) {
    throw std::invalid_argument(
        std::string("science::climate_dynamics: non-finite number for '") + field_name + "'");
  }
  return v;
}

inline double json_double(const Json& obj, const char* key, double fallback) {
  const Json* v = obj.find(key);
  if (!v) return fallback;
  return require_finite(v->as_number(), key);
}

inline double json_required_double(const Json& obj, const char* key) {
  const Json* v = obj.find(key);
  if (!v) {
    throw std::invalid_argument(
        std::string("science::climate_dynamics: missing required number '") + key + "'");
  }
  return require_finite(v->as_number(), key);
}

inline int parse_exact_int(double num, const char* key) {
  if (!std::isfinite(num) || std::floor(num) != num ||
      num < static_cast<double>(std::numeric_limits<int>::min()) ||
      num > static_cast<double>(std::numeric_limits<int>::max())) {
    throw std::invalid_argument(
        std::string("science::climate_dynamics: invalid integer for '") + key + "'");
  }
  return static_cast<int>(num);
}

inline int json_int(const Json& obj, const char* key, int fallback) {
  const Json* v = obj.find(key);
  if (!v) return fallback;
  return parse_exact_int(v->as_number(), key);
}

inline std::uint64_t parse_exact_u64(double num, const char* key) {
  constexpr double kMaxExactInt = 9007199254740992.0;  // 2^53
  if (!std::isfinite(num) || num < 0.0 || num > kMaxExactInt || std::floor(num) != num) {
    throw std::invalid_argument(
        std::string("science::climate_dynamics: invalid non-negative uint64 for '") + key + "'");
  }
  return static_cast<std::uint64_t>(num);
}

inline std::uint64_t json_u64(const Json& obj, const char* key, std::uint64_t fallback) {
  const Json* v = obj.find(key);
  if (!v) return fallback;
  return parse_exact_u64(v->as_number(), key);
}

inline bool json_bool(const Json& obj, const char* key, bool fallback) {
  const Json* v = obj.find(key);
  if (!v || v->is_null()) return fallback;
  return v->as_bool();
}

inline std::string json_string(const Json& obj, const char* key, const char* fallback) {
  const Json* v = obj.find(key);
  if (!v || v->is_null()) return std::string(fallback);
  if (!v->is_string()) {
    throw std::invalid_argument(
        std::string("science::climate_dynamics: expected string for '") + key + "'");
  }
  return v->as_string();
}

inline std::vector<double> parse_double_vec(const Json& j, const char* field_name) {
  if (!j.is_array()) {
    throw std::invalid_argument(
        std::string("science::climate_dynamics: expected array for '") + field_name + "'");
  }
  std::vector<double> out;
  out.reserve(j.size());
  for (const auto& el : j.as_array()) {
    out.push_back(require_finite(el.as_number(), field_name));
  }
  return out;
}

inline std::vector<int> parse_int_vec(const Json& j, const char* field_name) {
  if (!j.is_array()) {
    throw std::invalid_argument(
        std::string("science::climate_dynamics: expected integer array for '") + field_name + "'");
  }
  std::vector<int> out;
  out.reserve(j.size());
  for (const auto& el : j.as_array()) {
    out.push_back(parse_exact_int(el.as_number(), field_name));
  }
  return out;
}

inline std::vector<std::vector<double>> parse_double_matrix(const Json& j, const char* field_name) {
  if (!j.is_array()) {
    throw std::invalid_argument(
        std::string("science::climate_dynamics: expected 2D array for '") + field_name + "'");
  }
  std::vector<std::vector<double>> out;
  out.reserve(j.size());
  for (const auto& row : j.as_array()) {
    out.push_back(parse_double_vec(row, field_name));
  }
  return out;
}

inline std::vector<std::vector<std::vector<double>>> parse_double_tensor3(
    const Json& j, const char* field_name) {
  if (!j.is_array()) {
    throw std::invalid_argument(
        std::string("science::climate_dynamics: expected 3D array for '") + field_name + "'");
  }
  std::vector<std::vector<std::vector<double>>> out;
  out.reserve(j.size());
  for (const auto& mat : j.as_array()) {
    out.push_back(parse_double_matrix(mat, field_name));
  }
  return out;
}

inline Json finite_or_null(double x) {
  return std::isfinite(x) ? Json(x) : Json(nullptr);
}

inline double finite_or_zero(double x) {
  return std::isfinite(x) ? x : 0.0;
}

inline Json vec_json(const std::vector<double>& v) {
  Json arr = Json::array();
  for (double x : v) arr.push(finite_or_zero(x));
  return arr;
}

inline Json int_vec_json(const std::vector<int>& v) {
  Json arr = Json::array();
  for (int x : v) arr.push(Json(x));
  return arr;
}

inline Json bool_vec_json(const std::vector<bool>& v) {
  Json arr = Json::array();
  for (bool x : v) arr.push(Json(x));
  return arr;
}

inline Json matrix_json(const std::vector<std::vector<double>>& mat) {
  Json arr = Json::array();
  for (const auto& row : mat) arr.push(vec_json(row));
  return arr;
}

inline Json tensor3_json(const std::vector<std::vector<std::vector<double>>>& t) {
  Json arr = Json::array();
  for (const auto& mat : t) arr.push(matrix_json(mat));
  return arr;
}

inline std::string coupling_class_str(klimax::rg::CouplingClass c) {
  switch (c) {
    case klimax::rg::CouplingClass::Relevant: return "Relevant";
    case klimax::rg::CouplingClass::Marginal: return "Marginal";
    case klimax::rg::CouplingClass::Irrelevant: return "Irrelevant";
  }
  return "Marginal";
}

inline std::string slope_regime_str(climate::predictability::SpectralSlopeRegime r) {
  switch (r) {
    case climate::predictability::SpectralSlopeRegime::EnstrophyCascadeK3:
      return "EnstrophyCascadeK3";
    case climate::predictability::SpectralSlopeRegime::EnergyCascadeK53:
      return "EnergyCascadeK53";
    case climate::predictability::SpectralSlopeRegime::FlatOrWhite:
      return "FlatOrWhite";
  }
  return "FlatOrWhite";
}

// ============================================================================
// Reusable Report Serializers
// ============================================================================

inline Json linear_mz_json(const klimax::memory::LinearMoriZwanzigReport& rep) {
  return Json::object({
      {"ok", Json(rep.ok)},
      {"mode", Json("linear")},
      {"fast_block_hurwitz", Json(rep.fast_block_hurwitz)},
      {"n_slow", Json(rep.n_slow)},
      {"n_fast", Json(rep.n_fast)},
      {"max_fast_real_eigenvalue", Json(finite_or_zero(rep.max_fast_real_eigenvalue))},
      {"tau_grid", vec_json(rep.tau_grid)},
      {"kernel_samples", tensor3_json(rep.kernel_samples)},
      {"integral_weight_M0", matrix_json(rep.integral_weight_M0)},
      {"first_moment_M1", matrix_json(rep.first_moment_M1)},
      {"adiabatic_drift_A_eff", matrix_json(rep.adiabatic_drift_A_eff)},
      {"tau_mem", Json(finite_or_zero(rep.tau_mem))},
      {"adiabatic_elimination_residual", Json(finite_or_zero(rep.adiabatic_elimination_residual))},
      {"adiabatic_elimination_rel_residual",
       Json(finite_or_zero(rep.adiabatic_elimination_rel_residual))},
      {"kernel_frobenius_t0", Json(finite_or_zero(rep.kernel_frobenius_t0))},
  });
}

inline Json empirical_mz_json(const klimax::memory::EmpiricalGleReport& rep, bool return_noise) {
  Json out = Json::object({
      {"ok", Json(rep.ok)},
      {"mode", Json("empirical")},
      {"n_samples", Json(rep.n_samples)},
      {"max_lag", Json(rep.max_lag)},
      {"dt", Json(finite_or_zero(rep.dt))},
      {"mean_x", Json(finite_or_zero(rep.mean_x))},
      {"variance_x", Json(finite_or_zero(rep.variance_x))},
      {"omega", Json(finite_or_zero(rep.omega))},
      {"forcing_coeff", Json(finite_or_zero(rep.forcing_coeff))},
      {"tau_grid", vec_json(rep.tau_grid)},
      {"autocovariance", vec_json(rep.autocovariance)},
      {"autocorrelation", vec_json(rep.autocorrelation)},
      {"dC_dt", vec_json(rep.dC_dt)},
      {"kernel", vec_json(rep.kernel)},
      {"fdt_noise_cov", vec_json(rep.fdt_noise_cov)},
      {"memory_integral", Json(finite_or_zero(rep.memory_integral))},
      {"tau_mem", Json(finite_or_zero(rep.tau_mem))},
      {"volterra_fit_rel_error", Json(finite_or_zero(rep.volterra_fit_rel_error))},
      {"orthogonality_residual", Json(finite_or_zero(rep.orthogonality_residual))},
      {"fdt_relative_error", Json(finite_or_zero(rep.fdt_relative_error))},
      {"fdt_correlation", Json(finite_or_zero(rep.fdt_correlation))},
      {"non_markovianity_index", Json(finite_or_zero(rep.non_markovianity_index))},
  });
  if (return_noise) {
    out.set("orthogonal_noise", vec_json(rep.orthogonal_noise));
  }
  return out;
}

inline climate::landscape::ClimatePotentialParams parse_potential_params(const Json& obj) {
  climate::landscape::ClimatePotentialParams p;
  p.Q = json_double(obj, "Q", p.Q);
  p.A = json_double(obj, "A", p.A);
  p.lambda_planck = json_double(obj, "lambda_planck", p.lambda_planck);
  p.lambda_wv = json_double(obj, "lambda_wv", p.lambda_wv);
  p.gamma_wv_nl = json_double(obj, "gamma_wv_nl", p.gamma_wv_nl);
  p.wv_sat_scale = json_double(obj, "wv_sat_scale", p.wv_sat_scale);
  p.T_ref_wv = json_double(obj, "T_ref_wv", p.T_ref_wv);
  p.heat_capacity = json_double(obj, "heat_capacity", p.heat_capacity);
  p.alpha_ice = json_double(obj, "alpha_ice", p.alpha_ice);
  p.alpha_open = json_double(obj, "alpha_open", p.alpha_open);
  p.T_albedo_center = json_double(obj, "T_albedo_center", p.T_albedo_center);
  p.T_albedo_width = json_double(obj, "T_albedo_width", p.T_albedo_width);
  p.co2_ppm = json_double(obj, "co2_ppm", p.co2_ppm);
  p.co2_ref_ppm = json_double(obj, "co2_ref_ppm", p.co2_ref_ppm);
  p.ch4_ppb = json_double(obj, "ch4_ppb", p.ch4_ppb);
  p.ch4_ref_ppb = json_double(obj, "ch4_ref_ppb", p.ch4_ref_ppb);
  p.alpha_ch4 = json_double(obj, "alpha_ch4", p.alpha_ch4);
  p.df_aerosol = json_double(obj, "df_aerosol", p.df_aerosol);
  p.df_extra = json_double(obj, "df_extra", p.df_extra);
  p.noise_sigma = json_double(obj, "noise_sigma", p.noise_sigma);
  p.T_min = json_double(obj, "T_min", p.T_min);
  p.T_max = json_double(obj, "T_max", p.T_max);
  p.n_grid = json_int(obj, "n_grid", p.n_grid);
  return p;
}

inline Json equilibrium_json(const climate::landscape::ClimateEquilibrium& eq) {
  return Json::object({
      {"T", Json(finite_or_zero(eq.T))},
      {"potential", Json(finite_or_zero(eq.potential))},
      {"curvature", Json(finite_or_zero(eq.curvature))},
      {"stable", Json(eq.stable)},
      {"barrier_height", Json(finite_or_zero(eq.barrier_height))},
      {"separatrix_distance", Json(finite_or_zero(eq.separatrix_distance))},
      {"fold_distance_dF", Json(finite_or_zero(eq.fold_distance_dF))},
      {"kramers_escape_rate", Json(finite_or_zero(eq.kramers_escape_rate))},
      {"kramers_escape_time", finite_or_null(eq.kramers_escape_time)},
  });
}

inline Json kendall_json(const climate::landscape::KendallTrend& k) {
  return Json::object({
      {"tau", Json(finite_or_zero(k.tau))},
      {"z_score", Json(finite_or_zero(k.z_score))},
      {"p_value", Json(finite_or_zero(k.p_value))},
  });
}

inline Json continuation_json(const climate::landscape::BifurcationContinuationReport& rep,
                              bool return_series) {
  Json sns = Json::array();
  for (const auto& sn : rep.saddle_nodes) {
    sns.push(Json::object({
        {"mu", Json(finite_or_zero(sn.mu))},
        {"state", vec_json(sn.state)},
        {"det_J", Json(finite_or_zero(sn.det_J))},
        {"trace_J", Json(finite_or_zero(sn.trace_J))},
    }));
  }
  Json hopfs = Json::array();
  for (const auto& hp : rep.hopf_points) {
    hopfs.push(Json::object({
        {"mu", Json(finite_or_zero(hp.mu))},
        {"state", Json::array({finite_or_zero(hp.state[0]), finite_or_zero(hp.state[1])})},
        {"omega0", Json(finite_or_zero(hp.omega0))},
        {"trace_J", Json(finite_or_zero(hp.trace_J))},
        {"det_J", Json(finite_or_zero(hp.det_J))},
        {"first_lyapunov_ell1", Json(finite_or_zero(hp.first_lyapunov_ell1))},
        {"supercritical", Json(hp.supercritical)},
    }));
  }
  Json out = Json::object({
      {"ok", Json(rep.ok)},
      {"n_points", Json(static_cast<int>(rep.mu_grid.size()))},
      {"saddle_nodes", std::move(sns)},
      {"hopf_points", std::move(hopfs)},
  });
  if (return_series) {
    out.set("mu_grid", vec_json(rep.mu_grid));
    out.set("equilibria", matrix_json(rep.equilibria));
    out.set("det_J_series", vec_json(rep.det_J_series));
    out.set("trace_J_series", vec_json(rep.trace_J_series));
    out.set("stable_series", bool_vec_json(rep.stable_series));
  }
  return out;
}

inline Json fixed_point_json(const klimax::rg::FixedPointReport& fp) {
  Json dirs = Json::array();
  for (const auto& d : fp.directions) {
    dirs.push(Json::object({
        {"eigenvalue", Json(finite_or_zero(d.eigenvalue))},
        {"classification", Json(coupling_class_str(d.classification))},
        {"eigenvector", vec_json(d.eigenvector)},
    }));
  }
  return Json::object({
      {"converged", Json(fp.converged)},
      {"iterations", Json(fp.iterations)},
      {"residual_norm", Json(finite_or_zero(fp.residual_norm))},
      {"fixed_point", vec_json(fp.fixed_point)},
      {"stability_jacobian", matrix_json(fp.stability_jacobian)},
      {"directions", std::move(dirs)},
      {"n_relevant", Json(fp.n_relevant)},
      {"n_marginal", Json(fp.n_marginal)},
      {"n_irrelevant", Json(fp.n_irrelevant)},
      {"correlation_exponent_nu", Json(finite_or_zero(fp.correlation_exponent_nu))},
  });
}

inline Json empirical_rg_json(const klimax::rg::EmpiricalRGFlowReport& rep) {
  Json classes = Json::array();
  for (auto c : rep.classifications) classes.push(Json(coupling_class_str(c)));
  Json dirs = Json::array();
  for (const auto& d : rep.jacobian_directions) {
    dirs.push(Json::object({
        {"eigenvalue", Json(finite_or_zero(d.eigenvalue))},
        {"classification", Json(coupling_class_str(d.classification))},
        {"eigenvector", vec_json(d.eigenvector)},
    }));
  }
  return Json::object({
      {"n_scales", Json(rep.n_scales)},
      {"n_couplings", Json(rep.n_couplings)},
      {"log_scales", vec_json(rep.log_scales)},
      {"discrete_beta", matrix_json(rep.discrete_beta)},
      {"mean_beta", vec_json(rep.mean_beta)},
      {"scaling_exponents", vec_json(rep.scaling_exponents)},
      {"scale_migration_jacobian", matrix_json(rep.scale_migration_jacobian)},
      {"classifications", std::move(classes)},
      {"jacobian_directions", std::move(dirs)},
      {"n_relevant", Json(rep.n_relevant)},
      {"n_marginal", Json(rep.n_marginal)},
      {"n_irrelevant", Json(rep.n_irrelevant)},
  });
}

inline Json brier_murphy_json(const climate::predictability::BrierMurphyReport& b) {
  return Json::object({
      {"n_samples", Json(b.n_samples)},
      {"n_bins_used", Json(b.n_bins_used)},
      {"base_rate", Json(finite_or_zero(b.base_rate))},
      {"brier_score", Json(finite_or_zero(b.brier_score))},
      {"binned_brier_score", Json(finite_or_zero(b.binned_brier_score))},
      {"reliability", Json(finite_or_zero(b.reliability))},
      {"resolution", Json(finite_or_zero(b.resolution))},
      {"uncertainty", Json(finite_or_zero(b.uncertainty))},
      {"within_bin_term", Json(finite_or_zero(b.within_bin_term))},
      {"brier_skill_score", Json(finite_or_zero(b.brier_skill_score))},
      {"murphy_identity_error", Json(finite_or_zero(b.murphy_identity_error))},
      {"exact_decomposition_error", Json(finite_or_zero(b.exact_decomposition_error))},
  });
}

inline Json lorenz_growth_json(const climate::predictability::LorenzErrorGrowthReport& lg) {
  return Json::object({
      {"converged", Json(lg.converged)},
      {"n_points", Json(lg.n_points)},
      {"lambda", Json(finite_or_zero(lg.lambda))},
      {"e_inf", Json(finite_or_zero(lg.e_inf))},
      {"alpha_model", Json(finite_or_zero(lg.alpha_model))},
      {"e0", Json(finite_or_zero(lg.e0))},
      {"asymptotic_error_e_plus", Json(finite_or_zero(lg.asymptotic_error_e_plus))},
      {"predictability_horizon", Json(finite_or_zero(lg.predictability_horizon))},
      {"acc_horizon", Json(finite_or_zero(lg.acc_horizon))},
      {"decorrelation_time", Json(finite_or_zero(lg.decorrelation_time))},
      {"fit_rmse", Json(finite_or_zero(lg.fit_rmse))},
      {"r_squared", Json(finite_or_zero(lg.r_squared))},
      {"lead_times", vec_json(lg.lead_times)},
      {"fitted_curve", vec_json(lg.fitted_curve)},
  });
}

inline Json ensemble_skill_json(const climate::predictability::EnsembleSkillReport& r) {
  return Json::object({
      {"n_samples", Json(r.n_samples)},
      {"n_members", Json(r.n_members)},
      {"is_parametric_gaussian", Json(r.is_parametric_gaussian)},
      {"mean_crps", Json(finite_or_zero(r.mean_crps))},
      {"rmse", Json(finite_or_zero(r.rmse))},
      {"mae", Json(finite_or_zero(r.mae))},
      {"bias", Json(finite_or_zero(r.bias))},
      {"rms_spread", Json(finite_or_zero(r.rms_spread))},
      {"spread_skill_ratio", Json(finite_or_zero(r.spread_skill_ratio))},
      {"unbiased_spread_skill_ratio", Json(finite_or_zero(r.unbiased_spread_skill_ratio))},
      {"acc", Json(finite_or_zero(r.acc))},
      {"brier_score", Json(finite_or_zero(r.brier_score))},
      {"brier_skill_score", Json(finite_or_zero(r.brier_skill_score))},
      {"brier_reliability", Json(finite_or_zero(r.brier_reliability))},
      {"brier_resolution", Json(finite_or_zero(r.brier_resolution))},
      {"brier_uncertainty", Json(finite_or_zero(r.brier_uncertainty))},
      {"brier_within_bin_term", Json(finite_or_zero(r.brier_within_bin_term))},
      {"decorrelation_time_tau", Json(finite_or_zero(r.decorrelation_time_tau))},
      {"predictability_horizon", Json(finite_or_zero(r.predictability_horizon))},
      {"brier_murphy", brier_murphy_json(r.brier_murphy)},
  });
}

inline Json closure_metrics_json(const climate::predictability::ClosureModelMetrics& m) {
  return Json::object({
      {"name", Json(m.name)},
      {"lead_times", vec_json(m.lead_times)},
      {"rmse_by_lead", vec_json(m.rmse_by_lead)},
      {"crps_by_lead", vec_json(m.crps_by_lead)},
      {"ssr_by_lead", vec_json(m.ssr_by_lead)},
      {"acc_by_lead", vec_json(m.acc_by_lead)},
      {"mean_rmse", Json(finite_or_zero(m.mean_rmse))},
      {"mean_crps", Json(finite_or_zero(m.mean_crps))},
      {"mean_ssr", Json(finite_or_zero(m.mean_ssr))},
      {"mean_acc", Json(finite_or_zero(m.mean_acc))},
      {"predictability_horizon", Json(finite_or_zero(m.predictability_horizon))},
      {"lorenz_growth", lorenz_growth_json(m.lorenz_growth)},
  });
}

inline Json spectral_cascade_json(const climate::predictability::SpectralErrorCascadeReport& rep,
                                  bool return_spectra) {
  Json leads = Json::array();
  for (const auto& lp : rep.leads) {
    Json item = Json::object({
        {"lead_time", Json(finite_or_zero(lp.lead_time))},
        {"total_signal_energy", Json(finite_or_zero(lp.total_signal_energy))},
        {"total_error_energy", Json(finite_or_zero(lp.total_error_energy))},
        {"saturation_wavenumber", Json(finite_or_zero(lp.saturation_wavenumber))},
        {"any_wavenumber_saturated", Json(lp.any_wavenumber_saturated)},
        {"fully_saturated", Json(lp.fully_saturated)},
        {"planetary_error", Json(finite_or_zero(lp.planetary_error))},
        {"synoptic_error", Json(finite_or_zero(lp.synoptic_error))},
        {"synoptic_to_planetary_ratio", Json(finite_or_zero(lp.synoptic_to_planetary_ratio))},
        {"normalized_synoptic_to_planetary_ratio",
         Json(finite_or_zero(lp.normalized_synoptic_to_planetary_ratio))},
    });
    if (return_spectra) {
      item.set("error_spectrum", vec_json(lp.error_spectrum));
      item.set("saturation_ratio_by_k", vec_json(lp.saturation_ratio_by_k));
    }
    leads.push(std::move(item));
  }
  Json out = Json::object({
      {"grid_n_lat", Json(rep.grid_n_lat)},
      {"grid_n_lon", Json(rep.grid_n_lon)},
      {"k_max", Json(rep.k_max)},
      {"parseval_max_error", Json(finite_or_zero(rep.parseval_max_error))},
      {"inertial_slope", Json(finite_or_zero(rep.inertial_slope))},
      {"inertial_k_min_used", Json(rep.inertial_k_min_used)},
      {"inertial_k_max_used", Json(rep.inertial_k_max_used)},
      {"slope_regime", Json(slope_regime_str(rep.slope_regime))},
      {"upscale_cascade_speed", Json(finite_or_zero(rep.upscale_cascade_speed))},
      {"upscale_log_cascade_rate", Json(finite_or_zero(rep.upscale_log_cascade_rate))},
      {"leads", std::move(leads)},
  });
  if (return_spectra) {
    out.set("wavenumbers", vec_json(rep.wavenumbers));
    out.set("signal_spectrum", vec_json(rep.signal_spectrum));
  }
  return out;
}

inline Json kinetics_state_json(const climate::geochem_sphere::AtmosphericKineticsState& s) {
  return Json::object({
      {"co2_ppm", Json(finite_or_zero(s.co2_ppm))},
      {"ch4_ppb", Json(finite_or_zero(s.ch4_ppb))},
      {"oh_1e6", Json(finite_or_zero(s.oh_1e6))},
      {"h2o_gkg", Json(finite_or_zero(s.h2o_gkg))},
      {"o3_du", Json(finite_or_zero(s.o3_du))},
      {"aerosol_od", Json(finite_or_zero(s.aerosol_od))},
  });
}

inline Json delayed_feedback_json(const climate::memory_lag::DelayedFeedbackReport& r,
                                  bool return_series) {
  Json out = Json::object({
      {"ok", Json(r.ok)},
      {"supercritical_oscillation", Json(r.supercritical_oscillation)},
      {"tau_crit_exact", finite_or_null(r.tau_crit_exact)},
      {"hopf_period_exact", finite_or_null(r.hopf_period_exact)},
      {"estimated_period", Json(finite_or_zero(r.estimated_period))},
      {"asymptotic_amplitude", Json(finite_or_zero(r.asymptotic_amplitude))},
      {"final_state", Json(finite_or_zero(r.final_state))},
      {"peak_overshoot", Json(finite_or_zero(r.peak_overshoot))},
      {"n_points", Json(static_cast<int>(r.t.size()))},
  });
  if (return_series) {
    out.set("t", vec_json(r.t));
    out.set("state", vec_json(r.state));
  }
  return out;
}

}  // namespace detail

// ============================================================================
// Main Dispatcher: science::climate_dynamics::answer
// ============================================================================

inline Json answer(const Json& req) {
  if (!req.is_object()) {
    throw std::invalid_argument("science::climate_dynamics: request must be a JSON object");
  }
  const Json* op_j = req.find("op");
  if (!op_j || !op_j->is_string()) {
    throw std::invalid_argument("science::climate_dynamics: missing string field 'op'");
  }
  const std::string op = op_j->as_string();
  const Json& p = (req.has("params") && req["params"].is_object()) ? req["params"] : req;

  // --------------------------------------------------------------------------
  // 1. solve_dde_memory (klimax::memory: multi-lag DDE + Volterra lifting)
  // --------------------------------------------------------------------------
  if (op == "solve_dde_memory") {
    const std::string mode = detail::lower_copy(detail::json_string(p, "mode", "dde"));
    const double t0 = detail::json_double(p, "t0", 0.0);
    const double t1 = detail::json_double(p, "t1", 10.0);
    const double dt = detail::json_double(p, "dt", 0.02);
    const bool return_series = detail::json_bool(p, "return_series", true);
    if (dt <= 0.0 || t1 < t0) {
      throw std::invalid_argument(
          "science::climate_dynamics::solve_dde_memory: require dt > 0 and t1 >= t0");
    }

    if (mode == "dde") {
      klimax::memory::DdeConfig cfg;
      cfg.t0 = t0;
      cfg.t1 = t1;
      cfg.dt = dt;
      cfg.max_picard_iters = detail::json_int(p, "max_picard_iters", 8);
      cfg.picard_tol = detail::json_double(p, "picard_tol", 1e-12);
      cfg.max_steps = detail::json_int(p, "max_steps", 200000);
      if (const Json* dj = p.find("delays"); dj && !dj->is_null()) {
        cfg.delays = detail::parse_double_vec(*dj, "delays");
      } else {
        cfg.delays = {1.0};
      }
      for (double tau : cfg.delays) {
        if (tau < 0.0) {
          throw std::invalid_argument(
              "science::climate_dynamics::solve_dde_memory: delays must be >= 0");
        }
      }

      const std::string model = detail::lower_copy(detail::json_string(p, "model", "scalar_delay"));
      std::vector<double> hist = {1.0};
      if (const Json* hj = p.find("initial_history"); hj && !hj->is_null()) {
        hist = detail::parse_double_vec(*hj, "initial_history");
      }
      if (hist.empty()) {
        throw std::invalid_argument(
            "science::climate_dynamics::solve_dde_memory: initial_history must be non-empty");
      }

      klimax::memory::DdeSolution sol;
      if (model == "scalar_delay" || model == "suarez_schopf") {
        const double a = detail::json_double(p, "a", 0.0);
        const double c = detail::json_double(p, "c", 0.0);
        const double forcing = detail::json_double(p, "forcing", 0.0);
        std::vector<double> b_coeffs;
        if (const Json* bj = p.find("b_coeffs"); bj && !bj->is_null()) {
          b_coeffs = detail::parse_double_vec(*bj, "b_coeffs");
        } else {
          const double b_scalar = detail::json_double(p, "b", 1.0);
          b_coeffs.assign(cfg.delays.size(), b_scalar);
        }
        if (b_coeffs.size() != cfg.delays.size()) {
          throw std::invalid_argument(
              "science::climate_dynamics::solve_dde_memory: b_coeffs length must match delays");
        }
        auto rhs = [a, b_coeffs, c, forcing](double /*t*/, const std::vector<double>& x,
                                             const std::vector<std::vector<double>>& xd) {
          const std::size_t dim = x.size();
          std::vector<double> out(dim, 0.0);
          for (std::size_t i = 0; i < dim; ++i) {
            double v = a * x[i] - c * x[i] * x[i] * x[i] + forcing;
            for (std::size_t j = 0; j < b_coeffs.size(); ++j) {
              v -= b_coeffs[j] * xd[j][i];
            }
            out[i] = v;
          }
          return out;
        };
        sol = klimax::memory::solve_dde(cfg, rhs, hist);
      } else if (model == "linear_matrix") {
        const Json* aj = p.find("A");
        const Json* bmj = p.find("B_matrices");
        if (!aj || aj->is_null()) {
          throw std::invalid_argument(
              "science::climate_dynamics::solve_dde_memory: linear_matrix requires 'A'");
        }
        const auto A = detail::parse_double_matrix(*aj, "A");
        const std::size_t dim = A.size();
        if (dim == 0 || hist.size() != dim) {
          throw std::invalid_argument(
              "science::climate_dynamics::solve_dde_memory: A and initial_history dimension mismatch");
        }
        for (const auto& row : A) {
          if (row.size() != dim) {
            throw std::invalid_argument("science::climate_dynamics::solve_dde_memory: A must be square");
          }
        }
        std::vector<std::vector<std::vector<double>>> Bs;
        if (bmj && !bmj->is_null()) {
          Bs = detail::parse_double_tensor3(*bmj, "B_matrices");
        }
        if (Bs.size() != cfg.delays.size()) {
          throw std::invalid_argument(
              "science::climate_dynamics::solve_dde_memory: B_matrices count must match delays");
        }
        for (const auto& B : Bs) {
          if (B.size() != dim) {
            throw std::invalid_argument(
                "science::climate_dynamics::solve_dde_memory: each B matrix must be dim x dim");
          }
          for (const auto& r : B) {
            if (r.size() != dim) {
              throw std::invalid_argument(
                  "science::climate_dynamics::solve_dde_memory: each B matrix must be dim x dim");
            }
          }
        }
        std::vector<double> u_const(dim, 0.0);
        if (const Json* uj = p.find("constant_forcing"); uj && !uj->is_null()) {
          u_const = detail::parse_double_vec(*uj, "constant_forcing");
          if (u_const.size() != dim) {
            throw std::invalid_argument(
                "science::climate_dynamics::solve_dde_memory: constant_forcing dimension mismatch");
          }
        }
        auto rhs = [A, Bs, u_const, dim](double /*t*/, const std::vector<double>& x,
                                         const std::vector<std::vector<double>>& xd) {
          std::vector<double> out = u_const;
          for (std::size_t i = 0; i < dim; ++i) {
            double s = 0.0;
            for (std::size_t k = 0; k < dim; ++k) s += A[i][k] * x[k];
            for (std::size_t d = 0; d < Bs.size(); ++d) {
              for (std::size_t k = 0; k < dim; ++k) s += Bs[d][i][k] * xd[d][k];
            }
            out[i] += s;
          }
          return out;
        };
        sol = klimax::memory::solve_dde(cfg, rhs, hist);
      } else if (model == "mackey_glass") {
        if (cfg.delays.empty()) {
          throw std::invalid_argument(
              "science::climate_dynamics::solve_dde_memory: mackey_glass requires at least 1 delay");
        }
        const double beta = detail::json_double(p, "beta", 0.2);
        const double gamma = detail::json_double(p, "gamma", 0.1);
        const double n_exp = detail::json_double(p, "n", 10.0);
        auto rhs = [beta, gamma, n_exp](double /*t*/, const std::vector<double>& x,
                                        const std::vector<std::vector<double>>& xd) {
          const double xdel = std::max(0.0, xd[0][0]);
          const double denom = 1.0 + std::pow(xdel, n_exp);
          return std::vector<double>{beta * xdel / denom - gamma * x[0]};
        };
        sol = klimax::memory::solve_dde(cfg, rhs, {hist[0]});
      } else {
        throw std::invalid_argument(
            "science::climate_dynamics::solve_dde_memory: unknown DDE model '" + model + "'");
      }

      if (!sol.ok || sol.x.empty()) {
        throw std::invalid_argument("science::climate_dynamics::solve_dde_memory: DDE integration failed");
      }
      Json out = Json::object({
          {"ok", Json(sol.ok)},
          {"mode", Json("dde")},
          {"model", Json(model)},
          {"n_steps", Json(sol.n_steps)},
          {"n_picard_steps", Json(sol.n_picard_steps)},
          {"total_picard_iters", Json(sol.total_picard_iters)},
          {"n_short_delay_evaluations", Json(sol.n_short_delay_evaluations)},
          {"max_picard_residual", Json(detail::finite_or_zero(sol.max_picard_residual))},
          {"dt_used", Json(detail::finite_or_zero(sol.dt_used))},
          {"max_state_norm", Json(detail::finite_or_zero(sol.max_state_norm))},
          {"final_state", detail::vec_json(sol.x.back())},
      });
      if (return_series) {
        out.set("t", detail::vec_json(sol.t));
        out.set("x", detail::matrix_json(sol.x));
      }
      return out;
    }

    if (mode == "volterra") {
      klimax::memory::VolterraConfig cfg;
      cfg.t0 = t0;
      cfg.t1 = t1;
      cfg.dt = dt;
      cfg.max_steps = detail::json_int(p, "max_steps", 200000);

      const Json* mj = p.find("modes");
      if (mj && !mj->is_null()) {
        if (!mj->is_array() || mj->size() == 0) {
          throw std::invalid_argument(
              "science::climate_dynamics::solve_dde_memory: 'modes' must be a non-empty array");
        }
        for (const auto& item : mj->as_array()) {
          if (!item.is_object()) {
            throw std::invalid_argument(
                "science::climate_dynamics::solve_dde_memory: each mode must be {weight, tau}");
          }
          klimax::memory::ExponentialKernelMode m;
          m.weight = detail::json_required_double(item, "weight");
          m.tau = detail::json_required_double(item, "tau");
          if (m.tau <= 0.0) {
            throw std::invalid_argument(
                "science::climate_dynamics::solve_dde_memory: mode tau must be > 0");
          }
          cfg.modes.push_back(m);
        }
      } else {
        cfg.modes = {{-0.5, 1.0}, {-0.25, 4.0}};
      }

      std::vector<double> x0 = {1.0};
      if (const Json* xj = p.find("x0"); xj && !xj->is_null()) {
        x0 = detail::parse_double_vec(*xj, "x0");
      }
      if (x0.empty()) {
        throw std::invalid_argument("science::climate_dynamics::solve_dde_memory: x0 cannot be empty");
      }

      const double decay = detail::json_double(p, "decay_rate", 1.0);
      const double forcing_const = detail::json_double(p, "forcing_const", 0.0);
      const double forcing_amp = detail::json_double(p, "forcing_amp", 0.0);
      const double forcing_freq = detail::json_double(p, "forcing_freq", 0.0);
      const double g_scale = detail::json_double(p, "g_scale", 1.0);
      const bool compare_trap = detail::json_bool(p, "compare_direct_trapezoidal", false);

      auto f_fn = [decay](double /*t*/, const std::vector<double>& x, double u) {
        std::vector<double> out(x.size(), 0.0);
        for (std::size_t i = 0; i < x.size(); ++i) out[i] = -decay * x[i] + u;
        return out;
      };
      auto g_fn = [g_scale](const std::vector<double>& x) {
        std::vector<double> out(x.size(), 0.0);
        for (std::size_t i = 0; i < x.size(); ++i) out[i] = g_scale * x[i];
        return out;
      };
      auto u_fn = [forcing_const, forcing_amp, forcing_freq](double t) {
        return forcing_const + forcing_amp * std::sin(forcing_freq * t);
      };

      const auto sol = klimax::memory::solve_volterra_memory(cfg, x0, f_fn, g_fn, u_fn);
      if (!sol.ok || sol.x.empty()) {
        throw std::invalid_argument(
            "science::climate_dynamics::solve_dde_memory: Volterra integration failed");
      }

      double max_trap_diff = 0.0;
      if (compare_trap) {
        const auto trap = klimax::memory::solve_volterra_direct_trapezoidal(cfg, x0, f_fn, g_fn, u_fn);
        if (!trap.ok || trap.x.size() != sol.x.size()) {
          throw std::invalid_argument(
              "science::climate_dynamics::solve_dde_memory: direct trapezoidal comparison failed");
        }
        for (std::size_t k = 0; k < sol.x.size(); ++k) {
          for (std::size_t i = 0; i < x0.size(); ++i) {
            max_trap_diff = std::max(max_trap_diff, std::fabs(sol.x[k][i] - trap.x[k][i]));
          }
        }
      }

      Json out = Json::object({
          {"ok", Json(sol.ok)},
          {"mode", Json("volterra")},
          {"n_steps", Json(sol.n_steps)},
          {"n_substeps_per_step", Json(sol.n_substeps_per_step)},
          {"dt_used", Json(detail::finite_or_zero(sol.dt_used))},
          {"max_state_norm", Json(detail::finite_or_zero(sol.max_state_norm))},
          {"final_state", detail::vec_json(sol.x.back())},
          {"final_memory_term", detail::vec_json(sol.memory_term.back())},
          {"direct_trapezoidal_max_diff", Json(detail::finite_or_zero(max_trap_diff))},
      });
      if (return_series) {
        out.set("t", detail::vec_json(sol.t));
        out.set("x", detail::matrix_json(sol.x));
        out.set("memory_term", detail::matrix_json(sol.memory_term));
      }
      return out;
    }

    throw std::invalid_argument(
        "science::climate_dynamics::solve_dde_memory: unknown mode '" + mode +
        "' (expected 'dde' or 'volterra')");
  }

  // --------------------------------------------------------------------------
  // 2. extract_mori_zwanzig_kernel (klimax::memory: linear + empirical GLE)
  // --------------------------------------------------------------------------
  if (op == "extract_mori_zwanzig_kernel") {
    std::string mode = detail::lower_copy(detail::json_string(p, "mode", ""));
    if (mode.empty()) {
      mode = p.has("x_series") ? "empirical" : "linear";
    }
    if (mode == "linear") {
      const Json* aj = p.find("A");
      const Json* bj = p.find("B");
      const Json* cj = p.find("C");
      const Json* dj = p.find("D");
      if (!aj || !bj || !cj || !dj || aj->is_null() || bj->is_null() || cj->is_null() ||
          dj->is_null()) {
        throw std::invalid_argument(
            "science::climate_dynamics::extract_mori_zwanzig_kernel: linear mode requires A, B, C, D");
      }
      klimax::memory::LinearMoriZwanzigConfig cfg;
      cfg.A = detail::parse_double_matrix(*aj, "A");
      cfg.B = detail::parse_double_matrix(*bj, "B");
      cfg.C = detail::parse_double_matrix(*cj, "C");
      cfg.D = detail::parse_double_matrix(*dj, "D");
      if (const Json* tg = p.find("tau_grid"); tg && !tg->is_null()) {
        cfg.tau_grid = detail::parse_double_vec(*tg, "tau_grid");
      }
      const auto rep = klimax::memory::extract_mori_zwanzig_kernel(cfg);
      if (!rep.ok) {
        throw std::invalid_argument(
            "science::climate_dynamics::extract_mori_zwanzig_kernel: invalid linear block matrices or singular D");
      }
      return detail::linear_mz_json(rep);
    }

    if (mode == "empirical") {
      const Json* xj = p.find("x_series");
      if (!xj || xj->is_null()) {
        throw std::invalid_argument(
            "science::climate_dynamics::extract_mori_zwanzig_kernel: empirical mode requires 'x_series'");
      }
      const auto x_series = detail::parse_double_vec(*xj, "x_series");
      std::vector<double> forcing_u;
      if (const Json* uj = p.find("forcing_u"); uj && !uj->is_null()) {
        forcing_u = detail::parse_double_vec(*uj, "forcing_u");
      }
      klimax::memory::EmpiricalGleConfig cfg;
      cfg.dt = detail::json_double(p, "dt", 0.01);
      cfg.max_lag = detail::json_int(p, "max_lag", 40);
      cfg.tikhonov_lambda = detail::json_double(p, "tikhonov_lambda", 1e-3);
      cfg.smoothness_lambda = detail::json_double(p, "smoothness_lambda", 5e-3);
      if (cfg.dt <= 0.0 || cfg.max_lag < 2 || cfg.tikhonov_lambda < 0.0 ||
          cfg.smoothness_lambda < 0.0) {
        throw std::invalid_argument(
            "science::climate_dynamics::extract_mori_zwanzig_kernel: invalid empirical GLE config");
      }
      const bool return_noise = detail::json_bool(p, "return_noise", false);
      const auto rep = klimax::memory::extract_mori_zwanzig_kernel(x_series, cfg, forcing_u);
      if (!rep.ok) {
        throw std::invalid_argument(
            "science::climate_dynamics::extract_mori_zwanzig_kernel: empirical GLE deconvolution failed (need >=16 non-constant samples)");
      }
      return detail::empirical_mz_json(rep, return_noise);
    }

    throw std::invalid_argument(
        "science::climate_dynamics::extract_mori_zwanzig_kernel: unknown mode '" + mode + "'");
  }

  // --------------------------------------------------------------------------
  // 3. reconstruct_climate_potential (climate::landscape)
  // --------------------------------------------------------------------------
  if (op == "reconstruct_climate_potential") {
    std::string mode = detail::lower_copy(detail::json_string(p, "mode", ""));
    if (mode.empty()) {
      mode = p.has("samples") ? "empirical" : "analytical";
    }
    const bool return_grids = detail::json_bool(p, "return_grids", true);

    if (mode == "analytical") {
      const auto params = detail::parse_potential_params(p);
      const auto rep = climate::landscape::reconstruct_climate_potential(params);
      if (!rep.ok) {
        throw std::invalid_argument(
            "science::climate_dynamics::reconstruct_climate_potential: invalid EBM parameters");
      }
      Json wells = Json::array();
      for (const auto& w : rep.wells) wells.push(detail::equilibrium_json(w));
      Json saddles = Json::array();
      for (const auto& s : rep.saddles) saddles.push(detail::equilibrium_json(s));

      Json out = Json::object({
          {"ok", Json(rep.ok)},
          {"mode", Json("analytical")},
          {"df_chem", Json(detail::finite_or_zero(rep.df_chem))},
          {"is_bistable", Json(rep.is_bistable)},
          {"wells", std::move(wells)},
          {"saddles", std::move(saddles)},
          {"warm_fold_dF", Json(detail::finite_or_zero(rep.warm_fold_dF))},
          {"warm_fold_T", Json(detail::finite_or_zero(rep.warm_fold_T))},
          {"cold_fold_dF", Json(detail::finite_or_zero(rep.cold_fold_dF))},
          {"cold_fold_T", Json(detail::finite_or_zero(rep.cold_fold_T))},
          {"fold_distance_nearest", Json(detail::finite_or_zero(rep.fold_distance_nearest))},
          {"warm_to_cold_barrier", Json(detail::finite_or_zero(rep.warm_to_cold_barrier))},
          {"cold_to_warm_barrier", Json(detail::finite_or_zero(rep.cold_to_warm_barrier))},
          {"warm_to_cold_kramers_rate",
           Json(detail::finite_or_zero(rep.warm_to_cold_kramers_rate))},
          {"cold_to_warm_kramers_rate",
           Json(detail::finite_or_zero(rep.cold_to_warm_kramers_rate))},
      });
      if (return_grids) {
        out.set("T_grid", detail::vec_json(rep.T_grid));
        out.set("V_grid", detail::vec_json(rep.V_grid));
        out.set("drift_grid", detail::vec_json(rep.drift_grid));
      }
      return out;
    }

    if (mode == "empirical") {
      const Json* sj = p.find("samples");
      if (!sj || sj->is_null()) {
        throw std::invalid_argument(
            "science::climate_dynamics::reconstruct_climate_potential: empirical mode requires 'samples'");
      }
      const auto samples = detail::parse_double_vec(*sj, "samples");
      const double noise_sigma = detail::json_double(p, "noise_sigma", 1.0);
      const int n_grid = detail::json_int(p, "n_grid", 201);
      const double bandwidth = detail::json_double(p, "bandwidth", 0.0);
      if (noise_sigma <= 0.0 || n_grid < 21 || bandwidth < 0.0) {
        throw std::invalid_argument(
            "science::climate_dynamics::reconstruct_climate_potential: require noise_sigma > 0, n_grid >= 21, bandwidth >= 0");
      }
      const auto rep =
          climate::landscape::reconstruct_empirical_quasipotential(samples, noise_sigma, n_grid, bandwidth);
      if (!rep.ok) {
        throw std::invalid_argument(
            "science::climate_dynamics::reconstruct_climate_potential: empirical KDE reconstruction failed (need >=20 non-constant samples)");
      }
      Json out = Json::object({
          {"ok", Json(rep.ok)},
          {"mode", Json("empirical")},
          {"bandwidth", Json(detail::finite_or_zero(rep.bandwidth))},
          {"well_positions", detail::vec_json(rep.well_positions)},
          {"saddle_positions", detail::vec_json(rep.saddle_positions)},
          {"empirical_barrier", Json(detail::finite_or_zero(rep.empirical_barrier))},
      });
      if (return_grids) {
        out.set("x_grid", detail::vec_json(rep.x_grid));
        out.set("pdf_grid", detail::vec_json(rep.pdf_grid));
        out.set("V_emp_grid", detail::vec_json(rep.V_emp_grid));
      }
      return out;
    }

    throw std::invalid_argument(
        "science::climate_dynamics::reconstruct_climate_potential: unknown mode '" + mode + "'");
  }

  // --------------------------------------------------------------------------
  // 4. compute_thermodynamic_metric (climate::landscape)
  // --------------------------------------------------------------------------
  if (op == "compute_thermodynamic_metric") {
    const Json& st_obj = (p.has("state") && p["state"].is_object()) ? p["state"] : p;
    climate::landscape::ClimateThermoState st;
    st.T_C = detail::json_double(st_obj, "T_C", st.T_C);
    st.co2_ppm = detail::json_double(st_obj, "co2_ppm", st.co2_ppm);
    st.ch4_ppb = detail::json_double(st_obj, "ch4_ppb", st.ch4_ppb);
    st.h2o_gkg = detail::json_double(st_obj, "h2o_gkg", st.h2o_gkg);

    std::optional<climate::landscape::ClimateThermoState> target;
    if (const Json* tj = p.find("target_state"); tj && !tj->is_null()) {
      if (!tj->is_object()) {
        throw std::invalid_argument(
            "science::climate_dynamics::compute_thermodynamic_metric: target_state must be an object");
      }
      climate::landscape::ClimateThermoState ts;
      ts.T_C = detail::json_double(*tj, "T_C", st.T_C);
      ts.co2_ppm = detail::json_double(*tj, "co2_ppm", st.co2_ppm);
      ts.ch4_ppb = detail::json_double(*tj, "ch4_ppb", st.ch4_ppb);
      ts.h2o_gkg = detail::json_double(*tj, "h2o_gkg", st.h2o_gkg);
      target = ts;
    }

    climate::landscape::ThermodynamicMetricParams mp;
    mp.Q = detail::json_double(p, "Q", mp.Q);
    mp.lambda_eff = detail::json_double(p, "lambda_eff", mp.lambda_eff);
    mp.alpha_ice = detail::json_double(p, "alpha_ice", mp.alpha_ice);
    mp.alpha_open = detail::json_double(p, "alpha_open", mp.alpha_open);
    mp.T_albedo_center = detail::json_double(p, "T_albedo_center", mp.T_albedo_center);
    mp.T_albedo_width = detail::json_double(p, "T_albedo_width", mp.T_albedo_width);
    mp.co2_ref = detail::json_double(p, "co2_ref", mp.co2_ref);
    mp.ch4_ref = detail::json_double(p, "ch4_ref", mp.ch4_ref);
    mp.h2o_ref = detail::json_double(p, "h2o_ref", mp.h2o_ref);
    mp.alpha_ch4 = detail::json_double(p, "alpha_ch4", mp.alpha_ch4);
    mp.gamma_h2o_rad = detail::json_double(p, "gamma_h2o_rad", mp.gamma_h2o_rad);
    mp.lambda_floor = detail::json_double(p, "lambda_floor", mp.lambda_floor);
    mp.kappa_rad = detail::json_double(p, "kappa_rad", mp.kappa_rad);
    mp.kappa_crit = detail::json_double(p, "kappa_crit", mp.kappa_crit);
    mp.chem_warp = detail::json_double(p, "chem_warp", mp.chem_warp);
    mp.geodesic_segments = detail::json_int(p, "geodesic_segments", mp.geodesic_segments);
    mp.geodesic_iters = detail::json_int(p, "geodesic_iters", mp.geodesic_iters);

    const bool return_christoffel = detail::json_bool(p, "return_christoffel", false);
    const bool return_path = detail::json_bool(p, "return_geodesic_path", true);

    const auto rep = climate::landscape::compute_thermodynamic_metric(st, mp, target);
    if (!rep.ok) {
      throw std::invalid_argument(
          "science::climate_dynamics::compute_thermodynamic_metric: invalid thermodynamic state or parameters");
    }

    Json out = Json::object({
        {"ok", Json(rep.ok)},
        {"positive_definite", Json(rep.positive_definite)},
        {"effective_stability_margin", Json(detail::finite_or_zero(rep.effective_stability_margin))},
        {"metric", detail::matrix_json(rep.metric)},
        {"eigenvalues", detail::vec_json(rep.eigenvalues)},
        {"determinant", Json(detail::finite_or_zero(rep.determinant))},
        {"condition_number", detail::finite_or_null(rep.condition_number)},
        {"ricci_tensor", detail::matrix_json(rep.ricci_tensor)},
        {"ricci_symmetry_error", Json(detail::finite_or_zero(rep.ricci_symmetry_error))},
        {"scalar_curvature", Json(detail::finite_or_zero(rep.scalar_curvature))},
        {"straight_path_length", Json(detail::finite_or_zero(rep.straight_path_length))},
        {"geodesic_path_length", Json(detail::finite_or_zero(rep.geodesic_path_length))},
    });
    if (return_christoffel) {
      out.set("christoffel", detail::vec_json(rep.christoffel));
    }
    if (return_path && !rep.geodesic_path.empty()) {
      Json path = Json::array();
      for (const auto& pt : rep.geodesic_path) {
        path.push(Json::array({detail::finite_or_zero(pt[0]), detail::finite_or_zero(pt[1]),
                               detail::finite_or_zero(pt[2]), detail::finite_or_zero(pt[3])}));
      }
      out.set("geodesic_path", std::move(path));
    }
    return out;
  }

  // --------------------------------------------------------------------------
  // 5. analyze_tipping_and_basins (climate::landscape)
  // --------------------------------------------------------------------------
  if (op == "analyze_tipping_and_basins") {
    const Json* cont_j = p.find("continuation");
    const Json* hopf_j = p.find("hopf_2d");
    const Json* basin_j = p.find("basin_stability");
    const Json* ews_j = p.find("ews");
    const Json* x_top = p.find("x_series");

    const bool has_explicit = (cont_j && !cont_j->is_null()) || (hopf_j && !hopf_j->is_null()) ||
                              (basin_j && !basin_j->is_null()) || (ews_j && !ews_j->is_null()) ||
                              (x_top && !x_top->is_null());

    const bool run_cont = detail::json_bool(p, "run_continuation",
                                            (cont_j && !cont_j->is_null()) || !has_explicit);
    const bool run_hopf = detail::json_bool(p, "run_hopf_2d", hopf_j && !hopf_j->is_null());
    const bool run_basin = detail::json_bool(p, "run_basin_stability",
                                             (basin_j && !basin_j->is_null()) || !has_explicit);
    const bool run_ews = detail::json_bool(
        p, "run_ews", (ews_j && !ews_j->is_null()) || (x_top && !x_top->is_null()));

    Json out = Json::object({{"ok", Json(true)}});

    if (run_cont) {
      const Json& c_obj = (cont_j && cont_j->is_object()) ? *cont_j : p;
      const auto ebm_p = detail::parse_potential_params(c_obj);
      const double dF_min = detail::json_double(c_obj, "dF_min", -40.0);
      const double dF_max = detail::json_double(c_obj, "dF_max", 60.0);
      const int n_steps = detail::json_int(c_obj, "n_steps", 200);
      const bool ret_s = detail::json_bool(c_obj, "return_series", false);
      const auto rep = climate::landscape::track_climate_bifurcations(ebm_p, dF_min, dF_max, n_steps);
      if (!rep.ok) {
        throw std::invalid_argument(
            "science::climate_dynamics::analyze_tipping_and_basins: 1D continuation failed");
      }
      out.set("continuation", detail::continuation_json(rep, ret_s));
    }

    if (run_hopf) {
      const Json& h_obj = (hopf_j && hopf_j->is_object()) ? *hopf_j : p;
      const std::string model =
          detail::lower_copy(detail::json_string(h_obj, "model", "stuart_landau"));
      const double mu_min = detail::json_double(h_obj, "mu_min", -0.5);
      const double mu_max = detail::json_double(h_obj, "mu_max", 0.5);
      const int n_steps = detail::json_int(h_obj, "n_steps", 100);
      const bool ret_s = detail::json_bool(h_obj, "return_series", false);

      climate::landscape::BifurcationContinuationReport rep;
      if (model == "stuart_landau") {
        const double omega = detail::json_double(h_obj, "omega", 1.5);
        const double alpha = detail::json_double(h_obj, "alpha", 1.0);
        auto sys = [omega, alpha](double x, double y, double mu) -> std::array<double, 2> {
          const double r2 = x * x + y * y;
          return {mu * x - omega * y - alpha * r2 * x, omega * x + mu * y - alpha * r2 * y};
        };
        rep = climate::landscape::track_climate_bifurcations_2d(sys, mu_min, mu_max, n_steps,
                                                                {0.0, 0.0});
      } else if (model == "brusselator") {
        const double a_br = detail::json_double(h_obj, "a", 1.0);
        if (a_br <= 0.0) {
          throw std::invalid_argument(
              "science::climate_dynamics::analyze_tipping_and_basins: brusselator a must be > 0");
        }
        auto sys = [a_br](double x, double y, double mu) -> std::array<double, 2> {
          return {a_br - (mu + 1.0) * x + x * x * y, mu * x - x * x * y};
        };
        rep = climate::landscape::track_climate_bifurcations_2d(
            sys, mu_min, mu_max, n_steps, {a_br, (mu_min > 0.0 ? mu_min : 1.0) / a_br});
      } else {
        throw std::invalid_argument(
            "science::climate_dynamics::analyze_tipping_and_basins: unknown hopf_2d model '" +
            model + "' (expected 'stuart_landau' or 'brusselator')");
      }
      if (!rep.ok) {
        throw std::invalid_argument(
            "science::climate_dynamics::analyze_tipping_and_basins: 2D Hopf continuation failed");
      }
      out.set("hopf_2d", detail::continuation_json(rep, ret_s));
    }

    if (run_basin) {
      const Json& b_obj = (basin_j && basin_j->is_object()) ? *basin_j : p;
      const auto ebm_p = detail::parse_potential_params(b_obj);
      const double T_box_lo = detail::json_double(b_obj, "T_box_lo", -55.0);
      const double T_box_hi = detail::json_double(b_obj, "T_box_hi", 35.0);
      double target_T = 0.0;
      if (const Json* ttj = b_obj.find("target_T"); ttj && !ttj->is_null()) {
        target_T = detail::require_finite(ttj->as_number(), "target_T");
      } else {
        const auto pot = climate::landscape::reconstruct_climate_potential(ebm_p);
        if (!pot.ok || pot.wells.empty()) {
          throw std::invalid_argument(
              "science::climate_dynamics::analyze_tipping_and_basins: could not resolve target attractor");
        }
        target_T = pot.wells.back().T;
      }
      climate::landscape::BasinStabilityConfig bcfg;
      bcfg.n_samples = detail::json_int(b_obj, "n_samples", 400);
      bcfg.t_horizon = detail::json_double(b_obj, "t_horizon", 80.0);
      bcfg.dt = detail::json_double(b_obj, "dt", 0.1);
      bcfg.target_radius = detail::json_double(b_obj, "target_radius", 2.0);
      bcfg.seed = detail::json_u64(b_obj, "seed", bcfg.seed);

      const auto rep = climate::landscape::estimate_basin_stability(ebm_p, T_box_lo, T_box_hi,
                                                                    target_T, bcfg);
      if (!rep.ok) {
        throw std::invalid_argument(
            "science::climate_dynamics::analyze_tipping_and_basins: basin stability estimation failed");
      }
      out.set("basin_stability",
              Json::object({
                  {"ok", Json(rep.ok)},
                  {"target_T", Json(detail::finite_or_zero(target_T))},
                  {"n_samples", Json(rep.n_samples)},
                  {"n_converged_target", Json(rep.n_converged_target)},
                  {"basin_stability", Json(detail::finite_or_zero(rep.basin_stability))},
                  {"standard_error", Json(detail::finite_or_zero(rep.standard_error))},
                  {"mean_convergence_time", Json(detail::finite_or_zero(rep.mean_convergence_time))},
              }));
    }

    if (run_ews) {
      const Json& e_obj = (ews_j && ews_j->is_object()) ? *ews_j : p;
      const Json* xsj = e_obj.find("x_series");
      if (!xsj || xsj->is_null()) xsj = x_top;
      if (!xsj || xsj->is_null()) {
        throw std::invalid_argument(
            "science::climate_dynamics::analyze_tipping_and_basins: EWS requires 'x_series'");
      }
      const auto x_series = detail::parse_double_vec(*xsj, "x_series");
      climate::landscape::TippingIndicatorConfig ecfg;
      ecfg.dt = detail::json_double(e_obj, "dt", ecfg.dt);
      ecfg.window_size = detail::json_int(e_obj, "window_size", ecfg.window_size);
      ecfg.window_stride = detail::json_int(e_obj, "window_stride", ecfg.window_stride);
      ecfg.noise_sigma = detail::json_double(e_obj, "noise_sigma", ecfg.noise_sigma);
      ecfg.ar1_floor = detail::json_double(e_obj, "ar1_floor", ecfg.ar1_floor);
      ecfg.switch_hysteresis =
          detail::json_double(e_obj, "switch_hysteresis", ecfg.switch_hysteresis);
      const bool ret_s = detail::json_bool(e_obj, "return_series", true);

      const auto rep = climate::landscape::analyze_tipping_indicators(x_series, ecfg);
      if (!rep.ok) {
        throw std::invalid_argument(
            "science::climate_dynamics::analyze_tipping_and_basins: EWS analysis failed (need >=24 finite points and dt > 0)");
      }
      Json ews_out = Json::object({
          {"ok", Json(rep.ok)},
          {"n_windows", Json(rep.n_windows)},
          {"kendall_ar1", detail::kendall_json(rep.kendall_ar1)},
          {"kendall_restoring_rate", detail::kendall_json(rep.kendall_restoring_rate)},
          {"kendall_variance", detail::kendall_json(rep.kendall_variance)},
          {"kendall_skewness", detail::kendall_json(rep.kendall_skewness)},
          {"global_bimodality_coeff", Json(detail::finite_or_zero(rep.global_bimodality_coeff))},
          {"global_mode_switch_rate", Json(detail::finite_or_zero(rep.global_mode_switch_rate))},
          {"flickering_detected", Json(rep.flickering_detected)},
          {"estimated_noise_sigma", Json(detail::finite_or_zero(rep.estimated_noise_sigma))},
          {"kramers_mean_escape_time", detail::finite_or_null(rep.kramers_mean_escape_time)},
      });
      if (ret_s) {
        ews_out.set("window_times", detail::vec_json(rep.window_times));
        ews_out.set("ar1_series", detail::vec_json(rep.ar1_series));
        ews_out.set("restoring_rate_series", detail::vec_json(rep.restoring_rate_series));
        ews_out.set("variance_series", detail::vec_json(rep.variance_series));
        ews_out.set("skewness_series", detail::vec_json(rep.skewness_series));
        ews_out.set("kurtosis_series", detail::vec_json(rep.kurtosis_series));
        ews_out.set("susceptibility_series", detail::vec_json(rep.susceptibility_series));
        ews_out.set("bimodality_series", detail::vec_json(rep.bimodality_series));
        ews_out.set("mode_switch_rate_series", detail::vec_json(rep.mode_switch_rate_series));
      }
      out.set("ews", std::move(ews_out));
    }

    return out;
  }

  // --------------------------------------------------------------------------
  // 6. simulate_spherical_geochem_climate (climate::geochem_sphere)
  // --------------------------------------------------------------------------
  if (op == "simulate_spherical_geochem_climate") {
    const std::string mode = detail::lower_copy(detail::json_string(p, "mode", "pde"));
    if (mode != "pde" && mode != "kinetics" && mode != "both") {
      throw std::invalid_argument(
          "science::climate_dynamics::simulate_spherical_geochem_climate: unknown mode '" + mode +
          "' (expected 'pde', 'kinetics', or 'both')");
    }

    auto run_kinetics = [&](const Json& ko) -> Json {
      climate::geochem_sphere::AtmosphericKineticsState y0;
      y0.co2_ppm = detail::json_double(ko, "co2_ppm", y0.co2_ppm);
      y0.ch4_ppb = detail::json_double(ko, "ch4_ppb", y0.ch4_ppb);
      y0.oh_1e6 = detail::json_double(ko, "oh_1e6", y0.oh_1e6);
      y0.h2o_gkg = detail::json_double(ko, "h2o_gkg", y0.h2o_gkg);
      y0.o3_du = detail::json_double(ko, "o3_du", y0.o3_du);
      y0.aerosol_od = detail::json_double(ko, "aerosol_od", y0.aerosol_od);

      climate::geochem_sphere::AtmosphericKineticsParams kp;
      kp.temperature_C = detail::json_double(ko, "temperature_C", kp.temperature_C);
      kp.co2_emissions_ppm_yr =
          detail::json_double(ko, "co2_emissions_ppm_yr", kp.co2_emissions_ppm_yr);
      kp.ch4_emissions_ppb_yr =
          detail::json_double(ko, "ch4_emissions_ppb_yr", kp.ch4_emissions_ppb_yr);
      kp.aerosol_source_yr = detail::json_double(ko, "aerosol_source_yr", kp.aerosol_source_yr);
      kp.nox_catalytic = detail::json_double(ko, "nox_catalytic", kp.nox_catalytic);
      kp.clox_catalytic = detail::json_double(ko, "clox_catalytic", kp.clox_catalytic);
      kp.relative_humidity = detail::json_double(ko, "relative_humidity", kp.relative_humidity);
      kp.oh_rate_scale = detail::json_double(ko, "oh_rate_scale", kp.oh_rate_scale);
      kp.permafrost_rate = detail::json_double(ko, "permafrost_rate", kp.permafrost_rate);
      kp.permafrost_T_thresh =
          detail::json_double(ko, "permafrost_T_thresh", kp.permafrost_T_thresh);
      kp.permafrost_active = detail::json_double(ko, "permafrost_active", kp.permafrost_active);
      kp.twomey_coeff = detail::json_double(ko, "twomey_coeff", kp.twomey_coeff);
      kp.cloud_fraction = detail::json_double(ko, "cloud_fraction", kp.cloud_fraction);
      kp.Q_solar = detail::json_double(ko, "Q_solar", kp.Q_solar);

      const double t_end = detail::json_double(ko, "t_end", 20.0);
      const double rtol = detail::json_double(ko, "rtol", 1e-5);
      const double atol = detail::json_double(ko, "atol", 1e-8);
      const bool ret_s = detail::json_bool(ko, "return_series", false);

      const auto rep =
          climate::geochem_sphere::solve_atmospheric_kinetics(y0, kp, t_end, rtol, atol);
      if (!rep.ok) {
        throw std::invalid_argument(
            "science::climate_dynamics::simulate_spherical_geochem_climate: ROS2 kinetics failed");
      }
      Json out = Json::object({
          {"ok", Json(rep.ok)},
          {"mode", Json("kinetics")},
          {"positivity_preserved", Json(rep.positivity_preserved)},
          {"terminal", detail::kinetics_state_json(rep.terminal)},
          {"stiffness_ratio", Json(detail::finite_or_zero(rep.stiffness_ratio))},
          {"ch4_lifetime_yr", Json(detail::finite_or_zero(rep.ch4_lifetime_yr))},
          {"clausius_clapeyron_h2o_eq",
           Json(detail::finite_or_zero(rep.clausius_clapeyron_h2o_eq))},
          {"twomey_albedo_shift", Json(detail::finite_or_zero(rep.twomey_albedo_shift))},
          {"df_co2", Json(detail::finite_or_zero(rep.df_co2))},
          {"df_ch4", Json(detail::finite_or_zero(rep.df_ch4))},
          {"df_aerosol_twomey", Json(detail::finite_or_zero(rep.df_aerosol_twomey))},
          {"df_total", Json(detail::finite_or_zero(rep.df_total))},
          {"accepted_steps", Json(rep.accepted_steps)},
          {"rejected_steps", Json(rep.rejected_steps)},
      });
      if (ret_s) {
        out.set("t", detail::vec_json(rep.t));
        Json st_arr = Json::array();
        for (const auto& s : rep.states) st_arr.push(detail::kinetics_state_json(s));
        out.set("states", std::move(st_arr));
      }
      return out;
    };

    auto run_pde = [&](const Json& po) -> Json {
      climate::geochem_sphere::SphericalClimateConfig cfg;
      cfg.n_lat = detail::json_int(po, "n_lat", cfg.n_lat);
      cfg.t_end_yr = detail::json_double(po, "t_end_yr", cfg.t_end_yr);
      cfg.dt_yr = detail::json_double(po, "dt_yr", cfg.dt_yr);
      cfg.Q0 = detail::json_double(po, "Q0", cfg.Q0);
      cfg.A = detail::json_double(po, "A", cfg.A);
      cfg.B = detail::json_double(po, "B", cfg.B);
      cfg.heat_capacity = detail::json_double(po, "heat_capacity", cfg.heat_capacity);
      cfg.D_thermal = detail::json_double(po, "D_thermal", cfg.D_thermal);
      cfg.D_tracer = detail::json_double(po, "D_tracer", cfg.D_tracer);
      cfg.alpha_ice = detail::json_double(po, "alpha_ice", cfg.alpha_ice);
      cfg.alpha_open = detail::json_double(po, "alpha_open", cfg.alpha_open);
      cfg.T_ice_center = detail::json_double(po, "T_ice_center", cfg.T_ice_center);
      cfg.T_ice_width = detail::json_double(po, "T_ice_width", cfg.T_ice_width);
      cfg.co2_init_ppm = detail::json_double(po, "co2_init_ppm", cfg.co2_init_ppm);
      cfg.co2_emissions_ppm_yr =
          detail::json_double(po, "co2_emissions_ppm_yr", cfg.co2_emissions_ppm_yr);
      cfg.ch4_init_ppb = detail::json_double(po, "ch4_init_ppb", cfg.ch4_init_ppb);
      cfg.ch4_emissions_ppb_yr =
          detail::json_double(po, "ch4_emissions_ppb_yr", cfg.ch4_emissions_ppb_yr);
      cfg.aerosol_source_yr = detail::json_double(po, "aerosol_source_yr", cfg.aerosol_source_yr);
      cfg.nox_catalytic = detail::json_double(po, "nox_catalytic", cfg.nox_catalytic);
      cfg.clox_catalytic = detail::json_double(po, "clox_catalytic", cfg.clox_catalytic);
      cfg.permafrost_coupling =
          detail::json_double(po, "permafrost_coupling", cfg.permafrost_coupling);
      cfg.compute_polar_amplification =
          detail::json_bool(po, "compute_polar_amplification", cfg.compute_polar_amplification);
      const bool ret_prof = detail::json_bool(po, "return_profiles", true);

      const auto rep = climate::geochem_sphere::simulate_spherical_geochem_climate(cfg);
      if (!rep.ok) {
        throw std::invalid_argument(
            "science::climate_dynamics::simulate_spherical_geochem_climate: invalid spherical PDE parameters");
      }
      Json out = Json::object({
          {"ok", Json(rep.ok)},
          {"mode", Json("pde")},
          {"n_lat", Json(static_cast<int>(rep.latitudes_deg.size()))},
          {"global_mean_T", Json(detail::finite_or_zero(rep.global_mean_T))},
          {"equator_T", Json(detail::finite_or_zero(rep.equator_T))},
          {"pole_T", Json(detail::finite_or_zero(rep.pole_T))},
          {"equator_to_pole_delta_T", Json(detail::finite_or_zero(rep.equator_to_pole_delta_T))},
          {"polar_amplification_factor",
           Json(detail::finite_or_zero(rep.polar_amplification_factor))},
          {"ice_edge_latitude_deg", Json(detail::finite_or_zero(rep.ice_edge_latitude_deg))},
          {"mass_conservation_residual",
           Json(detail::finite_or_zero(rep.mass_conservation_residual))},
          {"radiative_forcing_mean", Json(detail::finite_or_zero(rep.radiative_forcing_mean))},
          {"radiative_metric_shift", Json(detail::finite_or_zero(rep.radiative_metric_shift))},
      });
      if (ret_prof) {
        out.set("latitudes_deg", detail::vec_json(rep.latitudes_deg));
        out.set("T_profile", detail::vec_json(rep.T_profile));
        out.set("albedo_profile", detail::vec_json(rep.albedo_profile));
        out.set("co2_profile", detail::vec_json(rep.co2_profile));
        out.set("ch4_profile", detail::vec_json(rep.ch4_profile));
        out.set("h2o_profile", detail::vec_json(rep.h2o_profile));
        out.set("o3_profile", detail::vec_json(rep.o3_profile));
        out.set("aerosol_profile", detail::vec_json(rep.aerosol_profile));
      }
      return out;
    };

    if (mode == "kinetics") return run_kinetics(p);
    if (mode == "pde") return run_pde(p);
    const Json& ko = (p.has("kinetics") && p["kinetics"].is_object()) ? p["kinetics"] : p;
    const Json& po = (p.has("pde") && p["pde"].is_object()) ? p["pde"] : p;
    return Json::object({
        {"ok", Json(true)},
        {"mode", Json("both")},
        {"kinetics", run_kinetics(ko)},
        {"pde", run_pde(po)},
    });
  }

  // --------------------------------------------------------------------------
  // 7. analyze_spherical_turing_patterns (climate::geochem_sphere)
  // --------------------------------------------------------------------------
  if (op == "analyze_spherical_turing_patterns") {
    climate::geochem_sphere::SphericalTuringConfig cfg;
    const std::string preset_s =
        detail::lower_copy(detail::json_string(p, "preset", "schnakenberg"));
    if (preset_s == "schnakenberg") {
      cfg.preset = climate::geochem_sphere::TuringKineticsPreset::schnakenberg;
    } else if (preset_s == "gray_scott") {
      cfg.preset = climate::geochem_sphere::TuringKineticsPreset::gray_scott;
    } else if (preset_s == "cloud_aerosol_humidity" || preset_s == "cah") {
      cfg.preset = climate::geochem_sphere::TuringKineticsPreset::cloud_aerosol_humidity;
    } else if (preset_s == "custom") {
      cfg.preset = climate::geochem_sphere::TuringKineticsPreset::custom;
    } else {
      throw std::invalid_argument(
          "science::climate_dynamics::analyze_spherical_turing_patterns: unknown preset '" +
          preset_s + "'");
    }

    cfg.radius = detail::json_double(p, "radius", cfg.radius);
    cfg.l_max = detail::json_int(p, "l_max", cfg.l_max);
    cfg.param_a = detail::json_double(p, "param_a", cfg.param_a);
    cfg.param_b = detail::json_double(p, "param_b", cfg.param_b);
    cfg.D_u = detail::json_double(p, "D_u", cfg.D_u);
    cfg.D_v = detail::json_double(p, "D_v", cfg.D_v);
    if (const Json* jj = p.find("custom_J"); jj && !jj->is_null()) {
      cfg.custom_J = detail::parse_double_matrix(*jj, "custom_J");
    }
    if (const Json* dj = p.find("custom_D"); dj && !dj->is_null()) {
      cfg.custom_D = detail::parse_double_vec(*dj, "custom_D");
    }

    const auto rep = climate::geochem_sphere::analyze_spherical_turing_patterns(cfg);
    if (!rep.ok) {
      throw std::invalid_argument(
          "science::climate_dynamics::analyze_spherical_turing_patterns: invalid Turing parameters");
    }
    return Json::object({
        {"ok", Json(rep.ok)},
        {"preset", Json(preset_s)},
        {"homogeneous_stable", Json(rep.homogeneous_stable)},
        {"has_turing_instability", Json(rep.has_turing_instability)},
        {"jacobian_J", detail::matrix_json(rep.jacobian_J)},
        {"diffusivities_D", detail::vec_json(rep.diffusivities_D)},
        {"dispersion_growth", detail::vec_json(rep.dispersion_growth)},
        {"l_min", Json(rep.l_min)},
        {"l_max_unstable", Json(rep.l_max_unstable)},
        {"l_star", Json(rep.l_star)},
        {"max_growth_rate", Json(detail::finite_or_zero(rep.max_growth_rate))},
        {"k_sq_min_flat", Json(detail::finite_or_zero(rep.k_sq_min_flat))},
        {"k_sq_max_flat", Json(detail::finite_or_zero(rep.k_sq_max_flat))},
        {"k_sq_star_flat", Json(detail::finite_or_zero(rep.k_sq_star_flat))},
        {"max_growth_rate_flat", Json(detail::finite_or_zero(rep.max_growth_rate_flat))},
        {"R_crit", detail::finite_or_null(rep.R_crit)},
        {"eigenvalue_curvature_shift",
         Json(detail::finite_or_zero(rep.eigenvalue_curvature_shift))},
        {"wavenumber_curvature_shift",
         Json(detail::finite_or_zero(rep.wavenumber_curvature_shift))},
        {"growth_rate_curvature_shift",
         Json(detail::finite_or_zero(rep.growth_rate_curvature_shift))},
    });
  }

  // --------------------------------------------------------------------------
  // 8. simulate_multiscale_climate_memory (climate::memory_lag)
  // --------------------------------------------------------------------------
  if (op == "simulate_multiscale_climate_memory") {
    climate::memory_lag::MultiscaleClimateParams cfg;
    cfg.C_m = detail::json_double(p, "C_m", cfg.C_m);
    cfg.C_d = detail::json_double(p, "C_d", cfg.C_d);
    cfg.lambda = detail::json_double(p, "lambda", cfg.lambda);
    cfg.gamma = detail::json_double(p, "gamma", cfg.gamma);
    cfg.efficacy = detail::json_double(p, "efficacy", cfg.efficacy);
    cfg.tau_ice_yr = detail::json_double(p, "tau_ice_yr", cfg.tau_ice_yr);
    cfg.beta_ice = detail::json_double(p, "beta_ice", cfg.beta_ice);
    cfg.alpha_ice = detail::json_double(p, "alpha_ice", cfg.alpha_ice);
    cfg.co2_pi_ppm = detail::json_double(p, "co2_pi_ppm", cfg.co2_pi_ppm);
    cfg.gtc_per_ppm = detail::json_double(p, "gtc_per_ppm", cfg.gtc_per_ppm);
    cfg.F_2x = detail::json_double(p, "F_2x", cfg.F_2x);
    cfg.emission_rate_gtc_yr =
        detail::json_double(p, "emission_rate_gtc_yr", cfg.emission_rate_gtc_yr);
    cfg.emission_duration_yr =
        detail::json_double(p, "emission_duration_yr", cfg.emission_duration_yr);
    cfg.post_cessation_yr = detail::json_double(p, "post_cessation_yr", cfg.post_cessation_yr);
    cfg.dt_yr = detail::json_double(p, "dt_yr", cfg.dt_yr);

    if (const Json* ja = p.find("joos_a"); ja && !ja->is_null()) {
      const auto v = detail::parse_double_vec(*ja, "joos_a");
      if (v.size() != 4) {
        throw std::invalid_argument(
            "science::climate_dynamics::simulate_multiscale_climate_memory: joos_a must have length 4");
      }
      for (std::size_t i = 0; i < 4; ++i) cfg.joos_a[i] = v[i];
    }
    if (const Json* jt = p.find("joos_tau_yr"); jt && !jt->is_null()) {
      const auto v = detail::parse_double_vec(*jt, "joos_tau_yr");
      if (v.size() != 3) {
        throw std::invalid_argument(
            "science::climate_dynamics::simulate_multiscale_climate_memory: joos_tau_yr must have length 3");
      }
      for (std::size_t i = 0; i < 3; ++i) {
        if (v[i] <= 0.0) {
          throw std::invalid_argument(
              "science::climate_dynamics::simulate_multiscale_climate_memory: joos_tau_yr entries must be > 0");
        }
        cfg.joos_tau_yr[i] = v[i];
      }
    }

    const bool return_series = detail::json_bool(p, "return_series", false);
    const auto rep = climate::memory_lag::simulate_multiscale_climate_memory(cfg);
    if (!rep.ok) {
      throw std::invalid_argument(
          "science::climate_dynamics::simulate_multiscale_climate_memory: invalid multiscale climate memory parameters");
    }

    Json out = Json::object({
        {"ok", Json(rep.ok)},
        {"ecs_K", Json(detail::finite_or_zero(rep.ecs_K))},
        {"ess_K", Json(detail::finite_or_zero(rep.ess_K))},
        {"tcr_K", Json(detail::finite_or_zero(rep.tcr_K))},
        {"rwf", Json(detail::finite_or_zero(rep.rwf))},
        {"tau_fast_yr", Json(detail::finite_or_zero(rep.tau_fast_yr))},
        {"tau_slow_yr", Json(detail::finite_or_zero(rep.tau_slow_yr))},
        {"tau_eff_analytic_yr", Json(detail::finite_or_zero(rep.tau_eff_analytic_yr))},
        {"tau_eff_step_integral_yr", Json(detail::finite_or_zero(rep.tau_eff_step_integral_yr))},
        {"cumulative_emissions_gtc", Json(detail::finite_or_zero(rep.cumulative_emissions_gtc))},
        {"co2_at_cessation_ppm", Json(detail::finite_or_zero(rep.co2_at_cessation_ppm))},
        {"T_at_cessation_K", Json(detail::finite_or_zero(rep.T_at_cessation_K))},
        {"zec_50yr_K", Json(detail::finite_or_zero(rep.zec_50yr_K))},
        {"zec_100yr_K", Json(detail::finite_or_zero(rep.zec_100yr_K))},
        {"committed_warming_const_conc_K",
         Json(detail::finite_or_zero(rep.committed_warming_const_conc_K))},
        {"tcre_K_per_1000gtc", Json(detail::finite_or_zero(rep.tcre_K_per_1000gtc))},
        {"n_points", Json(static_cast<int>(rep.t_yr.size()))},
    });
    if (return_series) {
      out.set("t_yr", detail::vec_json(rep.t_yr));
      out.set("co2_ppm", detail::vec_json(rep.co2_ppm));
      out.set("forcing_Wm2", detail::vec_json(rep.forcing_Wm2));
      out.set("T_m_K", detail::vec_json(rep.T_m_K));
      out.set("T_d_K", detail::vec_json(rep.T_d_K));
      out.set("ice_anomaly", detail::vec_json(rep.ice_anomaly));
      out.set("T_eq_instant_K", detail::vec_json(rep.T_eq_instant_K));
    }
    return out;
  }

  // --------------------------------------------------------------------------
  // 9. analyze_climate_masking_and_dde (climate::memory_lag)
  // --------------------------------------------------------------------------
  if (op == "analyze_climate_masking_and_dde") {
    const std::string mode = detail::lower_copy(detail::json_string(p, "mode", "all"));
    if (mode != "all" && mode != "masking" && mode != "enso_dde" && mode != "delayed_ebm") {
      throw std::invalid_argument(
          "science::climate_dynamics::analyze_climate_masking_and_dde: unknown mode '" + mode +
          "' (expected 'all', 'masking', 'enso_dde', or 'delayed_ebm')");
    }
    const bool ret_s = detail::json_bool(p, "return_series", false);

    auto run_masking = [&](const Json& mo) -> Json {
      climate::memory_lag::ClimateMaskingConfig cfg;
      cfg.Q = detail::json_double(mo, "Q", cfg.Q);
      cfg.A = detail::json_double(mo, "A", cfg.A);
      cfg.B = detail::json_double(mo, "B", cfg.B);
      cfg.heat_capacity = detail::json_double(mo, "heat_capacity", cfg.heat_capacity);
      cfg.alpha_ice = detail::json_double(mo, "alpha_ice", cfg.alpha_ice);
      cfg.alpha_open = detail::json_double(mo, "alpha_open", cfg.alpha_open);
      cfg.T_albedo_center = detail::json_double(mo, "T_albedo_center", cfg.T_albedo_center);
      cfg.T_albedo_width = detail::json_double(mo, "T_albedo_width", cfg.T_albedo_width);
      cfg.F_start_Wm2 = detail::json_double(mo, "F_start_Wm2", cfg.F_start_Wm2);
      cfg.ramp_rate_Wm2_yr = detail::json_double(mo, "ramp_rate_Wm2_yr", cfg.ramp_rate_Wm2_yr);
      cfg.duration_yr = detail::json_double(mo, "duration_yr", cfg.duration_yr);
      cfg.dt_yr = detail::json_double(mo, "dt_yr", cfg.dt_yr);
      cfg.reversal_rate_Wm2_yr =
          detail::json_double(mo, "reversal_rate_Wm2_yr", cfg.reversal_rate_Wm2_yr);
      cfg.F_safe_Wm2 = detail::json_double(mo, "F_safe_Wm2", cfg.F_safe_Wm2);
      cfg.run_mori_zwanzig = detail::json_bool(mo, "run_mori_zwanzig", cfg.run_mori_zwanzig);
      cfg.mz_dt = detail::json_double(mo, "mz_dt", cfg.mz_dt);
      cfg.mz_n_samples = detail::json_int(mo, "mz_n_samples", cfg.mz_n_samples);
      cfg.mz_max_lag = detail::json_int(mo, "mz_max_lag", cfg.mz_max_lag);
      cfg.mz_seed = detail::json_u64(mo, "mz_seed", cfg.mz_seed);

      std::vector<double> obs_T, obs_F;
      if (const Json* tj = mo.find("observed_T_series"); tj && !tj->is_null()) {
        obs_T = detail::parse_double_vec(*tj, "observed_T_series");
      }
      if (const Json* fj = mo.find("observed_F_series"); fj && !fj->is_null()) {
        obs_F = detail::parse_double_vec(*fj, "observed_F_series");
      }

      const auto rep = climate::memory_lag::analyze_climate_masking_and_dde(cfg, obs_T, obs_F);
      if (!rep.ok) {
        throw std::invalid_argument(
            "science::climate_dynamics::analyze_climate_masking_and_dde: invalid masking parameters");
      }

      Json m_out = Json::object({
          {"ok", Json(rep.ok)},
          {"F_fold_Wm2", Json(detail::finite_or_zero(rep.F_fold_Wm2))},
          {"T_fold_C", Json(detail::finite_or_zero(rep.T_fold_C))},
          {"cooling_toward_warm_fold", Json(rep.cooling_toward_warm_fold)},
          {"final_F_Wm2", Json(detail::finite_or_zero(rep.final_F_Wm2))},
          {"final_T_C", Json(detail::finite_or_zero(rep.final_T_C))},
          {"final_T_eq_C", Json(detail::finite_or_zero(rep.final_T_eq_C))},
          {"thermal_inertia_lag_K", Json(detail::finite_or_zero(rep.thermal_inertia_lag_K))},
          {"max_abs_thermal_lag_K", Json(detail::finite_or_zero(rep.max_abs_thermal_lag_K))},
          {"crossed_equilibrium_fold", Json(rep.crossed_equilibrium_fold)},
          {"committed_tipping_flag", Json(rep.committed_tipping_flag)},
          {"overshoot_past_fold_Wm2", Json(detail::finite_or_zero(rep.overshoot_past_fold_Wm2))},
          {"overshoot_debt_K", Json(detail::finite_or_zero(rep.overshoot_debt_K))},
          {"ews_masking_index", Json(detail::finite_or_zero(rep.ews_masking_index))},
          {"peak_ews_masking_index", Json(detail::finite_or_zero(rep.peak_ews_masking_index))},
          {"safe_reversal_window_yr", detail::finite_or_null(rep.safe_reversal_window_yr)},
      });
      if (cfg.run_mori_zwanzig) {
        m_out.set("linear_mz", detail::linear_mz_json(rep.linear_mz));
        m_out.set("empirical_mz", detail::empirical_mz_json(rep.empirical_mz, false));
      }
      if (ret_s) {
        m_out.set("t_yr", detail::vec_json(rep.t_yr));
        m_out.set("F_series", detail::vec_json(rep.F_series));
        m_out.set("T_series", detail::vec_json(rep.T_series));
        m_out.set("T_eq_series", detail::vec_json(rep.T_eq_series));
        m_out.set("lag_series", detail::vec_json(rep.lag_series));
        m_out.set("masking_series", detail::vec_json(rep.masking_series));
      }
      return m_out;
    };

    auto run_enso = [&](const Json& eo) -> Json {
      climate::memory_lag::EnsoDelayedOscillatorConfig cfg;
      cfg.a = detail::json_double(eo, "a", cfg.a);
      cfg.b = detail::json_double(eo, "b", cfg.b);
      cfg.c = detail::json_double(eo, "c", cfg.c);
      cfg.tau = detail::json_double(eo, "tau", cfg.tau);
      cfg.h0 = detail::json_double(eo, "h0", cfg.h0);
      cfg.t_end = detail::json_double(eo, "t_end", cfg.t_end);
      cfg.dt = detail::json_double(eo, "dt", cfg.dt);
      const auto rep = climate::memory_lag::simulate_delayed_climate_feedback(cfg);
      if (!rep.ok) {
        throw std::invalid_argument(
            "science::climate_dynamics::analyze_climate_masking_and_dde: invalid ENSO DDE parameters");
      }
      return detail::delayed_feedback_json(rep, ret_s);
    };

    auto run_delayed_ebm = [&](const Json& do_obj) -> Json {
      climate::memory_lag::DelayedClimateEbmConfig cfg;
      cfg.Q = detail::json_double(do_obj, "Q", cfg.Q);
      cfg.A = detail::json_double(do_obj, "A", cfg.A);
      cfg.B = detail::json_double(do_obj, "B", cfg.B);
      cfg.heat_capacity = detail::json_double(do_obj, "heat_capacity", cfg.heat_capacity);
      cfg.alpha_ice = detail::json_double(do_obj, "alpha_ice", cfg.alpha_ice);
      cfg.alpha_open = detail::json_double(do_obj, "alpha_open", cfg.alpha_open);
      cfg.T_albedo_center = detail::json_double(do_obj, "T_albedo_center", cfg.T_albedo_center);
      cfg.T_albedo_width = detail::json_double(do_obj, "T_albedo_width", cfg.T_albedo_width);
      cfg.tau_ice_yr = detail::json_double(do_obj, "tau_ice_yr", cfg.tau_ice_yr);
      cfg.tau_permafrost_yr =
          detail::json_double(do_obj, "tau_permafrost_yr", cfg.tau_permafrost_yr);
      cfg.permafrost_gain = detail::json_double(do_obj, "permafrost_gain", cfg.permafrost_gain);
      cfg.permafrost_T0 = detail::json_double(do_obj, "permafrost_T0", cfg.permafrost_T0);
      cfg.df_ext = detail::json_double(do_obj, "df_ext", cfg.df_ext);
      cfg.T0 = detail::json_double(do_obj, "T0", cfg.T0);
      cfg.t_end_yr = detail::json_double(do_obj, "t_end_yr", cfg.t_end_yr);
      cfg.dt_yr = detail::json_double(do_obj, "dt_yr", cfg.dt_yr);
      const auto rep = climate::memory_lag::simulate_delayed_climate_feedback(cfg);
      if (!rep.ok) {
        throw std::invalid_argument(
            "science::climate_dynamics::analyze_climate_masking_and_dde: invalid delayed EBM parameters");
      }
      return detail::delayed_feedback_json(rep, ret_s);
    };

    if (mode == "masking") return run_masking(p);
    if (mode == "enso_dde") return run_enso(p);
    if (mode == "delayed_ebm") return run_delayed_ebm(p);

    const Json& mo = (p.has("masking") && p["masking"].is_object()) ? p["masking"] : p;
    const Json& eo = (p.has("enso_dde") && p["enso_dde"].is_object()) ? p["enso_dde"] : Json::object();
    const Json& de =
        (p.has("delayed_ebm") && p["delayed_ebm"].is_object()) ? p["delayed_ebm"] : Json::object();
    return Json::object({
        {"ok", Json(true)},
        {"mode", Json("all")},
        {"masking", run_masking(mo)},
        {"enso_dde", run_enso(eo)},
        {"delayed_ebm", run_delayed_ebm(de)},
    });
  }

  // --------------------------------------------------------------------------
  // 10. analyze_field_spatial_rg (climate::renormalization: 2D spatial + LRG)
  // --------------------------------------------------------------------------
  if (op == "analyze_field_spatial_rg") {
    std::string mode = detail::lower_copy(detail::json_string(p, "mode", ""));
    if (mode.empty()) {
      if (p.has("grid") && p.has("anomaly_series")) mode = "both";
      else if (p.has("anomaly_series")) mode = "network";
      else mode = "spatial";
    }
    if (mode != "spatial" && mode != "network" && mode != "both") {
      throw std::invalid_argument(
          "science::climate_dynamics::analyze_field_spatial_rg: unknown mode '" + mode +
          "' (expected 'spatial', 'network', or 'both')");
    }

    auto run_spatial = [&](const Json& so) -> Json {
      const Json* gj = so.find("grid");
      if (!gj || gj->is_null()) {
        throw std::invalid_argument(
            "science::climate_dynamics::analyze_field_spatial_rg: spatial mode requires 2D 'grid'");
      }
      const auto grid = detail::parse_double_matrix(*gj, "grid");
      if (grid.empty() || grid[0].empty()) {
        throw std::invalid_argument(
            "science::climate_dynamics::analyze_field_spatial_rg: 'grid' must be non-empty 2D");
      }
      std::vector<double> lat_deg;
      if (const Json* lj = so.find("lat_deg"); lj && !lj->is_null()) {
        lat_deg = detail::parse_double_vec(*lj, "lat_deg");
        if (lat_deg.size() != grid.size()) {
          throw std::invalid_argument(
              "science::climate_dynamics::analyze_field_spatial_rg: lat_deg length must equal n_lat");
        }
      }
      std::vector<int> block_sizes;
      if (const Json* bj = so.find("block_sizes"); bj && !bj->is_null()) {
        block_sizes = detail::parse_int_vec(*bj, "block_sizes");
        for (int b : block_sizes) {
          if (b < 1) {
            throw std::invalid_argument(
                "science::climate_dynamics::analyze_field_spatial_rg: block_sizes must be >= 1");
          }
        }
      }
      climate::renormalization::SpatialRGOptions opts;
      opts.periodic_lon = detail::json_bool(so, "periodic_lon", opts.periodic_lon);
      opts.max_corr_lag = detail::json_int(so, "max_corr_lag", opts.max_corr_lag);
      opts.marginal_tol = detail::json_double(so, "marginal_tol", opts.marginal_tol);
      if (opts.marginal_tol < 0.0 || opts.max_corr_lag < 0) {
        throw std::invalid_argument(
            "science::climate_dynamics::analyze_field_spatial_rg: marginal_tol and max_corr_lag must be >= 0");
      }

      const auto rep =
          climate::renormalization::analyze_field_spatial_rg(grid, lat_deg, block_sizes, opts);
      Json scales_arr = Json::array();
      for (const auto& sp : rep.scales) {
        scales_arr.push(Json::object({
            {"block_size", Json(sp.block_size)},
            {"n_blocks_lat", Json(sp.n_blocks_lat)},
            {"n_blocks_lon", Json(sp.n_blocks_lon)},
            {"log_scale", Json(detail::finite_or_zero(sp.log_scale))},
            {"area_weighted_mean", Json(detail::finite_or_zero(sp.area_weighted_mean))},
            {"coarse_variance", Json(detail::finite_or_zero(sp.coarse_variance))},
            {"susceptibility", Json(detail::finite_or_zero(sp.susceptibility))},
            {"nearest_neighbor_corr", Json(detail::finite_or_zero(sp.nearest_neighbor_corr))},
            {"effective_coupling_K", Json(detail::finite_or_zero(sp.effective_coupling_K))},
            {"coherence_gain", Json(detail::finite_or_zero(sp.coherence_gain))},
            {"c_effective_dof", Json(detail::finite_or_zero(sp.c_effective_dof))},
            {"info_loss_kl", Json(detail::finite_or_zero(sp.info_loss_kl))},
        }));
      }
      return Json::object({
          {"ok", Json(true)},
          {"mode", Json("spatial")},
          {"n_lat", Json(rep.n_lat)},
          {"n_lon", Json(rep.n_lon)},
          {"used_latitude_weights", Json(rep.used_latitude_weights)},
          {"global_mean", Json(detail::finite_or_zero(rep.global_mean))},
          {"global_variance", Json(detail::finite_or_zero(rep.global_variance))},
          {"max_mean_conservation_error",
           Json(detail::finite_or_zero(rep.max_mean_conservation_error))},
          {"variance_scaling_exponent_zeta",
           Json(detail::finite_or_zero(rep.variance_scaling_exponent_zeta))},
          {"susceptibility_growth_exponent",
           Json(detail::finite_or_zero(rep.susceptibility_growth_exponent))},
          {"correlation_length_xi", Json(detail::finite_or_zero(rep.correlation_length_xi))},
          {"system_length_L", Json(detail::finite_or_zero(rep.system_length_L))},
          {"critical_opalescence_ratio",
           Json(detail::finite_or_zero(rep.critical_opalescence_ratio))},
          {"susceptibility_ratio_max_to_base",
           Json(detail::finite_or_zero(rep.susceptibility_ratio_max_to_base))},
          {"dpi_monotone_ok", Json(rep.dpi_monotone_ok)},
          {"radial_lags", detail::vec_json(rep.radial_lags)},
          {"radial_correlation", detail::vec_json(rep.radial_correlation)},
          {"scales", std::move(scales_arr)},
          {"discrete_beta_K", detail::vec_json(rep.discrete_beta_K)},
          {"empirical_rg_flow", detail::empirical_rg_json(rep.empirical_rg_flow)},
          {"coarse_graining_loss",
           Json::object({
               {"micro_entropy", Json(detail::finite_or_zero(rep.coarse_graining_loss.micro_entropy))},
               {"macro_entropy", Json(detail::finite_or_zero(rep.coarse_graining_loss.macro_entropy))},
               {"information_loss_kl",
                Json(detail::finite_or_zero(rep.coarse_graining_loss.information_loss_kl))},
               {"dpi_monotone_ok", Json(rep.coarse_graining_loss.dpi_monotone_ok)},
               {"effective_degrees_of_freedom_c",
                Json(detail::finite_or_zero(rep.coarse_graining_loss.effective_degrees_of_freedom_c))},
               {"c_curve_by_scale", detail::vec_json(rep.coarse_graining_loss.c_curve_by_scale)},
               {"info_loss_curve", detail::vec_json(rep.coarse_graining_loss.info_loss_curve)},
           })},
      });
    };

    auto run_network = [&](const Json& no) -> Json {
      const Json* aj = no.find("anomaly_series");
      if (!aj || aj->is_null()) {
        throw std::invalid_argument(
            "science::climate_dynamics::analyze_field_spatial_rg: network mode requires 2D 'anomaly_series'");
      }
      const auto series = detail::parse_double_matrix(*aj, "anomaly_series");
      if (series.size() < 2) {
        throw std::invalid_argument(
            "science::climate_dynamics::analyze_field_spatial_rg: anomaly_series needs >= 2 nodes");
      }
      climate::renormalization::ClimateNetworkLRGOptions opts;
      opts.corr_threshold = detail::json_double(no, "corr_threshold", opts.corr_threshold);
      opts.soft_power = detail::json_double(no, "soft_power", opts.soft_power);
      opts.use_absolute_corr = detail::json_bool(no, "use_absolute_corr", opts.use_absolute_corr);
      opts.lrg_options.cluster_quantile =
          detail::json_double(no, "cluster_quantile", opts.lrg_options.cluster_quantile);
      opts.lrg_options.target_supernodes =
          detail::json_int(no, "target_supernodes", opts.lrg_options.target_supernodes);
      if (const Json* tg = no.find("tau_grid"); tg && !tg->is_null()) {
        opts.lrg_options.tau_grid = detail::parse_double_vec(*tg, "tau_grid");
      }
      if (opts.corr_threshold < 0.0 || opts.corr_threshold > 1.0 || opts.soft_power <= 0.0) {
        throw std::invalid_argument(
            "science::climate_dynamics::analyze_field_spatial_rg: invalid network LRG options");
      }
      const bool ret_mat = detail::json_bool(no, "return_matrices", false);

      const auto rep = climate::renormalization::analyze_climate_network_lrg(series, opts);
      Json lrg_flow = Json::array();
      for (const auto& pt : rep.lrg_report.flow) {
        lrg_flow.push(Json::object({
            {"tau", Json(detail::finite_or_zero(pt.tau))},
            {"spectral_entropy", Json(detail::finite_or_zero(pt.spectral_entropy))},
            {"specific_heat", Json(detail::finite_or_zero(pt.specific_heat))},
            {"effective_rank", Json(detail::finite_or_zero(pt.effective_rank))},
            {"n_metanodes", Json(pt.n_metanodes)},
            {"fiedler_lambda2", Json(detail::finite_or_zero(pt.fiedler_lambda2))},
        }));
      }
      Json out = Json::object({
          {"ok", Json(true)},
          {"mode", Json("network")},
          {"n_nodes", Json(rep.n_nodes)},
          {"n_time", Json(rep.n_time)},
          {"mean_positive_correlation", Json(detail::finite_or_zero(rep.mean_positive_correlation))},
          {"network_density", Json(detail::finite_or_zero(rep.network_density))},
          {"characteristic_tau", Json(detail::finite_or_zero(rep.characteristic_tau))},
          {"max_specific_heat", Json(detail::finite_or_zero(rep.max_specific_heat))},
          {"scale_invariance_index", Json(detail::finite_or_zero(rep.scale_invariance_index))},
          {"semigroup_composition_error",
           Json(detail::finite_or_zero(rep.semigroup_composition_error))},
          {"lrg_effective_rank_at_tau_star",
           Json(detail::finite_or_zero(rep.lrg_effective_rank_at_tau_star))},
          {"correlation_effective_rank",
           Json(detail::finite_or_zero(rep.correlation_effective_rank))},
          {"rank_collapse_indicator", Json(detail::finite_or_zero(rep.rank_collapse_indicator))},
          {"lrg_entropy_collapse_at_tau_star",
           Json(detail::finite_or_zero(rep.lrg_entropy_collapse_at_tau_star))},
          {"n_super_regions", Json(rep.n_super_regions)},
          {"super_region_labels", detail::int_vec_json(rep.super_region_labels)},
          {"specific_heat_peaks_tau", detail::vec_json(rep.specific_heat_peaks_tau)},
          {"specific_heat_peaks_value", detail::vec_json(rep.specific_heat_peaks_value)},
          {"lrg_flow", std::move(lrg_flow)},
      });
      if (ret_mat) {
        out.set("correlation_matrix", detail::matrix_json(rep.correlation_matrix));
        out.set("adjacency_matrix", detail::matrix_json(rep.adjacency_matrix));
      }
      return out;
    };

    if (mode == "spatial") return run_spatial(p);
    if (mode == "network") return run_network(p);
    return Json::object({
        {"ok", Json(true)},
        {"mode", Json("both")},
        {"spatial", run_spatial(p)},
        {"network", run_network(p)},
    });
  }

  // --------------------------------------------------------------------------
  // 11. analyze_spectral_climate_rg (climate::renormalization)
  // --------------------------------------------------------------------------
  if (op == "analyze_spectral_climate_rg") {
    climate::renormalization::SpectralClimateRGParams cfg;
    cfg.dimension = detail::json_double(p, "dimension", cfg.dimension);
    cfg.D0 = detail::json_double(p, "D0", cfg.D0);
    cfg.r0 = detail::json_double(p, "r0", cfg.r0);
    cfg.u0 = detail::json_double(p, "u0", cfg.u0);
    cfg.sigma = detail::json_double(p, "sigma", cfg.sigma);
    cfg.lambda_uv = detail::json_double(p, "lambda_uv", cfg.lambda_uv);
    cfg.l_max = detail::json_double(p, "l_max", cfg.l_max);
    cfg.n_steps = detail::json_int(p, "n_steps", cfg.n_steps);
    cfg.albedo_ice = detail::json_double(p, "albedo_ice", cfg.albedo_ice);
    cfg.albedo_open = detail::json_double(p, "albedo_open", cfg.albedo_open);
    cfg.albedo_center_T = detail::json_double(p, "albedo_center_T", cfg.albedo_center_T);
    cfg.albedo_width = detail::json_double(p, "albedo_width", cfg.albedo_width);
    cfg.mean_temperature = detail::json_double(p, "mean_temperature", cfg.mean_temperature);
    cfg.marginal_tol = detail::json_double(p, "marginal_tol", cfg.marginal_tol);

    if (cfg.dimension < 1.0 || cfg.dimension > 6.0 || cfg.D0 <= 0.0 || cfg.u0 < 0.0 ||
        cfg.sigma < 0.0 || cfg.lambda_uv <= 0.0 || cfg.l_max <= 0.0 || cfg.n_steps < 4 ||
        cfg.albedo_width <= 0.0 || cfg.marginal_tol < 0.0) {
      throw std::invalid_argument(
          "science::climate_dynamics::analyze_spectral_climate_rg: invalid spectral RG parameters");
    }

    const bool ret_flow = detail::json_bool(p, "return_flow", true);
    const auto rep = climate::renormalization::analyze_spectral_climate_rg(cfg);

    Json ops_arr = Json::array();
    for (const auto& op_item : rep.operators) {
      ops_arr.push(Json::object({
          {"name", Json(op_item.name)},
          {"eigenvalue", Json(detail::finite_or_zero(op_item.eigenvalue))},
          {"classification", Json(detail::coupling_class_str(op_item.classification))},
      }));
    }

    Json out = Json::object({
        {"ok", Json(true)},
        {"dimension", Json(detail::finite_or_zero(rep.dimension))},
        {"epsilon", Json(detail::finite_or_zero(rep.epsilon))},
        {"phase_space_Kd", Json(detail::finite_or_zero(rep.phase_space_Kd))},
        {"critical_bare_r_c", Json(detail::finite_or_zero(rep.critical_bare_r_c))},
        {"distance_to_criticality", Json(detail::finite_or_zero(rep.distance_to_criticality))},
        {"potential_flattening_factor",
         Json(detail::finite_or_zero(rep.potential_flattening_factor))},
        {"diffusivity_enhancement_ratio",
         Json(detail::finite_or_zero(rep.diffusivity_enhancement_ratio))},
        {"initial_albedo", Json(detail::finite_or_zero(rep.initial_albedo))},
        {"final_albedo", Json(detail::finite_or_zero(rep.final_albedo))},
        {"y_t", Json(detail::finite_or_zero(rep.y_t))},
        {"y_h", Json(detail::finite_or_zero(rep.y_h))},
        {"y_g", Json(detail::finite_or_zero(rep.y_g))},
        {"omega", Json(detail::finite_or_zero(rep.omega))},
        {"nu", Json(detail::finite_or_zero(rep.nu))},
        {"beta", Json(detail::finite_or_zero(rep.beta))},
        {"gamma", Json(detail::finite_or_zero(rep.gamma))},
        {"eta_crit", Json(detail::finite_or_zero(rep.eta_crit))},
        {"alpha_crit", Json(detail::finite_or_zero(rep.alpha_crit))},
        {"rushbrooke_residual", Json(detail::finite_or_zero(rep.rushbrooke_residual))},
        {"fisher_residual", Json(detail::finite_or_zero(rep.fisher_residual))},
        {"is_wilson_fisher_regime", Json(rep.is_wilson_fisher_regime)},
        {"operators", std::move(ops_arr)},
        {"fixed_point_report", detail::fixed_point_json(rep.fixed_point_report)},
        {"wilson_fisher_cross_check", detail::fixed_point_json(rep.wilson_fisher_cross_check)},
        {"wf_cross_check_eps", Json(detail::finite_or_zero(rep.wf_cross_check_eps))},
        {"wf_g_star_diff", Json(detail::finite_or_zero(rep.wf_g_star_diff))},
        {"wf_omega_diff", Json(detail::finite_or_zero(rep.wf_omega_diff))},
    });
    if (ret_flow) {
      Json fl = Json::array();
      for (const auto& pt : rep.flow) {
        fl.push(Json::object({
            {"ell", Json(detail::finite_or_zero(pt.ell))},
            {"scale_b", Json(detail::finite_or_zero(pt.scale_b))},
            {"cutoff_lambda", Json(detail::finite_or_zero(pt.cutoff_lambda))},
            {"D_eff", Json(detail::finite_or_zero(pt.D_eff))},
            {"r_eff", Json(detail::finite_or_zero(pt.r_eff))},
            {"u_eff", Json(detail::finite_or_zero(pt.u_eff))},
            {"alpha_eff", Json(detail::finite_or_zero(pt.alpha_eff))},
            {"r_dimless", Json(detail::finite_or_zero(pt.r_dimless))},
            {"g_dimless", Json(detail::finite_or_zero(pt.g_dimless))},
            {"subgrid_variance", Json(detail::finite_or_zero(pt.subgrid_variance))},
            {"potential_curvature_ratio",
             Json(detail::finite_or_zero(pt.potential_curvature_ratio))},
        }));
      }
      out.set("flow", std::move(fl));
    }
    return out;
  }

  // --------------------------------------------------------------------------
  // 12. evaluate_predictability_and_subgrid (climate::predictability)
  // --------------------------------------------------------------------------
  if (op == "evaluate_predictability_and_subgrid") {
    const std::string mode = detail::lower_copy(detail::json_string(p, "mode", "ensemble_skill"));

    if (mode == "brier_murphy") {
      const Json* pj = p.find("probs");
      const Json* oj = p.find("outcomes");
      if (!pj || pj->is_null() || !oj || oj->is_null()) {
        throw std::invalid_argument(
            "science::climate_dynamics::evaluate_predictability_and_subgrid: brier_murphy requires 'probs' and 'outcomes'");
      }
      const auto probs = detail::parse_double_vec(*pj, "probs");
      const auto outcomes = detail::parse_int_vec(*oj, "outcomes");
      if (probs.empty() || probs.size() != outcomes.size()) {
        throw std::invalid_argument(
            "science::climate_dynamics::evaluate_predictability_and_subgrid: probs and outcomes must have equal non-zero length");
      }
      const int n_bins = detail::json_int(p, "n_bins", 0);
      const auto rep = climate::predictability::compute_brier_murphy(probs, outcomes, n_bins);
      Json out = detail::brier_murphy_json(rep);
      out.set("ok", Json(true));
      out.set("mode", Json("brier_murphy"));
      return out;
    }

    if (mode == "lorenz_growth") {
      const Json* lj = p.find("lead_times");
      const Json* rj = p.find("rmse_curve");
      if (!lj || lj->is_null() || !rj || rj->is_null()) {
        throw std::invalid_argument(
            "science::climate_dynamics::evaluate_predictability_and_subgrid: lorenz_growth requires 'lead_times' and 'rmse_curve'");
      }
      const auto leads = detail::parse_double_vec(*lj, "lead_times");
      const auto rmses = detail::parse_double_vec(*rj, "rmse_curve");
      if (leads.size() < 2 || leads.size() != rmses.size()) {
        throw std::invalid_argument(
            "science::climate_dynamics::evaluate_predictability_and_subgrid: lead_times and rmse_curve must have matching length >= 2");
      }
      std::vector<double> accs;
      if (const Json* aj = p.find("acc_curve"); aj && !aj->is_null()) {
        accs = detail::parse_double_vec(*aj, "acc_curve");
      }
      climate::predictability::LorenzErrorGrowthOptions lopt;
      lopt.saturation_fraction = detail::json_double(p, "saturation_fraction", lopt.saturation_fraction);
      lopt.fixed_error_threshold =
          detail::json_double(p, "fixed_error_threshold", lopt.fixed_error_threshold);
      lopt.acc_threshold = detail::json_double(p, "acc_threshold", lopt.acc_threshold);
      lopt.allow_model_error_alpha =
          detail::json_bool(p, "allow_model_error_alpha", lopt.allow_model_error_alpha);

      const auto rep = climate::predictability::fit_lorenz_error_growth(leads, rmses, accs, lopt);
      Json out = detail::lorenz_growth_json(rep);
      out.set("ok", Json(true));
      out.set("mode", Json("lorenz_growth"));
      return out;
    }

    if (mode == "ensemble_skill") {
      climate::predictability::EnsembleSkillOptions opt;
      opt.event_threshold = detail::json_double(p, "event_threshold", opt.event_threshold);
      opt.brier_bins = detail::json_int(p, "brier_bins", opt.brier_bins);
      opt.sample_dt = detail::json_double(p, "sample_dt", opt.sample_dt);
      if (const Json* cj = p.find("climatology"); cj && !cj->is_null()) {
        opt.climatology = detail::parse_double_vec(*cj, "climatology");
      }
      opt.single_lead_time = detail::json_double(p, "single_lead_time", opt.single_lead_time);
      opt.single_lead_initial_err =
          detail::json_double(p, "single_lead_initial_err", opt.single_lead_initial_err);
      opt.single_lead_saturation_err =
          detail::json_double(p, "single_lead_saturation_err", opt.single_lead_saturation_err);
      opt.lorenz_options.saturation_fraction =
          detail::json_double(p, "saturation_fraction", opt.lorenz_options.saturation_fraction);
      opt.lorenz_options.fixed_error_threshold =
          detail::json_double(p, "fixed_error_threshold", opt.lorenz_options.fixed_error_threshold);
      opt.lorenz_options.acc_threshold =
          detail::json_double(p, "acc_threshold", opt.lorenz_options.acc_threshold);
      opt.lorenz_options.allow_model_error_alpha =
          detail::json_bool(p, "allow_model_error_alpha", opt.lorenz_options.allow_model_error_alpha);

      auto pack_multi = [](const climate::predictability::MultiLeadEnsembleSkillReport& ml) {
        Json pl = Json::array();
        for (const auto& r : ml.per_lead) pl.push(detail::ensemble_skill_json(r));
        return Json::object({
            {"ok", Json(true)},
            {"mode", Json("ensemble_skill")},
            {"multi_lead", Json(true)},
            {"n_leads", Json(ml.n_leads)},
            {"is_parametric_gaussian", Json(ml.is_parametric_gaussian)},
            {"lead_times", detail::vec_json(ml.lead_times)},
            {"rmse_by_lead", detail::vec_json(ml.rmse_by_lead)},
            {"crps_by_lead", detail::vec_json(ml.crps_by_lead)},
            {"ssr_by_lead", detail::vec_json(ml.ssr_by_lead)},
            {"acc_by_lead", detail::vec_json(ml.acc_by_lead)},
            {"bss_by_lead", detail::vec_json(ml.bss_by_lead)},
            {"mean_crps", Json(detail::finite_or_zero(ml.mean_crps))},
            {"mean_rmse", Json(detail::finite_or_zero(ml.mean_rmse))},
            {"mean_ssr", Json(detail::finite_or_zero(ml.mean_ssr))},
            {"mean_acc", Json(detail::finite_or_zero(ml.mean_acc))},
            {"decorrelation_time_tau", Json(detail::finite_or_zero(ml.decorrelation_time_tau))},
            {"predictability_horizon", Json(detail::finite_or_zero(ml.predictability_horizon))},
            {"lorenz_growth", detail::lorenz_growth_json(ml.lorenz_growth)},
            {"per_lead", std::move(pl)},
        });
      };

      if (p.has("lead_times") && !p["lead_times"].is_null()) {
        const auto leads = detail::parse_double_vec(p["lead_times"], "lead_times");
        const Json* obs_j = p.find("observations_by_lead");
        if (!obs_j || obs_j->is_null()) {
          throw std::invalid_argument(
              "science::climate_dynamics::evaluate_predictability_and_subgrid: multi-lead mode requires 'observations_by_lead'");
        }
        const auto obs_bl = detail::parse_double_matrix(*obs_j, "observations_by_lead");
        if (const Json* mj = p.find("means_by_lead"); mj && !mj->is_null()) {
          const Json* sj = p.find("stddevs_by_lead");
          if (!sj || sj->is_null()) {
            throw std::invalid_argument(
                "science::climate_dynamics::evaluate_predictability_and_subgrid: multi-lead Gaussian requires 'stddevs_by_lead'");
          }
          const auto means_bl = detail::parse_double_matrix(*mj, "means_by_lead");
          const auto stds_bl = detail::parse_double_matrix(*sj, "stddevs_by_lead");
          if (leads.empty() || leads.size() != means_bl.size() || leads.size() != stds_bl.size() ||
              leads.size() != obs_bl.size()) {
            throw std::invalid_argument(
                "science::climate_dynamics::evaluate_predictability_and_subgrid: multi-lead array length mismatch");
          }
          const auto ml = climate::predictability::evaluate_ensemble_skill_by_lead(
              leads, means_bl, stds_bl, obs_bl, opt);
          return pack_multi(ml);
        }
        const Json* ej = p.find("ensemble_members_by_lead");
        if (!ej || ej->is_null()) {
          throw std::invalid_argument(
              "science::climate_dynamics::evaluate_predictability_and_subgrid: multi-lead requires 'ensemble_members_by_lead' or 'means_by_lead'");
        }
        const auto ens_bl = detail::parse_double_tensor3(*ej, "ensemble_members_by_lead");
        if (leads.empty() || leads.size() != ens_bl.size() || leads.size() != obs_bl.size()) {
          throw std::invalid_argument(
              "science::climate_dynamics::evaluate_predictability_and_subgrid: multi-lead array length mismatch");
        }
        const auto ml = climate::predictability::evaluate_ensemble_skill_by_lead(
            leads, ens_bl, obs_bl, opt);
        return pack_multi(ml);
      }

      const Json* oj = p.find("observations");
      if (!oj || oj->is_null()) {
        throw std::invalid_argument(
            "science::climate_dynamics::evaluate_predictability_and_subgrid: single-lead ensemble_skill requires 'observations'");
      }
      const auto obs = detail::parse_double_vec(*oj, "observations");
      if (obs.empty()) {
        throw std::invalid_argument(
            "science::climate_dynamics::evaluate_predictability_and_subgrid: observations cannot be empty");
      }

      if (const Json* mj = p.find("forecast_mean"); mj && !mj->is_null()) {
        const Json* sj = p.find("forecast_stddev");
        if (!sj || sj->is_null()) {
          throw std::invalid_argument(
              "science::climate_dynamics::evaluate_predictability_and_subgrid: Gaussian mode requires 'forecast_stddev'");
        }
        const auto fmean = detail::parse_double_vec(*mj, "forecast_mean");
        const auto fstd = detail::parse_double_vec(*sj, "forecast_stddev");
        if (fmean.size() != obs.size() || fstd.size() != obs.size()) {
          throw std::invalid_argument(
              "science::climate_dynamics::evaluate_predictability_and_subgrid: forecast_mean/stddev/observations length mismatch");
        }
        const auto rep = climate::predictability::evaluate_ensemble_skill(fmean, fstd, obs, opt);
        Json out = detail::ensemble_skill_json(rep);
        out.set("ok", Json(true));
        out.set("mode", Json("ensemble_skill"));
        out.set("multi_lead", Json(false));
        return out;
      }

      const Json* ej = p.find("ensemble_members");
      if (!ej || ej->is_null()) {
        throw std::invalid_argument(
            "science::climate_dynamics::evaluate_predictability_and_subgrid: requires 'ensemble_members' or 'forecast_mean'+'forecast_stddev'");
      }
      const auto ens = detail::parse_double_matrix(*ej, "ensemble_members");
      if (ens.size() != obs.size()) {
        throw std::invalid_argument(
            "science::climate_dynamics::evaluate_predictability_and_subgrid: ensemble_members row count must match observations");
      }
      const auto rep = climate::predictability::evaluate_ensemble_skill(ens, obs, opt);
      Json out = detail::ensemble_skill_json(rep);
      out.set("ok", Json(true));
      out.set("mode", Json("ensemble_skill"));
      out.set("multi_lead", Json(false));
      return out;
    }

    if (mode == "chaotic_lorenz96") {
      climate::predictability::Lorenz96Params lp;
      lp.K = detail::json_int(p, "K", lp.K);
      lp.J = detail::json_int(p, "J", lp.J);
      lp.F = detail::json_double(p, "F", lp.F);
      lp.h = detail::json_double(p, "h", lp.h);
      lp.c = detail::json_double(p, "c", lp.c);
      lp.b = detail::json_double(p, "b", lp.b);
      lp.dt = detail::json_double(p, "dt", lp.dt);
      lp.spinup_time = detail::json_double(p, "spinup_time", lp.spinup_time);
      lp.integration_time = detail::json_double(p, "integration_time", lp.integration_time);
      lp.qr_interval_steps = detail::json_int(p, "qr_interval_steps", lp.qr_interval_steps);
      lp.n_exponents = detail::json_int(p, "n_exponents", lp.n_exponents);
      lp.n_bred_vectors = detail::json_int(p, "n_bred_vectors", lp.n_bred_vectors);
      lp.bred_cycles = detail::json_int(p, "bred_cycles", lp.bred_cycles);
      lp.bred_interval = detail::json_double(p, "bred_interval", lp.bred_interval);
      lp.bred_amplitude = detail::json_double(p, "bred_amplitude", lp.bred_amplitude);
      lp.seed = detail::json_u64(p, "seed", lp.seed);
      if (lp.K < 4 || lp.J < 0 || lp.c <= 0.0 || lp.b <= 0.0 || lp.integration_time <= 0.0) {
        throw std::invalid_argument(
            "science::climate_dynamics::evaluate_predictability_and_subgrid: invalid Lorenz-96 parameters");
      }
      const bool ret_state = detail::json_bool(p, "return_final_state", false);
      const auto rep = climate::predictability::analyze_chaotic_predictability(lp);
      Json out = Json::object({
          {"ok", Json(true)},
          {"mode", Json("chaotic_lorenz96")},
          {"K", Json(rep.K)},
          {"J", Json(rep.J)},
          {"state_dim", Json(rep.state_dim)},
          {"n_exponents_computed", Json(rep.n_exponents_computed)},
          {"dt_used", Json(detail::finite_or_zero(rep.dt_used))},
          {"integration_time_used", Json(detail::finite_or_zero(rep.integration_time_used))},
          {"is_two_scale", Json(rep.is_two_scale)},
          {"is_chaotic", Json(rep.is_chaotic)},
          {"lyapunov_spectrum", detail::vec_json(rep.lyapunov_spectrum)},
          {"max_lyapunov", Json(detail::finite_or_zero(rep.max_lyapunov))},
          {"sum_lyapunov", Json(detail::finite_or_zero(rep.sum_lyapunov))},
          {"theoretical_divergence", Json(detail::finite_or_zero(rep.theoretical_divergence))},
          {"divergence_error", Json(detail::finite_or_zero(rep.divergence_error))},
          {"n_positive_exponents", Json(rep.n_positive_exponents)},
          {"kaplan_yorke_dim", Json(detail::finite_or_zero(rep.kaplan_yorke_dim))},
          {"ks_entropy", Json(detail::finite_or_zero(rep.ks_entropy))},
          {"error_doubling_time", Json(detail::finite_or_zero(rep.error_doubling_time))},
          {"bred_vector_growth_rate", Json(detail::finite_or_zero(rep.bred_vector_growth_rate))},
          {"bred_vector_alignment", Json(detail::finite_or_zero(rep.bred_vector_alignment))},
          {"bred_vector_effective_dim", Json(detail::finite_or_zero(rep.bred_vector_effective_dim))},
          {"bred_vector_lyapunov_alignment",
           Json(detail::finite_or_zero(rep.bred_vector_lyapunov_alignment))},
      });
      if (ret_state) {
        out.set("final_state", detail::vec_json(rep.final_state));
      }
      return out;
    }

    if (mode == "spectral_cascade_1d" || mode == "spectral_cascade_2d") {
      const Json* lj = p.find("lead_times");
      if (!lj || lj->is_null()) {
        throw std::invalid_argument(
            "science::climate_dynamics::evaluate_predictability_and_subgrid: spectral_cascade requires 'lead_times'");
      }
      const auto leads = detail::parse_double_vec(*lj, "lead_times");
      climate::predictability::SpectralCascadeOptions opts;
      opts.gamma_sat = detail::json_double(p, "gamma_sat", opts.gamma_sat);
      opts.planetary_k_min = detail::json_int(p, "planetary_k_min", opts.planetary_k_min);
      opts.planetary_k_max = detail::json_int(p, "planetary_k_max", opts.planetary_k_max);
      opts.synoptic_k_min = detail::json_int(p, "synoptic_k_min", opts.synoptic_k_min);
      opts.synoptic_k_max = detail::json_int(p, "synoptic_k_max", opts.synoptic_k_max);
      opts.inertial_k_min = detail::json_int(p, "inertial_k_min", opts.inertial_k_min);
      opts.inertial_k_max = detail::json_int(p, "inertial_k_max", opts.inertial_k_max);
      if (opts.gamma_sat <= 0.0) {
        throw std::invalid_argument(
            "science::climate_dynamics::evaluate_predictability_and_subgrid: gamma_sat must be > 0");
      }
      const bool ret_spec = detail::json_bool(p, "return_spectra", true);

      if (mode == "spectral_cascade_1d") {
        const Json* tj = p.find("truth_by_lead");
        const Json* fj = p.find("forecast_by_lead");
        if (!tj || tj->is_null() || !fj || fj->is_null()) {
          throw std::invalid_argument(
              "science::climate_dynamics::evaluate_predictability_and_subgrid: spectral_cascade_1d requires truth_by_lead & forecast_by_lead");
        }
        const auto tr = detail::parse_double_matrix(*tj, "truth_by_lead");
        const auto fc = detail::parse_double_matrix(*fj, "forecast_by_lead");
        if (leads.empty() || leads.size() != tr.size() || leads.size() != fc.size()) {
          throw std::invalid_argument(
              "science::climate_dynamics::evaluate_predictability_and_subgrid: 1D spectral cascade lead length mismatch");
        }
        const auto rep = climate::predictability::analyze_spectral_error_cascade(leads, tr, fc, opts);
        Json out = detail::spectral_cascade_json(rep, ret_spec);
        out.set("ok", Json(true));
        out.set("mode", Json("spectral_cascade_1d"));
        return out;
      }

      const Json* tj = p.find("truth_2d_by_lead");
      const Json* fj = p.find("forecast_2d_by_lead");
      if (!tj || tj->is_null() || !fj || fj->is_null()) {
        throw std::invalid_argument(
            "science::climate_dynamics::evaluate_predictability_and_subgrid: spectral_cascade_2d requires truth_2d_by_lead & forecast_2d_by_lead");
      }
      const auto tr = detail::parse_double_tensor3(*tj, "truth_2d_by_lead");
      const auto fc = detail::parse_double_tensor3(*fj, "forecast_2d_by_lead");
      if (leads.empty() || leads.size() != tr.size() || leads.size() != fc.size()) {
        throw std::invalid_argument(
            "science::climate_dynamics::evaluate_predictability_and_subgrid: 2D spectral cascade lead length mismatch");
      }
      const auto rep =
          climate::predictability::analyze_spectral_error_cascade_2d(leads, tr, fc, opts);
      Json out = detail::spectral_cascade_json(rep, ret_spec);
      out.set("ok", Json(true));
      out.set("mode", Json("spectral_cascade_2d"));
      return out;
    }

    if (mode == "subgrid_closure") {
      climate::predictability::SubgridClosureParams sp;
      sp.K = detail::json_int(p, "K", sp.K);
      sp.J = detail::json_int(p, "J", sp.J);
      sp.F = detail::json_double(p, "F", sp.F);
      sp.h = detail::json_double(p, "h", sp.h);
      sp.c = detail::json_double(p, "c", sp.c);
      sp.b = detail::json_double(p, "b", sp.b);
      sp.dt_truth = detail::json_double(p, "dt_truth", sp.dt_truth);
      sp.dt_macro = detail::json_double(p, "dt_macro", sp.dt_macro);
      sp.spinup_time = detail::json_double(p, "spinup_time", sp.spinup_time);
      sp.train_time = detail::json_double(p, "train_time", sp.train_time);
      sp.n_hindcasts = detail::json_int(p, "n_hindcasts", sp.n_hindcasts);
      sp.hindcast_spacing = detail::json_double(p, "hindcast_spacing", sp.hindcast_spacing);
      sp.n_members = detail::json_int(p, "n_members", sp.n_members);
      sp.forecast_horizon = detail::json_double(p, "forecast_horizon", sp.forecast_horizon);
      sp.n_lead_eval = detail::json_int(p, "n_lead_eval", sp.n_lead_eval);
      sp.ic_perturbation_std =
          detail::json_double(p, "ic_perturbation_std", sp.ic_perturbation_std);
      sp.ridge_reg = detail::json_double(p, "ridge_reg", sp.ridge_reg);
      sp.seed = detail::json_u64(p, "seed", sp.seed);
      if (sp.K < 4 || sp.J < 2 || sp.c <= 0.0 || sp.b <= 0.0 || sp.dt_truth <= 0.0 ||
          sp.dt_macro <= 0.0 || sp.train_time <= 0.0 || sp.n_hindcasts < 4 || sp.n_members < 4) {
        throw std::invalid_argument(
            "science::climate_dynamics::evaluate_predictability_and_subgrid: invalid subgrid_closure parameters");
      }

      const auto rep = climate::predictability::fit_renormalized_subgrid_parameterization(sp);
      return Json::object({
          {"ok", Json(true)},
          {"mode", Json("subgrid_closure")},
          {"K", Json(rep.K)},
          {"J", Json(rep.J)},
          {"n_train_samples", Json(rep.n_train_samples)},
          {"dt_macro_used", Json(detail::finite_or_zero(rep.dt_macro_used))},
          {"poly_coeffs", Json::array({detail::finite_or_zero(rep.poly_coeffs[0]),
                                       detail::finite_or_zero(rep.poly_coeffs[1]),
                                       detail::finite_or_zero(rep.poly_coeffs[2]),
                                       detail::finite_or_zero(rep.poly_coeffs[3])})},
          {"deterministic_r2", Json(detail::finite_or_zero(rep.deterministic_r2))},
          {"ar1_phi", Json(detail::finite_or_zero(rep.ar1_phi))},
          {"ar1_sigma_e", Json(detail::finite_or_zero(rep.ar1_sigma_e))},
          {"memory_timescale_tau", Json(detail::finite_or_zero(rep.memory_timescale_tau))},
          {"truth_clim_std", Json(detail::finite_or_zero(rep.truth_clim_std))},
          {"unparameterized", detail::closure_metrics_json(rep.unparameterized)},
          {"deterministic_closure", detail::closure_metrics_json(rep.deterministic_closure)},
          {"stochastic_memory_closure",
           detail::closure_metrics_json(rep.stochastic_memory_closure)},
          {"rmse_reduction_det_vs_unparam",
           Json(detail::finite_or_zero(rep.rmse_reduction_det_vs_unparam))},
          {"rmse_reduction_stoch_vs_unparam",
           Json(detail::finite_or_zero(rep.rmse_reduction_stoch_vs_unparam))},
          {"crps_reduction_det_vs_unparam",
           Json(detail::finite_or_zero(rep.crps_reduction_det_vs_unparam))},
          {"crps_reduction_stoch_vs_det",
           Json(detail::finite_or_zero(rep.crps_reduction_stoch_vs_det))},
          {"crps_reduction_stoch_vs_unparam",
           Json(detail::finite_or_zero(rep.crps_reduction_stoch_vs_unparam))},
          {"horizon_gain_det_vs_unparam",
           Json(detail::finite_or_zero(rep.horizon_gain_det_vs_unparam))},
          {"horizon_gain_stoch_vs_unparam",
           Json(detail::finite_or_zero(rep.horizon_gain_stoch_vs_unparam))},
          {"horizon_gain_stoch_vs_det",
           Json(detail::finite_or_zero(rep.horizon_gain_stoch_vs_det))},
      });
    }

    throw std::invalid_argument(
        "science::climate_dynamics::evaluate_predictability_and_subgrid: unknown mode '" + mode +
        "' (expected 'ensemble_skill', 'brier_murphy', 'lorenz_growth', 'chaotic_lorenz96', 'spectral_cascade_1d', 'spectral_cascade_2d', or 'subgrid_closure')");
  }

  throw std::invalid_argument("science::climate_dynamics: unknown operation '" + op + "'");
}

}  // namespace science::climate_dynamics
