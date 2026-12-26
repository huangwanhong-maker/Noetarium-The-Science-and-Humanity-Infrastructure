#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <economics/kinetic_wealth_boltzmann_h.hpp>

int main() {
  using namespace economics::kinetic_wealth_boltzmann_h;
  const auto rep = analyze_kinetic_wealth({});
  assert(rep.kinetic_wealth_certified);
  assert(rep.entropy_production_gain > 0.01);
  assert(std::abs(rep.gibbs_temperature_inv - std::log(2.0)) < 1e-12);
  assert(rep.remaining_gibbs_kl < rep.boltzmann.kl_init);
  return 0;
}
