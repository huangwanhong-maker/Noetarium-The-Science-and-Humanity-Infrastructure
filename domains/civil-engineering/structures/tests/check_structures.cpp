#include <calx/verification/check.hpp>
#include <civil_engineering/structures/structures.hpp>

#include <cmath>
#include <vector>

int main() {
  using namespace civil_engineering::structures;
  calx::verification::Suite s;

  // 1. Classic 3-bar symmetric equilateral triangle truss (span 4 m, apex at (2, 2*sqrt(3)), load P = -10 kN at apex)
  //    Exact statics: R0y = R1y = +5000 N; diagonal members in compression N = -5000 / sin(60 deg) = -5773.5027 N;
  //    bottom chord in tension N = +5000 / tan(60 deg) = +2886.7513 N.
  {
    const double h = 2.0 * std::sqrt(3.0);
    const std::vector<Node2D> nodes = {
        {0.0, 0.0, true,  true,  0.0,      0.0},      // pin support at left
        {4.0, 0.0, false, true,  0.0,      0.0},      // roller support at right
        {2.0, h,   false, false, 0.0, -10000.0},      // loaded apex
    };
    const std::vector<TrussMember> members = {
        {0, 1, 200.0e9, 1.0e-3},  // bottom chord
        {0, 2, 200.0e9, 1.0e-3},  // left diagonal
        {1, 2, 200.0e9, 1.0e-3},  // right diagonal
    };
    const auto sol = solve_truss_2d(nodes, members);

    const double N_diag_exact = -5000.0 / (std::sqrt(3.0) / 2.0);
    const double N_bot_exact  =  5000.0 / std::sqrt(3.0);

    s.require("symmetric truss vertical reactions equal +5000 N each",
              std::fabs(sol.ry_N[0] - 5000.0) < 1e-8 && std::fabs(sol.ry_N[1] - 5000.0) < 1e-8);
    s.require("bottom chord axial tension matches exact P / (2 sqrt(3))",
              std::fabs(sol.axial_force_N[0] - N_bot_exact) < 1e-7);
    s.require("diagonal members compression matches exact -P / sqrt(3)",
              std::fabs(sol.axial_force_N[1] - N_diag_exact) < 1e-7 &&
              std::fabs(sol.axial_force_N[2] - N_diag_exact) < 1e-7);
    s.require("global static equilibrium sum Fx = sum Fy = sum Mz == 0",
              sol.global_fx_residual_N < 1e-9 && sol.global_fy_residual_N < 1e-9 && sol.global_mz_residual_Nm < 1e-9);
    s.require("exact Clapeyron strain-energy identity (1/2)F^Tu == (1/2)u^TKu == sum N^2 L/(2EA)",
              sol.clapeyron_residual_J < 1e-12 && sol.external_work_J > 0.0);
  }

  // 2. Statically indeterminate 4-node braced box truss (6 members, 3 supports => indeterminate degree 1)
  {
    const std::vector<Node2D> nodes = {
        {0.0, 0.0, true,  true,  0.0,      0.0},
        {3.0, 0.0, false, true,  0.0,      0.0},
        {3.0, 3.0, false, false, 8000.0, -12000.0},
        {0.0, 3.0, false, false, 4000.0,  -6000.0},
    };
    const std::vector<TrussMember> members = {
        {0, 1, 200e9, 1.5e-3}, {1, 2, 200e9, 1.5e-3}, {2, 3, 200e9, 1.5e-3},
        {3, 0, 200e9, 1.5e-3}, {0, 2, 200e9, 1.0e-3}, {1, 3, 200e9, 1.0e-3},
    };
    const auto sol = solve_truss_2d(nodes, members);
    s.require("indeterminate X-braced truss satisfies exact global force and moment balance",
              sol.global_fx_residual_N < 1e-8 && sol.global_fy_residual_N < 1e-8 && sol.global_mz_residual_Nm < 1e-8);
    s.require("indeterminate X-braced truss satisfies exact Clapeyron work-energy identity",
              sol.clapeyron_residual_J < 1e-11 && sol.strain_energy_members_J > 0.0);
  }

  // 3. Euler-Bernoulli simply supported beam & Euler column buckling
  {
    const auto bm = simply_supported_point_load(12000.0, 2.0, 6.0, 200e9, 1.0e-4);
    s.require("beam reaction balance R1 + R2 == P exact",
              std::fabs((bm.reaction_left_N + bm.reaction_right_N) - 12000.0) < 1e-10);
    s.require("beam moment equilibrium R2 * L == P * a exact",
              std::fabs(bm.reaction_right_N * 6.0 - 12000.0 * 2.0) < 1e-10);
    s.require("beam midspan formula check at a=L/2: delta == P L^3 / (48 E I)",
              std::fabs(simply_supported_point_load(10000.0, 3.0, 6.0, 200e9, 1e-4).deflection_load_m -
                        (10000.0 * 216.0 / (48.0 * 200e9 * 1e-4))) < 1e-15);

    const double p_pin = euler_buckling_load_N(200e9, 1e-4, 4.0, 1.0);
    const double p_fix = euler_buckling_load_N(200e9, 1e-4, 4.0, 0.5);
    const double p_can = euler_buckling_load_N(200e9, 1e-4, 4.0, 2.0);
    s.require("Euler fixed-fixed column is 4x stronger than pinned-pinned, cantilever is 4x weaker",
              std::fabs(p_fix / p_pin - 4.0) < 1e-13 && std::fabs(p_pin / p_can - 4.0) < 1e-13);
  }

  return s.done();
}
