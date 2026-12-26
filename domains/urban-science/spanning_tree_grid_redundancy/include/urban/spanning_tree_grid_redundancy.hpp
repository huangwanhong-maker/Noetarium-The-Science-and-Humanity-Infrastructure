#pragma once

#include <ploke/laplacian_kirchhoff_spanning.hpp>

namespace urban::spanning_tree_grid_redundancy {

struct GridRedundancyParams {
  double main_chord_conductance{1.0};
  double cross_chord_conductance{1.0};
};

struct GridRedundancyReport {
  ploke::laplacian_kirchhoff_spanning::KirchhoffTreeResult kirchhoff;
  double weighted_spanning_trees{0.0};
  double redundancy_over_ring{0.0}; // tau(G) / tau(C4) = (1+w)(1+c)
  double chord_criticality{0.0};    // p_w = w / (1+w)
  bool grid_redundancy_certified{false};
};

inline GridRedundancyReport analyze_grid_redundancy(const GridRedundancyParams& p) {
  GridRedundancyReport rep{};
  ploke::laplacian_kirchhoff_spanning::KirchhoffTreeParams kp{};
  kp.chord_w = p.main_chord_conductance;
  kp.cross_c = p.cross_chord_conductance;

  rep.kirchhoff = ploke::laplacian_kirchhoff_spanning::analyze_kirchhoff_trees(kp);
  rep.weighted_spanning_trees = rep.kirchhoff.det_reduced_L;
  rep.redundancy_over_ring = rep.kirchhoff.det_reduced_L / 4.0;
  rep.chord_criticality = rep.kirchhoff.prob_chord_w;
  rep.grid_redundancy_certified = rep.kirchhoff.certified;
  return rep;
}

} // namespace urban::spanning_tree_grid_redundancy
