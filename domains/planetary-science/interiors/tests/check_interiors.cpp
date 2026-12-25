#include <calx/verification/check.hpp>
#include <planetary_science/interiors/interiors.hpp>

#include <cmath>

int main() {
  using namespace planetary_science::interiors;
  calx::verification::Suite s;

  // 1. Exact homogeneous sphere limit: MoIF == 2/5 and P_c == 3 G M^2 / (8 pi R^4)
  {
    const TwoLayerBody hom{6.371e6, 0.0, 5514.0, 5514.0};
    const auto res = solve_two_layer(hom);
    const double p_analytic = 3.0 * kG * res.mass_kg * res.mass_kg / (8.0 * kPi * std::pow(hom.radius_m, 4));
    s.require("homogeneous sphere exact MoIF == 0.4", std::fabs(res.moif - 0.4) < 1e-15);
    s.require("homogeneous sphere exact central pressure == 3GM^2/(8pi R^4)",
            std::fabs(res.central_pressure_Pa - p_analytic) / p_analytic < 1e-14);
  }

  // 2. Differentiated Earth-like two-layer interior: MoIF < 0.4, higher P_c, exact inversion & numerical match
  {
    const TwoLayerBody earth{6.371e6, 3.480e6, 10900.0, 4460.0};
    const auto res = solve_two_layer(earth);
    s.require("differentiated Earth MoIF strictly below 0.4 and near 0.33",
            res.moif < 0.4 && res.moif > 0.32 && res.moif < 0.35);
    s.require("differentiated Earth mean density near 5510 kg/m^3",
            std::fabs(res.mean_density_kg_m3 - 5508.0) < 10.0);
    s.require("differentiated Earth central pressure > 300 GPa",
            res.central_pressure_Pa > 300.0e9 && res.central_pressure_Pa < 360.0e9);

    // Closed-form MoIF-to-core inversion recovers exact (f, rho_c) to machine precision
    const auto inv = invert_core_from_moif(res.mean_density_kg_m3, res.moif, earth.mantle_density_kg_m3);
    s.require("closed-form MoIF inversion recovers core fraction f to < 1e-13",
            std::fabs(inv.core_radius_fraction - res.core_radius_fraction) < 1e-13);
    s.require("closed-form MoIF inversion recovers core density rho_c to < 1e-10",
            std::fabs(inv.core_density_kg_m3 - earth.core_density_kg_m3) < 1e-10);

    // Numerical spherical shell integrator matches analytical two-layer MoIF and P_c
    const auto prof = integrate_hydrostatic(
        earth.radius_m,
        [&](double r) { return (r < earth.core_radius_m) ? earth.core_density_kg_m3 : earth.mantle_density_kg_m3; },
        2000);
    s.require("numerical hydrostatic integrator matches analytical MoIF to < 1e-4",
            std::fabs(prof.moif - res.moif) < 1e-4);
    s.require("numerical hydrostatic integrator matches analytical central pressure to < 0.2%",
            std::fabs(prof.pressure_Pa[0] - res.central_pressure_Pa) / res.central_pressure_Pa < 2e-3);
  }

  // 3. Kelvin-Love number k2 bounds & Io Peale-Cassen-Reynolds volcanic tidal heating
  {
    const double k2_fluid = kelvin_love_k2(0.0, 3528.0, 1.796, 1.8216e6);
    const double k2_rock  = kelvin_love_k2(6.0e10, 3528.0, 1.796, 1.8216e6);
    s.require("Kelvin-Love fluid limit (mu=0) equals exact 1.5", std::fabs(k2_fluid - 1.5) < 1e-15);
    s.require("elastic rocky sphere Love number strictly in (0, 1.5)", k2_rock > 0.0 && k2_rock < 1.5);

    // Io around Jupiter: M_J = 1.898e27 kg, a = 4.217e8 m, e = 0.0041, R = 1.8216e6 m, k2/Q ~ 0.015
    const auto io = eccentricity_tidal_heating(1.89813e27, 4.217e8, 0.0041, 1.8216e6, 0.54, 36.0);
    s.require("Io tidal heating reproduces > 1.5 W/m^2 global volcanic heat flux",
            io.surface_flux_W_m2 > 1.5 && io.surface_flux_W_m2 < 6.0);
    const auto io_zero = eccentricity_tidal_heating(1.89813e27, 4.217e8, 0.0, 1.8216e6, 0.54, 36.0);
    s.require("circular orbit (e=0) produces exact zero eccentricity tidal heating",
            io_zero.power_W == 0.0);
  }

  return s.done();
}
