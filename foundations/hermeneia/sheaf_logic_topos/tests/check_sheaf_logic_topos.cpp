#include <hermeneia/sheaf_logic_topos.hpp>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>

using namespace hermeneia::sheaf_logic_topos;

int main() {
  // 1. Sierpinski 2-point space: opens = {empty, {1}, {0,1}} (3 truth values -> non-Boolean!)
  const auto sierp = make_chain_topology(2);
  const auto s_audit = audit_heyting_topos(sierp);
  assert(s_audit.num_opens == 3);
  assert(s_audit.is_heyting_algebra);
  assert(!s_audit.is_boolean_algebra);
  assert(s_audit.residuation_violations == 0);
  assert(s_audit.triple_neg_violations == 0);
  assert(s_audit.glivenko_violations == 0);
  assert(s_audit.lem_failure_count == 1);  // U = {1}: ~{1} = empty, {1} \/ empty = {1} != {0,1}
  assert(s_audit.dne_failure_count == 1);  // ~~{1} = {0,1} != {1}

  // 2. 4-point overlapping multi-jurisdiction topology:
  //    Points {0,1,2,3}, opens = {0, {0}, {2}, {0,2}, {0,1,2}, {0,2,3}, {0,1,2,3}} (7 opens)
  const auto multi = make_topology(4, {0u, 1u, 4u, 5u, 7u, 13u, 15u});
  const auto m_audit = audit_heyting_topos(multi);
  assert(m_audit.is_heyting_algebra);
  assert(!m_audit.is_boolean_algebra);
  assert(m_audit.residuation_violations == 0);
  assert(m_audit.lem_failure_count > 0);
  assert(m_audit.glivenko_violations == 0);

  // 3. Double-negation Lawvere-Tierney modality j(p) = ~~p recovers a classical Boolean algebra!
  const auto dn = audit_double_negation_modality(multi);
  assert(dn.is_lawvere_tierney);
  assert(dn.fixed_points_form_boolean);
  // Fixed points of ~~ on {0,1,2,3} with dense open {0,2}: {0, {0,1}, ...}? Wait:
  // ~{0} = {2}, ~~{0} = {0,1}? No, {0,1} is not open -> int({0,1,3}) = {0}!
  // Let's verify exact fixed_point_count == 4 (2^2 Boolean algebra on {0} and {2}!)
  assert(dn.fixed_point_count == 4);

  // 4. Open localization Lawvere-Tierney modality j_W(p) = (W => p) on dense open W = {0,2} (mask 5)
  const auto loc = audit_open_localization_modality(multi, 5u);
  assert(loc.is_lawvere_tierney);
  assert(loc.fixed_points_form_boolean);

  return 0;
}
