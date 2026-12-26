#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <phainein/spectral_graph_sparsifier.hpp>

int main() {
  const auto r = phainein::spectral_graph_sparsifier::audit_spectral_sparsifier(0.25);
  assert(r.loewner_sandwich_certified);
  assert(std::abs(r.lambda_max_H - 5.0) < 1e-14);
  assert(std::abs(r.lambda_min_H - 3.5) < 1e-14);
  assert(std::abs(r.loewner_epsilon - 0.25) < 1e-14);
  assert(std::abs(r.spectral_condition - (10.0 / 7.0)) < 1e-14);
  assert(r.trace_conservation_err < 1e-14);

  const auto c4 = phainein::spectral_graph_sparsifier::audit_spectral_sparsifier(0.50);
  assert(std::abs(c4.edge_weight_chord) < 1e-14);
  assert(std::abs(c4.lambda_max_H - 6.0) < 1e-14);
  assert(std::abs(c4.lambda_min_H - 3.0) < 1e-14);
  assert(std::abs(c4.spectral_condition - 2.0) < 1e-14);
  return 0;
}
