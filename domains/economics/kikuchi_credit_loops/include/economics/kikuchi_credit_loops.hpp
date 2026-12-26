#pragma once

// economics::kikuchi_credit_loops — Interbank Credit-Default Contagion on Hierarchical
// Trees (Exact Bethe-Peierls) vs. Ferromagnetic and Frustrated Clearinghouse Cycles
// (Exact Chertkov-Chernyak Loop-Series Free-Energy Correction).
// Pure header-only C++20, zero I/O.

#include "ploke/bethe_kikuchi_variational.hpp"

#include <vector>

namespace economics::kikuchi_credit_loops {

struct CreditLoopContagionReport {
  ploke::bethe_kikuchi_variational::BetheBpReport banking_tree;
  ploke::bethe_kikuchi_variational::LoopSeriesCycleReport ferro_clearing_cycle;
  ploke::bethe_kikuchi_variational::LoopSeriesCycleReport frustrated_clearing_cycle;
  std::vector<double> coupling_sweep;
  std::vector<double> ferro_bethe_err_sweep;
  std::vector<double> frust_loop_r_sweep;
  bool credit_loops_certified = false;
};

[[nodiscard]] inline CreditLoopContagionReport audit_credit_loop_contagion(
    double tree_coupling = 0.55,
    double cycle_coupling = 0.70) {
  CreditLoopContagionReport rep;
  const std::vector<ploke::bethe_kikuchi_variational::IsingEdge> tree = {
      {0, 1, tree_coupling},
      {0, 2, -0.40},
      {1, 3, tree_coupling + 0.15},
      {1, 4, 0.35},
      {2, 5, 0.60},
  };
  const std::vector<double> fields = {0.25, -0.15, 0.30, -0.20, 0.10, 0.40};
  rep.banking_tree = ploke::bethe_kikuchi_variational::solve_bethe_bp(6, tree, fields);

  rep.ferro_clearing_cycle = ploke::bethe_kikuchi_variational::audit_chertkov_chernyak_cycle(
      {cycle_coupling, cycle_coupling * 0.90, cycle_coupling * 1.10, cycle_coupling * 0.80});
  rep.frustrated_clearing_cycle = ploke::bethe_kikuchi_variational::audit_chertkov_chernyak_cycle(
      {cycle_coupling, cycle_coupling, -cycle_coupling});

  for (int i = 1; i <= 8; ++i) {
    const double j = 0.15 * static_cast<double>(i);
    const auto rf = ploke::bethe_kikuchi_variational::audit_chertkov_chernyak_cycle({j, j, j, j});
    const auto rx = ploke::bethe_kikuchi_variational::audit_chertkov_chernyak_cycle({j, j, -j});
    rep.coupling_sweep.push_back(j);
    rep.ferro_bethe_err_sweep.push_back(rf.bethe_error);
    rep.frust_loop_r_sweep.push_back(rx.loop_correction_r);
  }

  rep.credit_loops_certified = (rep.banking_tree.bp_converged &&
                                rep.banking_tree.bethe_error < 1e-12 &&
                                rep.banking_tree.max_marginal_error < 1e-12 &&
                                rep.ferro_clearing_cycle.loop_series_exact &&
                                rep.frustrated_clearing_cycle.loop_series_exact &&
                                rep.ferro_clearing_cycle.loop_correction_r > 0.0 &&
                                rep.frustrated_clearing_cycle.loop_correction_r < 0.0);
  return rep;
}

}  // namespace economics::kikuchi_credit_loops
