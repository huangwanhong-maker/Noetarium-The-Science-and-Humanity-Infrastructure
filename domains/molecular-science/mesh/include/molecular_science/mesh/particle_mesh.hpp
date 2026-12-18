// The same bonded, real-space, exception and self terms as mechanics::ForceField.
// Only the reciprocal evaluation changes to a smooth particle mesh.
#pragma once
#include <molecular_science/mechanics/force_field.hpp>
#include <molecular_science/mesh/reciprocal.hpp>

namespace molecular_science::mesh {

class ParticleMesh {
  mechanics::BasicForceField<detail::Reciprocal> field_;

  static mechanics::Nonbonded settings(mechanics::Nonbonded options, const Grid& grid) {
    if (!options.box) throw std::invalid_argument("particle mesh Ewald requires an orthorhombic box");
    if (options.ewald && options.ewald->alpha != grid.alpha)
      throw std::invalid_argument("conflicting mesh and real-space Ewald splitting parameters");
    // The direct mode bounds are unused. The mesh dimensions determine the frequency grid.
    options.ewald = mechanics::Ewald{grid.alpha};
    return options;
  }

 public:
  ParticleMesh(mechanics::Parameters parameters, mechanics::Nonbonded options, Grid grid)
      : field_(std::move(parameters), settings(options, grid), grid) {}

  geometry::Evaluation operator()(std::span<const geometry::Vec3> x) const { return field_(x); }
  mechanics::Breakdown detailed(std::span<const geometry::Vec3> x) const { return field_.detailed(x); }
  std::size_t neighbour_builds() const { return field_.neighbour_builds(); }
};
}  // namespace molecular_science::mesh
