#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <urban/jump_process_crowd_evacuation.hpp>

int main() {
  const auto rep = urban::jump_process_crowd_evacuation::audit_crowd_evacuation(3.0, 1.0, 0.25, 100);
  assert(rep.crowd_evacuation_certified);
  return 0;
}
