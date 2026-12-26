#include <phainein/free_probability_rmt.hpp>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>

using namespace phainein::free_probability_rmt;

int main() {
  // q = 1/4, sigma^2 = 1 -> lambda_- = 1/4, lambda_+ = 9/4, theta_c = 1/2
  // At spike theta = 1.0 > 0.5 -> BBP outlier = (1 + 1)*(1 + 1/4) = 2.5 > 2.25!
  // Eigenvector overlap^2 = (1 - 1/4)/(1 + 1/4) = (3/4)/(5/4) = 0.6!
  const auto res = audit_free_probability_rmt(0.25, 1.0, 1.0);
  assert(std::abs(res.mp_lambda_minus - 0.25) < 1e-14);
  assert(std::abs(res.mp_lambda_plus - 2.25) < 1e-14);
  assert(res.moment_cumulant_residual < 1e-14);
  assert(res.r_transform_additivity_err < 1e-14);
  assert(std::abs(res.bbp_threshold_theta_c - 0.5) < 1e-14);
  assert(res.spike_detached);
  assert(std::abs(res.bbp_outlier_lambda - 2.5) < 1e-14);
  assert(std::abs(res.bbp_eigenvector_overlap_sq - 0.6) < 1e-14);

  // Subcritical spike theta = 0.4 <= 0.5 -> stays trapped at bulk edge 2.25, overlap = 0!
  const auto sub = audit_free_probability_rmt(0.25, 1.0, 0.40);
  assert(!sub.spike_detached);
  assert(std::abs(sub.bbp_outlier_lambda - 2.25) < 1e-14);
  assert(std::abs(sub.bbp_eigenvector_overlap_sq) < 1e-14);
  return 0;
}
