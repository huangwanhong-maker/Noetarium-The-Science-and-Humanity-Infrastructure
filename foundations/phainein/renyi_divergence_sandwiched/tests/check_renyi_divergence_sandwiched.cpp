#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <phainein/renyi_divergence_sandwiched.hpp>

int main() {
  using namespace phainein::renyi_divergence_sandwiched;
  // Default: alpha=2, P=(0.24, 0.36, 0.40), Q=(0.36, 0.54, 0.10)
  // Exact D_2: sum P^2/Q = 0.0576/0.36 + 0.1296/0.54 + 0.16/0.10 = 0.16 + 0.24 + 1.60 = 2.0 -> ln(2)!
  // Exact D_infty: ln(0.40 / 0.10) = ln(4)!
  const auto r = analyze_renyi_divergence({});
  assert(r.certified);
  assert(std::abs(r.d_chi2_renyi - std::log(2.0)) < 1e-12);
  assert(std::abs(r.d_infty - std::log(4.0)) < 1e-12);
  assert(r.bhattacharyya_err < 1e-12);
  assert(r.chi2_identity_err < 1e-12);
  assert(r.skew_symmetry_err < 1e-12);
  assert(r.additivity_err < 1e-12);
  assert(r.dpi_contraction > 0.1);
  assert(r.monotonicity_holds);

  // Identical distributions => zero divergence across all orders
  const auto eq = analyze_renyi_divergence({3.0, 0.2, 0.2});
  assert(eq.certified);
  assert(std::abs(eq.d_alpha) < 1e-12);
  assert(std::abs(eq.d_kl) < 1e-12);
  assert(std::abs(eq.d_infty) < 1e-12);
  return 0;
}
