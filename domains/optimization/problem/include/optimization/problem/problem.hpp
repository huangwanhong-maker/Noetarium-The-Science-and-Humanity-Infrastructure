// Core multi-objective optimization problem and Pareto frontier containers.
//
// Forms the top-level abstraction of the `optimization` domain. Subdomains such as `event_scheduling`
// refine this contract with structured decision spaces, transition semantics, and exact or heuristic solvers.

#pragma once

#include <optimization/problem/objective.hpp>
#include <optimization/problem/pareto.hpp>

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace optimization::problem {

template <typename Decision>
struct OptimizationSolution {
  Decision decision;
  CostVector internal_costs;  // All objectives oriented as minimization
  CostVector public_costs;    // Values restored to each ObjectiveSpec's declared sense
};

template <typename Decision>
struct ParetoFront {
  std::vector<ObjectiveSpec> objectives;
  std::vector<OptimizationSolution<Decision>> solutions;

  bool empty() const noexcept { return solutions.empty(); }
  std::size_t size() const noexcept { return solutions.size(); }

  std::vector<CostVector> internal_matrix() const {
    std::vector<CostVector> mat;
    mat.reserve(solutions.size());
    for (const auto& s : solutions) mat.push_back(s.internal_costs);
    return mat;
  }

  std::vector<double> utopia_distances() const {
    return optimization::problem::utopia_distances(internal_matrix());
  }

  std::size_t knee_index() const {
    return optimization::problem::select_knee_index(internal_matrix());
  }

  std::vector<std::size_t> extreme_indices() const {
    return optimization::problem::select_extreme_indices(internal_matrix());
  }

  bool is_valid_antichain(double eps = 1e-9) const {
    return optimization::problem::is_pareto_antichain(internal_matrix(), eps);
  }
};

// Base descriptor shared by structured multi-objective optimization problems.
class MultiObjectiveProblem {
 public:
  explicit MultiObjectiveProblem(std::string name) : name_(std::move(name)) {}
  virtual ~MultiObjectiveProblem() = default;

  const std::string& name() const noexcept { return name_; }
  const ObjectiveRegistry& objectives() const noexcept { return objectives_; }

  std::vector<std::pair<std::string, double>> format_public_costs(const CostVector& internal_costs) const {
    const auto pub = objectives_.to_public(internal_costs);
    std::vector<std::pair<std::string, double>> out;
    out.reserve(pub.size());
    for (std::size_t i = 0; i < pub.size(); ++i) {
      out.emplace_back(objectives_[i].label(), pub[i]);
    }
    return out;
  }

 protected:
  void register_objective(ObjectiveSpec spec) { objectives_.add(std::move(spec)); }

  std::string name_;
  ObjectiveRegistry objectives_;
};

}  // namespace optimization::problem
