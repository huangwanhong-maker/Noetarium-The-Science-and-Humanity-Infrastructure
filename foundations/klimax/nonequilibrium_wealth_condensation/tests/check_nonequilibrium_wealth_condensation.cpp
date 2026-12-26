#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <klimax/nonequilibrium_wealth_condensation.hpp>

int main() {
  const auto rep = klimax::nonequilibrium_wealth_condensation::audit_wealth_condensation(0.50, 0.50, 0.25);
  assert(std::abs(rep.pareto_alpha - 2.0) < 1e-14);
  assert(std::abs(rep.pareto_gini - 1.0 / 3.0) < 1e-14);
  assert(rep.condensed_share == 0.0);
  assert(std::abs(rep.subcritical_condensed_share - 0.50) < 1e-14);
  assert(rep.total_wealth_conservation_err < 1e-14);
  assert(rep.condensation_prevented);
  return 0;
}
