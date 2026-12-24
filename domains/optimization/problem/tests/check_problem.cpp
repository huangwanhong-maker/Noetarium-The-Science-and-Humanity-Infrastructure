// Checks of optimization::problem: objective sign normalization, tolerance-aware Pareto dominance,
// antichain verification, and utopia-distance knee/extreme selection.

#include <optimization/problem/problem.hpp>

#include <calx/verification/check.hpp>

#include <cmath>
#include <string>
#include <vector>

using namespace optimization::problem;

int main() {
  calx::verification::Suite s;

  // 1. Objective registry and canonical minimization orientation.
  {
    ObjectiveRegistry reg;
    reg.add({"cost", "Total Cost", "JPY", ObjectiveSense::minimize});
    reg.add({"score", "Quality Score", "pt", ObjectiveSense::maximize});

    const auto internal = reg.to_internal({10000.0, 8.5});
    const auto restored = reg.to_public(internal);
    s.require("minimization objective unchanged in internal space", std::abs(internal[0] - 10000.0) < 1e-12);
    s.require("maximization objective negated in internal space", std::abs(internal[1] + 8.5) < 1e-12);
    s.require("public round-trip restores both senses",
              std::abs(restored[0] - 10000.0) < 1e-12 && std::abs(restored[1] - 8.5) < 1e-12);
    s.require("label formats name and unit", reg[0].label() == "Total Cost (JPY)");

    bool rejected_dup = false;
    try {
      reg.add({"cost", "Duplicate", "", ObjectiveSense::minimize});
    } catch (const std::invalid_argument&) {
      rejected_dup = true;
    }
    s.require("duplicate objective key is refused", rejected_dup);
  }

  // 2. Pareto dominance and non-dominated filtering (exact and eps-tolerant).
  {
    const std::vector<CostVector> pts = {
        {1.0, 5.0},   // 0: Pareto
        {2.0, 2.0},   // 1: Pareto (knee)
        {5.0, 1.0},   // 2: Pareto
        {2.5, 3.0},   // 3: dominated by 1
        {1.0, 5.0 + 1e-12},  // 4: equal within eps=1e-9 to 0 (neither strictly dominates)
    };
    s.require("strict dominance holds for (2,2) < (2.5,3)", dominates(pts[1], pts[3]));
    s.require("reverse dominance is false", !dominates(pts[3], pts[1]));
    s.require("within-epsilon tie is not strict dominance", !dominates(pts[0], pts[4], 1e-9));
    s.require("exact zero-epsilon delegates to heuresis and detects 1e-12 gap", dominates(pts[0], pts[4], 0.0));

    const auto nd_exact = non_dominated_indices(pts, 0.0);
    s.require("exact non-dominated front has 3 points {0, 1, 2}",
              nd_exact.size() == 3 && nd_exact[0] == 0 && nd_exact[1] == 1 && nd_exact[2] == 2);

    const std::vector<CostVector> front = {pts[0], pts[1], pts[2]};
    s.require("front is a valid Pareto antichain", is_pareto_antichain(front));
    s.require("unfiltered set is not an antichain", !is_pareto_antichain(pts));

    const auto dists = utopia_distances(front);
    s.require("knee is the balanced interior point (index 1)", select_knee_index(front) == 1);
    s.check("utopia distance at symmetric knee (0.25, 0.25)", std::abs(dists[1] - std::sqrt(0.125)), 1e-12);

    const auto ext = select_extreme_indices(front);
    s.require("extremes pick dim 0 -> index 0 and dim 1 -> index 2", ext.size() == 2 && ext[0] == 0 && ext[1] == 2);
  }

  // 3. Degenerate zero-span dimension handling in ParetoFront.
  {
    ParetoFront<std::string> pf;
    pf.objectives = {{"x", "X", "", ObjectiveSense::minimize}, {"const", "Const", "", ObjectiveSense::minimize}};
    pf.solutions = {
        {"a", {1.0, 7.0}, {1.0, 7.0}},
        {"b", {3.0, 7.0}, {3.0, 7.0}},
    };
    const auto d = pf.utopia_distances();
    s.require("zero-span axis produces finite utopia distances", std::isfinite(d[0]) && std::isfinite(d[1]));
    s.require("minimum along non-degenerate axis has zero utopia distance", std::abs(d[0]) < 1e-12 && pf.knee_index() == 0);
  }

  return s.done();
}
