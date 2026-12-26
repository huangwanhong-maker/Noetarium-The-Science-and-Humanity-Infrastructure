#include <hermeneia/categorical_cybernetics.hpp>

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <vector>

using namespace hermeneia::categorical_cybernetics;

int main() {
  // 1. Parameterized Optic Composition & Associativity Audit
  const ParamOptic L1{1.2, 0.8, 0.3};
  const ParamOptic L2{-0.7, 1.5, -0.2};
  const ParamOptic L3{0.9, -0.4, 0.15};
  const auto opt = audit_optic_composition(L1, L2, L3);
  assert(opt.optic_laws_verified);
  assert(opt.associativity_fwd_err < 1e-14);
  assert(opt.associativity_bwd_err < 1e-14);

  // 2. Bellman Value Iteration as Optic Composition (2-state MDP, gamma = 0.8)
  //    State 0: a0 -> stay (R=1), a1 -> go to 1 (R=0)
  //    State 1: a0 -> stay (R=3), a1 -> go to 0 (R=0)
  //    Exact fixed point: V*(1) = 3 / (1 - 0.8) = 15, V*(0) = max(1 + 0.8*V*(0), 0 + 0.8*15) = 12!
  const std::vector<std::vector<double>> R = {{1.0, 0.0}, {3.0, 0.0}};
  const std::vector<std::vector<std::vector<double>>> P = {
      {{1.0, 0.0}, {0.0, 1.0}},
      {{0.0, 1.0}, {1.0, 0.0}},
  };
  const auto bell = run_bellman_optic_iteration(R, P, 0.8, 300, 1e-12);
  assert(bell.contraction_bound_holds);
  assert(std::abs(bell.optimal_value[0] - 12.0) < 1e-10);
  assert(std::abs(bell.optimal_value[1] - 15.0) < 1e-10);
  assert(bell.optimal_policy[0] == 1 && bell.optimal_policy[1] == 0);

  // 3. Differentiated Bertrand Algorithmic Pricing & Collusion Index
  //    a=12, c=2, d=0.5 -> p_N = 14 / 1.5 = 28/3, p_M = 13 / 1 = 13!
  const auto pr0 = audit_algorithmic_pricing(12.0, 2.0, 0.5, 0.0);
  assert(pr0.nash_equilibrium_converged);
  assert(std::abs(pr0.nash_price - (28.0 / 3.0)) < 1e-13);
  assert(std::abs(pr0.monopoly_price - 13.0) < 1e-13);
  assert(std::abs(pr0.collusion_index_delta) < 1e-12);

  const auto pr1 = audit_algorithmic_pricing(12.0, 2.0, 0.5, 1.0);
  assert(std::abs(pr1.realized_price - 13.0) < 1e-11);
  assert(std::abs(pr1.collusion_index_delta - 1.0) < 1e-11);

  return 0;
}
