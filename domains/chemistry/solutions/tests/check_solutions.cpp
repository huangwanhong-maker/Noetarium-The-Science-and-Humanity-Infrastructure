#include <chemistry/solutions/aqueous.hpp>
#include <calx/verification/check.hpp>

using namespace chemistry::solutions;
int main() {
  calx::verification::Suite s;
  s.check("pure water", speciate({}).ph - 7, 1e-11);
  s.check("strong acid", speciate({{}, {{.01, -1}}}).ph - 2, 1e-9);
  s.check("strong base", speciate({{}, {{.01, 1}}}).ph - 12, 1e-9);
  const double k = 1.75e-5, pka = -std::log10(k);
  auto acid = speciate({{{.1, 0, {pka}}}, {}});
  s.check("weak acid vs quadratic limit", acid.hydrogen - (std::sqrt(k * k + .4 * k) - k) / 2, 1e-10);
  s.check("weak acid inventory", acid.populations[0][0] + acid.populations[0][1] - .1, 1e-14);
  Mixture half{{{.1, 0, {pka}}}, {{.05, 1}}};
  s.check("half-neutralization", speciate(half).ph - pka, .0005);
  auto salt = speciate(half, Model::davies);
  s.check("activity balance",
          std::log10(salt.populations[0][1] / salt.populations[0][0]) + log_gamma(-1, salt.strength, Model::davies) + pka -
              salt.ph,
          1e-10);
  s.check("water activity product",
          std::log10(salt.hydrogen * salt.hydroxide) + 2 * log_gamma(1, salt.strength, Model::davies) + 14, 1e-12);
  s.check("Davies NaCl at I=0.1", std::pow(10., log_gamma(1, .1, Model::davies)) - .7816, 1e-4);
  Mixture phosphate{{{.01, 0, {2.15, 7.2, 12.35}}}, {{.015, 1}}};
  auto p = speciate(phosphate);
  s.check("polyprotic midpoint", p.ph - 7.2, .0001);
  s.check("polyprotic charge", p.charge_residual, 1e-14);
  auto p2 = speciate({{{.02, 1, {9.25}}, {.01, 0, {6.35, 10.33}}}, {{.01, -1}}}, Model::davies);
  s.check("two coupled families", p2.charge_residual, 1e-12);
  s.require("two populations", p2.populations.size() == 2);
  auto salt11 = precipitate(.1, .1, 1, 1, -20);
  s.check("low-solubility 1:1 salt", salt11.anion - 1e-10, 1e-20);
  s.check("solid and ion balance", salt11.solid + salt11.cation - .1, 1e-15);
  auto salt12 = precipitate(.02, .025, 1, 2, -10);
  s.check("1:2 product", salt12.cation * salt12.anion * salt12.anion / 1e-10 - 1, 1e-12);
  s.check("common ion", salt12.cation + salt12.solid - .02, 1e-14);
  s.check("below saturation", precipitate(.01, .001, 1, 2, -5).solid, 1e-15);
  auto refuses = [](auto f) {
    try {
      f();
      return false;
    } catch (const std::exception&) {
      return true;
    }
  };
  s.require("Davies limit", refuses([] { speciate({{}, {{.8, 1}, {.8, -1}}}, Model::davies); }));
  s.require("negative input", refuses([] { speciate({{{-1., 0, {7}}}, {}}); }));
  s.require("invalid stoichiometry", refuses([] { precipitate(.1, .2, 0, 2, -10); }));
  s.check("neutral spectators preserve tiny water charge", speciate({{}, {{.1, 1}, {.1, -1}}, 39}).ph - 19.5, 1e-12);
  auto limiting = precipitate(.21, 1., 3, 1, -50);
  s.check("trace limiting ion with excess counterion", 3 * std::log10(limiting.cation) + std::log10(limiting.anion) + 50,
          1e-12);
  return s.done();
}
