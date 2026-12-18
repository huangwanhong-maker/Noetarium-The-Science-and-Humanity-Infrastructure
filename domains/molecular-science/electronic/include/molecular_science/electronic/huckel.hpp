// One equivalent pi orbital for each vertex of a caller-selected conjugated graph.
#pragma once

#include <molecular_science/graphs/molecule.hpp>
#include <calx/linalg/eigen.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

namespace molecular_science::electronic {

struct Huckel {
  double energy;
  std::vector<double> orbital_energies, occupations;
  calx::linalg::Matrix coefficients, density;  // site populations on diagonal, pi bond orders off diagonal
};

inline Huckel huckel(const graphs::Molecule& pi_graph, std::size_t electrons, double alpha = 0, double beta = -1) {
  const auto n = pi_graph.atoms.size();
  if (!n || electrons > 2*n || !std::isfinite(alpha) || !std::isfinite(beta) || beta == 0)
    throw std::invalid_argument("huckel: invalid site count, electron count or energies");
  calx::linalg::Matrix adjacency(n), density(n);
  for (const auto& [i,j,order,aromatic] : pi_graph.bonds) {
    if (i >= n || j >= n || i == j || adjacency(i,j) != 0)
      throw std::invalid_argument("huckel: need a simple graph");
    adjacency(i,j) = adjacency(j,i) = std::copysign(1.0,beta);
  }
  auto [levels,c] = calx::linalg::symmetric_eigen(adjacency);
  std::vector<double> occupation(n);
  double total = 0;
  for (std::size_t i = 0; i < n;) {
    std::size_t j = i+1;
    while (j < n && std::abs(levels[j]-levels[i]) < 1e-12) ++j;
    // An equally populated degenerate group gives populations independent
    // of the solver's choice of eigenvectors inside that subspace.
    const std::size_t filled = std::min(electrons,2*(j-i));
    for (std::size_t k = i; k < j; ++k) {
      occupation[k] = static_cast<double>(filled)/(j-i);
      levels[k] = alpha + std::abs(beta)*levels[k];
      total += occupation[k]*levels[k];
      for (std::size_t a = 0; a < n; ++a)
        for (std::size_t b = 0; b < n; ++b) density(a,b) += occupation[k]*c(a,k)*c(b,k);
    }
    electrons -= filled;
    i = j;
  }
  return {total,std::move(levels),std::move(occupation),std::move(c),std::move(density)};
}

}  // namespace molecular_science::electronic
