#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <economics/kaldor_hopf_business_cycle.hpp>

int main() {
  using namespace economics::kaldor_hopf_business_cycle;
  const auto rep = analyze_kaldor_hopf({});
  assert(rep.kaldor_hopf_certified);
  assert(std::abs(rep.critical_accelerator_bc - 2.0) < 1e-14);
  assert(rep.self_sustaining_cycle);
  assert(rep.cycle_amplitude > 1.0);
  return 0;
}
