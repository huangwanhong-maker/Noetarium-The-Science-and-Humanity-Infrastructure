#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <hermeneia/alignment_capability_mechanism.hpp>

int main() {
  const auto rep = hermeneia::alignment_capability_mechanism::audit_alignment_mechanism(2.0, 3.0, 12.0);
  assert(rep.counterfeiting_blocked);
  assert(rep.nested_cyclical_monotone);
  assert(rep.max_one_sided_ic_regret < 1e-13);
  assert(std::abs(rep.naive_sandbagging_regret - 1.0) < 1e-13);
  assert(std::abs(rep.sandbagging_info_rent - 3.0) < 1e-13);
  assert(std::abs(rep.opt_transfers[0] - 0.0) < 1e-13);
  assert(std::abs(rep.opt_transfers[1] - (-3.5)) < 1e-13);
  assert(std::abs(rep.opt_transfers[2] - (-1.0)) < 1e-13);
  assert(std::abs(rep.opt_transfers[3] - (-3.5)) < 1e-13);
  assert(std::abs(rep.principal_net_surplus - 6.5) < 1e-13);
  assert(rep.surplus_gain_over_pooling > 4.2);
  return 0;
}
