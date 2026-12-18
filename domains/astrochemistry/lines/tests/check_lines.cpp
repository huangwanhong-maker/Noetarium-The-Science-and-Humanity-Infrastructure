#include <astrochemistry/lines/excitation.hpp>
#include <calx/verification/check.hpp>
#include <filesystem>
#include <iostream>

using namespace astrochemistry::lines;
namespace {
template <class F> bool fails(F f) {
  try {
    f();
  } catch (const std::exception&) {
    return true;
  }
  return false;
}

Species two_levels() {
  // Hypothetical 5 K energy gap and exact 3:1 weights.
  const double t = 5;
  return {"test",
          28,
          {{0, 1}, {t / kelvin_per_cm, 3}},
          {{1, 0, 1e-6, t * si::boltzmann / si::planck * 1e-9}},
          {{2, {10, 30}, {{1, 0, {1e-10, 3e-10}}}}}};
}
void references(calx::verification::Suite& s, const Species& co) {
  s.require("all CO levels and radiative transitions", co.levels.size() == 41 && co.lines.size() == 40);
  s.require("both H2 spin species", co.partners.size() == 2 && co.partners[1].collisions.size() == 820);
  s.check("CO ground transition in GHz", std::abs(co.lines[0].ghz - 115.2712018), 1e-10);
  std::ifstream f(std::string(LINE_FIXTURES) + "/populations.csv");
  std::string row;
  std::getline(f, row);
  double dp = 0, dt = 0, de = 0;
  int count = 0;
  Solution fit;
  while (std::getline(f, row)) {
    std::replace(row.begin(), row.end(), ',', ' ');
    std::istringstream in(row);
    int slab, j;
    double t, p, o, n, w, b, pop, tau, tex;
    if (!(in >> slab >> t >> p >> o >> n >> w >> b >> j >> pop >> tau >> tex)) throw std::runtime_error("bad fixture");
    if (j == 1) fit = solve(co, {t, {{2, p}, {3, o}}, n, w, b, slab ? Geometry::lvg_slab : Geometry::sphere});
    auto& l = fit.lines.at(j - 1);
    dp = std::max(dp, std::abs(fit.population.at(j) / pop - 1));
    dt = std::max(dt, std::abs(l.tau / tau - 1));
    de = std::max(de, std::abs(l.excitation / tex - 1));
    ++count;
  }
  s.require("six transitions in six pythonradex calculations", count == 36);
  s.check("pythonradex level populations, relative", dp, 5e-5);
  s.check("pythonradex line-centre optical depths, relative", dt, 5e-5);
  s.check("pythonradex excitation temperatures, relative", de, 5e-5);
  auto thermal = boltzmann(co, 60);
  auto high = solve(co, {60, {{2, 1e15}}, 1e15, 1});
  double err = 0;
  for (std::size_t i = 0; i < thermal.size(); ++i)
    err += std::abs(thermal[i] - high.population[i]);
  s.check("41-level CO dense-gas thermal limit", err, 1e-9);
}
} // namespace

int main() {
  calx::verification::Suite s;
  auto atom = two_levels();
  Species separate{"two isolated ladders",
                   28,
                   {{0, 1}, {1, 3}, {2, 5}, {3, 7}, {4, 9}},
                   {{1, 0, 1e-4, 29.9792458}, {3, 2, 2e-4, 29.9792458}, {4, 3, 3e-4, 29.9792458}},
                   {}};
  s.require("rounded pivots cannot connect isolated ladders", fails([&] { solve(separate, {10, {}, 0, 1, 10}); }));
  separate.partners = {{2, {10}, {{2, 1, {1e-10}}}}};
  s.require("inactive collider cannot connect ladders", fails([&] { solve(separate, {10, {{2, 0}}, 0, 1, 10}); }));
  s.require("active collisions connect ladders", solve(separate, {10, {{2, 1e6}}, 0, 1, 10}).population[4] > 0);
  Cloud c{20, {{2, 5000}}, 0, 2, 5};
  auto f = solve(atom, c);
  const double b = 1 / std::expm1(1.);
  s.check("stimulated and collisional equilibrium",
          std::abs(f.population[1] / f.population[0] - 3 * (b + std::exp(-.25)) / (2 + b)), 1e-13);
  s.check("zero column has no contrast", std::abs(f.lines[0].brightness()), 0);
  c.column = 1e16;
  auto thick = solve(atom, c);
  const auto line = thick.lines.front();
  s.require("trapping drives excitation closer to kinetic temperature",
            line.excitation > f.lines[0].excitation && line.excitation < c.kinetic);
  s.check("line transfer against Planck source",
          std::abs(line.brightness() - 5 * (1 / std::expm1(5 / line.excitation) - b) * (-std::expm1(-line.tau))), 1e-12);
  s.check("optically thick statistical balance", thick.residual, 1e-10);
  s.check("sum of populations", std::abs(thick.population[0] + thick.population[1] - 1), 1e-14);
  s.check("symmetric profile", std::abs(line.brightness(-1) - line.brightness(1)), 0);
  s.require("opacity broadening", line.integrated() > 1.1 * line.brightness() * c.width);
  s.check("thin sphere escape", std::abs(escape_probability(1e-12, Geometry::sphere) - (1 - 3.75e-13)), 1e-15);
  s.check("large diameter depth limit", std::abs(escape_probability(1e7, Geometry::sphere) * 1e7 - 1.5), 1e-12);
  s.check("escape series is continuous",
          std::abs(escape_probability(.05, Geometry::sphere) - escape_probability(.05 - 1e-13, Geometry::sphere)), 1e-11);
  s.require("fail on inverted lines", fails([] { escape_probability(-1, Geometry::lvg_slab); }));
  s.require("iteration exhaustion is explicit", fails([&] { solve(atom, c, {1e-12, 1}); }));
  c.background = 20;
  s.check("thermal equilibrium has zero line contrast", std::abs(solve(atom, c).lines[0].integrated()), 1e-11);
  c.background = 30;
  s.require("absorption against a hotter background", solve(atom, c).lines[0].brightness() < 0);
  c.column = 1e5;
  auto thin = solve(atom, c).lines[0];
  s.check(
      "thin Gaussian integral",
      std::abs(thin.integrated() / thin.brightness() / c.width - std::sqrt(std::numbers::pi / (4 * std::numbers::ln2))),
      1e-8);
  c.density.clear();
  s.check("pure radiation gives Tbg", std::abs(solve(atom, c).lines[0].excitation - 30), 1e-12);
  c.background = 0;
  s.check("cold empty cloud", std::abs(solve(atom, c).population[0] - 1), 1e-13);
  c.density = {{7, 1}};
  s.require("missing collider", fails([&] { solve(atom, c); }));
  c.density = {{2, -3}};
  s.require("negative density", fails([&] { solve(atom, c); }));
  c.density = {{2, 3}};
  c.kinetic = 40;
  s.require("out of range collision data", fails([&] { solve(atom, c); }));
  atom.lines[0].upper = 3;
  s.require("invalid level index", fails([&] { atom.validate(); }));
  std::string sample =
      "! test\nX\n10\n2\n1 0 1\n2 1 3\n1\n1 2 1 1e-7 29.9792458\n1\n2 para\n1\n2\n10 30\n1 2 1 2e-10 3e-10";
  std::istringstream good(sample), bad(sample.substr(0, sample.size() - 7)), extra(sample + " 2e-10");
  s.check("LAMDA parser", std::abs(read_lamda(good).partners.at(0).collisions.at(0).rate.at(1) - 3e-10), 0);
  s.require("truncated rates", fails([&] { read_lamda(bad); }));
  s.require("extra rates", fails([&] { read_lamda(extra); }));
  const auto path = std::string(SCIENCE_DATA) + "/lamda-co/co.dat";
  if (std::filesystem::exists(path))
    references(s, load_lamda(path));
  else
    std::cout << "skipped: fetch lamda-co to check CO against pythonradex\n";
  return s.done();
}
