#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <urban/urban_wind_corridor_helmholtz.hpp>

int main() {
  const auto r = urban::urban_wind_corridor_helmholtz::audit_wind_helmholtz(1.0, 1.0, 1.5, 0.5);
  assert(r.wind_helmholtz_certified && std::abs(r.helmholtz.total_energy - 34.0) < 1e-12);
  return 0;
}
