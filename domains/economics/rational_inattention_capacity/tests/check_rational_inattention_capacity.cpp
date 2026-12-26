#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/rational_inattention_capacity.hpp>

int main() {
  const auto r = economics::rational_inattention_capacity::audit_rational_inattention(0.25, 4.0, 1.0, 3.0);
  assert(r.rational_inattention_certified && r.capacity.wf_attention_gain > 0.0);
  return 0;
}
