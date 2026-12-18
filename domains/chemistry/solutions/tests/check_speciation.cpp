#include <chemistry/solutions/speciation.hpp>
#include <calx/verification/check.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <random>
#include <stdexcept>

namespace {
using namespace chemistry::solutions::speciation;
using calx::verification::Suite;
using chemistry::solutions::Model;

template <class E = std::invalid_argument, class F> bool rejects(F f) {
  try {
    f();
  } catch (const E&) {
    return true;
  }
  return false;
}

Problem water() {
  return {{{"Ca+2", 2, .04}, {"CO3-2", -2, .01}, {"SO4-2", -2, .035}},
          {{"HCO3-", {0, 1, 0}, 1, -1, 10.33},
           {"H2CO3", {0, 1, 0}, 2, 0, 16.68},
           {"CaCO3", {1, 1, 0}, 0, 0, 3.224},
           {"CaHCO3+", {1, 1, 0}, 1, 1, 10.91},
           {"CaSO4", {1, 0, 1}, 0, 0, 2.25}},
          {{"Calcite", {1, 1, 0}, 0, -8.48}, {"Anhydrite", {1, 0, 1}, 0, -4.36}, {"Aragonite", {1, 1, 0}, 0, -8.336}}};
}

void limiting_cases(Suite& s) {
  const auto pure = equilibrate({});
  s.check("water pH", pure.ph - 7., 2e-14);
  s.check("neutral ionic strength", pure.strength - 1.e-7, 1e-20);
  s.require("water represented explicitly", pure.aqueous.size() == 2 && pure.inventory.empty());
  s.check("strong counterion acid", equilibrate({{{"Cl-", -1, .01}}}).ph - 2, 1.e-9);
  s.check("strong counterion base", equilibrate({{{"Na+", 1, .01}}}).ph - 12, 1.e-9);
  const Problem carbonate{{{"Na+", 1, .012}, {"CO3-2", -2, .01}},
                          {{"HCO3-", {0, 1}, 1, -1, 10.33}, {"H2CO3", {0, 1}, 2, 0, 16.68}}};
  const Problem alternate{{{"Na+", 1, .012}, {"H2CO3", 0, .01}},
                          {{"HCO3-", {0, 1}, -1, -1, -6.35}, {"CO3-2", {0, 1}, -2, -2, -16.68}}};
  const chemistry::solutions::Mixture family{{{.01, 0, {6.35, 10.33}}}, {{.012, 1}}};
  for (auto m : {Model::ideal, Model::davies}) {
    const auto x = equilibrate(carbonate, {m});
    const auto y = equilibrate(alternate, {m});
    const auto ref = chemistry::solutions::speciate(family, m);
    s.check("acid family solver pH", x.ph - ref.ph, 2e-9);
    s.check("acid family solver ionic strength", x.strength - ref.strength, 1e-11);
    s.check("acid family bicarbonate molality", x.at("HCO3-").molality - ref.populations[0][1], 1e-11);
    s.check("change proton reference in dissolved basis", x.ph - y.ph, 1e-10);
    s.check("agreement of alternate carbonate activities", x.at("CO3-2").log_activity - y.at("CO3-2").log_activity, 1e-9);
    s.check("pH uses activity", x.ph + x.at("H+").log_activity, 1e-15);
    s.check("water product", x.at("H+").log_activity + x.at("OH-").log_activity + 14, 1e-13);
  }

  // Pair formation x = beta (T - x)^2 has an elementary solution.
  const Problem pair{{{"A", 1, .01}, {"B", -1, .01}}, {{"AB", {1, 1}, 0, 0, 3}}};
  const double free = (std::sqrt(41.) - 1.) / 2000.;
  const auto paired = equilibrate(pair);
  s.check("binary association quadratic", paired.at("A").molality - free, 1e-13);
  s.check("bound amount", paired.at("AB").molality + free - .01, 1e-13);
  s.check("neutral pairs excluded from strength", paired.strength - free - 1e-7, 1e-13);

  const Problem binary{{{"A", 3, .002}, {"B", -2, .003}}, {}, {{"A2B3", {2, 3}, 0, -20}}};
  const auto salt = equilibrate(binary);
  const auto independent = chemistry::solutions::precipitate(.002, .003, 2, 3, -20);
  s.check("non-unit stoichiometry against single-salt balance", salt.minerals.front().amount - independent.solid, 1e-13);
  s.check("two cation equivalents", salt.dissolved[0] - independent.cation, 1e-13);
  s.check("three anion equivalents", salt.dissolved[1] - independent.anion, 1e-13);
}

void phases(Suite& s) {
  Problem salt{{{"A", 1, 0}, {"B", -1, 0}}, {}, {{"solid", {1, 1}, 0, -6}}};
  const auto absent = equilibrate(salt);
  s.require("absent components exactly zero", absent.at("A").molality == 0 && absent.minerals[0].amount == 0);
  s.require("absent phase activity product",
            std::isinf(absent.minerals[0].saturation_index) && absent.minerals[0].saturation_index < 0);
  salt.minerals[0].initial = .0001;
  const auto dissolved = equilibrate(salt);
  s.require("finite amount exhausted", dissolved.minerals[0].amount == 0 && dissolved.minerals[0].change == -.0001);
  s.check("undersaturated solution", dissolved.minerals[0].saturation_index + 2, 1e-12);
  s.check("positive Gibbs energy of precipitation",
          dissolved.minerals[0].precipitation_gibbs_j_mol(298.15) - 11416.01900507, 1e-5);
  salt.minerals[0].initial = .005;
  const auto partial = equilibrate(salt);
  s.check("residual undissolved solid", partial.minerals[0].amount - .004, 2e-13);
  s.check("mineral change during partial dissolution", partial.minerals[0].change + .001, 2e-13);
  s.check("saturated mineral Gibbs energy", partial.minerals[0].precipitation_gibbs_j_mol(298.15), 1e-9);
  salt.components[0].dissolved = salt.components[1].dissolved = .005;
  salt.minerals[0].initial = 0;
  const auto precipitated = equilibrate(salt);
  s.check("same inventory from aqueous or solid input", precipitated.minerals[0].amount - partial.minerals[0].amount,
          1e-14);
  s.check("precipitation releases positive solid amount", precipitated.minerals[0].change - .004, 1e-12);
  salt.minerals[0].equilibrate = false;
  const auto measured = equilibrate(salt);
  s.require("monitor-only phase retains supersaturation",
            measured.minerals[0].amount == 0 && measured.minerals[0].precipitation_gibbs_j_mol(298.15) < 0);
  s.check("monitor saturation index", measured.minerals[0].saturation_index - std::log10(25), 1e-12);

  auto p = water();
  const auto original = equilibrate(p);
  const auto& q = original.minerals;
  s.require("two minerals coexist and compete for calcium", q[0].amount > 0 && q[1].amount > 0 && q[2].amount == 0);
  s.check("less stable polymorph undersaturation", q[2].saturation_index + .144, 1e-12);
  s.check("calcium closes across aqueous and solid phases", original.dissolved[0] + q[0].amount + q[1].amount - .04,
          1e-13);
  std::reverse(p.minerals.begin(), p.minerals.end());
  std::reverse(p.complexes.begin(), p.complexes.end());
  const auto other = equilibrate(p);
  s.check("mineral order invariance", q[0].amount - other.minerals[2].amount, 2e-12);
  s.check("complex order invariance", original.ph - other.ph, 2e-10);
  // Replace the carbonate basis by bicarbonate. Each carbonate unit
  // carries one fewer proton than the new supplied component.
  p = water();
  p.components[1] = {"HCO3-", -1, .01};
  p.complexes[0] = {"CO3-2", {0, 1, 0}, -1, -2, -10.33};
  for (std::size_t j = 1; j < p.complexes.size(); ++j) {
    auto& a = p.complexes[j];
    a.protons -= a.formula[1];
    a.log_beta -= 10.33 * a.formula[1];
  }
  for (auto& a : p.minerals) {
    a.protons -= a.formula[1];
    a.log_k += 10.33 * a.formula[1];
  }
  const auto revised = equilibrate(p);
  s.check("signed proton reaction for mineral dissolution", original.ph - revised.ph, 2e-10);
  s.check("basis-independent calcite amount", q[0].amount - revised.minerals[0].amount, 2e-12);
  s.check("basis-independent bicarbonate", original.at("HCO3-").molality - revised.at("HCO3-").molality, 2e-12);
}

void external(Suite& s) {
  // Independent PHREEQC 3.8.6 and SciPy fixtures in fixtures/speciation.py.
  auto p = water();
  const auto x = equilibrate(p);
  const double ideal[]{.007545684481771126, 4.388351014305042e-7, .005784973295758468,  .003624895814079401,
                       .003135376499502661, 5.546257129579105e-6, .0001039906206372329, .007762471166286911};
  double max_err = 0;
  for (std::size_t i = 0; i < std::size(ideal); ++i)
    max_err = std::max(max_err, std::abs(x.aqueous[i].molality - ideal[i]));
  s.check("PHREEQC 8 free and associated solutes, max mol/kg", max_err, 1e-10);
  s.check("PHREEQC simultaneous precipitation pH", x.ph - 6.4130058298295705, 2.e-8);
  s.check("PHREEQC ionic strength", x.strength - .028526842558600995, 1e-10);
  s.check("PHREEQC calcite", x.minerals[0].amount - .003129751922254754, 1e-10);
  s.check("PHREEQC anhydrite", x.minerals[1].amount - .0214525554367906, 2e-10);
  s.check("PHREEQC aragonite", x.minerals[2].saturation_index + .144, 1e-12);
  for (auto& a : p.minerals)
    a.equilibrate = false;
  const auto y = equilibrate(p);
  s.check("PHREEQC unreacted pH", y.ph - 7.644241292365388, 5e-7);
  s.check("PHREEQC unreacted ionic strength", y.strength - .052750233527389175, 1e-9);
  s.check("PHREEQC initial calcite SI", y.minerals[0].saturation_index - 1.8807037526685733, 4e-7);
  s.check("PHREEQC initial anhydrite SI", y.minerals[1].saturation_index - .5082679074344298, 1e-8);

  const auto z = equilibrate(water(), {Model::davies, 1e-12});
  const double independent[]{.01671572239396111,   1.107092485652066e-6, .01459432129415995,   .004358146099482885,
                             .0027621479078326285, 5.546257129579116e-6, .0001171581239259611, .0077624711662869035,
                             4.352837041342692e-7, 3.532277822709799e-8};
  double relative = 0;
  for (std::size_t i = 0; i < std::size(independent); ++i)
    relative = std::max(relative, std::abs(z.aqueous[i].molality / independent[i] - 1));
  s.check("SciPy all Davies molalities, maximum relative error", relative, 2e-10);
  s.check("SciPy active calcite", z.minerals[0].amount - .0027558945191432957, 1e-12);
  s.check("SciPy active anhydrite", z.minerals[1].amount - .012643207539553145, 1e-12);
  s.check("SciPy pH", z.ph - 6.4546412229969405, 1e-10);
  s.check("SciPy self-consistent ionic strength", z.strength - .06486018897615903, 1e-11);
}

void derivatives(Suite& s) {
  const std::array<double, 3> change{.001, .002, -.004};
  for (auto m : {Model::ideal, Model::davies})
    for (bool solids : {true, false}) {
      auto p = water();
      if (!solids) p.minerals.clear();
      const Settings options{m, 1.e-12};
      const auto d = sensitivity(p, change, options);
      constexpr double h = 2.e-5;
      auto plus = p, minus = p;
      for (std::size_t i = 0; i < change.size(); ++i) {
        plus.components[i].dissolved += h * change[i];
        minus.components[i].dissolved -= h * change[i];
      }
      const auto a = equilibrate(plus, options), b = equilibrate(minus, options);
      const auto central = [](double x, double y) { return (x - y) / (2 * h); };
      s.check("implicit pH derivative", d.ph - central(a.ph, b.ph), 5e-7);
      s.check("implicit strength derivative", d.strength - central(a.strength, b.strength), 2e-8);
      double max_err = 0;
      for (std::size_t i = 0; i < a.aqueous.size(); ++i)
        max_err = std::max(max_err, std::abs(d.aqueous[i] - central(a.aqueous[i].molality, b.aqueous[i].molality)));
      for (std::size_t i = 0; i < a.minerals.size(); ++i)
        max_err = std::max(max_err, std::abs(d.minerals[i] - central(a.minerals[i].amount, b.minerals[i].amount)));
      s.check("all species and phase derivatives", max_err, 1e-8);
      double ca = d.aqueous[0] + d.aqueous[5] + d.aqueous[6] + d.aqueous[7];
      if (solids) ca += d.minerals[0] + d.minerals[1] + d.minerals[2];
      s.check("linearized component balance", ca - change[0], 1e-13);
      double charge = 0;
      for (std::size_t i = 0; i < d.aqueous.size(); ++i)
        charge += d.aqueous[i] * a.aqueous[i].charge;
      s.check("linearized charge balance", charge, 1e-13);
    }
}

void properties(Suite& s) {
  // Reproducible inventory sweep, including an inactive component and
  // strong salt cancellation close to active phase constraints.
  std::mt19937 gen(433);
  double mass = 0, z = 0, ionic = 0, si = 0, active = 0, formation = 0;
  bool positive = true;
  std::set<int> combinations;
  for (auto m : {Model::ideal, Model::davies})
    for (int k = 0; k < 64; ++k) {
      auto p = water();
      for (auto& c : p.components)
        c.dissolved = std::pow(10., -6. + 4.65 * gen() / std::mt19937::max());
      if (k < 3) p.components[k].dissolved = 0;
      if (k == 3) p = water();
      if (k == 4) p.components = {{"Ca+2", 2, .0469824}, {"CO3-2", -2, .00357171}, {"SO4-2", -2, .0000135145}};
      if (k == 5) p.components = {{"Ca+2", 2, .00388692}, {"CO3-2", -2, .00384095}, {"SO4-2", -2, .00000304605}};
      if (k == 6) p.components = {{"Ca+2", 2, .04}, {"CO3-2", -2, .000001}, {"SO4-2", -2, .04}};
      if (k == 7) p.components = {{"Ca+2", 2, .004}, {"CO3-2", -2, .005}, {"SO4-2", -2, .000001}};
      auto x = equilibrate(p, {m});
      double strength = 0, charge = 0;
      for (const auto& a : x.aqueous) {
        positive = positive && a.molality >= 0;
        strength += .5 * a.charge * a.charge * a.molality;
        charge += std::abs(a.charge) * a.molality;
        if (a.molality > 0)
          formation = std::max(formation, std::abs(a.log_activity - std::log10(a.molality) -
                                                   chemistry::solutions::log_gamma(a.charge, x.strength, m)));
      }
      z = std::max(z, std::abs(x.charge_residual) / charge);
      ionic = std::max(ionic, std::abs(strength / x.strength - 1));
      for (std::size_t i = 0; i < x.inventory.size(); ++i) {
        if (x.inventory[i])
          mass = std::max(mass, std::abs(x.residual[i]) / x.inventory[i]);
        else
          positive = positive && x.dissolved[i] == 0 && x.residual[i] == 0;
      }
      for (const auto& a : x.minerals) {
        positive = positive && a.amount >= 0;
        si = std::max(si, a.saturation_index);
        if (a.amount > 0) active = std::max(active, std::abs(a.saturation_index));
      }
      combinations.insert((x.minerals[0].amount > 0) + 2 * (x.minerals[1].amount > 0));
    }
  s.require("all four calcite/anhydrite assemblages visited", combinations.size() == 4);
  s.require("nonnegative phase amounts and aqueous species", positive);
  s.check("sweep maximum relative mass discrepancy", mass, 1.1e-10);
  s.check("sweep maximum relative charge discrepancy", z, 1.1e-10);
  s.check("sweep ionic strength from actual charged species", ionic, 1e-14);
  s.check("sweep maximum activity coefficient discrepancy", formation, 1e-10);
  s.check("sweep no positive SI in equilibrated system", si, 1e-10);
  s.check("sweep present phases are saturated", active, 1e-10);
}

void mixing(Suite& s) {
  // Ideal analytical model without aqueous pairs. Both feeds are
  // undersaturated, even though their intermediate blends precipitate.
  const Problem a{
      {{"Ca", 2, .02}, {"Cl", -1, .04}, {"Na", 1, 0}, {"SO4", -2, 0}}, {}, {{"Anhydrite", {1, 0, 0, 1}, 0, -4.36}}};
  Problem b = a;
  b.components = {{"Ca", 2, 0}, {"Cl", -1, 0}, {"Na", 1, .04}, {"SO4", -2, .02}};
  const auto up = saturation_crossing(a, b, 0, 0, .5);
  const auto down = saturation_crossing(a, b, 0, .5, 1);
  const double k = std::pow(10., -4.36);
  const double first = .5 * (1 - std::sqrt(1 - 4 * k / .0004));
  s.check("rising saturation crossing", up.fraction_b - first, 1e-10);
  s.check("falling saturation crossing", down.fraction_b - (1 - first), 1e-10);
  s.require("mixing bracket resolution", up.upper - up.lower <= 1e-10 && up.lower <= first && first <= up.upper);
  s.check("monitored target at crossing", up.state.minerals[0].saturation_index, 2e-10);
  const auto mid = equilibrate(mix(a, b, .5));
  s.check("mixing-induced precipitation", mid.minerals[0].amount - (.01 - std::sqrt(k)), 1e-12);
  s.require("activity effects can suppress mixing-induced precipitation",
            equilibrate(mix(a, b, .5), {Model::davies}).minerals[0].amount == 0);
  s.require("equal-sign end members need sub-brackets", rejects([&] { saturation_crossing(a, b, 0, 0, 1); }));
  s.require("incompatible basis", rejects([&] { mix(a, water(), .2); }));
  s.require("fraction outside range", rejects([&] { mix(a, b, 1.2); }));
  b.minerals[0].initial = .003;
  s.check("entrained solid inventory", mix(a, b, .25).minerals[0].initial - .00075, 1e-16);
  s.require("seeded phase cannot be monitored for onset", rejects([&] { saturation_crossing(a, b, 0, 0, .5); }));
  b.minerals[0].log_k = -5;
  s.require("mismatched end-member thermodynamics", rejects([&] { mix(a, b, .25); }));
}

void invalid(Suite& s) {
  constexpr double nan = std::numeric_limits<double>::quiet_NaN();
  const auto invalid = [](auto edit) {
    auto p = water();
    edit(p);
    return rejects([&] { equilibrate(p); });
  };
  s.require("component shape", invalid([](auto& p) { p.complexes[0].formula.pop_back(); }));
  s.require("malformed complex charge", invalid([](auto& p) { p.complexes[1].charge = -1; }));
  s.require("non-neutral mineral", invalid([](auto& p) { p.minerals[1].protons = 1; }));
  s.require("blank formula", invalid([](auto& p) { p.minerals[0].formula = {0, 0, 0}; }));
  s.require("negative coefficient", invalid([](auto& p) { p.complexes[0].formula[0] = -1; }));
  s.require("nonfinite constant", invalid([&](auto& p) { p.complexes[0].log_beta = nan; }));
  s.require("nonfinite total", invalid([&](auto& p) { p.components[0].dissolved = nan; }));
  s.require("negative total", invalid([](auto& p) { p.components[0].dissolved = -.1; }));
  s.require("negative initial amount", invalid([](auto& p) { p.minerals[0].initial = -.1; }));
  s.require("initial amount on monitor", invalid([](auto& p) {
              p.minerals[0].initial = .1;
              p.minerals[0].equilibrate = false;
            }));
  s.require("duplicate names across phases", invalid([](auto& p) { p.minerals[0].name = "CaCO3"; }));
  s.require("reserved water name", invalid([](auto& p) { p.components[0].name = "H+"; }));
  s.require("indistinguishable polymorphs", invalid([](auto& p) { p.minerals[2].log_k = -8.48; }));
  s.require("indistinguishable scaled reactions", invalid([](auto& p) {
              p.minerals[2].formula = {2, 2, 0};
              p.minerals[2].log_k = -16.96;
            }));
  s.require("water constant", invalid([](auto& p) { p.pkw = -1; }));
  s.require("invalid tolerance", rejects([] { equilibrate(water(), {Model::ideal, 0}); }));
  s.require("no silent nonconvergence",
            rejects<std::runtime_error>([] { equilibrate(water(), {Model::ideal, 1e-12, 1}); }));
  s.require("no unconverged strength",
            rejects<std::runtime_error>([] { equilibrate(water(), {Model::davies, 1e-11, 160, 1}); }));
  s.require("high salinity excluded from Davies",
            rejects<std::domain_error>([] { equilibrate({{{"Na+", 1, .6}, {"Cl-", -1, .6}}}, {Model::davies}); }));
  s.require("unlisted species", rejects<std::out_of_range>([] { equilibrate({}).at("X"); }));
  s.require("invalid temperature", rejects([] { equilibrate(water()).minerals[0].precipitation_gibbs_j_mol(0); }));
  s.require("perturbation size", rejects([] { sensitivity(water(), std::array{1., 2.}); }));
  s.require("invalid direction", rejects([&] { sensitivity(water(), std::array{1., nan, 0.}); }));
  s.require("zero inventory derivative",
            rejects<std::domain_error>([] { sensitivity({{{"Na+", 1, 0.}}}, std::array{1.}); }));
  s.require("derivative at phase switch", rejects<std::domain_error>([] {
              sensitivity({{{"A", 1, .001}, {"B", -1, .001}}, {}, {{"AB", {1, 1}, 0, -6}}}, std::array{1., 1.});
            }));
}
} // namespace
int main() {
  Suite s;
  limiting_cases(s);
  phases(s);
  external(s);
  derivatives(s);
  properties(s);
  mixing(s);
  invalid(s);
  return s.done();
}
