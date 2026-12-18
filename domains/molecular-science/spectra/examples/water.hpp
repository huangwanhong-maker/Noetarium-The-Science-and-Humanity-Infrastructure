#pragma once
#include <molecular_science/mechanics/water.hpp>
#include <molecular_science/spectra/vibrational.hpp>

#include <algorithm>
#include <cmath>

namespace water_example {
using namespace molecular_science;

struct Run {
  spectra::FixedChargeTrajectory record;
  double maximum_relative_energy_error;
};

// Small displacements excite the bend and both stretches. One isolated,
// unconstrained molecule, no bath. The time step is 0.1 fs, stride five.
inline Run simulate() {
  const auto p = mechanics::flexible_tip3p(1);
  const double r = p.bonds[0].length, theta = p.angles[0].radians + .001;
  dynamics::State state{{{0,0,0}, {r+.0001,0,0},
                         {(r+.000035)*std::cos(theta), (r+.000035)*std::sin(theta), 0}},
                        geometry::Positions(3), {15.99943,1.007947,1.007947}};
  std::vector<double> charges;
  for (auto a : p.particles) charges.push_back(a.charge);
  Run result{spectra::FixedChargeTrajectory(charges), 0};
  const mechanics::ForceField field(p);
  const double initial = field(state.x).energy;
  dynamics::verlet(state, field, {.0001}, 5*(16384-1),
                   [&](std::size_t i, const dynamics::State& snapshot, const dynamics::Energy& energy) {
    result.maximum_relative_energy_error =
        std::max(result.maximum_relative_energy_error, std::abs(energy.total()/initial - 1));
    if (i % 5 == 0) result.record.append(snapshot);
  });
  return result;
}
}  // namespace water_example
