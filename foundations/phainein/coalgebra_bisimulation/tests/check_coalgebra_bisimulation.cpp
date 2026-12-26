#include <phainein/coalgebra_bisimulation.hpp>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <vector>

using namespace phainein::coalgebra_bisimulation;

int main() {
  // 1. 4-state probabilistic coalgebra collapsing to 2 exact bisimulation classes:
  //    States {0, 1} have identical output 0.2 and lumpable transitions into {0,1} (0.6) and {2,3} (0.4).
  //    States {2, 3} have identical output 0.9 and lumpable transitions into {0,1} (0.3) and {2,3} (0.7).
  ProbabilisticLTS lts{};
  lts.num_states = 4;
  lts.num_actions = 2;
  lts.labels = {0, 0, 1, 1};
  lts.outputs = {0.2, 0.2, 0.9, 0.9};
  lts.transitions = {
      // Action 0
      {
          {0.40, 0.20, 0.30, 0.10},
          {0.10, 0.50, 0.05, 0.35},
          {0.25, 0.05, 0.50, 0.20},
          {0.15, 0.15, 0.10, 0.60},
      },
      // Action 1
      {
          {0.50, 0.30, 0.10, 0.10},
          {0.20, 0.60, 0.15, 0.05},
          {0.40, 0.40, 0.10, 0.10},
          {0.30, 0.50, 0.05, 0.15},
      },
  };

  const auto bisim = bisimulation_quotient(lts);
  assert(bisim.num_blocks == 2);
  assert(bisim.block_of[0] == bisim.block_of[1]);
  assert(bisim.block_of[2] == bisim.block_of[3]);
  assert(bisim.block_of[0] != bisim.block_of[2]);
  assert(std::abs(bisim.compression_ratio - 2.0) < 1e-12);
  assert(bisim.is_exact_lumpable);
  assert(bisim.lumpability_residual < 1e-14);

  const auto metric = behavioral_pseudometric(lts, 0.85);
  assert(metric.kernel_matches_bisimulation);
  assert(metric.max_within_block_dist < 1e-12);
  assert(metric.min_between_block_dist > 0.99);
  assert(metric.max_triangle_violation < 1e-12);

  // 2. Break lumpability between state 0 and state 1 via action 0 target shift:
  //    In round 1 {0,1} splits into {0},{1}; because state 2 goes (0.25,0.05) and state 3 goes (0.15,0.15)
  //    to {0} vs {1}, round 2 cascades and splits {2,3} as well -> 4 blocks in >= 2 refinement rounds!
  ProbabilisticLTS cascade_lts = lts;
  cascade_lts.transitions[0][1] = {0.10, 0.30, 0.25, 0.35};
  const auto bisim_casc = bisimulation_quotient(cascade_lts);
  assert(bisim_casc.num_blocks == 4);
  assert(bisim_casc.refinement_rounds >= 2);
  const auto metric_casc = behavioral_pseudometric(cascade_lts, 0.85);
  assert(metric_casc.kernel_matches_bisimulation);
  assert(metric_casc.dist[0][1] > 0.16 && metric_casc.dist[0][1] < 0.25);

  // 2b. Symmetric {2,3} transitions into {0} vs {1} -> stays at exact 3 blocks ({0}, {1}, {2,3})!
  ProbabilisticLTS split3_lts = cascade_lts;
  split3_lts.transitions[0][2] = {0.15, 0.15, 0.50, 0.20};
  split3_lts.transitions[1][2] = {0.35, 0.45, 0.10, 0.10};
  split3_lts.transitions[1][3] = {0.35, 0.45, 0.05, 0.15};
  const auto bisim2 = bisimulation_quotient(split3_lts);
  assert(bisim2.num_blocks == 3);
  assert(bisim2.block_of[0] != bisim2.block_of[1]);
  assert(bisim2.block_of[2] == bisim2.block_of[3]);
  const auto metric2 = behavioral_pseudometric(split3_lts, 0.85);
  assert(metric2.kernel_matches_bisimulation);
  assert(metric2.dist[2][3] < 1e-12);

  // 3. Coinductive Hankel rank of period-3 infinite stream (exact rank 3 across length-15 window)
  std::vector<double> periodic{};
  for (int i = 0; i < 15; ++i) {
    const double vals[3] = {1.0, 2.0, -0.5};
    periodic.push_back(vals[i % 3]);
  }
  const auto hankel = coinductive_hankel_audit(periodic, 6);
  assert(hankel.effective_rank == 3);
  assert(std::abs(hankel.compression_ratio - 5.0) < 1e-12);

  return 0;
}
