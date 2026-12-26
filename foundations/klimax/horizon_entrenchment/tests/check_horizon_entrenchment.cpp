#include <calx/verification/check.hpp>
#include <klimax/horizon_entrenchment.hpp>

#include <cmath>
#include <vector>

int main() {
  using namespace klimax::horizon_entrenchment;
  calx::verification::Suite s;

  // 1. 4-node DAG: Architectural Foundation (0, tau=100) -> Street Grid (1, tau=40) -> Zoning (2, tau=10) -> Pop-up (3, tau=1)
  const std::vector<HorizonLayerNode> nodes = {
      {100.0, 1.0}, {40.0, 1.0}, {10.0, 1.0}, {1.0, 1.0},
  };
  const auto ent = audit_generative_entrenchment(nodes, {{0, 1}, {1, 2}, {2, 3}}, 0.5, 25.0);
  s.require("upstream_strictly_more_entrenched", ent.upstream_strictly_more_entrenched);
  s.require("root_has_cone_3_and_cost_4", ent.downstream_cone_size[0] == 3 && std::fabs(ent.entrenchment_cost[0] - 4.0) < 1e-12);
  s.require("fast_shock_persists_at_root_decays_at_leaf",
            ent.fast_shock_persistence[0] > 0.99 && ent.fast_shock_persistence[3] < 0.65);

  // 2. Non-Markovian Mori-Zwanzig memory kernel vs memoryless projection:
  //    gamma=0 gives exact 0 error; positive memory_gamma & memory_tau yields strictly positive hysteresis!
  std::vector<double> pulse(40, 0.0);
  for (std::size_t i = 0; i < 10; ++i) pulse[i] = 1.0;
  const auto zero_mem = simulate_mori_zwanzig_memory(0.0, 0.4, 0.0, 1.0, pulse, 0.05);
  s.check("zero_memory_exact_markov_match", zero_mem.max_memory_projection_error, 1e-14);
  const auto strong_mem = simulate_mori_zwanzig_memory(0.0, 0.2, 1.5, 0.8, pulse, 0.05);
  s.require("strong_memory_separates_from_markov", strong_mem.nonmarkovian_memory_significant);

  return s.done();
}
