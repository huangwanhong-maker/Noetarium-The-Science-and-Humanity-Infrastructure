#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <urban/maxplus_rail_buffer_propagation.hpp>

int main() {
  using namespace urban::maxplus_rail_buffer_propagation;
  const auto rep = analyze_rail_sync({});
  assert(rep.rail_sync_certified);
  assert(std::abs(rep.minimum_headway_min - 5.0) < 1e-12);
  assert(std::abs(rep.persistent_knockon_min - 1.5) < 1e-12);
  assert(std::abs(rep.buffer_absorption_min - 1.5) < 1e-12);
  return 0;
}
