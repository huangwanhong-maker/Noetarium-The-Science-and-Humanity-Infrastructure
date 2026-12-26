#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <phainein/divisia_gauge_curvature.hpp>

int main() {
  const auto rep = phainein::divisia_gauge_curvature::audit_divisia_gauge(0.25, 0.80, 0.50);
  assert(std::abs(rep.line_integral_holonomy - 0.20) < 1e-14);
  assert(rep.stokes_gauge_err < 1e-14);
  assert(rep.numeraire_invariance_err < 1e-14);
  assert(rep.cobb_douglas_holonomy == 0.0);
  assert(rep.gauge_curvature_nonzero);
  return 0;
}
