#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <urban/spectral_district_partitioning.hpp>

int main() {
  const auto r = urban::spectral_district_partitioning::audit_district_cheeger(1.0);
  assert(r.district_cheeger_certified && r.cheeger.exact_bisection_recovered);
  return 0;
}
