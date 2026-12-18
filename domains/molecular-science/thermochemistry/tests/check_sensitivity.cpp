#include <molecular_science/thermochemistry/sensitivity.hpp>
#include <molecular_science/thermochemistry/examples.hpp>
#include <calx/verification/check.hpp>

using namespace molecular_science::thermochemistry;

namespace {
auto gases(double t) {
  return std::array{GasSpecies{{1, 0, 1}, gri30::co.at(t)}, GasSpecies{{0, 2, 1}, gri30::h2o.at(t)},
                    GasSpecies{{1, 0, 2}, gri30::co2.at(t)}, GasSpecies{{0, 2, 0}, gri30::h2.at(t)},
                    GasSpecies{{1, 4, 0}, gri30::ch4.at(t)}};
}

template <class F> bool rejects(F f) {
  try {
    f();
    return false;
  } catch (const std::exception&) {
    return true;
  }
}
} // namespace

int main() {
  calx::verification::Suite s;
  constexpr std::array feed{1., 1., 0., 0., 0.};
  constexpr std::array perturbation{0., 400., -800., 2000., 50.};
  constexpr double t = 875, p = 2.4e5;
  auto mixture = gases(t);
  auto response = thermal_response(mixture, feed, p, perturbation);
  // Cantera Gibbs (TP) and VCS (HP and SP) with fourth-order thermodynamic differences (response_reference.py).
  s.check("total enthalpy", response.enthalpy + 359442.24276506784, 1e-6, "J");
  s.check("total entropy", response.entropy - 420.170866245554, 1e-9, "J/K");
  s.check("Gibbs identity", response.enthalpy - t * response.entropy - response.equilibrium.gibbs, 1e-8, "J");
  s.check("volume", response.volume - .05482569043217253, 1e-12, "m3");
  s.check("frozen heat capacity", response.frozen_cp - 77.67993529827565, 1e-9, "J/K");
  s.check("equilibrium heat capacity", response.equilibrium_cp - 361.0424886969364, 5e-7, "J/K");
  s.check("expansion", response.expansion - 2.052470373802859, 1e-8);
  s.check("compressibility", response.compressibility - 1.0630035465023655, 1e-8);
  s.check("equilibrium acoustic speed from isentropic density", response.sound_speed(.046025) - 567.552972456909, 2e-5,
          "m/s");
  auto hp = equilibrium_at(gases, feed, bar, Fixed::enthalpy, response.enthalpy, 500, 1250);
  auto sp = equilibrium_at(gases, feed, bar, Fixed::entropy, response.entropy, 500, 1250);
  s.check("independent HP temperature", hp.state.temperature - 842.3041163088894, 2e-5, "K");
  s.check("independent SP temperature", sp.state.temperature - 813.1701755774795, 2e-5, "K");
  s.check("enthalpy target residual", hp.residual, 1e-5, "J");
  s.check("entropy target residual", sp.residual, 1e-8, "J/K");
  s.require("endpoint accepted",
            equilibrium_at(gases, feed, p, Fixed::enthalpy, response.enthalpy, t, t + 1).iterations == 0);
  auto shift = [&](double dt, double dp, double dg) {
    auto states = gases(t * std::exp(dt));
    for (std::size_t i = 0; i < states.size(); ++i)
      states[i].standard.gibbs += perturbation[i] * dg;
    return equilibrate(states, feed, p * std::exp(dp));
  };
  const double eps = 1e-5;
  const auto tp = shift(eps, 0, 0), tm = shift(-eps, 0, 0), pp = shift(0, eps, 0), pm = shift(0, -eps, 0);
  const auto gp = shift(0, 0, eps), gm = shift(0, 0, -eps);
  double pressure_heat = 0, energy_shift = 0, dissipation = 0;
  for (std::size_t i = 0; i < feed.size(); ++i) {
    auto derivative = [&](const Equilibrium& a, const Equilibrium& b) { return (a.moles[i] - b.moles[i]) / (2 * eps); };
    s.check("mole derivative in log T", response.dn_dlog_temperature[i] - derivative(tp, tm), 5e-8);
    s.check("mole derivative in log p", response.dn_dlog_pressure[i] - derivative(pp, pm), 1e-8);
    s.check("mole derivative in standard Gibbs parameter", response.dn_dperturbation[i] - derivative(gp, gm), 1e-8);
    pressure_heat += response.dn_dlog_pressure[i] * mixture[i].standard.enthalpy;
    energy_shift += perturbation[i] * response.equilibrium.moles[i];
    dissipation += perturbation[i] * response.dn_dperturbation[i];
  }
  s.check("envelope derivative in temperature", (tp.gibbs - tm.gibbs) / (2 * eps * t) + response.entropy, 2e-7);
  s.check("envelope derivative in pressure", (pp.gibbs - pm.gibbs) / (2 * eps * p) - response.volume, 1e-9);
  s.check("envelope derivative in perturbation", (gp.gibbs - gm.gibbs) / (2 * eps) - energy_shift, 1e-4);
  s.check("Maxwell derivative of enthalpy", pressure_heat - p * response.volume * (1 - response.expansion), 3e-9);
  s.require("minimized free energy concave in reference shift", dissipation < 0);
  for (auto* row : {&response.dn_dlog_temperature, &response.dn_dlog_pressure, &response.dn_dperturbation})
    for (int j = 0; j < 3; ++j) {
      double balance = 0;
      for (std::size_t i = 0; i < feed.size(); ++i)
        balance += (*row)[i] * mixture[i].atoms[j];
      s.check("differentiated inventory", balance, 2e-14);
    }
  const auto tiny = thermal_response(mixture, std::array{1e-80, 1e-80, 0., 0., 0.}, p);
  s.check("heat capacity extensive", tiny.equilibrium_cp * 1e80 - response.equilibrium_cp, 1e-10);
  s.check("sound speed intensive", tiny.sound_speed(.046025e-80) - response.sound_speed(.046025), 1e-10);
  auto single = thermal_response(std::array{mixture[0]}, std::array{2.}, p);
  s.check("no reaction", single.frozen_cp - single.equilibrium_cp, 1e-13);
  s.check("ideal gas exponent", single.isentropic_exponent - single.frozen_cp / (single.frozen_cp - 2 * gas_constant),
          1e-14);

  // Same stoichiometric unit in a dimer and monomer, one missing element.
  auto standard = gri30::h2.at(t);
  standard.enthalpy = standard.entropy = standard.gibbs = 0;
  standard.internal_energy = -gas_constant * t;
  const std::array pair{GasSpecies{{2, 4, 0}, standard}, GasSpecies{{1, 2, 0}, standard}, GasSpecies{{0, 1, 1}, standard}};
  const auto dimer = thermal_response(pair, std::array{1., 0., 0.}, bar, std::array{200., 100., 500.});
  // Kp=1, extent of dissociation a=(1+4p/p0)^(-1/2).
  s.check("closed-form pressure response", dimer.dn_dlog_pressure[1] + 4 / std::pow(5., 1.5), 2e-13);
  s.check("elemental reference gauge", dimer.dn_dperturbation[0], 1e-14);
  s.require("inaccessible species excluded", dimer.dn_dlog_pressure[2] == 0 && dimer.equilibrium.moles[2] == 0);
  s.check("equal enthalpies at zero", dimer.equilibrium_cp - dimer.frozen_cp, 1e-13);
  s.require("reject invalid mass", rejects([&] { response.sound_speed(0); }));
  s.require("unbracketed", rejects([&] { equilibrium_at(gases, feed, p, Fixed::entropy, response.entropy, 2000, 2150); }));
  s.require("bracket limit",
            rejects([&] { equilibrium_at(gases, feed, p, Fixed::enthalpy, response.enthalpy, 500, 1000, 1e-13, 1); }));
  s.require("invalid model temperature",
            rejects([&] { equilibrium_at([&](double) { return mixture; }, feed, p, Fixed::enthalpy, 0, 500, 1000); }));
  s.require("wrong perturbation length", rejects([&] { thermal_response(mixture, feed, p, std::array{1., 2.}); }));
  s.require("nonfinite perturbation", rejects([&] {
              auto v = perturbation;
              v[0] = NAN;
              thermal_response(mixture, feed, p, v);
            }));
  auto deficient = standard;
  deficient.cp = gas_constant / 2;
  s.require("negative isochoric heat capacity",
            rejects([&] { thermal_response(std::array{GasSpecies{{1}, deficient}}, std::array{1.}, bar); }));
  auto baseline = thermal_response(mixture, feed, p);
  s.require("no optional perturbation", baseline.dn_dperturbation.empty());
  auto varying = [](double t) {
    auto m = gases(t);
    if (t > 900) m[0].atoms[0] += 1;
    return m;
  };
  s.require("element counts may not change during solve",
            rejects([&] { equilibrium_at(varying, feed, p, Fixed::entropy, response.entropy, 600, 1300); }));
  return s.done();
}
