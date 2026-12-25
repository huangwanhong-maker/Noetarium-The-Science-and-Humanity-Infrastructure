// Checks of air_sea::waves: exact finite-depth linear dispersion inversion across deep/intermediate/shallow limits,
// exact group-vs-phase speed bounds (0.5 * c_p <= c_g <= c_p), JONSWAP fetch-limited growth, and Langmuir turbulence number.

#include <air_sea/waves/waves.hpp>
#include <calx/verification/check.hpp>

#include <cmath>
#include <numbers>

namespace aw = air_sea::waves;

int main() {
  calx::verification::Suite s;

  // ---- 1. Exact Linear Dispersion Relation Across Deep, Intermediate, and Shallow Water
  const auto deep = aw::solve_dispersion(10.0, 4000.0);
  const double lambda_deep_exact = aw::GRAVITY_G * 100.0 / (2.0 * std::numbers::pi);  // g T^2 / (2 pi) ~ 156.08 m
  s.check("deep-water (T=10s, h=4000m) dispersion residual < 1e-13", deep.residual, 1e-13);
  s.check("deep-water wavelength matches g T^2 / (2 pi)", (deep.wavelength_m - lambda_deep_exact) / lambda_deep_exact, 1e-12);
  s.check("deep-water group velocity equals exactly 0.5 * phase speed", deep.group_speed_m_s / deep.phase_speed_m_s - 0.5, 1e-12);

  const auto inter = aw::solve_dispersion(10.0, 20.0);
  s.check("intermediate-depth (T=10s, h=20m) dispersion residual < 1e-13", inter.residual, 1e-13);
  s.require("group velocity strictly satisfies 0.5 * c_p < c_g < c_p in intermediate water",
            inter.group_speed_m_s > 0.5 * inter.phase_speed_m_s && inter.group_speed_m_s < inter.phase_speed_m_s);

  const auto shallow = aw::solve_dispersion(20.0, 1.0);  // kh ~ 0.10
  const double c_shallow_exact = std::sqrt(aw::GRAVITY_G * 1.0);
  s.check("shallow-water (T=20s, h=1m) dispersion residual < 1e-13", shallow.residual, 1e-13);
  s.check("shallow-water phase speed approaches sqrt(g h) within 1%",
          (shallow.phase_speed_m_s - c_shallow_exact) / c_shallow_exact, 0.01);
  s.require("shallow-water group speed approaches phase speed (c_g / c_p > 0.98) and shoaling raises wave height (K_s > 1)",
            shallow.group_speed_m_s / shallow.phase_speed_m_s > 0.98 && shallow.shoaling_coeff > 1.0);

  // ---- 2. JONSWAP Fetch-Limited Wind-Wave Spectrum, Significant Wave Height, Stokes Drift, & Langmuir Number
  const auto fetch_short = aw::jonswap_spectrum(12.0, 20000.0, 3.3);
  const auto fetch_long  = aw::jonswap_spectrum(12.0, 200000.0, 3.3);
  const auto pm_dev      = aw::jonswap_spectrum(12.0, 1000000.0, 1.0);  // Pierson-Moskowitz limit

  s.require("longer fetch grows larger significant wave height H_s and longer peak period T_p",
            fetch_long.Hs_m > fetch_short.Hs_m && fetch_long.tp_s > fetch_short.tp_s &&
                fetch_long.Hs_m > 1.5 && fetch_long.Hs_m < 4.5);
  // Exact Pierson-Moskowitz theoretical significant wave height: H_s = 0.21 * U10^2 / g ~ 3.08 m at U10 = 12 m/s
  const double hs_pm_theory = 0.21 * 12.0 * 12.0 / aw::GRAVITY_G;
  s.check("fully-developed Pierson-Moskowitz H_s matches 0.21 U10^2 / g within 8%",
          (pm_dev.Hs_m - hs_pm_theory) / hs_pm_theory, 0.08);
  s.require("open-ocean turbulent Langmuir number La_t lies in classic McWilliams (1997) 0.2 - 0.55 range",
            fetch_long.stokes_drift_m_s > 0.05 && fetch_long.langmuir_number > 0.2 && fetch_long.langmuir_number < 0.55);

  return s.done();
}
