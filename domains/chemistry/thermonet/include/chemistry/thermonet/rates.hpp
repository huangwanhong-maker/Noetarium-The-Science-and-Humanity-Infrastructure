// Joint reconciliation of measured forward and reverse rates of elementary
// ideal-gas steps. This layer infers consistent ratios, with no time integration.
#pragma once

#include "reconcile.hpp"

#include <cmath>
#include <cstddef>
#include <numeric>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace chemistry::thermonet {

struct RateReading {
  double rate;      // positive numerical coefficient in mol/m^3 and seconds
  double log_sigma; // private standard uncertainty of its natural logarithm
  Vector log_shared{};
};

struct RatePair {
  Vector stoichiometry; // product coefficients positive
  double temperature;
  RateReading forward, reverse;
};

struct ReconciledPair {
  Estimate log_forward, log_reverse, log_equilibrium;
  double log_rate_covariance;
};

class RateNetwork {
  struct Step {
    Vector thermal;
    double offset;
  };
  std::size_t thermal_size_;
  std::vector<Step> steps_;
  Fit fit_;

  Vector to_joint(std::span<const double> row) const {
    detail::validate(row, thermal_size_);
    Vector v(row.begin(), row.end());
    v.resize(thermal_size_ + steps_.size());
    return v;
  }
  Vector rate_row(std::size_t i, double sign) const {
    auto row = to_joint(steps_.at(i).thermal);
    for (auto& c : row)
      c *= 0.5 * sign;
    row[thermal_size_ + i] = 1;
    return row;
  }

  Fit assemble(const ThermalModel& model, std::span<const RatePair> pairs, std::span<const Observation> other,
               std::span<const Anchor> anchors, double pressure, Options options) {
    if (pairs.empty()) throw std::invalid_argument("thermonet: provide paired rate readings");
    if (pairs.size() > Vector().max_size() - thermal_size_ ||
        pairs.size() > (std::vector<Observation>().max_size() - other.size()) / 2)
      throw std::length_error("thermonet: too many kinetic steps");
    const auto width = thermal_size_ + pairs.size(), height = 2 * pairs.size() + other.size();
    detail::workspace(width, width, options.entry_budget);
    detail::workspace(height, width, options.entry_budget);
    detail::workspace(anchors.size(), width, options.entry_budget);
    for (const auto& pair : pairs) {
      auto row = model.reaction(pair.stoichiometry, Property::log_equilibrium, pair.temperature);
      const double dn = std::accumulate(pair.stoichiometry.begin(), pair.stoichiometry.end(), 0.);
      const double offset = log_equilibrium_from_rates(1, 1, dn, pair.temperature, pressure);
      steps_.push_back({std::move(row), offset});
    }
    std::vector<Observation> observations;
    for (std::size_t i = 0; i < pairs.size(); ++i) {
      auto append = [&](const RateReading& reading, double sign) {
        if (!(reading.rate > 0 && std::isfinite(reading.rate)))
          throw std::invalid_argument("thermonet: measured rates must be positive and finite");
        Instrument meter{rate_row(i, sign), reading.log_sigma, reading.log_shared};
        observations.push_back({std::move(meter), std::log(reading.rate) + 0.5 * sign * steps_[i].offset});
      };
      append(pairs[i].forward, 1);
      append(pairs[i].reverse, -1);
    }
    for (const auto& obs : other) {
      const auto& m = obs.instrument;
      observations.push_back({{to_joint(m.row), m.sigma, m.shared}, obs.value});
    }
    std::vector<Anchor> fixed;
    for (const auto& a : anchors)
      fixed.push_back({to_joint(a.row), a.value});
    return Fit(observations, fixed, options);
  }

public:
  // One free log geometric mean per pair. Thermal data can constrain
  // rate ratios even when the common kinetic scale is unknown.
  RateNetwork(const ThermalModel& model, std::span<const RatePair> pairs, std::span<const Observation> other = {},
              std::span<const Anchor> anchors = {}, double pressure = 100000, Options options = {})
      : thermal_size_(model.parameters()), fit_(assemble(model, pairs, other, anchors, pressure, options)) {}

  const Fit& joint() const { return fit_; }
  Estimate thermal(std::span<const double> row) const { return fit_.estimate(to_joint(row)); }

  ReconciledPair pair(std::size_t i) const {
    const auto& step = steps_.at(i);
    auto f = fit_.estimate(rate_row(i, 1)), r = fit_.estimate(rate_row(i, -1));
    f.value = detail::finite(f.value - 0.5 * step.offset);
    r.value = detail::finite(r.value + 0.5 * step.offset);
    const double c = covariance(f, r);
    return {std::move(f), std::move(r), thermal(step.thermal), c};
  }
};

} // namespace chemistry::thermonet
