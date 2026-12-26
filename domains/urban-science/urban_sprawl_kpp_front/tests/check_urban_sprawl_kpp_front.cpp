#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <urban/urban_sprawl_kpp_front.hpp>

int main() {
  const auto r = urban::urban_sprawl_kpp_front::audit_urban_sprawl_kpp(2.0, 2.0);
  assert(r.sprawl_kpp_certified && std::abs(r.kpp.c_min_speed - 4.0) < 1e-14);
  return 0;
}
