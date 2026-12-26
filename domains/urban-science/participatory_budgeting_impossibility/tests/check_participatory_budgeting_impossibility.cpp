#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <urban/participatory_budgeting_impossibility.hpp>

int main() {
  const auto rep = urban::participatory_budgeting_impossibility::audit_participatory_budgeting(1.0, 4.0, 9.0);
  assert(rep.social_choice_certified);
  return 0;
}
