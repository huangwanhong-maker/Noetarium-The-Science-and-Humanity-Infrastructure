#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/rare_crisis_escape_rates.hpp>

int main() {
  const auto rep = economics::rare_crisis_escape_rates::audit_crisis_escape(4.0, 1.0);
  assert(rep.crisis_escape_certified);
  return 0;
}
