#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <urban/morse_terrain_watershed_flow.hpp>

int main() {
  using namespace urban::morse_terrain_watershed_flow;
  const auto rep = analyze_watershed_morse({});
  assert(rep.watershed_morse_certified);
  assert(rep.active_flood_sinks == 2);
  assert(rep.critical_overflow_passes == 1);
  assert(std::abs(rep.levee_breach_margin - 1.0) < 1e-12);

  const auto tor = analyze_watershed_morse({1, 1.0, 1.5});
  assert(tor.watershed_morse_certified);
  assert(tor.active_flood_sinks == 1 && tor.critical_overflow_passes == 2);
  return 0;
}
