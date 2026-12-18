#include "models.hpp"
#include <iomanip>
#include <iostream>
#include <string_view>

using namespace chemistry::alloys;

namespace {
void show(const Model& phases, std::string_view name) {
  auto e = invariant(phases, 0, 1, 2, {340, 540}, {-5000, 10000});
  std::cout << name << "  invariant K " << e.temperature << "\n"
            << "x_Bi " << e.outer.left.x << "  " << e.middle.x << "  " << e.outer.right.x << "\ntransition J/mol "
            << e.transition_heat << "\n";
  auto state = equilibrium(Section(phases, e.temperature), .4L);
  auto h = enthalpy_range(state);
  auto result = from_enthalpy(phases, .4L, std::midpoint(h.low, h.high), {340, 580});
  std::cout << "x_Bi 0.4, middle of latent interval, T/K " << result.state.temperature << ", residual J/mol "
            << result.residual << "\n";
  for (auto& f : result.selected.portions)
    std::cout << "  phase " << f.contact.phase << "  x_Bi " << f.contact.x << "  fraction " << f.fraction << "\n";
}

// Whitespace columns for the optional independent checks. Inputs are
// mole fractions. Compare only interior compositions with resolvable
// solid solubilities and a liquidus crossing inside the bracket.
void table() {
  auto ideal = tin_bismuth::ideal();
  auto nominal = tin_bismuth::assessed().phases;
  auto alternate = tin_bismuth::assessed(true).phases;
  const auto models = {&ideal, &nominal, &alternate};
  std::vector<Real> crossings;
  for (const auto* model : models)
    crossings.push_back(invariant(*model, 0, 1, 2, {340, 540}, {-5000, 10000}).temperature);
  Real x;
  std::cout << std::setprecision(18);
  while (std::cin >> x) {
    std::cout << x;
    Index index = 0;
    for (const auto* model : models) {
      auto p = boundary(*model, 1, x, {310, 600});
      std::cout << " " << p.temperature;
      auto te = crossings[index++];
      auto e = equilibrium(Section(*model, te), x);
      auto h = enthalpy_range(e);
      std::cout << " " << te << " " << h.high - h.low;
    }
    std::cout << "\n";
  }
  if (!std::cin.eof()) throw std::invalid_argument("invalid mole fraction");
}
} // namespace

int main(int argc, char** argv) {
  try {
    if (argc == 2 && std::string_view(argv[1]) == "--table")
      table();
    else if (argc == 1) {
      std::cout << std::setprecision(10);
      show(tin_bismuth::ideal(), "ideal");
      show(tin_bismuth::assessed().phases, "nominal");
      show(tin_bismuth::assessed(true).phases, "sensitivity");
    } else
      throw std::invalid_argument("usage: example_chemistry_alloys [--table]");
  } catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}
