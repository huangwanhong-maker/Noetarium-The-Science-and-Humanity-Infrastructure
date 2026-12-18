#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <limits>
#include <numbers>
#include <stdexcept>

#include <astronomy/cosmology/hydrogen21.hpp>
#include <calx/verification/check.hpp>

namespace {
using namespace astronomy::cosmology;
using calx::verification::Suite;

template<class F> bool rejects(F f) {
  try { f(); } catch (const std::logic_error&) { return true; }
  return false;
}

void reference(Suite& s, const Recombination& history) {
#ifdef COSMOLOGY_FIXTURES
  const std::filesystem::path root = COSMOLOGY_FIXTURES;
#else
  const auto root = std::filesystem::path(__FILE__).parent_path()/"fixtures";
#endif
  std::ifstream f(root/"camb-spin.txt");
  double z, tm, xe, ts, tb, thermal = 0, electrons = 0, spin = 0, brightness = 0;
  int count = 0;
  while (f >> z >> tm >> xe >> ts >> tb) {
    const auto line = hydrogen21(history, z);
    thermal = std::max(thermal, std::abs(line.gas_temperature/tm-1));
    electrons = std::max(electrons, std::abs(history.recombined(z)/xe-1));
    spin = std::max(spin, std::abs(line.spin_temperature/ts-1));
    brightness = std::max(brightness, std::abs(line.brightness_mk-tb));
    ++count;
  }
  s.require("CAMB RECFAST dark-ages nodes", count == 21);
  s.check("CAMB gas temperature fractional residual", thermal, 5e-5);
  s.check("CAMB residual electron abundance fractional residual", electrons, 2e-4);
  s.check("CAMB spin temperature fractional residual", spin, 4e-4);
  s.check("brightness from CAMB spin and thermal history", brightness, .025, "mK");

  double minimum = 0, best = 0;
  bool ordering = true;
  for (int j = 300; j <= 3000; ++j) {
    const auto line = hydrogen21(history, j*.1);
    ordering &= line.gas_temperature < line.spin_temperature && line.spin_temperature < line.radiation_temperature;
    if (line.brightness_mk < minimum) { minimum = line.brightness_mk; best = j*.1; }
  }
  s.require("collisional spin temperature between gas and CMB", ordering);
  s.check("dark-ages trough vs reference cosmology in arXiv 2510.21633", minimum + 40.6, 1., "mK");
  s.check("trough redshift", best - 85.6, 1.5);
}

void equilibrium(Suite& s, const Recombination& history) {
  const auto rates = collision_rates21(100);
  s.check("H atom de-excitation at 100 K, SI", rates.atom/1.19e-16-1, 1e-13);
  s.check("electron de-excitation at 100 K, SI", rates.electron/2.26e-15-1, 1e-13);
  s.check("proton de-excitation at 100 K, SI", rates.proton/3.379e-16-1, 1e-13);
  s.check("hyperfine splitting", splitting21-.0681687, .000001, "K");
  constexpr double z = 17.;
  const double cmb = history.contents().temperature*(1+z);
  Gas21 gas;
  gas.gas_temperature = cmb;
  gas.lyman_scattering = 1e-9;
  const auto equal = hydrogen21(history,z,gas);
  s.check("common thermal bath fixes spin temperature", equal.spin_temperature-cmb, 2e-12, "K");
  s.check("no contrast in equilibrium", equal.brightness_mk, 1e-10, "mK");
  gas.gas_temperature = 8.;
  gas.neutral_fraction = 0.;
  const auto ionized = hydrogen21(history,z,gas);
  s.require("fully ionized gas is transparent", ionized.optical_depth==0 && ionized.brightness_mk==0);
  gas.neutral_fraction = 1.;
  gas.lyman_scattering = 0;
  gas.overdensity = -1 + 1e-10;
  const auto dilute = hydrogen21(history,z,gas);
  s.check("CMB fixes spin in dilute gas", dilute.spin_temperature/cmb-1, 1e-9);
  s.check("thin limit of escape", dilute.escape_probability-1, 1e-9);
  gas.overdensity = 0;
  gas.lyman_scattering = 1e-9;
  const auto line = hydrogen21(history,z,gas);
  s.check("Wouthuysen-Field coupling", line.lyman_coupling-(4./27)*1e-9*splitting21/(cmb*spontaneous21), 1e-12);
  // Independently impose detailed balance using the triplet-to-singlet ratio.
  const double photon = 1/std::expm1(splitting21/cmb);
  const double up = line.escape_probability*spontaneous21*photon +
                    (line.collision_rate + (4./27)*1e-9)*std::exp(-splitting21/8.);
  const double down = line.escape_probability*spontaneous21*(1+photon) + line.collision_rate + (4./27)*1e-9;
  s.check("up/down population ratio", std::exp(-splitting21/line.spin_temperature)-up/down, 1e-14);
  s.require("strong coupling drives absorption", line.brightness_mk < -100 && line.spin_temperature > 8);
  gas.lyman_scattering = 1e-3;
  gas.color_temperature = 120.;
  const auto hot = hydrogen21(history,z,gas);
  s.check("dominant scattering drives spin to color temperature", hot.spin_temperature-120., .001, "K");
  s.require("hot color bath produces emission", hot.brightness_mk > 0);
  gas.velocity_gradient = -.99999999;
  const auto thick = hydrogen21(history,z,gas);
  const auto radiation = [](double kelvin) { return splitting21/std::expm1(splitting21/kelvin); };
  s.check("optically thick saturation", thick.brightness_mk - 1000*(radiation(hot.spin_temperature)-radiation(cmb))/(1+z), 1e-8, "mK");
  s.check("directional gradient rescales optical depth", thick.optical_depth*(1+gas.velocity_gradient)/hot.optical_depth-1, 1e-12);
  gas.velocity_gradient = -1;
  s.require("velocity caustic rejected", rejects([&] { hydrogen21(history,z,gas); }));
  gas = {};
  gas.neutral_fraction = .8;
  gas.electron_fraction = .02;
  s.require("inconsistent electron count rejected", rejects([&] { hydrogen21(history,z,gas); }));
  s.require("temperature extrapolation rejected", rejects([] { collision_rates21(.9); }));
  s.require("nonfinite redshift rejected", rejects([&] {
    hydrogen21(history,std::numeric_limits<double>::quiet_NaN());
  }));
}

void observables(Suite& s, const Recombination& history) {
  constexpr double z = 80.;
  const auto line = hydrogen21(history,z);
  const double nu = line.frequency_mhz;
  s.check("narrow frequency bin", channel21(history,nu-.0001,nu+.0001)-line.brightness_mk, 1e-7, "mK");
  const double full = channel21(history,16.,18.,{},32);
  const double divided = (channel21(history,16.,16.5,{},32) + 3*channel21(history,16.5,18.,{},32))/4;
  s.check("rectangular band weighted by frequency width", full-divided, 1e-6, "mK");
  s.require("inverted receiver band rejected", rejects([&] { channel21(history,18.,16.); }));
  const auto a = response21(history,z,{},2./3);
  const auto b = response21(history,z,{},2./3,5e-5);
  s.check("density response under step refinement", a.density-b.density, 1e-5, "mK");
  Gas21 shear;
  shear.velocity_gradient = -1e-5;
  const double low = hydrogen21(history,z,shear).brightness_mk;
  shear.velocity_gradient = 1e-5;
  const double high = hydrogen21(history,z,shear).brightness_mk;
  s.check("velocity response vs perturbed optical depth", a.velocity-(low-high)/2e-5, 1e-6, "mK");
  const double f = .95, pm = 1.7;
  const auto p = power21(a,pm,f);
  const auto rule = calx::quadrature::gauss_legendre(12);
  const auto original = [&](double mu) { return pm*std::pow(a.density+mu*mu*f*a.velocity,2); };
  const double mono = .5*rule(original);
  const double quad = 2.5*rule([&](double mu) {return original(mu)*.5*(3*mu*mu-1);});
  s.check("monopole by angle integration", p.monopole-mono, 1e-8);
  s.check("quadrupole by angle integration", p.quadrupole-quad, 1e-8);
  s.check("power recovered from all three multipoles", p.at(.38)-original(.38), 1e-8);
  s.check("power per log wavenumber", p.variance_per_log(.2) - .008*mono/(2*std::numbers::pi*std::numbers::pi), 1e-10);
  s.require("invalid line-of-sight cosine rejected", rejects([&] { p.at(1.1); }));
  s.require("nonphysical power rejected", rejects([&] { power21(a,-.1,f); }));
}
}  // namespace

int main() {
  Suite s;
  const Recombination history(planck_2018());
  reference(s,history);
  equilibrium(s,history);
  observables(s,history);
  return s.done();
}
