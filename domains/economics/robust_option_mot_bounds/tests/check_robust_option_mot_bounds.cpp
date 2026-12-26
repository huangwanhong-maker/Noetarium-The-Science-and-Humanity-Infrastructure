#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/robust_option_mot_bounds.hpp>

int main() {
  const auto rep = economics::robust_option_mot_bounds::audit_robust_mot_bounds(0.125);
  assert(rep.mot_bounds_certified);
  return 0;
}
