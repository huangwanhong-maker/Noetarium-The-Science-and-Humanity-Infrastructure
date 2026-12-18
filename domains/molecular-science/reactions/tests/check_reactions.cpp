#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <limits>
#include <map>
#include <stdexcept>
#include <vector>

#include <calx/verification/check.hpp>
#include <molecular_science/reactions/mechanism.hpp>

namespace {
using calx::verification::Suite;
using namespace molecular_science::reactions;
namespace thermo = molecular_science::thermochemistry;
constexpr double rt = thermo::gas_constant * 500;
const thermo::GasState a{500, 1e5, 0, 0, 40, 0, -rt};
const thermo::GasState b{500, 1e5, 0, thermo::gas_constant * std::log(2.), 40, -rt * std::log(2.), -rt};

template<class F> bool rejects(F f) {
  try { f(); } catch (const std::logic_error&) { return true; }
  return false;
}

void analytic_checks(Suite& s) {
  const std::vector<Species> gases{from_smiles("A", "CCCC", a), from_smiles("B", "CC(C)C", b)};
  const std::vector<Reaction> conversion{{"isomers", {{"A", 1}}, {{"B", 1}}, {2}}};
  const Mechanism model(gases, conversion);
  const auto k = model.constants().front();
  s.check("reverse derived from statistical factor", k.reverse - 1., 2e-15);
  s.require("one exact conservation law", physis::chemistry::conservation_laws(model.network()).size() == 1);
  const auto at = model.integrate(std::array{1., 0.}, .4);
  s.check("analytical first order relaxation", at.concentrations[1] - 2./3 * (1-std::exp(-1.2)), 2e-11);
  s.check("isomer pressure unchanged", at.pressure - rt, 1e-10, "Pa");
  s.check("isomer detailed balance", model.fluxes(std::array{1., 2.})[0].net(), 1e-14);
  s.require("accepted nonempty trajectory", at.accepted > 0);
  s.require("zero duration", model.integrate(at.concentrations, 0).concentrations == at.concentrations);

  const Mechanism assisted({gases[0], gases[1], from_smiles("M", "[Ar]", a), from_smiles("I", "[Na+]", a)},
                           {{"collision", {{"A",1},{"M",1}}, {{"B",1},{"M",1}}, {2}}});
  const auto together = assisted.integrate(std::array{1., 0., 2., .25}, .2);
  s.check("explicit collider doubles relaxation rate", together.concentrations[1] - at.concentrations[1], 1e-11);
  s.check("collider has zero net coefficient", together.concentrations[2] - 2., 0);
  s.check("charged spectator inventory", assisted.inventory(together.concentrations).charge - .25, 0);

  const Mechanism cycle({from_smiles("X","CCCCC",a), from_smiles("Y","CC(C)CC",b), from_smiles("Z","CC(C)(C)C",a)},
                        {{"xy", {{"X",1}}, {{"Y",1}}, {3}}, {"yz", {{"Y",1}}, {{"Z",1}}, {7}},
                         {"zx", {{"Z",1}}, {{"X",1}}, {5}}});
  double product = 1.;
  for (const auto& constants : cycle.constants()) product *= constants.forward / constants.reverse;
  s.check("Wegscheider cycle condition", product - 1., 1e-14);

  const Mechanism pair({from_smiles("E", "C=C", a), from_smiles("B", "C=CCC", a)},
                       {{"double", {{"E", 2}}, {{"B", 1}}, {1}}});
  const double c0 = 1e5/rt;
  s.check("second order reverse uses standard concentration", pair.constants()[0].reverse - c0, 1e-12);
  s.check("coefficient enters mass action exponent", pair.derivative(std::array{3., 0.})[0] + 18, 1e-14);
  const auto eq = pair.integrate(std::array{3., 0.}, 3.);
  const double e = 6/(1 + std::sqrt(1 + 24/c0));
  s.check("quadratic association equilibrium", eq.concentrations[0] - e, 1e-11);
  s.check("change of pressure at constant volume", eq.pressure - rt*(3+e)/2, 1e-7, "Pa");
  s.check("conservation with repeated stoichiometry", eq.max_drift, 1e-12, "mol/m³");

  const Mechanism hydrogen({from_smiles("W", "O", a), from_smiles("X", "[H]O[H]", b),
                            from_smiles("H", "[H][H]", a), from_smiles("D", "[2H]O[2H]", a)},
                           {{"labels", {{"W",1}}, {{"X",1}}, {2}}});
  const auto inventory = hydrogen.inventory(std::array{1., 1., 2., 3.});
  s.check("implicit, bracketed and separate hydrogen", inventory.atoms.at({1,0}) - 8, 0);
  s.check("deuterium accounting", inventory.atoms.at({1,2}) - 6, 0);
  s.require("missing atomic mass rejected", rejects([&] {inventory.mass_density({});}));
  s.require("hydrogen imbalance", rejects([&] { Mechanism({gases[0], from_smiles("B","C=CCC", b)}, conversion); }));
  s.require("isotope imbalance", rejects([&] { Mechanism({gases[0], from_smiles("B","[13CH3]CCC", b)}, conversion); }));
  s.require("charge imbalance", rejects([&] {
    Mechanism({from_smiles("A","[Na]",a), from_smiles("B","[Na+]",b)}, conversion);
  }));
  s.require("missing species name", rejects([&] { Mechanism({gases[0]}, conversion); }));
  s.require("invalid SMILES", rejects([&] {from_smiles("C", "C1", a);}));
  s.require("mixed reference pressure rejected", rejects([&] {
    auto states = gases;
    states[0].standard.pressure = 101325;
    Mechanism m(states, conversion);
  }));
  s.require("nonpositive Arrhenius prefactor", rejects([&] { Arrhenius{0}.log_rate(500); }));
  s.require("invalid concentration", rejects([&] { model.integrate(std::array{1., -1.}, 0.1); }));
  s.require("wrong concentration length", rejects([&] { model.fluxes(std::array{1.}); }));
  s.require("negative time", rejects([&] { model.integrate(std::array{1., 1.}, -1); }));
  s.require("invalid tolerance", rejects([&] {
    model.integrate(std::array{1., 0.}, 1, std::numeric_limits<double>::infinity());
  }));
}

void reference_checks(Suite& s) {
#ifdef MOLECULAR_SCIENCE_FIXTURES
  const std::filesystem::path root = MOLECULAR_SCIENCE_FIXTURES;
#else
  const auto root = std::filesystem::path(__FILE__).parent_path() / "fixtures";
#endif
  std::ifstream nasa(root / "nasa7.txt"), reference(root / "cantera.txt");
  std::array<thermo::Nasa7,4> data{};
  for (auto& fit : data) {
    nasa >> fit.minimum >> fit.split >> fit.maximum >> fit.reference_pressure;
    for (auto& q : fit.low) nasa >> q;
    for (auto& q : fit.high) nasa >> q;
  }
  if (!nasa || !reference) throw std::runtime_error("missing or invalid reference file");
  const std::map<Nuclide, double> masses{{{1,0}, .001008}, {{6,0}, .012011}, {{8,0}, .015999}};
  const std::vector<Reaction> steps{
    {"association", {{"E",1}, {"W",1}}, {{"A",1}}, {.0002, .5, 12000}},
    {"isomerization", {{"A",1}}, {{"B",1}}, {25, -.3, 18000}}
  };
  auto mechanism = [&](double t, double p) {
    return Mechanism({from_smiles("E", "C=C", data[0].at(t,p)), from_smiles("W", "O", data[1].at(t,p)),
                      from_smiles("A", "CCO", data[2].at(t,p)), from_smiles("B", "COC", data[3].at(t,p))}, steps);
  };

  double rates = 0, shift = 0, concentration = 0, pressure = 0, drift = 0, mass = 0, residual = 0, rhs = 0;
  unsigned count = 0;
  for (double temperature : {425., 550., 700., 1000., 1250.}) {
    const auto gas = mechanism(temperature, 1e5);
    const auto changed = mechanism(temperature, 101325);
    const auto& k = gas.constants();
    shift = std::max(shift, std::abs(changed.constants()[0].reverse/k[0].reverse - 1));
    std::vector<double> current{.48,.45,.06,.01};
    for (double& x : current) x *= 1e5/(thermo::gas_constant * temperature);
    const double initial_mass = gas.inventory(current).mass_density(masses);
    std::vector<double> original(4);
    physis::chemistry::mass_action(gas.network(), current, original);
    const auto derivative = gas.derivative(current);
    for (std::size_t i = 0; i < 4; ++i)
      rhs = std::max(rhs, std::abs(derivative[i]-original[i])/(1 + std::abs(original[i])));
    double previous = 0;
    for (int n = 0; n < 8; ++n) {
      double t, k1, k2, kr1, kr2, time, p;
      std::array<double,4> c{};
      reference >> t >> k1 >> k2 >> kr1 >> kr2 >> time >> p;
      for (auto& x : c) reference >> x;
      if (!reference || t != temperature || time < previous) throw std::runtime_error("invalid Cantera data");
      rates = std::max({rates, std::abs(k[0].forward/k1-1), std::abs(k[1].forward/k2-1),
                        std::abs(k[0].reverse/kr1-1), std::abs(k[1].reverse/kr2-1)});
      const auto out = gas.integrate(current, time - previous, 1e-10, 1e-14);
      current = out.concentrations;
      previous = time;
      for (std::size_t i = 0; i < 4; ++i) concentration = std::max(concentration, std::abs(current[i]-c[i]));
      pressure = std::max(pressure, std::abs(out.pressure-p));
      drift = std::max(drift, out.max_drift);
      mass = std::max(mass, std::abs(gas.inventory(current).mass_density(masses) - initial_mass));
      ++count;
    }
    for (const auto& f : gas.fluxes(current)) residual = std::max(residual, std::abs(f.net()) / f.forward);
  }
  s.require("Cantera state count", count == 40);
  s.check("Cantera forward and reverse relative error", rates, 2e-12);
  s.check("Changing the standard pressure preserves rates", shift, 1e-12);
  s.check("physis mass action comparison", rhs, 1e-13);
  s.check("Cantera concentration", concentration, 1e-9, "mol/m³");
  s.check("Cantera pressure", pressure, 1e-5, "Pa");
  s.check("accepted-step elemental and charge drift", drift, 2e-10, "mol/m³");
  s.check("closed mixture mass density", mass, 1e-12, "kg/m³");
  s.check("relative detailed balance at final time", residual, 1e-9);
}
}  // namespace

int main() {
  Suite s;
  analytic_checks(s);
  reference_checks(s);
  return s.done();
}
