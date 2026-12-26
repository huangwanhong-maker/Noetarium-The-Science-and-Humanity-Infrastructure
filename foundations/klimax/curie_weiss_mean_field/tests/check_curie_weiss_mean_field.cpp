#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <klimax/curie_weiss_mean_field.hpp>

int main() {
  const auto f = klimax::curie_weiss_mean_field::audit_curie_weiss(1.5, 1.0);
  assert(f.curie_weiss_certified && f.symmetry_broken);
  assert(f.self_consistency_err < 1e-14 && f.magnetization_m > 0.85);
  assert(f.free_energy_gain > 0.0 && f.susceptibility_chi > 0.0);

  const auto p = klimax::curie_weiss_mean_field::audit_curie_weiss(0.5, 1.0);
  assert(p.curie_weiss_certified && !p.symmetry_broken);
  assert(p.magnetization_m == 0.0 && std::abs(p.susceptibility_chi - 1.0) < 1e-14);
  return 0;
}
