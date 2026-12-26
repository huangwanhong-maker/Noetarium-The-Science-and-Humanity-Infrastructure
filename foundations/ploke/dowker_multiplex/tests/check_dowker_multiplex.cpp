#include <calx/verification/check.hpp>
#include <ploke/dowker_multiplex.hpp>

#include <cmath>
#include <vector>

int main() {
  using namespace ploke::dowker_multiplex;
  calx::verification::Suite s;

  // 1. Exact Dowker Homology Duality on a 4-cycle bipartite relation (beta_0=1, beta_1=1 on BOTH!).
  const DenseMat ring_rel = {
      {1, 0, 0, 1},
      {1, 1, 0, 0},
      {0, 1, 1, 0},
      {0, 0, 1, 1},
  };
  const auto dd = audit_dowker_duality(ring_rel, 0.5);
  s.require("dowker_duality_betti0_and_betti1",
            dd.betti0_duality_holds && dd.betti1_duality_holds &&
            dd.row_betti0 == 1 && dd.row_betti1 == 1);

  // 2. Four-Way Boolean-Cube Parity Trade Obstruction & Lossless 2D Witness Recovery.
  const auto obs = audit_fourway_dowker_obstruction(2.0, 0.75);
  s.require("fourway_obstruction_witnessed", obs.obstruction_witnessed);
  s.check("fourway_zero_pairwise_marginal_diff", obs.max_pairwise_marginal_diff, 1e-13);
  s.check("fourway_exact_l1_gap_12", std::fabs(obs.joint_l1_separation - 12.0), 1e-12);
  s.check("witness_triangle_exact_recovery", obs.witness_triangle_recovery_err, 1e-13);

  // 3. Radicchi-Arenas Multiplex Supra-Laplacian Structural Phase Transition (2 connected 4-node layers).
  //    Layer 1: 4-cycle (0-1-2-3-0), Layer 2: star hub at 0 (0-1, 0-2, 0-3).
  //    Both layers are connected => exact decoupled eigenvalue lambda_2(D_x) = 2*D_x for small D_x,
  //    transitioning cleanly to the fused average-graph algebraic connectivity at high D_x!
  const DenseMat L1 = {
      {0, 1, 0, 1},
      {1, 0, 1, 0},
      {0, 1, 0, 1},
      {1, 0, 1, 0},
  };
  const DenseMat L2 = {
      {0, 1, 1, 1},
      {1, 0, 0, 0},
      {1, 0, 0, 0},
      {1, 0, 0, 0},
  };
  const auto mpx = audit_multiplex_supra_laplacian({L1, L2}, {0.1, 0.25, 0.5, 1.0, 2.0, 4.0});
  s.require("multiplex_avg_fiedler_gt_1", mpx.fused_average_fiedler > 1.2);
  s.check("multiplex_decoupled_linear_slope", std::fabs(mpx.lambda2_curve[0] - 0.2), 1e-11);
  s.require("multiplex_transitions_decoupled_to_fused",
            mpx.is_decoupled_regime[0] && mpx.is_decoupled_regime[1] && !mpx.is_decoupled_regime[4]);
  s.require("multiplex_bounded_by_avg_fiedler", mpx.lambda2_curve.back() <= mpx.fused_average_fiedler + 1e-9);

  return s.done();
}
