// Compositional Optic Dynamic Pricing, Algorithmic Collusion Diagnostics, and
// Nonlinear Macroeconomic Capability Fitness-Complexity (`economics::cybernetic_pricing`, ADR 0308).
//
// Composes `hermeneia::categorical_cybernetics` and `phainein::fitness_complexity`.
// Pure header-only C++20; zero file, console, or network I/O; zero raw new/delete.

#pragma once

#include <hermeneia/categorical_cybernetics.hpp>
#include <phainein/fitness_complexity.hpp>

#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

namespace economics::cybernetic_pricing {

struct CyberneticMarketAudit {
  bool optic_composition_valid{false};
  double optic_assoc_err{0.0};
  double nash_price{0.0};
  double monopoly_price{0.0};
  double realized_price{0.0};
  double collusion_index_delta{0.0};
  double bellman_low_stock_V{0.0};
  double bellman_high_stock_V{0.0};
  bool bellman_contraction_ok{false};
  double trade_nodf_nestedness{0.0};
  double hub_vs_periphery_fitness{1.0};
  double rare_vs_common_complexity{1.0};
  bool fitness_complexity_ordered{false};
  std::vector<double> collusion_grid{};
  std::vector<double> price_curve{};
  std::vector<double> delta_curve{};
  std::vector<double> country_fitness{};
  std::vector<double> sector_complexity{};
};

inline CyberneticMarketAudit audit_cybernetic_pricing_complexity(double demand_intercept = 12.0,
                                                                 double unit_cost = 2.0,
                                                                 double subst_d = 0.5,
                                                                 double collusion_weight = 0.4,
                                                                 double discount_gamma = 0.80) {
  using namespace hermeneia::categorical_cybernetics;
  using namespace phainein::fitness_complexity;

  const auto opt = audit_optic_composition({1.1, 0.7, 0.2}, {-0.6, 1.3, -0.15}, {0.8, -0.5, 0.1});
  const auto pr = audit_algorithmic_pricing(demand_intercept, unit_cost, subst_d, collusion_weight);

  // 2-state dynamic inventory-pricing MDP solved by Bellman optic iteration
  const std::vector<std::vector<double>> R = {{1.0, 0.0}, {3.0, 0.0}};
  const std::vector<std::vector<std::vector<double>>> P = {
      {{1.0, 0.0}, {0.0, 1.0}},
      {{0.0, 1.0}, {1.0, 0.0}},
  };
  const auto bell = run_bellman_optic_iteration(R, P, discount_gamma, 300, 1e-12);

  // 4-economy x 5-sector nested trade capability matrix
  const std::vector<std::vector<double>> M_trade = {
      {1.0, 1.0, 1.0, 1.0, 1.0},
      {1.0, 1.0, 1.0, 1.0, 0.0},
      {1.0, 1.0, 1.0, 0.0, 0.0},
      {1.0, 1.0, 0.0, 0.0, 0.0},
  };
  const auto fc = solve_fitness_complexity(M_trade, 500, 1e-11);

  CyberneticMarketAudit out{};
  out.optic_composition_valid = opt.optic_laws_verified;
  out.optic_assoc_err = std::max(opt.associativity_fwd_err, opt.associativity_bwd_err);
  out.nash_price = pr.nash_price;
  out.monopoly_price = pr.monopoly_price;
  out.realized_price = pr.realized_price;
  out.collusion_index_delta = pr.collusion_index_delta;
  out.bellman_low_stock_V = bell.optimal_value[0];
  out.bellman_high_stock_V = bell.optimal_value[1];
  out.bellman_contraction_ok = bell.contraction_bound_holds;
  out.trade_nodf_nestedness = fc.nodf_nestedness;
  out.hub_vs_periphery_fitness = fc.fitness_top_bottom_ratio;
  out.rare_vs_common_complexity = fc.complexity_top_bottom_ratio;
  out.fitness_complexity_ordered = fc.strictly_ordered_fitness && fc.strictly_ordered_complexity;
  out.country_fitness = fc.fitness;
  out.sector_complexity = fc.complexity;

  for (int i = 0; i <= 10; ++i) {
    const double lam = 0.1 * static_cast<double>(i);
    const auto sweep = audit_algorithmic_pricing(demand_intercept, unit_cost, subst_d, lam);
    out.collusion_grid.push_back(lam);
    out.price_curve.push_back(sweep.realized_price);
    out.delta_curve.push_back(sweep.collusion_index_delta);
  }
  return out;
}

}  // namespace economics::cybernetic_pricing
