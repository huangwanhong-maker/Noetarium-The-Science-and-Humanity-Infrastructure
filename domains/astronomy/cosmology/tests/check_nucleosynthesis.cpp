// Checks of the first nuclei: the weak rates and the warmth against their limits, the elements against the published codes and the
// sky, and how they answer to what the universe holds.

#include <algorithm>
#include <cmath>
#include <numbers>

#include <astronomy/cosmology/nucleosynthesis.hpp>
#include <calx/verification/check.hpp>

namespace ac = astronomy::cosmology;

namespace { double off(double a, double b) { return std::fabs(a / b - 1); } }

int main() {
  calx::verification::Suite s;
  const auto& stage = ac::EarlyThermal::shared();
  s.check("the neutrinos are colder by (4/11)^{1/3} once the positrons are gone (relative)", off(stage.neutrino_ratio(6e7), std::cbrt(4.0 / 11)), 1e-9);
  s.check("and as warm before (relative)", off(stage.neutrino_ratio(2e11), 1), 1e-3);
  {
    const ac::WeakInteraction weak(878.4, true), plain(878.4, false);
    const double cold = 1e7, hot = 5e10, kT = physis::units::si::boltzmann * hot / physis::chemistry::mega_electron_volt;
    s.check("a neutron in the cold lives 878.4 s (relative)", off(weak.at(cold, cold).neutron_to_proton * 878.4, 1), 1e-4);
    const auto b = weak.at(hot, hot), p = plain.at(hot, hot);
    s.check("with one temperature, rates back and forth as e^{−Q/kT} (relative)", std::max(off(b.proton_to_neutron / b.neutron_to_proton, std::exp(-1.29333236 / kT)), off(p.proton_to_neutron / p.neutron_to_proton, std::exp(-1.29333236 / kT))), 1e-6);
    s.check("hot rates grow as T⁵ (the power from 2 to 4 × 10¹¹ K, less 5)", std::fabs(std::log(plain.at(4e11, 4e11).neutron_to_proton / plain.at(2e11, 2e11).neutron_to_proton) / std::log(2.0) - 5), 0.05);
  }
  const ac::Contents c = ac::planck_2018();
  const auto r = ac::primordial_elements(c);
  s.check("baryons to light, 6.12 × 10⁻¹⁰ (relative)", off(r.baryons_per_photon, 6.12e-10), 2e-3);
  // Planck 2018 (VI, §7.6): 0.24672 for the number of baryons, by PArthENoPE; PRIMAT: 0.24709 ± 0.00017
  s.check("helium, 0.2462, less 0.2467–0.2471 of the codes that count what is left out here", std::fabs(r.helium - 0.2467), 1e-3);
  s.check("by weight 0.0013 less (Planck's 0.246727 and 0.245401)", std::fabs(r.helium - r.helium_by_weight() - 0.001326), 2e-5);
  s.check("deuterium, 2.49 × 10⁻⁵ of hydrogen (PRIMAT 2.46 ± 0.04, Cooke et al. 2018 2.527 ± 0.030 in the sky; less 2.50)", std::fabs(r.deuterium * 1e5 - 2.50), 0.05);
  s.check("helium-3, 1.04 × 10⁻⁵ (PRIMAT 1.074 ± 0.026)", std::fabs(r.helium3 * 1e5 - 1.05), 0.05);
  s.check("lithium, 4.8 × 10⁻¹⁰, where old stars show 1.6: the cosmological lithium problem (PRIMAT 5.62 ± 0.25, others 4.7)", std::fabs(r.lithium7 * 1e10 - 5.1), 0.6);
  {
    double worst = 0;
    const int a[] = {1, 1, 2, 3, 3, 4, 6, 7, 7};
    for (const auto& y : r.abundance) { double b = 0; for (int i = 0; i < 9; i++) b += a[i] * y[static_cast<std::size_t>(i)]; worst = std::max(worst, std::fabs(b - 1)); }
    s.check("baryons are kept all along", worst, 1e-9);
    std::size_t i = 0;
    while (r.temperature[i] > 1e9) i++;
    s.check("10⁹ K at 168 s (s; Weinberg's 182 s from three kinds of neutrino and rounded constants)", std::fabs(r.time[i] - 168), 2, "s");
  }
  {
    const auto with = [&](auto change) { ac::Contents d = c; ac::NucleosynthesisOptions o; change(d, o); return ac::primordial_elements(d, o); };
    const auto life = with([](auto&, auto& o) { o.neutron_life += 1; });
    s.check("a second more of the neutron's life: 2.0 × 10⁻⁴ more helium (relative)", off((life.helium - r.helium) / 2.05e-4, 1), 0.05);
    const auto more = with([](auto& d, auto&) { d.baryons *= 1.02; });
    s.check("deuterium falls as ω_b^{−1.6} (power less −1.6)", std::fabs(std::log(more.deuterium / r.deuterium) / std::log(1.02) + 1.6), 0.05);
    const auto kinds = with([](auto& d, auto&) { d.neutrinos += 1; });
    s.check("a fourth kind of neutrino: 0.013 more helium", std::fabs(kinds.helium - r.helium - 0.0128), 8e-4);
    const auto fine = with([](auto&, auto& o) { o.tolerance = 1e-10; });
    s.check("none of it depends on the tolerance (relative)", std::max({off(fine.helium, r.helium), off(fine.deuterium, r.deuterium), off(fine.helium3, r.helium3), off(fine.lithium7, r.lithium7)}), 1e-5);
    const auto plain = with([](auto&, auto& o) { o.corrected = false; });
    s.check("Coulomb's and the radiative corrections together: 0.0031 of helium", std::fabs(r.helium - plain.helium - 0.0031), 2e-4);
  }
  return s.done();
}
