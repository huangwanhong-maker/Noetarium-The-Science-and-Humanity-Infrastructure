// Nonlinear Metropolitan Capability Fitness-Complexity and Categorical Bellman
// Optic Dynamic Congestion Tolling (`urban::urban_fitness_optics`, ADR 0308).
//
// Composes `phainein::fitness_complexity` and `hermeneia::categorical_cybernetics`.
// Pure header-only C++20; zero file, console, or network I/O; zero raw new/delete.

#pragma once

#include <hermeneia/categorical_cybernetics.hpp>
#include <phainein/fitness_complexity.hpp>

#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

namespace urban::urban_fitness_optics {

struct UrbanFitnessOpticAudit {
  // Nonlinear metropolitan capability fitness-complexity hierarchy
  double urban_nodf_nestedness{0.0};
  double strict_triangular_nodf{1.0};
  double megacity_to_town_fitness_ratio{1.0};
  double deep_tech_to_retail_complexity_ratio{1.0};
  bool urban_hierarchy_strict{false};
  std::vector<double> city_fitness{};
  std::vector<double> industry_complexity{};
  // Bellman Optic Dynamic Congestion Tolling MDP
  bool optic_associativity_ok{false};
  double toll_bellman_congested_V{0.0};
  double toll_bellman_freeflow_V{0.0};
  double toll_contraction_ratio{0.0};
  bool toll_contraction_valid{false};
  std::vector<double> bellman_residual_curve{};
};

inline UrbanFitnessOpticAudit audit_urban_fitness_tolling(double discount_gamma = 0.85,
                                                          double freeflow_reward = 4.0,
                                                          double congested_reward = 1.0) {
  if (discount_gamma <= 0.1 || discount_gamma >= 0.98 || freeflow_reward <= congested_reward) {
    throw std::invalid_argument("Require gamma in (0.1, 0.98) and freeflow_reward > congested_reward");
  }
  using namespace phainein::fitness_complexity;
  using namespace hermeneia::categorical_cybernetics;

  // 4-tier urban hierarchy x 5 urban industry capabilities (Retail -> Logistics -> Finance -> Biotech -> Quantum)
  const std::vector<std::vector<double>> M_city = {
      {1.0, 1.0, 1.0, 1.0, 1.0},  // Global Megacity
      {1.0, 1.0, 1.0, 1.0, 0.0},  // Regional Metro
      {1.0, 1.0, 1.0, 0.0, 0.0},  // Mid-Size City
      {1.0, 1.0, 0.0, 0.0, 0.0},  // Peripheral Town
  };
  const auto fc = solve_fitness_complexity(M_city, 500, 1e-11);
  const double tri_nodf = compute_nodf(make_nested_triangular(4));

  // Parameterized optic composition audit (toll -> demand -> flow)
  const auto opt = audit_optic_composition({0.9, -0.5, 0.1}, {1.2, 0.6, -0.1}, {0.8, 0.4, 0.05});

  // 2-state congestion tolling MDP: State 0 = Congested, State 1 = Free-flow
  // Action 0 = No toll (stays in current state), Action 1 = Dynamic toll (transitions Congested -> Free-flow at cost 0.5)
  const std::vector<std::vector<double>> R = {
      {congested_reward, congested_reward - 0.5},
      {freeflow_reward, freeflow_reward - 0.5},
  };
  const std::vector<std::vector<std::vector<double>>> P = {
      {{1.0, 0.0}, {0.0, 1.0}},
      {{0.0, 1.0}, {0.0, 1.0}},
  };
  const auto bell = run_bellman_optic_iteration(R, P, discount_gamma, 300, 1e-12);

  UrbanFitnessOpticAudit out{};
  out.urban_nodf_nestedness = fc.nodf_nestedness;
  out.strict_triangular_nodf = tri_nodf;
  out.megacity_to_town_fitness_ratio = fc.fitness_top_bottom_ratio;
  out.deep_tech_to_retail_complexity_ratio = fc.complexity_top_bottom_ratio;
  out.urban_hierarchy_strict = fc.strictly_ordered_fitness && fc.strictly_ordered_complexity;
  out.city_fitness = fc.fitness;
  out.industry_complexity = fc.complexity;
  out.optic_associativity_ok = opt.optic_laws_verified;
  out.toll_bellman_congested_V = bell.optimal_value[0];
  out.toll_bellman_freeflow_V = bell.optimal_value[1];
  out.toll_contraction_ratio = bell.max_contraction_ratio;
  out.toll_contraction_valid = bell.contraction_bound_holds;
  out.bellman_residual_curve = bell.residual_curve;
  return out;
}

}  // namespace urban::urban_fitness_optics
