#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <klimax/fokker_planck_scharfetter.hpp>

int main() {
  const auto rep = klimax::fokker_planck_scharfetter::audit_fokker_planck_sg(2.0, 0.25, 2.5);
  // At kappa=2, D=0.25, h=0.5, max |w_mid - 2.5| = 2.25 => max_Pe = 2*2.25*0.5/0.25 = 9.0 > 2!
  assert(std::abs(rep.max_peclet - 9.0) < 1e-13);
  assert(rep.bernoulli_identity_err < 1e-13);
  assert(rep.detailed_balance_flux_err < 1e-14);
  assert(rep.mass_conservation_err < 1e-14);
  assert(rep.sg_positivity_preserved);
  assert(rep.central_diff_violates_positivity);
  return 0;
}
