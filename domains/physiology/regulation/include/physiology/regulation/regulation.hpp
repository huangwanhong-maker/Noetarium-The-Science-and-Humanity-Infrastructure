// Physiology — Homeostasis, Endocrine Regulation & Allometric Scaling: Bergman (1979) Minimal Model of glucose-insulin
// homeostasis (IVGTT clearance & insulin sensitivity S_I), closed-loop arterial baroreflex disturbance attenuation,
// and Kleiber (1932) / West-Brown-Enquist (1997) M^(3/4) metabolic scaling invariants.
//
// Pure header-only C++20, zero I/O. (ADR 0061, ADR 0284)

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace physiology::regulation {

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("physiology::regulation: ") + what);
}
}  // namespace detail

// ---- 1. Bergman (1979) Minimal Model of Glucose-Insulin Homeostasis (IVGTT) ------------------------------------------------
// dG/dt = -(p1 + X) * G + p1 * G_b          (G in mg/dL; p1 = S_G glucose effectiveness, min^-1)
// dX/dt = -p2 * X + p3 * (I - I_b)          (X = remote interstitial insulin action, min^-1)
// dI/dt = gamma * max(0, G - h) * t_or_1 - n * (I - I_b)   (pancreatic insulin secretion & clearance, uU/mL)
// Insulin sensitivity index: S_I = p3 / p2  ((uU/mL)^-1 min^-1).

struct BergmanParams {
  double G_b = 92.0;        // Basal plasma glucose (mg/dL)
  double I_b = 11.0;        // Basal plasma insulin (uU/mL)
  double p1 = 0.028;        // Glucose effectiveness S_G (min^-1)
  double p2 = 0.025;        // Insulin action decay rate (min^-1)
  double p3 = 1.3e-5;       // Insulin-dependent clearance sensitivity (min^-2 / (uU/mL))
  double n_clear = 0.23;    // First-order plasma insulin clearance rate (min^-1)
  double gamma = 0.004;     // Pancreatic beta-cell responsiveness ((uU/mL) / (mg/dL * min^2))
  double h_thresh = 95.0;   // Pancreatic glucose threshold (mg/dL)
  double G_bolus = 280.0;   // Initial IVGTT glucose peak (mg/dL)
  double I_bolus = 75.0;    // Phase-1 insulin spike (uU/mL)
};

struct BergmanTrace {
  std::vector<double> t_min;
  std::vector<double> glucose_mg_dL;
  std::vector<double> insulin_uU_mL;
  std::vector<double> action_X;
  double insulin_sensitivity_SI = 0.0;  // p3 / p2
  double glucose_at_60min = 0.0;
  double glucose_at_120min = 0.0;
  double glucose_auc_excess = 0.0;      // integral of max(0, G - G_b) dt
};

inline BergmanTrace simulate_bergman_ivgtt(const BergmanParams& p = {}, double t_end_min = 180.0, double dt = 0.1) {
  detail::require(p.p1 > 0.0 && p.p2 > 0.0 && p.p3 >= 0.0 && p.n_clear > 0.0 && t_end_min > 0.0 && dt > 0.0,
                  "invalid Bergman parameters");
  using Vec3 = std::array<double, 3>;  // G, X, I
  Vec3 y = {p.G_bolus, 0.0, p.I_bolus};

  auto rhs = [&](const Vec3& s, double t) -> Vec3 {
    const double G = std::max(0.0, s[0]);
    const double X = std::max(0.0, s[1]);
    const double I = std::max(0.0, s[2]);
    const double dG = -(p.p1 + X) * G + p.p1 * p.G_b;
    const double dX = -p.p2 * X + p.p3 * std::max(0.0, I - p.I_b);
    // Bounded time-weighted beta-cell second-phase secretion (Bergman 1979):
    const double sec = p.gamma * std::max(0.0, G - p.h_thresh) * std::min(t, 60.0);
    const double dI = sec - p.n_clear * (I - p.I_b);
    return {dG, dX, dI};
  };
  auto add = [](const Vec3& a, const Vec3& b, double sc) {
    return Vec3{a[0] + sc * b[0], a[1] + sc * b[1], a[2] + sc * b[2]};
  };

  BergmanTrace out;
  out.insulin_sensitivity_SI = p.p3 / p.p2;
  const std::size_t steps = static_cast<std::size_t>(std::ceil(t_end_min / dt));
  const std::size_t stride = std::max<std::size_t>(1, steps / 450);
  double t = 0.0;

  for (std::size_t i = 0; i <= steps; ++i) {
    if (i % stride == 0 || i == steps) {
      out.t_min.push_back(t);
      out.glucose_mg_dL.push_back(y[0]);
      out.insulin_uU_mL.push_back(y[2]);
      out.action_X.push_back(y[1]);
    }
    if (std::fabs(t - 60.0) <= 0.5 * dt) out.glucose_at_60min = y[0];
    if (std::fabs(t - 120.0) <= 0.5 * dt) out.glucose_at_120min = y[0];
    if (i == steps) break;
    out.glucose_auc_excess += std::max(0.0, y[0] - p.G_b) * dt;

    const Vec3 k1 = rhs(y, t);
    const Vec3 k2 = rhs(add(y, k1, 0.5 * dt), t + 0.5 * dt);
    const Vec3 k3 = rhs(add(y, k2, 0.5 * dt), t + 0.5 * dt);
    const Vec3 k4 = rhs(add(y, k3, dt), t + dt);
    for (std::size_t j = 0; j < 3; ++j) y[j] += (dt / 6.0) * (k1[j] + 2.0 * k2[j] + 2.0 * k3[j] + k4[j]);
    y[0] = std::max(0.0, y[0]);
    y[1] = std::max(0.0, y[1]);
    y[2] = std::max(0.0, y[2]);
    t += dt;
  }
  return out;
}

// ---- 2. Closed-Loop Arterial Baroreflex Negative Feedback -------------------------------------------------------------------
// Static negative feedback law: closed-loop disturbance response dP_cl = dP_ol / (1 + G_loop).

inline double baroreflex_closed_loop_shift(double open_loop_perturbation_mmHg, double open_loop_gain = 2.5) {
  detail::require(open_loop_gain >= 0.0, "baroreflex open-loop gain must be nonnegative");
  return open_loop_perturbation_mmHg / (1.0 + open_loop_gain);
}

// ---- 3. Kleiber (1932) & West-Brown-Enquist (1997) Allometric Metabolic Scaling ---------------------------------------------
// Basal metabolic rate B = B0 * M^(3/4) (Watts; Kleiber mammalian B0 ~ 3.4 W / kg^(3/4)),
// heart rate f_H = f0 * M^(-1/4), lifespan T = T0 * M^(1/4), yielding exact mass-invariant lifetime heartbeats f_H * T!

struct AllometricProfile {
  double mass_kg = 70.0;
  double bmr_watts = 0.0;
  double mass_specific_bmr_W_kg = 0.0;
  double heart_rate_bpm = 0.0;
  double lifespan_years = 0.0;
  double lifetime_heartbeats = 0.0;
};

inline AllometricProfile kleiber_wbe_scaling(double mass_kg, double B0_W = 3.4, double f0_bpm = 241.0, double T0_yr = 11.8) {
  detail::require(mass_kg > 0.0 && B0_W > 0.0 && f0_bpm > 0.0 && T0_yr > 0.0, "mass and scaling constants must be positive");
  AllometricProfile out;
  out.mass_kg = mass_kg;
  out.bmr_watts = B0_W * std::pow(mass_kg, 0.75);
  out.mass_specific_bmr_W_kg = out.bmr_watts / mass_kg;
  out.heart_rate_bpm = f0_bpm * std::pow(mass_kg, -0.25);
  out.lifespan_years = T0_yr * std::pow(mass_kg, 0.25);
  out.lifetime_heartbeats = out.heart_rate_bpm * out.lifespan_years * 525960.0;  // minutes/year
  return out;
}

}  // namespace physiology::regulation
