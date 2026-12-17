// Checks of our universe's contents (contents.hpp), against Planck's published values (P18, Table 2, the column
// TT, TE, EE + lowE + lensing, whose 68% intervals are given beside each).
//
// - ω_γ, and ω_ν = Σm/94.07 eV × (N_eff/3)^{3/4} for one neutrino of 0.06 eV (0.000645, as CAMB has it);
// - the age 13.797 ± 0.023 Gyr, Ω_m = 0.3153 ± 0.0073, Ω_Λ = 0.6847, z_eq = 3402 ± 26; with the BAO, 13.787,
//   0.3111 and 3387; WMAP's 13.74 ± 0.11;
// - the fluids sum to one, and the massive neutrino's law: its density falls as a⁻⁴ early and a⁻³ late, its state
//   follows the density's slope;
// - with no mass, three light neutrinos.

#include <cmath>

#include <astronomy/cosmology/contents.hpp>
#include <calx/verification/check.hpp>

namespace ac = astronomy::cosmology;

int main() {
  calx::verification::Suite s;
  const double Gyr = 365.25 * 86400e9;
  const auto off = [](double a, double b) { return std::fabs(a / b - 1); };
  const ac::Contents p = ac::planck_2018();
  const auto u = ac::universe(p);
  s.check("ω_γ = 2.4728 × 10⁻⁵ at 2.7255 K (relative)", off(ac::photon_density_parameter(p), 2.4728e-5), 1e-4);
  s.check("a neutrino of 0.06 eV: ω_ν = 0.000645 (relative)", off(ac::massive_neutrino_density_parameter(p), 0.06 / 94.07 * std::pow(3.046 / 3, 0.75)), 1e-3);
  s.check("the age, 13.797 Gyr (Gyr, its interval ± 0.023)", std::fabs(u.age() / Gyr - 13.797), 0.003);
  s.check("Ω_m = 0.3153 ± 0.0073", std::fabs(ac::matter_density_parameter(p) / (p.h * p.h) - 0.3153), 5e-4);
  s.check("Ω_Λ = 0.6847 ± 0.0073", std::fabs(u.fluids().back().omega - 0.6847), 5e-4);
  s.check("z_eq = 3402 ± 26", std::fabs(ac::equality_redshift(p) - 3402), 4);
  const ac::Contents b = ac::planck_2018_bao();
  const auto v = ac::universe(b);
  s.check("with the acoustic oscillations: 13.787 ± 0.020 Gyr, Ω_m = 0.3111 ± 0.0056, z_eq = 3387 ± 21 (in those intervals)",
          std::max({std::fabs(v.age() / Gyr - 13.787) / 0.020, std::fabs(ac::matter_density_parameter(b) / (b.h * b.h) - 0.3111) / 0.0056, std::fabs(ac::equality_redshift(b) - 3387) / 21}), 0.15);
  s.check("WMAP's nine years: 13.74 ± 0.11 Gyr (Gyr)", std::fabs(ac::universe(ac::wmap_nine_years()).age() / Gyr - 13.74), 0.02);
  double sum = u.omega_curvature();
  for (const auto& f : u.fluids()) sum += f.omega;
  s.check("the fluids fill space (their sum less one)", std::fabs(sum - 1), 1e-15);
  {
    const auto& n = u.fluids()[static_cast<std::size_t>(ac::Fluid::massive_neutrinos)];
    double law = 0;
    for (double a : {1e-6, 1e-3, 3e-3, 0.01, 0.1, 1.0}) {
      const double h = 1e-4;
      law = std::max(law, std::fabs((std::log(n.density(a * std::exp(h))) - std::log(n.density(a * std::exp(-h)))) / (2 * h) + 3 * (1 + n.w(a))));
    }
    s.check("the massive neutrino: d ln ρ/d ln a = −3(1 + w)", law, 1e-6);
    s.check("it is light early (w = 1/3) and matter late (w)", std::max(std::fabs(n.w(1e-6) - 1.0 / 3), n.w(1.0)), 2e-4);
  }
  ac::Contents z = p;
  z.massive = 0;
  const auto m = ac::universe(z);
  s.check("without mass: three light neutrinos, ω_γ [1 + (7/8)(4/11)^{4/3} N_eff] of light in all (relative)",
          off((m.fluids()[2].omega + m.fluids()[3].omega) * p.h * p.h, ac::photon_density_parameter(p) * (1 + 7.0 / 8 * std::pow(4.0 / 11, 4.0 / 3) * 3.046)), 1e-12);
  ac::Contents w = p;
  w.massive = 4;
  int refused = 0;
  try { ac::universe(w); } catch (const std::invalid_argument&) { refused++; }
  s.check("four massive neutrinos of three are refused (failures)", 1 - refused, 0);
  return s.done();
}
