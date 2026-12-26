#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <ploke/tropical_lcp_lemke.hpp>

int main() {
  const auto rep = ploke::tropical_lcp_lemke::audit_bimatrix_lcp_lemke(3.0);
  assert(rep.nash_count == 3 && rep.nash_count_odd);
  assert(rep.index_sum == 1);
  assert(std::abs(rep.mixed_payoff_each - 0.75) < 1e-14);
  assert(std::abs(rep.coordination_loss - 2.5) < 1e-14);
  assert(std::abs(rep.mixed_poa_ratio - 8.0 / 3.0) < 1e-14);
  assert(rep.lcp_complementarity_err < 1e-14);
  assert(rep.indifference_err < 1e-14);
  return 0;
}
