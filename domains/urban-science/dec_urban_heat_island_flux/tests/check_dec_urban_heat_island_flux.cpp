#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <urban/dec_urban_heat_island_flux.hpp>

int main() {
  const auto rep = urban::dec_urban_heat_island_flux::audit_dec_heat_island(2.0, 6.0);
  assert(rep.heat_island_dec_certified);
  return 0;
}
