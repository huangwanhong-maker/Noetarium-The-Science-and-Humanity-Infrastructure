#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <phainein/hawkes_self_exciting.hpp>

int main() {
  const auto r = phainein::hawkes_self_exciting::audit_hawkes_branching(2.0, 3.0, 5.0);
  assert(r.subcritical_stationary && r.super_poisson_clustering);
  assert(std::abs(r.branching_ratio_n - 0.60) < 1e-14);
  assert(std::abs(r.stationary_intensity - 5.0) < 1e-14);
  assert(std::abs(r.expected_cluster_size - 2.5) < 1e-14);
  assert(std::abs(r.asymptotic_fano_factor - 6.25) < 1e-14);
  assert(std::abs(r.cluster_variance - 9.375) < 1e-14);
  assert(std::abs(r.zero_freq_spectrum_2pi - 31.25) < 1e-14);
  assert(std::abs(r.excess_dispersion - 5.25) < 1e-14);
  return 0;
}
