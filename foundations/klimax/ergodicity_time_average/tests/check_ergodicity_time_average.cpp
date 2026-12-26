#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <klimax/ergodicity_time_average.hpp>

int main() {
  const auto rep = klimax::ergodicity_time_average::audit_ergodicity_growth(0.50, 0.40, 0.25);
  assert(std::abs(rep.full_ensemble_growth - std::log(1.05)) < 1e-14);
  assert(std::abs(rep.full_time_growth - 0.5 * std::log(0.90)) < 1e-14);
  assert(std::abs(rep.kelly_f_star - 0.25) < 1e-14);
  assert(std::abs(rep.kelly_time_growth - 0.5 * std::log(81.0 / 80.0)) < 1e-14);
  assert(rep.non_ergodic_ruin_paradox);
  assert(rep.kelly_recovers_positive_growth);
  return 0;
}
