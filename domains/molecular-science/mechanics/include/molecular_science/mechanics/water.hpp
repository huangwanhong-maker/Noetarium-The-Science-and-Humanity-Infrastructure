// O, H, H triplets with the parameters of OpenMM's tip3p.xml.
// Flexible O-H and H-O-H terms. A rigid water simulation requires separate constraints.
#pragma once
#include <molecular_science/mechanics/force_field.hpp>
#include <limits>

namespace molecular_science::mechanics {

inline Parameters flexible_tip3p(std::size_t count) {
  if (!count || count > std::numeric_limits<std::size_t>::max() / 3)
    throw std::invalid_argument("expected a representable positive water count");
  Parameters p;
  p.particles.reserve(3 * count);
  p.bonds.reserve(2 * count);
  p.angles.reserve(count);
  for (std::size_t n = 0; n < count; ++n) {
    const std::size_t i = 3 * n;
    p.particles.push_back({-.834, .31507524065751241, .635968});
    p.particles.push_back({.417, 0, 0});
    p.particles.push_back({.417, 0, 0});
    p.bonds.push_back({i, i + 1, .09572, 462750.4});
    p.bonds.push_back({i, i + 2, .09572, 462750.4});
    p.angles.push_back({i + 1, i, i + 2, 1.82421813418, 836.8});
  }
  return p;
}

}  // namespace molecular_science::mechanics
