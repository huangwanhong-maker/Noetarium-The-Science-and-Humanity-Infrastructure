// Physiology — Circulation & Vascular Hemodynamics: Poiseuille-Hagen vascular conductance with Pries-Secomb (1992)
// Fahraeus-Lindqvist apparent blood viscosity, exact nodal pressure/flow/wall-shear-stress solver directly on
// anatomy::vessels::Tree (fulfilling ADR 0070's next stage), Murray's Law (1926) minimum-work & constant-shear
// optimality diagnostics, 3-element arterial Windkessel (Westerhof 2009), and Moens-Korteweg pulse-wave velocity.
//
// Pure header-only C++20, zero I/O, standing directly on anatomy::vessels. (ADR 0070, ADR 0284)

#pragma once

#include <anatomy/vessels/vessels.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <stdexcept>
#include <string>
#include <vector>

namespace physiology::circulation {

inline constexpr double PA_PER_MMHG = 133.32236842105263;
inline constexpr double BLOOD_DENSITY_KG_M3 = 1060.0;

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("physiology::circulation: ") + what);
}
}  // namespace detail

// ---- 1. Pries-Secomb (1992) Fahraeus-Lindqvist In-Vitro Blood Viscosity (Pa s) ----------------------------------------------
// Accounts for the microvessel apparent-viscosity drop for lumen diameters D < 300 um, converging to bulk blood viscosity
// (~3.2 - 3.6 mPa s at Ht = 0.45) in large vessels.

inline double apparent_blood_viscosity_Pa_s(double diameter_mm, double hematocrit = 0.45, double plasma_viscosity_Pa_s = 0.0012) {
  detail::require(diameter_mm > 0.0 && hematocrit >= 0.0 && hematocrit < 0.85 && plasma_viscosity_Pa_s > 0.0,
                  "invalid blood rheology parameters");
  const double D_um = std::max(4.0, diameter_mm * 1000.0);
  // Pries, Neuhaus & Gaehtgens (1992, Am. J. Physiol. 263, H1770) in-vitro empirical viscosity law:
  const double mu_045 = 220.0 * std::exp(-1.3 * D_um) + 3.2 - 2.44 * std::exp(-0.06 * std::pow(D_um, 0.645));
  const double C = (0.8 + std::exp(-0.075 * D_um)) * (-1.0 + 1.0 / (1.0 + 1e-11 * std::pow(D_um, 12.0))) +
                   1.0 / (1.0 + 1e-11 * std::pow(D_um, 12.0));
  const double num = std::pow(1.0 - hematocrit, C) - 1.0;
  const double den = std::pow(1.0 - 0.45, C) - 1.0;
  const double mu_rel = 1.0 + (mu_045 - 1.0) * (num / den);
  return plasma_viscosity_Pa_s * std::max(1.0, mu_rel);
}

// Poiseuille-Hagen laminar hydraulic resistance R = 8 * mu * L / (pi * r^4) in Pa s / m^3.
inline double poiseuille_resistance(double length_m, double radius_m, double viscosity_Pa_s) {
  detail::require(length_m > 0.0 && radius_m > 0.0 && viscosity_Pa_s > 0.0, "positive length, radius, and viscosity required");
  const double r4 = radius_m * radius_m * radius_m * radius_m;
  return (8.0 * viscosity_Pa_s * length_m) / (std::numbers::pi * r4);
}

// Wall shear stress tau_w = 4 * mu * |Q| / (pi * r^3) in Pa (physiological arterial target ~ 1.0 - 2.0 Pa).
inline double wall_shear_stress_Pa(double flow_m3_s, double radius_m, double viscosity_Pa_s) {
  detail::require(radius_m > 0.0 && viscosity_Pa_s > 0.0, "positive radius and viscosity required");
  return (4.0 * viscosity_Pa_s * std::fabs(flow_m3_s)) / (std::numbers::pi * radius_m * radius_m * radius_m);
}

// Moens-Korteweg arterial pulse-wave velocity c = sqrt(E * h / (2 * rho * r)) in m/s.
inline double moens_korteweg_pwv_m_s(double youngs_modulus_Pa, double wall_thickness_m, double radius_m,
                                     double density_kg_m3 = BLOOD_DENSITY_KG_M3) {
  detail::require(youngs_modulus_Pa > 0.0 && wall_thickness_m > 0.0 && radius_m > 0.0 && density_kg_m3 > 0.0,
                  "positive arterial elasticity parameters required");
  return std::sqrt((youngs_modulus_Pa * wall_thickness_m) / (2.0 * density_kg_m3 * radius_m));
}

// Womersley dimensionless pulsatility number alpha = r * sqrt(omega * rho / mu).
inline double womersley_number(double radius_m, double heart_rate_bpm, double viscosity_Pa_s = 0.0035,
                               double density_kg_m3 = BLOOD_DENSITY_KG_M3) {
  detail::require(radius_m > 0.0 && heart_rate_bpm > 0.0 && viscosity_Pa_s > 0.0, "invalid Womersley parameters");
  const double omega = 2.0 * std::numbers::pi * (heart_rate_bpm / 60.0);
  return radius_m * std::sqrt(omega * density_kg_m3 / viscosity_Pa_s);
}

// ---- 2. Exact Hemodynamic Flow Solver Directly on anatomy::vessels::Tree (ADR 0070 Next Stage) ------------------------------

struct SegmentHemodynamics {
  std::size_t segment_index = 0;
  std::string name;
  double length_mm = 0.0;
  double radius_mm = 0.0;
  double viscosity_Pa_s = 0.0;
  double resistance_Pa_s_m3 = 0.0;
  double flow_m3_s = 0.0;
  double flow_mL_min = 0.0;
  double p_start_mmHg = 0.0;
  double p_end_mmHg = 0.0;
  double wall_shear_stress_Pa = 0.0;
  double reynolds_number = 0.0;
};

struct VascularTreeFlow {
  double inlet_pressure_mmHg = 0.0;
  double outlet_pressure_mmHg = 0.0;
  double total_flow_m3_s = 0.0;
  double total_flow_mL_min = 0.0;
  double equivalent_resistance_Pa_s_m3 = 0.0;
  double hydraulic_power_W = 0.0;
  double total_blood_volume_mL = 0.0;
  double max_kirchhoff_residual = 0.0;  // exact mass conservation check at every internal bifurcation
  double shear_stress_cv = 0.0;         // coefficient of variation of wall shear stress across segments (0 on Murray-optimal!)
  double fitted_murray_exponent = 3.0;
  std::vector<SegmentHemodynamics> segments;
};

// Solves exact steady laminar Poiseuille flow on a rooted anatomy::vessels::Tree under uniform terminal outlet pressure
// `p_out_mmHg` and root inlet pressure `p_in_mmHg` using exact recursive series-parallel subtree conductance reduction.
inline VascularTreeFlow solve_vascular_tree_flow(const anatomy::vessels::Tree& tree,
                                                 const anatomy::vessels::Rooted& rooted,
                                                 double p_in_mmHg = 100.0,
                                                 double p_out_mmHg = 20.0,
                                                 double hematocrit = 0.45,
                                                 bool use_fahraeus_lindqvist = true,
                                                 double constant_viscosity_Pa_s = 0.0035) {
  detail::require(!tree.segments.empty(), "vascular tree must contain at least one segment");
  detail::require(p_in_mmHg > p_out_mmHg, "inlet pressure must exceed outlet pressure");

  const std::size_t S = tree.segments.size();
  std::vector<double> L_m(S, 0.0), r_m(S, 0.0), mu(S, constant_viscosity_Pa_s), R_seg(S, 0.0);
  std::vector<std::size_t> root_segs;

  for (std::size_t e = 0; e < S; ++e) {
    if (!rooted.reached[e]) continue;
    const double lmm = anatomy::vessels::length(tree.segments[e]);
    const double rmm = anatomy::vessels::radius(tree.segments[e]);
    detail::require(lmm > 0.0 && rmm > 0.0, "every reached vessel segment must have positive length and radius");
    L_m[e] = lmm * 1e-3;
    r_m[e] = rmm * 1e-3;
    mu[e] = use_fahraeus_lindqvist ? apparent_blood_viscosity_Pa_s(2.0 * rmm, hematocrit) : constant_viscosity_Pa_s;
    R_seg[e] = poiseuille_resistance(L_m[e], r_m[e], mu[e]);
    if (rooted.parent[e] < 0) root_segs.push_back(e);
  }
  detail::require(!root_segs.empty(), "rooted vascular tree must have at least one root segment");

  // Bottom-up exact equivalent resistance of each segment's subtree (segment in series with parallel children subtrees).
  std::vector<double> R_sub(S, 0.0);
  auto compute_r_sub = [&](auto&& self, std::size_t e) -> double {
    if (rooted.children[e].empty()) {
      R_sub[e] = R_seg[e];
      return R_sub[e];
    }
    double g_children = 0.0;
    for (std::size_t c : rooted.children[e]) {
      const double rc = self(self, c);
      g_children += 1.0 / rc;
    }
    R_sub[e] = R_seg[e] + 1.0 / g_children;
    return R_sub[e];
  };

  double g_total = 0.0;
  for (std::size_t e : root_segs) g_total += 1.0 / compute_r_sub(compute_r_sub, e);

  VascularTreeFlow out;
  out.inlet_pressure_mmHg = p_in_mmHg;
  out.outlet_pressure_mmHg = p_out_mmHg;
  out.equivalent_resistance_Pa_s_m3 = 1.0 / g_total;
  const double dP_Pa = (p_in_mmHg - p_out_mmHg) * PA_PER_MMHG;
  out.total_flow_m3_s = dP_Pa * g_total;
  out.total_flow_mL_min = out.total_flow_m3_s * 6e7;
  out.segments.resize(S);

  // Top-down exact nodal pressure & flow propagation.
  auto propagate = [&](auto&& self, std::size_t e, double p_start_Pa) -> void {
    const double q = (p_start_Pa - p_out_mmHg * PA_PER_MMHG) / R_sub[e];
    const double p_end_Pa = p_start_Pa - q * R_seg[e];
    const double wss = wall_shear_stress_Pa(q, r_m[e], mu[e]);
    const double v_mean = std::fabs(q) / (std::numbers::pi * r_m[e] * r_m[e]);
    const double re = (BLOOD_DENSITY_KG_M3 * v_mean * (2.0 * r_m[e])) / mu[e];

    out.segments[e] = SegmentHemodynamics{
        e, tree.segments[e].name, L_m[e] * 1e3, r_m[e] * 1e3, mu[e], R_seg[e],
        q, q * 6e7, p_start_Pa / PA_PER_MMHG, p_end_Pa / PA_PER_MMHG, wss, re};

    for (std::size_t c : rooted.children[e]) self(self, c, p_end_Pa);
  };

  for (std::size_t e : root_segs) propagate(propagate, e, p_in_mmHg * PA_PER_MMHG);

  // Verify exact Kirchhoff conservation, power, blood volume, shear-stress uniformity, and Murray exponent.
  double sum_wss = 0.0, sum_wss2 = 0.0;
  std::size_t n_reached = 0;
  for (std::size_t e = 0; e < S; ++e) {
    if (!rooted.reached[e]) continue;
    ++n_reached;
    const auto& sh = out.segments[e];
    out.hydraulic_power_W += sh.flow_m3_s * sh.flow_m3_s * sh.resistance_Pa_s_m3;
    out.total_blood_volume_mL += (std::numbers::pi * r_m[e] * r_m[e] * L_m[e]) * 1e6;
    sum_wss += sh.wall_shear_stress_Pa;
    sum_wss2 += sh.wall_shear_stress_Pa * sh.wall_shear_stress_Pa;
    if (!rooted.children[e].empty()) {
      double q_kids = 0.0;
      for (std::size_t c : rooted.children[e]) q_kids += out.segments[c].flow_m3_s;
      out.max_kirchhoff_residual = std::max(out.max_kirchhoff_residual, std::fabs(sh.flow_m3_s - q_kids));
    }
  }
  const double mean_wss = n_reached > 0 ? sum_wss / static_cast<double>(n_reached) : 0.0;
  const double var_wss = n_reached > 0 ? std::max(0.0, sum_wss2 / static_cast<double>(n_reached) - mean_wss * mean_wss) : 0.0;
  out.shear_stress_cv = mean_wss > 1e-15 ? std::sqrt(var_wss) / mean_wss : 0.0;

  const auto bifs = anatomy::vessels::bifurcations(tree, rooted);
  if (!bifs.empty()) out.fitted_murray_exponent = anatomy::vessels::murray_exponent(bifs);
  return out;
}

// Helper: builds a synthetic symmetric binary branching vascular tree obeying r_{g+1} = r_g * 2^(-1/gamma)
// to test Murray's Law (gamma = 3.0) vs. sub-optimal (gamma = 2.0) or super-optimal branching.
inline anatomy::vessels::Tree make_binary_vascular_tree(std::size_t generations, double r0_mm = 4.0,
                                                        double L0_mm = 20.0, double murray_gamma = 3.0,
                                                        double length_ratio = 0.793700526) {
  detail::require(generations >= 1 && generations <= 7, "generations must lie in [1, 7]");
  anatomy::vessels::Tree tree;
  tree.nodes.push_back({0.0, 0.0, 0.0});

  auto add_branch = [&](auto&& self, std::size_t parent_node, std::size_t gen,
                        double x0, double y0, double angle, double r, double L) -> void {
    const double x1 = x0 + L * std::cos(angle);
    const double y1 = y0 + L * std::sin(angle);
    const std::size_t child_node = tree.nodes.size();
    tree.nodes.push_back({x1, y1, 0.0});

    anatomy::vessels::Segment seg;
    seg.from = parent_node;
    seg.to = child_node;
    seg.name = "gen" + std::to_string(gen);
    for (int k = 0; k <= 4; ++k) {
      const double f = static_cast<double>(k) / 4.0;
      seg.points.push_back({x0 + f * (x1 - x0), y0 + f * (y1 - y0), 0.0});
      seg.radii.push_back(r);
    }
    tree.segments.push_back(std::move(seg));

    if (gen + 1 < generations) {
      const double r_next = r * std::pow(0.5, 1.0 / murray_gamma);
      const double L_next = L * length_ratio;
      const double spread = 0.55;  // ~31.5 deg half-angle (close to Murray's theoretical 37.5 deg optimum)
      self(self, child_node, gen + 1, x1, y1, angle + spread, r_next, L_next);
      self(self, child_node, gen + 1, x1, y1, angle - spread, r_next, L_next);
    }
  };
  add_branch(add_branch, 0, 0, 0.0, 0.0, 0.0, r0_mm, L0_mm);
  return tree;
}

// ---- 3. 3-Element Arterial Windkessel (RCR) Model (Westerhof, Lankhaar & Westerhof 2009) ------------------------------------
// Differential equation for capacitor (arterial compliance) pressure P_c(t) under aortic inflow Q_in(t):
//   C * dP_c/dt + P_c / R_p = Q_in(t),     P_aorta(t) = P_c(t) + Z_0 * Q_in(t).
// Standard human systemic adult resting parameters:
//   Z_0 = 0.06 mmHg s / mL, R_p = 1.00 mmHg s / mL, C = 1.50 mL / mmHg, HR = 72 bpm, SV = 75 mL.

struct WindkesselParams {
  double Z0_mmHg_s_mL = 0.06;   // Characteristic aortic impedance
  double Rp_mmHg_s_mL = 1.00;   // Peripheral systemic vascular resistance
  double C_mL_mmHg = 1.50;      // Total arterial compliance
  double heart_rate_bpm = 72.0; // Cardiac rate
  double stroke_vol_mL = 75.0;  // Left-ventricular stroke volume per beat
  double systole_fraction = 0.35;
};

struct WindkesselTrace {
  std::vector<double> t_s;
  std::vector<double> flow_mL_s;
  std::vector<double> pressure_mmHg;
  double systolic_mmHg = 0.0;
  double diastolic_mmHg = 0.0;
  double mean_arterial_mmHg = 0.0;
  double pulse_pressure_mmHg = 0.0;
  double theoretical_mean_mmHg = 0.0;  // Exact cycle-averaged identity: MAP = CO * (Z0 + Rp)
};

inline WindkesselTrace simulate_windkessel(const WindkesselParams& p = {}, std::size_t n_beats = 10, double dt = 0.002) {
  detail::require(p.Rp_mmHg_s_mL > 0.0 && p.C_mL_mmHg > 0.0 && p.heart_rate_bpm > 0.0 && p.stroke_vol_mL > 0.0 && n_beats >= 2,
                  "invalid Windkessel parameters");
  const double T = 60.0 / p.heart_rate_bpm;
  const double T_sys = p.systole_fraction * T;
  // Half-sine systolic ejection whose integral over [0, T_sys] equals stroke_vol_mL exactly:
  // int_0^{T_sys} Q_peak * sin(pi t / T_sys) dt = Q_peak * 2 * T_sys / pi == SV => Q_peak = pi * SV / (2 * T_sys).
  const double Q_peak = (std::numbers::pi * p.stroke_vol_mL) / (2.0 * T_sys);
  auto q_in = [&](double t) {
    const double phi = std::fmod(t, T);
    return (phi <= T_sys) ? Q_peak * std::sin(std::numbers::pi * phi / T_sys) : 0.0;
  };

  double Pc = (p.stroke_vol_mL / T) * p.Rp_mmHg_s_mL;
  const double t_end = static_cast<double>(n_beats) * T;
  const double t_record_start = static_cast<double>(n_beats - 2) * T;  // record last 2 steady-state beats
  const std::size_t steps = static_cast<std::size_t>(std::ceil(t_end / dt));

  WindkesselTrace out;
  out.theoretical_mean_mmHg = (p.stroke_vol_mL / T) * (p.Z0_mmHg_s_mL + p.Rp_mmHg_s_mL);

  double t = 0.0;
  double p_max = -1e9, p_min = 1e9, p_sum = 0.0;
  std::size_t n_last_beat = 0;
  const double t_last_beat = static_cast<double>(n_beats - 1) * T;

  auto rhs = [&](double pc, double tt) { return (q_in(tt) - pc / p.Rp_mmHg_s_mL) / p.C_mL_mmHg; };

  for (std::size_t i = 0; i <= steps; ++i) {
    const double q = q_in(t);
    const double P = Pc + p.Z0_mmHg_s_mL * q;
    if (t >= t_record_start - 1e-12) {
      out.t_s.push_back(t - t_record_start);
      out.flow_mL_s.push_back(q);
      out.pressure_mmHg.push_back(P);
    }
    if (t >= t_last_beat && i < steps) {
      p_max = std::max(p_max, P);
      p_min = std::min(p_min, P);
      p_sum += P;
      ++n_last_beat;
    }
    if (i == steps) break;
    const double k1 = rhs(Pc, t);
    const double k2 = rhs(Pc + 0.5 * dt * k1, t + 0.5 * dt);
    const double k3 = rhs(Pc + 0.5 * dt * k2, t + 0.5 * dt);
    const double k4 = rhs(Pc + dt * k3, t + dt);
    Pc += (dt / 6.0) * (k1 + 2.0 * k2 + 2.0 * k3 + k4);
    t += dt;
  }

  out.systolic_mmHg = p_max;
  out.diastolic_mmHg = p_min;
  out.pulse_pressure_mmHg = p_max - p_min;
  out.mean_arterial_mmHg = n_last_beat > 0 ? p_sum / static_cast<double>(n_last_beat) : 0.0;
  return out;
}

}  // namespace physiology::circulation
