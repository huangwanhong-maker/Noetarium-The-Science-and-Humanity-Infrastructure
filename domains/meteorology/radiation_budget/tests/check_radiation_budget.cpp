#include <calx/verification/check.hpp>
#include <meteorology/radiation_budget/radiation_budget.hpp>

#include <cmath>

int main() {
  using namespace meteorology::radiation_budget;
  calx::verification::Suite s;

  // 1. Wien displacement peak maximizes Planck B_lambda(lambda, T) identically
  {
    const double T_sun = 5772.0;
    const double lam_sun = wien_peak_wavelength_m(T_sun);
    const double eps = 1.0e-10;
    const double b_peak = planck_radiance_lambda(lam_sun, T_sun);
    s.require("solar Wien peak wavelength near 502 nm", std::fabs(lam_sun - 502.0e-9) < 1.0e-9);
    s.require("Wien wavelength strictly maximizes Planck B_lambda(T_sun)",
              b_peak > planck_radiance_lambda(lam_sun - eps, T_sun) &&
              b_peak > planck_radiance_lambda(lam_sun + eps, T_sun));

    const double lam_earth = wien_peak_wavelength_m(288.0);
    s.require("terrestrial 288 K Wien peak near 10.06 um (thermal IR window)",
              std::fabs(lam_earth - 10.06e-6) < 0.05e-6);

    // Numerical Stefan-Boltzmann integral pi * int B_lambda dlambda == sigma T^4
    const double T = 300.0;
    const int N = 4000;
    const double lmin = 1.0e-6, lmax = 200.0e-6;
    const double dl = (lmax - lmin) / N;
    double integ = 0.0;
    for (int i = 0; i <= N; ++i) {
      const double w = (i == 0 || i == N) ? 0.5 : 1.0;
      integ += w * planck_radiance_lambda(lmin + i * dl, T);
    }
    const double flux_num = kPi * integ * dl;
    const double flux_sb  = stefan_boltzmann_flux_W_m2(T);
    s.require("integrated Planck radiance matches Stefan-Boltzmann sigma T^4 to < 0.2%",
              std::fabs(flux_num - flux_sb) / flux_sb < 2e-3);
  }

  // 2. Schwarzschild isothermal slab Kirchhoff conservation & N-layer gray greenhouse stack
  {
    const auto sl = schwarzschild_isothermal_slab(300.0, 200.0, 1.2, 0.8);
    s.require("Kirchhoff transmissivity + emissivity == 1.0 exact",
              std::fabs((sl.transmissivity + sl.emissivity) - 1.0) < 1e-15);
    const auto sl_eq = schwarzschild_isothermal_slab(250.0, 250.0, 3.5, 0.6);
    s.require("isothermal equilibrium I_in == B_slab leaves radiance unchanged",
              std::fabs(sl_eq.outgoing_radiance - 250.0) < 1e-13);

    const double teq = 255.0;
    s.require("0-layer greenhouse equals T_eq", std::fabs(n_layer_surface_temp_K(teq, 0) - teq) < 1e-13);
    s.require("1-layer greenhouse equals 2^(1/4) * T_eq (~303 K)",
              std::fabs(n_layer_surface_temp_K(teq, 1) - teq * std::pow(2.0, 0.25)) < 1e-12);
    s.require("surface temperature grows monotonically with opaque layer count N",
              n_layer_surface_temp_K(teq, 2) > n_layer_surface_temp_K(teq, 1));
  }

  // 3. Earth TOA budget, stabilizing Planck feedback & Myhre CO2 doubling forcing (~3.71 W/m^2)
  {
    const auto eb = earth_toa_budget(1361.0, 0.30, 288.0, 0.612);
    s.require("Earth ASR near 238 W/m^2 and OLR nearly balanced",
              std::fabs(eb.absorbed_shortwave_W_m2 - 238.175) < 0.1 && std::fabs(eb.net_imbalance_W_m2) < 5.0);
    s.require("Planck climate feedback strongly negative (stabilizing ~ -3.3 W/m^2/K)",
              eb.planck_feedback_W_m2_K < -3.0 && eb.planck_feedback_W_m2_K > -3.6);
    const double df_2x = myhre_co2_forcing_W_m2(560.0, 280.0);
    s.require("Myhre 2xCO2 radiative forcing equals 5.35 * ln(2) = 3.708 W/m^2",
              std::fabs(df_2x - 5.35 * std::log(2.0)) < 1e-13);
  }

  return s.done();
}
