#include <klimax/nonlinear_rg_criticality.hpp>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>

using namespace klimax::nonlinear_rg_criticality;

int main() {
  // 1. Exact Wilson-Fisher 1-loop RG flow in d=3 (epsilon=1)
  const auto wf = audit_wilson_fisher_rg(3.0, 0.05, 12.0, 240);
  assert(std::abs(wf.u_star - (1.0 / 3.0)) < 1e-15);
  assert(wf.beta_prime_gaussian > 0.0);
  assert(wf.beta_prime_wf < 0.0);
  assert(wf.trajectory_max_err < 1e-8);
  assert(std::abs(wf.final_u_rk4 - wf.u_star) < 1e-4);
  assert(wf.exponents.all_scaling_laws_exact);
  assert(wf.exponents.fisher_residual < 1e-14);
  assert(wf.exponents.josephson_residual < 1e-14);
  assert(wf.exponents.rushbrooke_residual < 1e-14);
  assert(wf.exponents.widom_residual < 1e-14);

  // 2. Exact Cusp-Catastrophe fold bifurcation & irreversible hysteresis loop
  const auto cusp = audit_cusp_hysteresis(-1.5, 241);
  const double expected_b_fold = (2.0 / (3.0 * std::sqrt(3.0))) * std::pow(1.5, 1.5);
  assert(std::abs(cusp.exact_b_fold - expected_b_fold) < 1e-14);
  assert(cusp.discriminant_at_fold < 1e-13);
  assert(cusp.width_error < 0.03);
  assert(cusp.numeric_forward_jump_b > 0.65);
  assert(cusp.numeric_backward_jump_b < -0.65);
  // Verify distinct branches inside the bistable window b = 0
  const std::size_t mid = cusp.b_sweep.size() / 2;
  assert(cusp.x_forward[mid] > 1.0);
  assert(cusp.x_backward[mid] < -1.0);

  return 0;
}
