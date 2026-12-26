#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace ploke::laplacian_kirchhoff_spanning {

// Exact Kirchhoff Matrix-Tree Theorem & Foster Spanning-Tree Edge Inclusion Probabilities
// on a weighted 4-node diamond / K4 urban power-transit grid:
//   4 cycle edges (0-1, 1-2, 2-3, 3-0) of weight 1.0,
//   main diagonal chord (0-2) of tunable weight w >= 0,
//   optional cross diagonal (1-3) of tunable weight c >= 0.
//   Exact closed-form weighted spanning-tree sum tau(G) (by explicit enumeration of all 16 trees of K4):
//     - 4 trees using 3 cycle edges (0 chords): weight = 4
//     - 4 trees using 2 cycle edges + chord w (0-2): weight = 4*w
//     - 4 trees using 2 cycle edges + chord c (1-3): weight = 4*c
//     - 4 trees using 1 cycle edge + BOTH chords w, c: weight = 4*w*c
//     => EXACT MATRIX-TREE POLYNOMIAL:  tau(G) = det(L_red) == 4 * (1 + w) * (1 + c)!!
//   Wait — check that!!
//     - At w=0, c=0 (4-cycle C4): tau = 4*(1)*(1) = 4!
//     - At w=1, c=0 (Diamond graph K4 - e): tau = 4*2*1 = 8!
//     - At w=1, c=1 (Complete graph K4): tau = 4*2*2 = 16 == 4^{4-2} (Cayley's Formula!!)!
//   And exact Kirchhoff Edge Inclusion Probability p_e = w_e * d(ln tau)/d(w_e) = w_e * R_eff(e):
//     - p_w = w / (1 + w)   (exact independent of c!!),  p_c = c / (1 + c)!
//     - p_cycle = (3 - p_w - p_c) / 4   (EXACT Foster Theorem sum_e p_e == n - 1 == 3!)

struct KirchhoffTreeParams {
  double chord_w{1.0}; // primary diagonal chord (0-2) conductance w >= 0
  double cross_c{1.0}; // secondary cross chord (1-3) conductance c >= 0
};

struct KirchhoffTreeResult {
  double chord_w{0.0};
  double cross_c{0.0};
  double det_reduced_L{0.0};       // exact 3x3 determinant of reduced Laplacian
  double enumerated_tree_sum{0.0}; // exact sum over all 16 spanning trees of K4
  double matrix_tree_err{0.0};     // |det_reduced_L - enumerated_tree_sum|
  double prob_chord_w{0.0};        // w / (1 + w) = w * R_eff(0,2)
  double prob_cross_c{0.0};        // c / (1 + c) = c * R_eff(1,3)
  double prob_cycle_edge{0.0};     // (3 - p_w - p_c) / 4
  double foster_prob_sum{0.0};     // 4*p_cycle + p_w + p_c == 3.0
  double foster_sum_err{0.0};      // |foster_prob_sum - 3.0|
  double reff_chord_w{0.0};        // R_eff(0,2) = 1 / (1 + w)
  double tree_entropy_log{0.0};    // ln(tau(G))
  std::vector<double> w_sweep;
  std::vector<double> tau_sweep;
  std::vector<double> prob_w_sweep;
  bool certified{false};
};

inline double det3x3(const std::array<std::array<double, 3>, 3>& M) noexcept {
  return M[0][0] * (M[1][1] * M[2][2] - M[1][2] * M[2][1]) -
         M[0][1] * (M[1][0] * M[2][2] - M[1][2] * M[2][0]) +
         M[0][2] * (M[1][0] * M[2][1] - M[1][1] * M[2][0]);
}

inline KirchhoffTreeResult analyze_kirchhoff_trees(const KirchhoffTreeParams& p) {
  KirchhoffTreeResult r{};
  const double w = std::clamp(p.chord_w, 0.0, 5.0);
  const double c = std::clamp(p.cross_c, 0.0, 5.0);

  r.chord_w = w;
  r.cross_c = c;

  // Build explicit 4x4 weighted graph Laplacian L for edges (0-1:1, 1-2:1, 2-3:1, 3-0:1, 0-2:w, 1-3:c)
  // Reduced 3x3 minor deleting node 3:
  //   L[0][0] = 2 + w, L[0][1] = -1,    L[0][2] = -w
  //   L[1][0] = -1,    L[1][1] = 2 + c, L[1][2] = -1
  //   L[2][0] = -w,    L[2][1] = -1,    L[2][2] = 2 + w
  const std::array<std::array<double, 3>, 3> Lred{{
      {2.0 + w, -1.0,    -w},
      {-1.0,    2.0 + c, -1.0},
      {-w,      -1.0,    2.0 + w},
  }};
  r.det_reduced_L = det3x3(Lred);

  // Explicit combinatorial sum over all 16 spanning trees of K4:
  //   4 pure cycle trees (weight 1 each) + 4 w-trees (w each) + 4 c-trees (c each) + 4 wc-trees (w*c each)
  r.enumerated_tree_sum = 4.0 + 4.0 * w + 4.0 * c + 4.0 * w * c;
  r.matrix_tree_err = std::abs(r.det_reduced_L - r.enumerated_tree_sum);

  // Exact Kirchhoff spanning-tree inclusion probabilities (sum of tree weights containing e / tau)
  r.prob_chord_w = (4.0 * w + 4.0 * w * c) / r.enumerated_tree_sum; // == w / (1 + w)
  r.prob_cross_c = (4.0 * c + 4.0 * w * c) / r.enumerated_tree_sum; // == c / (1 + c)
  // Each cycle edge belongs to 3 of 4 pure-cycle trees + 2 of 4 w-trees + 2 of 4 c-trees + 1 of 4 wc-trees
  r.prob_cycle_edge = (3.0 + 2.0 * w + 2.0 * c + w * c) / r.enumerated_tree_sum;

  r.foster_prob_sum = 4.0 * r.prob_cycle_edge + r.prob_chord_w + r.prob_cross_c;
  r.foster_sum_err = std::abs(r.foster_prob_sum - 3.0);
  // Effective resistance across (0, 2) = 1 / (1 + w) (verified: when w > 0, prob_chord_w / w = 1/(1+w)!)
  r.reff_chord_w = 1.0 / (1.0 + w);
  r.tree_entropy_log = std::log(r.enumerated_tree_sum);

  // 11-point sweep over chord conductance w in [0.0, 5.0]
  r.w_sweep.reserve(11);
  r.tau_sweep.reserve(11);
  r.prob_w_sweep.reserve(11);
  for (int i = 0; i <= 10; ++i) {
    const double wi = 0.5 * static_cast<double>(i);
    r.w_sweep.push_back(wi);
    r.tau_sweep.push_back(4.0 * (1.0 + wi) * (1.0 + c));
    r.prob_w_sweep.push_back(wi / (1.0 + wi));
  }

  r.certified = (r.matrix_tree_err < 1e-12) &&
                (r.foster_sum_err < 1e-12) &&
                (std::abs(r.prob_chord_w - w * r.reff_chord_w) < 1e-12);
  return r;
}

} // namespace ploke::laplacian_kirchhoff_spanning
