#include <calx/verification/check.hpp>
#include <climate/cryosphere/cryosphere.hpp>

#include <cmath>

int main() {
  using namespace climate::cryosphere;
  calx::verification::Suite s;

  // 1. Nye parabolic ice-sheet profile: Greenland-scale half-width L = 750 km, tau0 = 100 kPa -> H0 ~ 4.08 km
  const double L = 750000.0;
  const double tau0 = 1.0e5;
  const double H0_nye = nye_parabolic_thickness_m(0.0, L, tau0);
  s.require("Nye Greenland-scale divide thickness in [3.5, 4.5] km", H0_nye > 3500.0 && H0_nye < 4500.0);
  s.check("Nye thickness vanishes at margin x = L", nye_parabolic_thickness_m(L, L, tau0), 1e-12);
  // Numerical check of constant basal shear stress tau_b = -rho_i g H dH/dx == tau_0 at interior x = 300 km
  const double x_t = 300000.0, dx = 1.0;
  const double H_t = nye_parabolic_thickness_m(x_t, L, tau0);
  const double dH_dx = (nye_parabolic_thickness_m(x_t + dx, L, tau0) - nye_parabolic_thickness_m(x_t - dx, L, tau0)) / (2.0 * dx);
  const double tau_b = -kIceDensity * kGravity * H_t * dH_dx;
  s.check("Nye exact constant basal shear stress tau_b == tau_0", std::abs(tau_b - tau0) / tau0, 1e-8);

  // 2. Vialov (1958) isothermal Glen's law (n=3) steady-state flux balance q(x) == a * x identically!
  const VialovParams vp{};
  const double H0_v = vialov_summit_thickness_m(vp);
  s.require("Vialov Greenland-scale summit thickness in [2.5, 4.5] km", H0_v > 2500.0 && H0_v < 4500.0);
  s.check("Vialov H(0) == H_0", std::abs(vialov_thickness_m(0.0, vp) - H0_v), 1e-12);
  s.check("Vialov H(L) == 0", vialov_thickness_m(vp.half_span_L_m, vp), 1e-12);
  for (double frac : {0.2, 0.5, 0.8}) {
    const double x = frac * vp.half_span_L_m;
    const double q = vialov_flux_m2_s(x, vp);
    const double ax = vp.accumulation_m_s * x;
    s.check("Vialov exact SIA mass-conservation q(x) == a*x", std::abs(q - ax) / ax, 1e-12);
  }

  // 3. Stefan (1891) conductive sea-ice freezing over 100 days at dT = 20 K (~1.54 m)
  const double t_100d = 100.0 * 86400.0;
  const double h_100 = stefan_sea_ice_thickness_m(t_100d, 20.0);
  s.require("Stefan 100-day Arctic winter sea-ice thickness in [1.3, 1.8] m", h_100 > 1.3 && h_100 < 1.8);
  const double h_400 = stefan_sea_ice_thickness_m(4.0 * t_100d, 20.0);
  s.check("Stefan exact sqrt(t) scaling h(4t) == 2*h(t)", std::abs(h_400 - 2.0 * h_100), 1e-12);

  // 4. Eustatic Sea-Level Equivalent: Greenland (~2.96e15 m^3 ice -> ~7.3 m SLE)
  const double sle_gis = sea_level_equivalent_m(2.96e15);
  s.require("Greenland ice-sheet SLE in [7.0, 7.6] m", sle_gis > 7.0 && sle_gis < 7.6);
  s.check("SLE volume additivity",
          std::abs(sea_level_equivalent_m(2.96e15 + 2.65e16) -
                   (sea_level_equivalent_m(2.96e15) + sea_level_equivalent_m(2.65e16))),
          1e-12);

  return s.done();
}
