#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <ploke/pagerank_perron_frobenius.hpp>

int main() {
  using namespace ploke::pagerank_perron_frobenius;
  // Default alpha = 0.8: pi_0 = (2 + 4 + 0.64) / (2 * 7.84) = 6.64 / 15.68 = 83/196
  const auto r = analyze_pagerank({});
  assert(r.certified);
  assert(std::abs(r.pi_exact[0] - 83.0 / 196.0) < 1e-13);
  assert(r.eigen_residual_l1 < 1e-13);
  assert(r.prob_sum_err < 1e-13);
  assert(r.power_conv_err < 1e-10);
  assert(r.pi_exact[0] > r.pi_exact[1] && r.pi_exact[1] > r.pi_exact[3]);
  assert(std::abs(r.spectral_gap_bound - 0.2) < 1e-13);

  // Near-1 limit alpha -> 1 approaches exact (4/9, 2/9, 2/9, 1/9)
  const auto hi = analyze_pagerank({0.98});
  assert(hi.certified);
  assert(std::abs(hi.pi_exact[0] - 4.0 / 9.0) < 0.01);
  return 0;
}
