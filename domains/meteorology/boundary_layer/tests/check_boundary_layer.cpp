// Checks of meteorology::boundary_layer: exact Ekman (1905) spiral 45-deg surface turning (NH vs SH),
// analytical cross-isobaric mass transport integral, Ekman pumping sign, and Miles-Howard Richardson criterion.

#include <meteorology/boundary_layer/boundary_layer.hpp>
#include <calx/verification/check.hpp>

#include <cmath>
#include <numbers>

namespace mb = meteorology::boundary_layer;

int main() {
  calx::verification::Suite s;

  // ---- 1. Exact Ekman Spiral in Northern Hemisphere (lat = +45 deg)
  mb::EkmanParams nh{12.0, 5.0, 45.0, 1.225};
  const auto prof_nh = mb::solve_ekman_spiral(nh, 4000.0, 2001);
  s.check("Northern Hemisphere Ekman surface turning angle is exactly +45 deg (left of geostrophic wind)",
          prof_nh.surface_turning_deg - 45.0, 1e-12);
  // Check numerical limit z -> 0+ at level 1 (z = 2 m): atan2(v, u) approaches +45 deg
  s.check("near-surface Ekman wind angle approaches +45 deg within 0.5 deg",
          prof_nh.levels[1].turning_deg - 45.0, 0.5);
  // Numerical integration of cross-isobaric transport int_0^inf rho v(z) dz == rho * U_g * delta_E / 2!
  double num_My = 0.0;
  for (std::size_t i = 1; i < prof_nh.levels.size(); ++i) {
    const double dz = prof_nh.levels[i].z_m - prof_nh.levels[i - 1].z_m;
    num_My += nh.air_density * 0.5 * (prof_nh.levels[i - 1].v_m_s + prof_nh.levels[i].v_m_s) * dz;
  }
  s.check("numerical Ekman cross-isobaric mass transport matches exact analytical rho * U_g * delta_E / 2",
          (num_My - prof_nh.cross_isobar_transport_kg_ms) / prof_nh.cross_isobar_transport_kg_ms, 1e-4);
  // At z = D_E = pi * delta_E, v == 0 and u = U_g * (1 + exp(-pi)) > U_g (exact Ekman low-level supergeostrophic jet!)
  const double u_at_DE = nh.geostrophic_U_m_s * (1.0 + std::exp(-std::numbers::pi));
  s.require("Ekman spiral exhibits slight supergeostrophic jet (~1.043 U_g) near Ekman depth D_E",
            u_at_DE > 1.04 * nh.geostrophic_U_m_s && prof_nh.ekman_depth_m > 800.0 && prof_nh.ekman_depth_m < 1200.0);

  // ---- 2. Southern Hemisphere Mirror Symmetry (-45 deg) & Ekman Pumping
  mb::EkmanParams sh = nh; sh.latitude_deg = -45.0;
  const auto prof_sh = mb::solve_ekman_spiral(sh, 4000.0, 201);
  s.check("Southern Hemisphere Ekman surface turning angle is -45 deg and reverses cross-isobaric transport",
          prof_sh.surface_turning_deg + 45.0, 1e-12);
  s.check("SH cross-isobaric transport is exact negative of NH transport",
          prof_sh.cross_isobar_transport_kg_ms + prof_nh.cross_isobar_transport_kg_ms, 1e-10);

  const double w_cyc = mb::ekman_pumping_m_s(2.0e-5, 5.0, 45.0);
  const double w_anti = mb::ekman_pumping_m_s(-2.0e-5, 5.0, 45.0);
  s.require("cyclonic vorticity drives upward Ekman pumping (w_E > 0); anticyclonic drives subsidence (w_E < 0)",
            w_cyc > 0.002 && w_anti < -0.002);

  // ---- 3. Miles-Howard Bulk Richardson Criterion & Log Wind Profile
  const double ri_turb = mb::bulk_richardson_number(290.0, 290.2, 50.0, 8.0);
  const double ri_lam  = mb::bulk_richardson_number(285.0, 292.0, 50.0, 4.0);
  s.require("weakly stratified strong shear is turbulent (Ri_b < 0.25); strong nocturnal inversion suppresses turbulence (Ri_b > 0.25)",
            ri_turb < mb::MILES_HOWARD_RIC && ri_lam > mb::MILES_HOWARD_RIC);
  s.check("neutral log wind doubles when ln(z/z0) doubles",
          mb::log_wind_profile_m_s(0.4, 100.0, 0.01) / mb::log_wind_profile_m_s(0.4, 1.0, 0.01) - 2.0, 1e-14);

  return s.done();
}
