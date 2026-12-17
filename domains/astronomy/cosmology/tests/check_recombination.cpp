// Checks of recombination and reionisation (recombination.hpp).
//
// - Planck's derived parameters (P18, Table 2, TT, TE, EE + lowE + lensing): z_* = 1089.92 ± 0.25, r_* = 144.43 ±
//   0.26 Mpc, 100 θ_* = 1.04110 ± 0.00031, z_d = 1059.94 ± 0.30, r_d = 147.09 ± 0.26 Mpc, z_re = 7.67 ± 0.73; the
//   same with the acoustic oscillations: 1089.80, 144.57, 1060.01, 147.21;
// - equilibrium where it holds: helium and hydrogen on Saha's equation before they leave it; hydrogen later than Saha
//   after, and frozen near 2 × 10⁻⁴ electrons per nucleus;
// - the gas: at the light's temperature until z ≈ 200, then cooling as (1 + z)²;
// - what the three levels alone give: z_* half a unit earlier;
// - the optical depth asked for, the sound horizon by its closed form with light, baryons and matter (Hu and
//   Sugiyama 1995), and independence of the tolerance.

#include <cmath>
#include <vector>

#include <astronomy/cosmology/recombination.hpp>
#include <calx/verification/check.hpp>

namespace ac = astronomy::cosmology;
namespace pt = physis::thermodynamics;

int main() {
  calx::verification::Suite s;
  const auto off = [](double a, double b) { return std::fabs(a / b - 1); };
  const ac::Recombination r(ac::planck_2018());
  const double zs = r.last_scattering(), zd = r.drag_epoch(), rs = r.sound_horizon(zs), rd = r.sound_horizon(zd);
  s.check("last scattering at z_* = 1089.92 ± 0.25", std::fabs(zs - 1089.92), 0.05);
  s.check("sound had come r_* = 144.43 ± 0.26 Mpc (Mpc)", std::fabs(rs - 144.43), 0.03, "Mpc");
  s.check("the angle 100 θ_* = 1.04110 ± 0.00031", std::fabs(100 * rs / (r.expansion().comoving_distance(zs) / ac::megaparsec) - 1.04110), 1e-4);
  s.check("the drag epoch z_d = 1059.94 ± 0.30", std::fabs(zd - 1059.94), 0.05);
  s.check("r_d = 147.09 ± 0.26 Mpc, the ruler of the galaxies (Mpc)", std::fabs(rd - 147.09), 0.03, "Mpc");
  s.check("reionisation at z = 7.67 ± 0.73 for an optical depth of 0.0544", std::fabs(r.reionisation_redshift() - 7.67), 0.1);
  {
    const ac::Recombination b(ac::planck_2018_bao());
    const double z = b.last_scattering(), d = b.drag_epoch();
    s.check("with the acoustic oscillations: 1089.80, 144.57, 1060.01, 147.21 (the greatest difference)",
            std::max({std::fabs(z - 1089.80), std::fabs(b.sound_horizon(z) - 144.57), std::fabs(d - 1060.01), std::fabs(b.sound_horizon(d) - 147.21)}), 0.1);
  }
  {
    const double h = physis::units::si::planck, c = physis::units::si::speed_of_light, f = r.helium_fraction();
    const std::vector<pt::Element> gas{{{h * c * ac::levels::hydrogen_ionisation}, {2, 1}}, {{h * c * ac::levels::helium_ionisation, h * c * ac::levels::helium_second_ionisation}, {1, 2, 1}}};
    const auto saha = [&](double z) { const double n = r.hydrogen_today() * std::pow(1 + z, 3); return pt::ionise(gas, std::vector<double>{n, f * n}, 2.7255 * (1 + z)).electrons / n; };
    double early = 0;
    for (double z : {9000.0, 6000.0, 4500.0, 3300.0, 3000.0, 2800.0}) early = std::max(early, off(r.recombined(z), saha(z)));
    s.check("Saha's equation down to z = 2800 (relative)", early, 2e-3);
    s.check("after it hydrogen is late: at z = 1200 five times the electrons of equilibrium and more (ratio, inverted)", saha(1200) / r.recombined(1200), 0.2);
    s.check("about 2 × 10⁻⁴ electrons per nucleus are left at z = 10 (less 2 × 10⁻⁴)", std::fabs(r.recombined(10) - 2e-4), 2e-5);
  }
  s.check("the gas has the light's temperature at z = 600 (relative)", off(r.gas_temperature(600), 2.7255 * 601), 6e-3);
  s.check("and cools as (1 + z)² once it is let go: d ln T/d ln(1+z) at z = 15, less 2", std::fabs(std::log(r.gas_temperature(16) / r.gas_temperature(14)) / std::log(17.0 / 15) - 2), 0.04);
  {
    const ac::Recombination plain(ac::planck_2018(), {.corrected = false});
    s.check("the three levels alone: last scattering earlier by 0.42", std::fabs(zs - plain.last_scattering() - 0.42), 0.02);
    const ac::Recombination fine(ac::planck_2018(), {.tolerance = 1e-10});
    double d = 0;
    for (double z : {1400.0, 1100.0, 900.0, 300.0, 20.0}) d = std::max(d, off(fine.recombined(z), r.recombined(z)));
    s.check("the electrons do not depend on the tolerance (relative)", d, 2e-5);
  }
  s.check("the optical depth through reionisation is the one asked for", std::fabs(r.optical_depth(100) - r.optical_depth(100, false) - 0.0544), 1e-7);
  {
    // massless neutrinos only, before dark energy matters: r_s = (2/3k_eq) √(6/R_eq) ln[(√(1+R)+√(R+R_eq))/(1+√R_eq)]
    ac::Contents c = ac::planck_2018();
    c.massive = 0;
    const ac::Recombination m(c);
    const double z = 1100, aeq = (ac::photon_density_parameter(c) + 3 * ac::massless_neutrino_density_parameter(c)) / (c.baryons + c.cold_matter);
    const double R = m.baryon_loading(z), Req = m.baryon_loading(1 / aeq - 1), keq = std::sqrt(2 * (c.baryons + c.cold_matter) / aeq) * 100e3 / physis::units::si::speed_of_light;
    s.check("the sound horizon against its closed form (relative)", off(m.sound_horizon(z), 2 / (3 * keq) * std::sqrt(6 / Req) * std::log((std::sqrt(1 + R) + std::sqrt(R + Req)) / (1 + std::sqrt(Req)))), 2e-6);
  }
  return s.done();
}
