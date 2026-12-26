#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <urban/cotranscriptional_code_zoning.hpp>

int main() {
  const auto rep = urban::cotranscriptional_code_zoning::audit_cotranscriptional_zoning(2.0, 4.0, 3.0);
  assert(rep.dual_zoning_certified);
  assert(rep.dual_field.delta_q_rescue > 0.0);
  assert(rep.dual_field.delta_q_repress < 0.0);
  return 0;
}
