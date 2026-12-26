#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/malaney_weinstein_price_gauge.hpp>

int main() {
  const auto rep = economics::malaney_weinstein_price_gauge::audit_price_gauge(0.25, 0.80, 0.50);
  assert(rep.price_gauge_certified);
  assert(rep.gauge.gauge_curvature_nonzero);
  return 0;
}
