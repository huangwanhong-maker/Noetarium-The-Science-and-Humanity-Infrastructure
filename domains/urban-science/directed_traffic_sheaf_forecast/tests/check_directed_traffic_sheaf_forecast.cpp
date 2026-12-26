#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <urban/directed_traffic_sheaf_forecast.hpp>

int main() {
  const auto rep = urban::directed_traffic_sheaf_forecast::audit_directed_traffic_sheaf(0.7853981633974483);
  assert(rep.directed_sheaf_certified);
  assert(rep.sheaf.oversmoothing_prevented);
  return 0;
}
