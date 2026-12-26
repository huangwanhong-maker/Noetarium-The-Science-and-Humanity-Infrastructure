#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <iostream>

#include "ploke/yamabe_bochner_geometry.hpp"

int main() {
  using namespace ploke::yamabe_bochner_geometry;

  // 1. Exact Bochner-Weitzenbock Curvature-Hodge Decomposition
  const auto bh = audit_bochner_weitzenbock_hodge();
  assert(bh.bochner_vanishing_verified);
  assert(bh.filled_k3_bochner_err < 1e-13);
  assert(std::abs(bh.filled_k3_lambda_min - 3.0) < 1e-12);
  assert(bh.filled_k3_betti1 == 0);
  assert(bh.hollow_c4_betti1 == 1);
  assert(bh.hollow_c4_lambda_min < 1e-12);
  assert(bh.filled_k4_bochner_err < 1e-13);
  assert(std::abs(bh.filled_k4_lambda_min - 4.0) < 1e-12);

  // 2. Combinatorial Discrete Yamabe Conformal Metric Flow
  const auto yf = run_discrete_yamabe_flow(2.5, 3.0);
  assert(yf.converged_uniform_curvature);
  assert(yf.energy_monotone_decreasing);
  assert(yf.final_max_dev < 1e-8);
  assert(yf.final_curv_variance < 1e-14);
  assert(yf.final_fiedler_gap > yf.initial_fiedler_gap);

  std::cout << "[PASS] check_yamabe_bochner_geometry (k4_lam=" << bh.filled_k4_lambda_min
            << ", yamabe_dev=" << yf.final_max_dev
            << ", fiedler=" << yf.initial_fiedler_gap << "->" << yf.final_fiedler_gap << ")\n";
  return 0;
}
