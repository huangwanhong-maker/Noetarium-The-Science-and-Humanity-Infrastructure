#include <ploke/rough_path_signatures.hpp>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <vector>

using namespace ploke::rough_path_signatures;

int main() {
  // Lead-lag L-shaped trajectory: Channel 0 moves 0 -> 1 first, then Channel 1 moves 0 -> 1
  // Exact Levy signed area A_{01} = +0.5!
  const std::vector<std::vector<double>> lead_path = {
      {0.0, 0.0}, {1.0, 0.0}, {1.0, 1.0}
  };
  const auto res = audit_path_signature(lead_path);
  assert(res.all_rough_path_laws_exact);
  assert(res.chen_identity_residual < 1e-14);
  assert(res.shuffle_identity_residual < 1e-14);
  assert(res.reparam_invariance_residual < 1e-14);
  assert(std::abs(res.levy_area_01 - 0.5) < 1e-14);
  assert(std::abs(res.reversed_levy_area_01 + 0.5) < 1e-14);

  // Closed unit square loop (0,0)->(1,0)->(1,1)->(0,1)->(0,0): exact enclosed signed area = +1.0!
  const std::vector<std::vector<double>> sq_loop = {
      {0.0, 0.0}, {1.0, 0.0}, {1.0, 1.0}, {0.0, 1.0}, {0.0, 0.0}
  };
  const auto sq_res = audit_path_signature(sq_loop);
  assert(sq_res.all_rough_path_laws_exact);
  assert(std::abs(sq_res.levy_area_01 - 1.0) < 1e-14);

  return 0;
}
