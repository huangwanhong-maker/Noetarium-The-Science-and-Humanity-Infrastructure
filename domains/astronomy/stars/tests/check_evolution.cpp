// Exercise the public headers together. Opacity is checked before any stellar model is fitted.
#include <astronomy/stars/evolution.hpp>
#include <astronomy/stars/white_dwarfs.hpp>
#include <calx/verification/check.hpp>

#include <cstdlib>
#include <filesystem>

int main() {
  namespace stars = astronomy::stars;
  calx::verification::Suite s;
  calx::scheduler::ThreadPool pool(2);
  bool refused = false;
  try { stars::Star invalid({}, nullptr, pool); } catch (const std::invalid_argument&) { refused = true; }
  s.require("a star needs its opacity table", refused);

  const char* env = std::getenv("SCIENCE_CACHE");
  const auto path = std::filesystem::path(env ? env : SCIENCE_DATA) / "products/stellar-opacities/gs98.opacity";
  if (!std::filesystem::exists(path)) {
    s.skip("stellar structure needs gs98.opacity (data/products/stellar_opacities.py)");
    return s.done();
  }
  const stars::Opacity table(path.string(), 0.02);
  // MESA kap_data, gs98_z0.02_x0.7.data, log T = 7 and log R = -2. Units there are cm²/g.
  const double light = table.light(0.7, 1e4, 1e7);
  s.check("OPAL grid point, log10 opacity in cgs", std::log10(10 * light) - 0.075, 2e-7);
  const auto m = physis::thermodynamics::mixture(0.7, 0.28);
  const double total = table(m, 0.7, 1e4, 1e7);
  s.require("parallel conductive transport lowers the effective opacity", total > 0 && total < light);
  const stars::StarOptions o;
  const auto opacity = std::make_shared<const stars::Opacity>(path.string(), o.metals);
  refused = false;
  try { stars::Star invalid({.hydrogen = 1}, opacity, pool); } catch (const std::invalid_argument&) { refused = true; }
  s.require("negative initial helium abundance refused", refused);
  stars::Star star(o, opacity, pool);
  s.check("hydrogen mass fraction at birth", star.central("p") - o.hydrogen, 1e-12);
  star.advance();
  s.require("a forward step advances the age", star.age() == star.last_step() && star.age() > 0);
  const double goal = star.age() + 0.5 * star.last_step();
  star.advance(goal);
  s.check("an age inside the next step", star.age() / goal - 1, 1e-12);
  const auto& grid = star.points();
  bool ordered = grid.size() >= 3;
  for (std::size_t i = 1; i < grid.size(); ++i)
    ordered &= grid[i].m > grid[i - 1].m && grid[i].lnr > grid[i - 1].lnr && grid[i].P < grid[i - 1].P;
  s.require("mass and radius increase as pressure falls", ordered);
  s.check("remeshing conserves the total mass", grid.back().m / stars::solar_mass - 1, 2e-13);
  const double L = 4 * std::numbers::pi * physis::radiation::stefan_boltzmann *
                   std::pow(star.radius() * stars::solar_radius, 2) * std::pow(star.effective_temperature(), 4);
  s.check("Stefan-Boltzmann surface boundary", L / (star.luminosity() * stars::solar_luminosity) - 1, 1e-6);
  refused = false;
  try { star.advance(star.age()); } catch (const std::invalid_argument&) { refused = true; }
  s.require("a zero time step is refused", refused);
  return s.done();
}
