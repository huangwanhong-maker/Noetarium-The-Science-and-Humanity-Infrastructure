#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <hermeneia/bayesian_persuasion_kamenica.hpp>

int main() {
  const auto rep = hermeneia::bayesian_persuasion_kamenica::audit_bayesian_persuasion(0.30, 0.50);
  assert(rep.no_disclosure_val == 0.0);
  assert(std::abs(rep.full_disclosure_val - 0.30) < 1e-14);
  assert(std::abs(rep.optimal_cav_val - 0.60) < 1e-14);
  assert(std::abs(rep.persuasion_gain_over_full - 0.30) < 1e-14);
  assert(rep.bayes_plausibility_err < 1e-14);
  assert(std::abs(rep.insolvent_pass_prob - 3.0 / 7.0) < 1e-14);
  assert(rep.strictly_improves_transparency);
  return 0;
}
