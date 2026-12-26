#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <economics/first_passage_default_barrier.hpp>

int main() {
  using namespace economics::first_passage_default_barrier;
  const auto rep = analyze_default_barrier({});
  assert(rep.default_barrier_certified);
  assert(std::abs(rep.default_arrow_debreu_price - std::exp(1.0 - std::sqrt(3.0))) < 1e-12);
  assert(std::abs(rep.implied_hazard_rate - 0.25) < 1e-12);
  assert(std::abs(rep.credit_tail_skewness - 3.0) < 1e-12);
  assert(rep.early_default_prob > 0.5 && rep.early_default_prob < 1.0);
  return 0;
}
