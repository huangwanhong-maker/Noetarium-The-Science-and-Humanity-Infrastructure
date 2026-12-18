#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <vector>

#include <molecular_science/thermochemistry/examples.hpp>
#include <calx/verification/check.hpp>

namespace {
using namespace molecular_science::thermochemistry;
using calx::verification::Suite;
constexpr auto inf = std::numeric_limits<double>::infinity();

template<class F> bool rejects(F f) {
  try { f(); } catch (const std::logic_error&) { return true; }
  return false;
}

void partition_checks(Suite& s) {
  constexpr double t = 298.15;
  const Molecule argon{.039948, {}, 1, {}};
  const auto ar = ideal_gas(argon, t);
  s.check("argon entropy vs NIST", ar.entropy - 154.846, .003, "J/(mol K)");
  s.check("monatomic Cp/R", ar.cp / gas_constant - 2.5, 1e-14);
  s.check("ideal-gas H-U", ar.enthalpy - ar.internal_energy - gas_constant*t, 1e-11);
  const auto carbon_monoxide = ideal_gas({.0280101, {1.92253}, 1, {2170}}, t);
  s.check("CO linear rotor entropy vs NIST", carbon_monoxide.entropy - 197.660, .03, "J/(mol K)");
  s.check("CO heat capacity vs CCCBDB", carbon_monoxide.cp - 29.14, .03, "J/(mol K)");
  const auto h = ideal_gas(water(), t);
  s.check("water nonlinear rotor entropy vs NIST", h.entropy - 188.835, .2, "J/(mol K)");
  s.check("water heat capacity vs CCCBDB", h.cp - 33.60, .2, "J/(mol K)");
  s.check("water H(298)-H(0) vs CCCBDB", h.thermal_enthalpy - 9900, 35, "J/mol");
  s.check("water harmonic zero-point energy", h.zero_point - 56368.03772895, 1e-6, "J/mol");
  s.check("molecular Gibbs identity", h.gibbs - h.enthalpy + t*h.entropy, 1e-10);
  auto labelled = water();
  labelled.symmetry = 1;
  s.check("proper-rotation symmetry number", ideal_gas(labelled, t).entropy - h.entropy - gas_constant*std::log(2.), 1e-12);
  const auto compressed = ideal_gas(water(), t, 10*bar);
  s.check("G pressure dependence", compressed.gibbs - h.gibbs - gas_constant*t*std::log(10.), 1e-10);
  s.check("H pressure independence", compressed.enthalpy - h.enthalpy, 0);

  auto atom = argon;
  atom.electronic = {{0, 1}, {t * std::log(3.) / kelvin_per_cm, 3}};
  const auto excited = ideal_gas(atom, t);
  s.check("equal electronic populations", excited.log_q.electronic - std::log(2.), 1e-14);
  s.check("electronic Schottky contribution", excited.cp - ar.cp - gas_constant * std::pow(std::log(3.)/2, 2), 1e-13);
  s.check("electronic mean energy", excited.enthalpy - ar.enthalpy - gas_constant*t*std::log(3.)/2, 1e-11);
  auto weak = water();
  weak.vibration_cm = {1e-15, 1e7};
  s.check("classical soft mode plus frozen mode", ideal_gas(weak, t).cp / gas_constant - 5, 1e-13);
  constexpr double dt = .005;
  const auto upper = ideal_gas(water(), 700 + dt), lower = ideal_gas(water(), 700 - dt);
  const auto centre = ideal_gas(water(), 700);
  s.check("Cp from enthalpy derivative", (upper.enthalpy-lower.enthalpy)/(2*dt) - centre.cp, 1e-7);
  s.check("entropy from Gibbs derivative", (upper.gibbs-lower.gibbs)/(2*dt) + centre.entropy, 1e-7);
  s.check("NASA7 water formation enthalpy vs CODATA", gri30::h2o.at(t).enthalpy + 241826, 40, "J/mol");
  s.check("NASA7 entropy corrected to 1 bar vs Cantera", gri30::h2o.at(t).entropy - 188.93748265799243, 1e-10, "J/(mol K)");
  s.check("GRI-Mech vs CODATA entropy difference at 1 bar", gri30::h2o.at(t).entropy - 188.835, .15, "J/(mol K)");
  const auto co = from_modes(std::array{12., 15.99491462}, {0., .08728726924018, .08728726924018}, {2170}, 1);
  s.check("linear rotor inertia in Da nm² to equilibrium constant in cm⁻¹", co.rotation_cm.at(0) - 1.931602, .001);
  s.check("summed daltons converted to kg/mol", co.molar_mass - .02799491462, 1e-10);
  const auto bend = from_modes(std::array{1., 1., 16.}, {.006, .011, .017}, {3800, 1650, 3900}, 2);
  s.require("bent triatomic has three rotational constants", bend.rotation_cm.size() == 3);
  s.require("reject an incomplete vibrational basis", rejects([]{
    from_modes(std::array{1., 1., 16.}, {.006, .011, .017}, {3800, 1650}, 2);
  }));
}

void reference_checks(Suite& s) {
#ifdef MOLECULAR_SCIENCE_FIXTURES
  const std::filesystem::path directory = MOLECULAR_SCIENCE_FIXTURES;
#else
  const auto directory = std::filesystem::path(__FILE__).parent_path() / "fixtures";
#endif
  std::ifstream file(directory / "cantera.txt");
  int count = 0;
  double energy = 0, entropy = 0, capacity = 0, log_k = 0, shift = 0, extended = 0, balance = 0;
  double analytical = 0, mass_action = 0;
  bool downhill = true;
  for (double t, p, h, s0, cp, ln_k, x; file >> t >> p >> h >> s0 >> cp >> ln_k >> x;) {
    std::array<double, 5> expected;
    for (auto& a : expected) if (!(file >> a)) throw std::runtime_error("missing Cantera reference");
    ++count;
    const std::array states{gri30::co.at(t), gri30::h2o.at(t), gri30::co2.at(t), gri30::h2.at(t)};
    const auto rx = reaction(states, std::array{-1., -1., 1., 1.});
    energy = std::max(energy, std::abs(rx.enthalpy - h));
    entropy = std::max(entropy, std::abs(rx.entropy - s0));
    capacity = std::max(capacity, std::abs(rx.cp - cp));
    log_k = std::max(log_k, std::abs(rx.log_k - ln_k));
    const auto result = water_gas_shift(t, p);
    shift = std::max(shift, std::abs(result.fractions[2] - x));
    // For an equimolar feed, K = extent² / (1 − extent)².
    analytical = std::max(analytical, std::abs(result.moles[2] - 1 / (1 + std::exp(-rx.log_k / 2))));
    const std::array species{GasSpecies{{1, 0, 1}, states[0]}, GasSpecies{{0, 2, 1}, states[1]},
                             GasSpecies{{1, 0, 2}, states[2]}, GasSpecies{{0, 2, 0}, states[3]},
                             GasSpecies{{1, 4, 0}, gri30::ch4.at(t)}};
    const auto mix = equilibrate(species, std::array{1., 1., 0., 0., 0.}, p);
    for (std::size_t i = 0; i < expected.size(); ++i)
      extended = std::max(extended, std::abs(mix.fractions[i] - expected[i]));
    balance = std::max(balance, mix.max_relative_imbalance);
    downhill &= mix.gibbs < mix.initial_gibbs && result.gibbs < result.initial_gibbs;
    const auto& y = mix.log_fractions;
    const auto methanation = reaction(std::array{states[0], states[3], states[1], species[4].standard},
                                       std::array{-1., -3., 1., 1.});
    const double ln_q = y[4] + y[1] - y[0] - 3*y[3] - 2 * std::log(p / bar);
    mass_action = std::max(mass_action, std::abs(ln_q - methanation.log_k));
  }
  s.require("21 independent Cantera temperature and pressure cases", count == 21);
  s.check("water-gas shift reaction enthalpy vs Cantera", energy, 1e-7, "J/mol");
  s.check("reaction entropy vs Cantera", entropy, 1e-10);
  s.check("reaction heat capacity vs Cantera", capacity, 1e-10);
  s.check("log K vs Cantera", log_k, 1e-11);
  s.check("four-species CO2 fraction vs Cantera VCS", shift, 1e-8);
  s.check("all five fractions with methane vs Cantera VCS", extended, 1e-8);
  s.check("closed-form water-gas shift conversion", analytical, 1e-11);
  s.check("log reaction quotient vs log K including pressure dependence", mass_action, 1e-10);
  s.check("elemental inventories conserved", balance, 2e-12);
  s.require("both systems reduce total Gibbs energy", downhill);
}

void limiting_checks(Suite& s) {
  const double t = 850, rt = gas_constant*t;
  // A₂ ⇌ 2A with ΔG° = 0. Duplicate rows describe a stoichiometrically
  // fixed group, and a third species requires a completely absent element.
  const GasState gas{t, bar, 0, 0, 20, 0, -rt};
  const std::array gases{GasSpecies{{2, 4, 0}, gas}, GasSpecies{{1, 2, 0}, gas}, GasSpecies{{0, 1, 1}, gas}};
  const auto result = equilibrate(gases, std::array{1., 0., 0.}, 2*bar);
  s.check("dissociation with redundant balances", result.moles[1] - 2./3, 1e-11);
  s.require("unavailable element forces zero abundance", result.fractions[2] == 0 && result.log_fractions[2] == -inf);
  const auto small = equilibrate(gases, std::array{1e-95, 0., 0.}, 2*bar);
  s.check("invariance to overall feed scale", small.moles[1]*1e95 - result.moles[1], 1e-12);
  // AB cannot form A alone when no B-bearing coproduct is allowed.
  const std::array face{GasSpecies{{1, 1}, gas}, GasSpecies{{1, 0}, gas}};
  const auto restricted = equilibrate(face, std::array{1., 0.});
  s.require("structurally excluded gas despite all elements present", restricted.fractions[1] == 0);
  auto rare = gas;
  rare.gibbs = rare.enthalpy = 1000 * rt;
  const std::array isomers{GasSpecies{{1}, gas}, GasSpecies{{1}, rare}};
  const auto trace = equilibrate(isomers, std::array{0., 1.});
  s.check("trace gas log abundance survives underflow", trace.log_fractions[1] + 1000, 1e-10);
  const auto rate = log_tst_rate(80000, 298.15);
  s.check("Eyring unimolecular rate", std::exp(rate) - .059960941123853, 1e-14, "1/s");
  s.check("bimolecular concentration standard state", std::exp(log_tst_rate(80000, 298.15, 2) - rate)
           - gas_constant * 298.15 / bar, 1e-14, "m³/mol");
  s.require("reject imaginary frequency", rejects([]{ ideal_gas({.02, {1.}, 1, {-1.}}, 300); }));
  s.require("reject invalid rotor", rejects([]{ ideal_gas({.02, {1., 2.}, 1, {}}, 300); }));
  s.require("reject missing ground state", rejects([]{ ideal_gas({.02, {}, 1, {}, {{1., 2}}}, 300); }));
  s.require("reject nonfinite pressure", rejects([]{ ideal_gas(water(), 300, inf); }));
  s.require("no extrapolation beyond NASA fit", rejects([]{ gri30::co.at(3501); }));
  s.require("reject mixed standard states", rejects([]{
    reaction(std::array{gri30::co.at(300), gri30::h2.at(300, 101325)}, std::array{-1., 1.});
  }));
  s.require("reject negative feed", rejects([&]{ equilibrate(face, std::array{1., -.1}); }));
  s.require("reject empty inventory", rejects([&]{ equilibrate(face, std::array{0., 0.}); }));
  s.require("reject incompatible element definitions", rejects([&]{
    equilibrate(std::array{face[0], gases[0]}, std::array{1., 1.});
  }));
}
}  // namespace

int main() {
  Suite s;
  partition_checks(s);
  reference_checks(s);
  limiting_checks(s);
  return s.done();
}
