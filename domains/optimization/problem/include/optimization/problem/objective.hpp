// Objective specifications and canonical minimization orientation for multi-objective optimization problems.
//
// Every objective dimension declares a stable key, human-readable name, unit, and optimization sense
// (minimize or maximize). Internal solvers operate on canonical minimization vectors where maximized
// objectives are sign-negated; public reporting restores the declared sense.

#pragma once

#include <cmath>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace optimization::problem {

enum class ObjectiveSense {
  minimize,
  maximize,
};

inline std::string_view sense_name(ObjectiveSense s) noexcept {
  return s == ObjectiveSense::minimize ? "min" : "max";
}

struct ObjectiveSpec {
  std::string key;
  std::string name;
  std::string unit;
  ObjectiveSense sense = ObjectiveSense::minimize;

  // Convert a raw objective value into canonical internal minimization space.
  double to_internal(double public_value) const noexcept {
    return sense == ObjectiveSense::minimize ? public_value : -public_value;
  }

  // Convert a canonical internal minimized value back to the objective's public sense.
  double to_public(double internal_value) const noexcept {
    return sense == ObjectiveSense::minimize ? internal_value : -internal_value;
  }

  // Display label with optional unit suffix, e.g. "Monetary Cost (JPY)".
  std::string label() const {
    if (unit.empty()) return name.empty() ? key : name;
    return (name.empty() ? key : name) + " (" + unit + ")";
  }
};

// Ordered registry of unique objective specifications for a multi-objective problem.
class ObjectiveRegistry {
 public:
  void add(ObjectiveSpec spec) {
    if (spec.key.empty()) {
      throw std::invalid_argument("optimization::problem::ObjectiveRegistry: objective key must not be empty");
    }
    if (index_by_key_.contains(spec.key)) {
      throw std::invalid_argument("optimization::problem::ObjectiveRegistry: duplicate objective key '" + spec.key + "'");
    }
    index_by_key_.emplace(spec.key, specs_.size());
    specs_.push_back(std::move(spec));
  }

  std::size_t size() const noexcept { return specs_.size(); }
  bool empty() const noexcept { return specs_.empty(); }
  const std::vector<ObjectiveSpec>& specs() const noexcept { return specs_; }
  const ObjectiveSpec& operator[](std::size_t i) const { return specs_.at(i); }

  bool contains(std::string_view key) const { return index_by_key_.contains(std::string(key)); }

  std::size_t index_of(std::string_view key) const {
    auto it = index_by_key_.find(std::string(key));
    if (it == index_by_key_.end()) {
      throw std::out_of_range("optimization::problem::ObjectiveRegistry: unknown objective key '" + std::string(key) + "'");
    }
    return it->second;
  }

  std::vector<double> to_internal(const std::vector<double>& public_values) const {
    if (public_values.size() != specs_.size()) {
      throw std::invalid_argument("optimization::problem::ObjectiveRegistry: objective vector size mismatch");
    }
    std::vector<double> out(specs_.size());
    for (std::size_t i = 0; i < specs_.size(); ++i) out[i] = specs_[i].to_internal(public_values[i]);
    return out;
  }

  std::vector<double> to_public(const std::vector<double>& internal_values) const {
    if (internal_values.size() != specs_.size()) {
      throw std::invalid_argument("optimization::problem::ObjectiveRegistry: objective vector size mismatch");
    }
    std::vector<double> out(specs_.size());
    for (std::size_t i = 0; i < specs_.size(); ++i) out[i] = specs_[i].to_public(internal_values[i]);
    return out;
  }

 private:
  std::vector<ObjectiveSpec> specs_;
  std::unordered_map<std::string, std::size_t> index_by_key_;
};

}  // namespace optimization::problem
