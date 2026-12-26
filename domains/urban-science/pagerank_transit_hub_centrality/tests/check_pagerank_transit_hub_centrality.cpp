#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <urban/pagerank_transit_hub_centrality.hpp>

int main() {
  using namespace urban::pagerank_transit_hub_centrality;
  const auto rep = analyze_hub_centrality({});
  assert(rep.hub_centrality_certified);
  assert(std::abs(rep.central_hub_share - 83.0 / 196.0) < 1e-13);
  assert(rep.hub_dominance_ratio > 2.5);
  return 0;
}
