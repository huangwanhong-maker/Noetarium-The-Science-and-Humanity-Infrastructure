#include <calx/verification/check.hpp>
#include <ecology/communities/communities.hpp>

#include <cmath>
#include <vector>

namespace ec = ecology::communities;

int main() {
  calx::verification::Suite suite;

  // 1. Levins exact equilibrium p* = 1 - e/c
  suite.check("Levins p* = 1 - e/c", ec::levins_equilibrium(0.5, 0.2) - 0.6, 1e-12);
  suite.check("Levins extinction when e >= c", ec::levins_equilibrium(0.2, 0.3), 1e-12);

  // 2. Metapopulation capacity: 2 identical patches of area A at distance d -> lambda_M = A^2 * exp(-alpha*d)
  {
    const double A = 2.0, d = 1.5, alpha = 0.4;
    const auto mc = ec::metapopulation_capacity({A, A}, {0.0, d, d, 0.0}, alpha);
    const double exact = A * A * std::exp(-alpha * d);
    suite.require("metapopulation capacity valid", mc.valid);
    suite.check("2-patch symmetric Perron root exact", mc.lambda_M - exact, 1e-12);
    suite.check("symmetric patch weights equal 0.5", mc.patch_weights[0] - 0.5, 1e-12);
  }

  // 3. GLV exact interior equilibrium & convergence from perturbed initial state
  {
    ec::GlvSystem sys;
    sys.S = 2;
    sys.r = {1.0, 0.8};
    sys.A = {-1.0, -0.3, -0.2, -1.0};
    const auto eq = ec::glv_interior_equilibrium(sys);
    suite.require("2-species competitive GLV feasible", eq.feasible);
    const auto traj = ec::simulate_glv(sys, {0.2, 0.1}, 0.02, 2000);
    suite.check("GLV converges to exact x*_0", traj.back()[0] - eq.x_star[0], 1e-6);
    suite.check("GLV converges to exact x*_1", traj.back()[1] - eq.x_star[1], 1e-6);

    // 1-step forecast comparison against naive random walk on transient trajectory
    std::vector<double> obs(50), pred(50);
    for (std::size_t t = 0; t < 50; ++t) {
      obs[t] = traj[t][0];
      if (t == 0) {
        pred[t] = obs[t];
      } else {
        auto one = ec::simulate_glv(sys, traj[t - 1], 0.02, 1);
        pred[t] = one.back()[0];
      }
    }
    const auto cmp = ec::compare_vs_random_walk(obs, pred);
    suite.require("GLV beats naive random-walk baseline on transient dynamics",
                  cmp.skill_vs_rw > 0.99);
  }

  // 4. May & Allesina-Tang stability bounds
  {
    const auto sb = ec::random_matrix_stability(100, 0.1, 0.4, 1.0);
    // sigma*sqrt(S*C) = 0.4 * sqrt(10) = 1.2649 > 1 (May unstable),
    // predator-prey = 1.2649 * (1 - 2/pi) = 0.4596 < 1 (Allesina-Tang stabilizing!)
    suite.require("May unstable while predator-prey stabilized",
                  !sb.may_stable && sb.predator_prey_stable);
  }

  return suite.done();
}
