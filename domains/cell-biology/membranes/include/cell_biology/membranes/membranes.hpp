// Cell Biology — Membranes and Excitability: exact Nernst equilibrium potentials, Goldman-Hodgkin-Katz (GHK) membrane
// voltage equation, van 't Hoff / Kedem-Katchalsky osmotic volume homeostasis, and Hodgkin-Huxley (1952) biophysical
// squid giant axon action potential.
//
// Pure header-only C++20, zero I/O, exact SI / CODATA constants. (ADR 0061, ADR 0284)

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace cell_biology::membranes {

inline constexpr double GAS_CONSTANT_R = 8.31446261815324;  // J / (mol K)
inline constexpr double FARADAY_F = 96485.3321233100184;    // C / mol

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("cell_biology::membranes: ") + what);
}
}  // namespace detail

// ---- 1. Exact Nernst & Goldman-Hodgkin-Katz (GHK) Potentials (in mV) -------------------------------------------------------

inline double nernst_potential_mV(double conc_out_mM, double conc_in_mM, int valence = 1, double temp_K = 310.15) {
  detail::require(conc_out_mM > 0.0 && conc_in_mM > 0.0 && valence != 0 && temp_K > 0.0,
                  "concentrations and temperature must be positive, valence non-zero");
  const double rtf_mV = 1000.0 * (GAS_CONSTANT_R * temp_K) / (static_cast<double>(valence) * FARADAY_F);
  return rtf_mV * std::log(conc_out_mM / conc_in_mM);
}

struct GhkIons {
  // Mammalian neuron / skeletal muscle reference ionic concentrations (mM) and relative permeabilities
  double K_out = 4.0,   K_in = 140.0,  P_K = 1.0;
  double Na_out = 145.0, Na_in = 12.0, P_Na = 0.04;
  double Cl_out = 115.0, Cl_in = 4.2,  P_Cl = 0.45;
  double temp_K = 310.15;
};

inline double ghk_potential_mV(const GhkIons& x) {
  detail::require(x.K_out > 0 && x.K_in > 0 && x.Na_out > 0 && x.Na_in > 0 && x.Cl_out > 0 && x.Cl_in > 0 && x.temp_K > 0,
                  "ionic concentrations and temperature must be positive");
  detail::require(x.P_K >= 0 && x.P_Na >= 0 && x.P_Cl >= 0 && (x.P_K + x.P_Na + x.P_Cl) > 0,
                  "at least one permeability must be positive");
  const double num = x.P_K * x.K_out + x.P_Na * x.Na_out + x.P_Cl * x.Cl_in;
  const double den = x.P_K * x.K_in  + x.P_Na * x.Na_in  + x.P_Cl * x.Cl_out;
  return 1000.0 * (GAS_CONSTANT_R * x.temp_K / FARADAY_F) * std::log(num / den);
}

// ---- 2. Van 't Hoff Osmotic Pressure & Boyle-van 't Hoff Cell Volume Equilibrium -------------------------------------------

inline double vant_hoff_pressure_Pa(double osmolarity_mol_m3, double temp_K = 310.15) {
  detail::require(osmolarity_mol_m3 >= 0.0 && temp_K > 0.0, "osmolarity must be nonnegative and temp positive");
  return osmolarity_mol_m3 * GAS_CONSTANT_R * temp_K;
}

// Exact steady-state relative cell volume V / V_iso = b + (1 - b) * (c_iso / c_ext),
// where b in [0, 1) is the osmotically inactive volume fraction (Boyle-van 't Hoff law).
inline double boyle_vant_hoff_relative_volume(double c_ext_mOsm, double c_iso_mOsm = 300.0, double inactive_fraction = 0.25) {
  detail::require(c_ext_mOsm > 0.0 && c_iso_mOsm > 0.0 && inactive_fraction >= 0.0 && inactive_fraction < 1.0,
                  "invalid Boyle-van 't Hoff parameters");
  return inactive_fraction + (1.0 - inactive_fraction) * (c_iso_mOsm / c_ext_mOsm);
}

// ---- 3. Hodgkin-Huxley (1952) Squid Giant Axon Biophysical Action Potential ------------------------------------------------
// Classic 1952 formulation shifted to standard resting potential V_rest = -65 mV (C_m = 1 uF/cm^2, g_Na = 120, g_K = 36, g_L = 0.3 mS/cm^2).

struct HodgkinHuxleyParams {
  double C_m = 1.0;        // uF / cm^2
  double g_Na = 120.0;     // mS / cm^2
  double g_K = 36.0;       // mS / cm^2
  double g_L = 0.3;        // mS / cm^2
  double E_Na = 50.0;      // mV
  double E_K = -77.0;      // mV
  double E_L = -54.387;    // mV
  double temp_C = 6.3;     // Squid axon reference temperature (Q10 = 3.0)
};

struct ActionPotentialTrace {
  std::vector<double> t_ms;
  std::vector<double> V_mV;
  std::vector<double> m;
  std::vector<double> h;
  std::vector<double> n;
  double peak_V_mV = -65.0;
  double min_V_mV = -65.0;
  std::size_t spike_count = 0;
};

inline ActionPotentialTrace simulate_hodgkin_huxley(double I_ext_uA_cm2 = 10.0,
                                                    double t_stim_start = 5.0,
                                                    double t_stim_end = 25.0,
                                                    double t_end = 40.0,
                                                    const HodgkinHuxleyParams& p = {},
                                                    double dt = 0.01) {
  detail::require(t_end > 0.0 && dt > 0.0 && p.C_m > 0.0, "invalid Hodgkin-Huxley integration params");
  const double phi = std::pow(3.0, (p.temp_C - 6.3) / 10.0);

  auto safe_expm1_ratio = [](double x) noexcept {
    return std::fabs(x) < 1e-6 ? 1.0 - 0.5 * x + (x * x) / 12.0 : x / std::expm1(x);
  };
  auto alpha_m = [&](double V) { return 0.1 * 10.0 * safe_expm1_ratio(-(V + 40.0) / 10.0); };
  auto beta_m  = [&](double V) { return 4.0 * std::exp(-(V + 65.0) / 18.0); };
  auto alpha_h = [&](double V) { return 0.07 * std::exp(-(V + 65.0) / 20.0); };
  auto beta_h  = [&](double V) { return 1.0 / (1.0 + std::exp(-(V + 35.0) / 10.0)); };
  auto alpha_n = [&](double V) { return 0.01 * 10.0 * safe_expm1_ratio(-(V + 55.0) / 10.0); };
  auto beta_n  = [&](double V) { return 0.125 * std::exp(-(V + 65.0) / 80.0); };

  using Vec4 = std::array<double, 4>;
  double V0 = -65.0;
  Vec4 y = {
      V0,
      alpha_m(V0) / (alpha_m(V0) + beta_m(V0)),
      alpha_h(V0) / (alpha_h(V0) + beta_h(V0)),
      alpha_n(V0) / (alpha_n(V0) + beta_n(V0)),
  };

  auto rhs = [&](const Vec4& s, double t) -> Vec4 {
    const double V = s[0], m = s[1], h = s[2], n = s[3];
    const double I = (t >= t_stim_start && t <= t_stim_end) ? I_ext_uA_cm2 : 0.0;
    const double I_Na = p.g_Na * m * m * m * h * (V - p.E_Na);
    const double I_K  = p.g_K * n * n * n * n * (V - p.E_K);
    const double I_L  = p.g_L * (V - p.E_L);
    return {
        (I - I_Na - I_K - I_L) / p.C_m,
        phi * (alpha_m(V) * (1.0 - m) - beta_m(V) * m),
        phi * (alpha_h(V) * (1.0 - h) - beta_h(V) * h),
        phi * (alpha_n(V) * (1.0 - n) - beta_n(V) * n),
    };
  };
  auto add = [](const Vec4& a, const Vec4& b, double sc) {
    return Vec4{a[0] + sc * b[0], a[1] + sc * b[1], a[2] + sc * b[2], a[3] + sc * b[3]};
  };

  ActionPotentialTrace out;
  const std::size_t steps = static_cast<std::size_t>(std::ceil(t_end / dt));
  const std::size_t stride = std::max<std::size_t>(1, steps / 800);
  double t = 0.0;
  bool above_zero = false;

  for (std::size_t i = 0; i <= steps; ++i) {
    if (y[0] > out.peak_V_mV) out.peak_V_mV = y[0];
    if (y[0] < out.min_V_mV) out.min_V_mV = y[0];
    if (!above_zero && y[0] > 0.0) { ++out.spike_count; above_zero = true; }
    if (above_zero && y[0] < -20.0) above_zero = false;
    if (i % stride == 0 || i == steps) {
      out.t_ms.push_back(t);
      out.V_mV.push_back(y[0]);
      out.m.push_back(y[1]);
      out.h.push_back(y[2]);
      out.n.push_back(y[3]);
    }
    if (i == steps) break;
    const Vec4 k1 = rhs(y, t);
    const Vec4 k2 = rhs(add(y, k1, 0.5 * dt), t + 0.5 * dt);
    const Vec4 k3 = rhs(add(y, k2, 0.5 * dt), t + 0.5 * dt);
    const Vec4 k4 = rhs(add(y, k3, dt), t + dt);
    for (std::size_t j = 0; j < 4; ++j) y[j] += (dt / 6.0) * (k1[j] + 2.0 * k2[j] + 2.0 * k3[j] + k4[j]);
    for (std::size_t j = 1; j < 4; ++j) y[j] = std::clamp(y[j], 0.0, 1.0);
    t += dt;
  }
  return out;
}

}  // namespace cell_biology::membranes
