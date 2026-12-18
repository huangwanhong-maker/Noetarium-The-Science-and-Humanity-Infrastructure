#include <molecular_science/thermochemistry/hindered_rotor.hpp>
#include <molecular_science/thermochemistry/rovibration.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <vector>

namespace {
using namespace molecular_science::thermochemistry;
using calx::verification::Suite;
constexpr double pi = std::numbers::pi;
constexpr double R = gas_constant;

template<class Exception = std::logic_error, class F> bool rejected(F f) {
  try { f(); }
  catch (const Exception&) { return true; }
  return false;
}

void partition_checks(Suite& s) {
  const NuclearSpectrum levels{{{100, 3}, {-20}}};
  constexpr double t = 173.;
  const auto q = nuclear_partition(levels, t);
  const auto x = 120 * kelvin_per_cm / t, p = 3. / (std::exp(x) + 3.);
  s.check("unsorted Schottky partition", q.log_q - std::log1p(3 * std::exp(-x)), 2e-15);
  s.check("two-level energy", q.thermal_enthalpy / (R * t) - x * p, 2e-15);
  s.check("two-level heat capacity", q.cp / R - x * x * p * (1 - p), 2e-15);
  s.check("frozen mode", nuclear_partition(levels, 1e-6).cp, 0.);
  auto shifted = levels;
  for (auto& l : shifted.levels) l.energy_cm += 1e9;
  const auto other = nuclear_partition(shifted, t);
  s.require("energy origin leaves thermal terms invariant",
            other.log_q == q.log_q && other.cp == q.cp && other.entropy == q.entropy);
  s.check("origin contributes to ground energy", (other.zero_point - q.zero_point) / 1e9 - R * kelvin_per_cm, 3e-15);
  s.require("zero statistical weight", rejected([] { nuclear_partition({{{0., 0}}}, 200.); }));
  s.require("empty spectrum", rejected([] { nuclear_partition({}, 200.); }));
  s.require("invalid temperature", rejected([&] { nuclear_partition(levels, 0.); }));

  const Molecule m{.045, {3., 1., .8}, 2, {223., 495., 223.}, {{0, 2}, {1000, 1}}, -123456.};
  NuclearSpectrum harmonic;
  for (int v = 0; v < 100; ++v) harmonic.levels.push_back({(v + .5) * 223.});
  const std::array modes{ModeReplacement{2, harmonic}, ModeReplacement{0, harmonic}};
  const auto ref = ideal_gas(m, 310., 2 * bar);
  const auto sum = replace_modes(m, 310., modes, 2 * bar);
  s.check("recover harmonic partition with repeated frequencies", sum.log_q.total() - ref.log_q.total(), 1e-14);
  s.check("recover harmonic zero point", sum.zero_point - ref.zero_point, 5e-12);
  s.check("recover harmonic enthalpy", sum.enthalpy - ref.enthalpy, 6e-11);
  s.check("recover harmonic Cp", sum.cp - ref.cp, 4e-14);
  s.check("recover harmonic Gibbs energy", sum.gibbs - ref.gibbs, 6e-11);
  s.require("duplicate replacement", rejected([&] { replace_modes(m, t, std::array{modes[0], modes[0]}); }));
  s.require("mode index", rejected([&] { replace_modes(m, t, std::array{ModeReplacement{3, levels}}); }));
}

void rotor_checks(Suite& s) {
  // For period 1, x = phi/2 gives Mathieu's equation, q = -V/B.
  // Even-index a and b values in SciPy select pi-periodic solutions.
  const auto one = HinderedRotor::cosine(5., 300., 1);
  const auto m = rotor_levels(one, 34);
  constexpr double reference[]{19.047110475240203, 56.48271566854349, 92.56132179513295,
    127.19421063866497, 160.27007770523434, 191.64476313560854, 221.10166405616627,
    248.4865565423621, 272.0796993752805};
  double largest = 0.;
  for (std::size_t i = 0; i < std::size(reference); ++i)
    largest = std::max(largest, std::abs(m.levels[i].energy_cm - reference[i]));
  s.check("SciPy Mathieu characteristic values", largest, 2e-10);

  const auto three = HinderedRotor::cosine(10., 900., 3, 3);
  const auto result = hindered_rotor(three, 298.15, 1e-9);
  const auto& q = result.partition;
  s.require("independent basis and thermal stopping checks", result.tail_bound <= 1e-9 && result.change <= 1e-9);
  s.check("FFT grid rotor ground", q.ground_cm - 136.41795097517337, 2e-10);
  s.check("FFT grid rotor log q", q.log_q - .3674115550155492, 2e-11);
  s.check("FFT grid rotor entropy", q.entropy - 7.807116099412922, 2e-10);
  s.check("FFT grid rotor Cp", q.cp - 8.49825060694002, 2e-10);
  const auto sector0 = rotor_levels(three, 45, std::array{1u, 0u});
  const auto sector1 = rotor_levels(three, 45, std::array{0u, 1u});
  s.check("tunnelling splitting in conjugate Fourier sectors",
          sector1.levels[0].energy_cm - sector0.levels[0].energy_cm - .00721340189623, 2e-10);
  s.check("conjugate pair degeneracy", sector1.levels[1].energy_cm - sector1.levels[0].energy_cm, 2e-10);
  const auto physical = hindered_rotor(three, 298.15, 1e-9, 128, std::array{1u, 1u});
  s.check("explicit statistics supersede symmetry divisor", physical.partition.entropy - q.entropy - R * std::log(3.), 2e-10);
  const auto shifted = rotor_levels(HinderedRotor::cosine(10., 900., 3, 3, .71), 45);
  s.check("origin of torsion angle", shifted.levels[0].energy_cm - q.ground_cm, 2e-10);
  const auto free = hindered_rotor({7.5, 0., {}}, 298.15);
  s.check("free rotor Gaussian sum at high temperature", free.partition.log_q -
          .5 * std::log(pi * 298.15 / (kelvin_per_cm * 7.5)), 1e-12);
  s.check("free rotor heat capacity", free.partition.cp / R - .5, 1e-12);
  const auto deep = rotor_levels(HinderedRotor::cosine(1., 10000., 1), 80);
  s.check("high-barrier harmonic spacing limit", deep.levels[1].energy_cm - deep.levels[0].energy_cm - 100., .3);

  // Ethane-like equivalent tops, reduced inertia half the assumed methyl value.
  const double b = torsional_constant(.031549 / 2);
  const auto ethane = rotor_levels(HinderedRotor::cosine(b, 1024., 3, 3), 48);
  double gap = 0.;
  for (int i = 0; i < 3; ++i) gap += (ethane.levels[i + 3].energy_cm - ethane.levels[i].energy_cm) / 3;
  s.check("torsion band versus NIST ethane frequency", gap - 289., 3.);
  s.require("Fourier limit reports failure", rejected<std::runtime_error>([&] { hindered_rotor(three, 2000., 1e-10, 8); }));
  s.require("incompatible rotor symmetry", rejected([] { HinderedRotor::cosine(5, 200, 3, 2); }));
  s.require("zero effective inertia", rejected([] { torsional_constant(0.); }));
  s.require("missing sector", rejected([&] { rotor_levels(three, 20, std::array{1u}); }));
}

void scan_checks(Suite& s) {
  std::array<double, 64> scan;
  for (std::size_t j = 0; j < scan.size(); ++j) {
    const double x = 2 * pi * j / scan.size();
    scan[j] = 310 - 175 * std::cos(x) + 48 * std::sin(x) + 20 * std::cos(2 * x) +
              42 * std::sin(2 * x) + 83 * std::cos(3 * x) - 55 * std::sin(3 * x) + 2.5 * std::cos(7 * x);
  }
  const auto fit = fit_rotor(7.25, scan, 3);
  s.check("unmodelled scan harmonic RMS", fit.rms_cm - 2.5 / std::sqrt(2.), 2e-13);
  s.check("unmodelled scan peak", fit.maximum_error_cm - 2.5, 4e-13);
  s.check("sine phase recovered", fit.rotor.harmonics[2].sine_cm + 55, 8e-14);
  // Independently diagonalized on a 129-point periodic coordinate grid.
  const auto r = hindered_rotor(fit.rotor, 600.);
  s.check("asymmetric FFT reference E0", r.partition.ground_cm - 109.95286569063876, 3e-10);
  s.check("asymmetric FFT reference E6", r.spectrum.levels[6].energy_cm - 430.7198997436782, 3e-10);
  s.check("asymmetric FFT reference Cp", r.partition.cp - 5.147544576111215, 3e-10);
  s.check("asymmetric FFT reference enthalpy", r.partition.thermal_enthalpy - 4259.119724488753, 1e-7);
  const Molecule test{.04, {3., 2., 1.5}, 1, {55., 500., 1500.}};
  const std::array substitutions{ModeReplacement{0, r.spectrum}};
  const auto gas = [&](double t) { return replace_modes(test, t, substitutions); };
  constexpr double dt = .01;
  const auto old = gas(600. - dt), now = gas(600.), next = gas(600. + dt);
  s.check("corrected dH/dT", (next.enthalpy - old.enthalpy) / (2 * dt) - now.cp, 3e-8);
  s.check("corrected -dG/dT", (old.gibbs - next.gibbs) / (2 * dt) - now.entropy, 3e-8);
  s.check("G = H - TS", now.gibbs - now.enthalpy + 600 * now.entropy, 8e-11);
  s.require("Nyquist scan ambiguity", rejected([&] { fit_rotor(7.25, scan, 32); }));
  scan[11] = std::numeric_limits<double>::infinity();
  s.require("nonfinite scan", rejected([&] { fit_rotor(7.25, scan, 3); }));
}

void radial_checks(Suite& s) {
  constexpr double h = 1.00782503223, cl = 34.968852682, mu = h * cl / (h + cl);
  const auto well = MorseWell::from_constants(mu, .1274552, 2990.9463, 52.8186);
  const Molecule hcl{.001 * (h + cl), {10.593416}, 1, {2990.9463}};
  const RovibrationalLevels levels(mu, well, well.depth_cm, {.04, .32, 64}, 32);
  double largest = 0.;
  for (unsigned v = 0; v < 4; ++v)
    largest = std::max(largest, std::abs(levels.at(v, 0).energy_cm - well.full_line_energy(v, mu)));
  s.check("four exact full-line Morse levels", largest, 3e-7);
  // Independent Richardson-extrapolated second differences on [.04, .38].
  s.check("SciPy radial v2 J13", levels.at(2, 13).energy_cm - 8929.85041402331, 1e-6);
  s.check("ground bond length", levels.at(0, 0).mean_radius_nm - .12898680345066182, 4e-12);
  s.check("vibrationally averaged B0", levels.at(0, 0).rotation_cm - 10.454344867703547, 2e-10);
  s.require("centrifugal and vibrational expansion", levels.at(0, 10).mean_radius_nm > levels.at(0, 0).mean_radius_nm &&
            levels.at(0, 0).rotation_cm > levels.at(1, 0).rotation_cm);
  const auto r1 = levels.at(1, 2).energy_cm - levels.at(0, 1).energy_cm;
  s.check("R(1) versus numerical radial reference", r1 - 2925.428073441542, 2e-7);
  s.check("R(1) versus Halfacre et al. HCl line", r1 - 2925.89645, .6);
  const auto q = levels.sum(298.15);
  s.check("independent finite-difference log q", q.partition.log_q - 3.0056216199193004, 1e-9);
  s.check("independent thermal enthalpy", q.partition.thermal_enthalpy - 2442.1886005438323, 2e-6);
  s.check("independent nuclear Cp", q.partition.cp - 8.350278067615646, 2e-9);
  s.require("angular and grid tail diagnostics", q.angular_tail_bound < 1e-12 &&
            q.wall_weight < 1e-15 && q.high_frequency_weight < 1e-15 && q.ceiling_over_kt > 190);
  const auto full = rovibrational_gas(hcl, levels, 298.15);
  auto excited = hcl;
  excited.electronic_energy = 42000.;
  excited.electronic = {{0., 3}};
  const auto triplet = rovibrational_gas(excited, levels, 298.15);
  s.check("electronic origin preserved", triplet.enthalpy - full.enthalpy - 42000., 3e-10);
  s.check("electronic degeneracy preserved", triplet.entropy - full.entropy - R * std::log(3.), 1e-12);
  s.check("coupled rotation and stretch counted once", full.cp - q.partition.cp - 2.5 * R, 3e-14);
  s.check("coupled ZPE included once", full.zero_point / (R * kelvin_per_cm) - 1482.2685, 2e-8);
  s.check("ideal gas identity", full.enthalpy - full.internal_energy - R * 298.15, 5e-12);
  s.check("standard entropy versus bulk HCl", full.entropy - 186.902, .25);
  const auto thermal = [&](double t) { return rovibrational_gas(hcl, levels, t); };
  s.check("coupled Cp by dH/dT", (thermal(298.16).enthalpy - thermal(298.14).enthalpy) / .02 - full.cp, 3e-8);
  const auto raw = levels.sum(1000.);
  const RovibrationalLevels extended(mu, well, well.depth_cm, {.04, .32, 64}, 55);
  const auto fine = extended.sum(1000.);
  s.require("angular tail covers added J shells", std::expm1(fine.partition.log_q - raw.partition.log_q)
            <= raw.angular_tail_bound && fine.angular_tail_bound < 1e-7);
  s.require("insufficient J rejected", rejected<std::runtime_error>([&] { thermal(1000.); }));
  s.check("converged gas after angular refinement", rovibrational_gas(hcl, extended, 1000.).cp -
          fine.partition.cp - 2.5 * R, 4e-14);
  const RovibrationalLevels coarse(mu, well, well.depth_cm, {.04, .32, 20}, 28);
  s.require("insufficient radial resolution diagnosed", coarse.sum(298.15).high_frequency_weight > 1e-4 &&
            rejected<std::runtime_error>([&] { rovibrational_gas(hcl, coarse, 298.15); }));
  const RovibrationalLevels tight(mu, well, well.depth_cm, {.109, .148, 48}, 25);
  s.require("walls intrude on wavefunction", tight.sum(298.15).wall_weight > 1e-4 &&
            rejected<std::runtime_error>([&] { rovibrational_gas(hcl, tight, 298.15); }));
  s.require("out-of-range level", rejected([&] { levels.at(100, 0); }));
  s.require("unbound Morse request", rejected([&] { well.full_line_energy(33, mu); }));
  s.require("no bound states below ceiling", rejected([&] { RovibrationalLevels(mu, well, 500., {.04, .32, 32}, 3); }));
  s.require("invalid radial grid", rejected([&] { RovibrationalLevels(mu, well, 10000., {.32, .04, 32}, 3); }));
  s.require("arbitrary curve validation", rejected([&] {
    RovibrationalLevels(mu, [](double) { return std::numeric_limits<double>::quiet_NaN(); }, 10., {.04, .32, 32}, 3);
  }));
}

void spin_checks(Suite& s) {
  // Synthetic hydrogen-like rotor. Compare sectors with a separate weighted sum.
  constexpr double mu = .504;
  const auto well = MorseWell::from_constants(mu, .074, 4400., 121.);
  const RovibrationalLevels levels(mu, well, well.depth_cm, {.005, .25, 64}, 16);
  const Molecule h2{.002016, {60.}, 2, {4400.}};
  const SpinWeights spin{1, 3};
  const auto para = levels.sum(70., {1, 0});
  const auto ortho = levels.sum(70., {0, 3});
  const auto both = levels.sum(70., spin);
  const auto delta = (ortho.partition.ground_cm - para.partition.ground_cm) * kelvin_per_cm / 70.;
  const auto ratio = std::exp(ortho.partition.log_q - para.partition.log_q - delta);
  s.check("odd-J equilibrium fraction from separate sectors", both.odd_fraction - ratio / (1 + ratio), 1e-14);
  s.check("odd sector has its own energy reference", ortho.partition.ground_cm - levels.at(0, 1).energy_cm, 0.);
  s.require("low-temperature even-J limit", levels.sum(5., spin).odd_fraction < 1e-12);
  s.require("homonuclear spin weights required", rejected([&] { rovibrational_gas(h2, levels, 70.); }));
  const auto gas = rovibrational_gas(h2, levels, 70., bar, spin);
  s.check("no second symmetry divisor", gas.log_q.vibration - both.partition.log_q, 2e-15);
  s.require("all parity sectors excluded", rejected([&] { levels.sum(70., {0, 0}); }));
}
} // namespace

int main() {
  Suite s;
  partition_checks(s);
  rotor_checks(s);
  scan_checks(s);
  radial_checks(s);
  spin_checks(s);
  return s.done();
}
