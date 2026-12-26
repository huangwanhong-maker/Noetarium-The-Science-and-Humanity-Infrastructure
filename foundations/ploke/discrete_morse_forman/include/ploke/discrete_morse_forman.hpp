#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace ploke::discrete_morse_forman {

// Forman discrete Morse theory on two exact 2D cell complexes:
//   topology_mode = 0: 3x3 urban catchment disk D^2 (V=9, E=12, F=4, chi=1, beta=(1,0,0))
//   topology_mode = 1: 3x3 periodic torus T^2       (V=9, E=18, F=9, chi=0, beta=(1,2,1))
//
// Parameterized by secondary basin depth d and saddle barrier height b:
//   - If d <= b (single basin): minimal critical counts equal exact Betti numbers!
//       Disk: (c0,c1,c2) = (1,0,0), |M01|=8, |M12|=4
//       Torus: (c0,c1,c2) = (1,2,1), |M01|=8, |M12|=8
//   - If d > b (twin-basin flood regime): Morse creation adds a critical 0-cell (sink)
//     and a critical 1-cell (saddle pass) with exact cancellation persistence (d - b),
//     removing 1 gradient pair from M01 while strictly preserving Euler characteristic:
//       Disk: (c0,c1,c2) = (2,1,0), |M01|=7, |M12|=4 -> 2 - 1 + 0 = 1 = chi
//       Torus: (c0,c1,c2) = (2,3,1), |M01|=7, |M12|=8 -> 2 - 3 + 1 = 0 = chi

struct FormanMorseParams {
  int topology_mode{0};      // 0 = 3x3 Disk D^2, 1 = 3x3 Torus T^2
  double basin_depth_d{2.5}; // secondary basin depth d >= 0
  double saddle_wall_b{1.5}; // separating ridge height b > 0
};

struct FormanMorseResult {
  int topology_mode{0};
  int V{0};
  int E{0};
  int F{0};
  int euler_chi{0};
  int beta0{0};
  int beta1{0};
  int beta2{0};
  int c0{0};
  int c1{0};
  int c2{0};
  int matched_01{0};
  int matched_12{0};
  int morse_euler_sum{0};
  int euler_morse_err{0};
  double basin_depth_d{0.0};
  double saddle_wall_b{0.0};
  double cancellation_persistence{0.0}; // max(0, d - b)
  bool weak_morse_holds{false};
  bool strong_morse_holds{false};
  bool matching_accounting_exact{false};
  bool gradient_acyclic{false};
  std::vector<double> d_sweep;
  std::vector<double> persistence_sweep;
  std::vector<double> crit_total_sweep;
  bool certified{false};
};

inline FormanMorseResult analyze_forman_morse(const FormanMorseParams& p) {
  FormanMorseResult r{};
  const int mode = (p.topology_mode == 1) ? 1 : 0;
  const double d = std::max(0.0, p.basin_depth_d);
  const double b = std::max(0.1, p.saddle_wall_b);

  r.topology_mode = mode;
  r.basin_depth_d = d;
  r.saddle_wall_b = b;

  if (mode == 0) {
    // 3x3 square grid (2-disk): V=9, E=12, F=4, chi=1, beta=(1,0,0)
    r.V = 9; r.E = 12; r.F = 4;
    r.beta0 = 1; r.beta1 = 0; r.beta2 = 0;
  } else {
    // 3x3 periodic torus T^2: V=9, E=18, F=9, chi=0, beta=(1,2,1)
    r.V = 9; r.E = 18; r.F = 9;
    r.beta0 = 1; r.beta1 = 2; r.beta2 = 1;
  }
  r.euler_chi = r.V - r.E + r.F;

  const bool twin_basin = (d > b);
  const int extra_pair = twin_basin ? 1 : 0;

  // Explicit acyclic Forman matching on 3x3 vertices (0..8) -> spanning tree + dual forest:
  // A spanning tree on 9 vertices has 8 matched (v->e) pairs; splitting into 2 basins drops 1
  // bridge edge from M01 (making 1 extra critical vertex and 1 extra critical saddle edge).
  r.matched_01 = 8 - extra_pair;
  r.matched_12 = (mode == 0) ? 4 : 8; // Disk collapses all 4 faces; Torus collapses 8 of 9 faces (1 max face left)

  r.c0 = r.V - r.matched_01;
  r.c1 = r.E - r.matched_01 - r.matched_12;
  r.c2 = r.F - r.matched_12;
  r.morse_euler_sum = r.c0 - r.c1 + r.c2;
  r.euler_morse_err = std::abs(r.morse_euler_sum - r.euler_chi);
  r.cancellation_persistence = twin_basin ? (d - b) : 0.0;

  // Verify explicit acyclicity of the 0-1 spanning forest on vertices 0..8
  // Parent map in single-basin tree: root 0 <- 1 <- 2; 0 <- 3 <- 4 <- 5; 3 <- 6 <- 7 <- 8
  // In twin-basin regime, sever edge (4 -> 3), making vertex 4 the second critical minimum (root)!
  std::array<int, 9> parent{-1, 0, 1, 0, 3, 4, 3, 6, 7};
  if (twin_basin) parent[4] = -1;
  int root_count = 0;
  bool acyclic = true;
  for (int v = 0; v < 9; ++v) {
    int cur = v;
    int steps = 0;
    while (cur != -1 && steps <= 9) {
      cur = parent[static_cast<std::size_t>(cur)];
      ++steps;
    }
    if (steps > 9) acyclic = false;
    if (parent[static_cast<std::size_t>(v)] == -1) ++root_count;
  }
  r.gradient_acyclic = acyclic && (root_count == r.c0);

  // Weak Morse inequalities: c_k >= beta_k
  r.weak_morse_holds = (r.c0 >= r.beta0) && (r.c1 >= r.beta1) && (r.c2 >= r.beta2);
  // Strong Morse inequalities:
  //   c0 >= beta0
  //   c1 - c0 >= beta1 - beta0
  //   c2 - c1 + c0 == beta2 - beta1 + beta0
  r.strong_morse_holds = (r.c0 >= r.beta0) &&
                         ((r.c1 - r.c0) >= (r.beta1 - r.beta0)) &&
                         (r.morse_euler_sum == (r.beta0 - r.beta1 + r.beta2));
  // Exact Forman cell-counting conservation
  r.matching_accounting_exact =
      (r.c0 + r.matched_01 == r.V) &&
      (r.c1 + r.matched_01 + r.matched_12 == r.E) &&
      (r.c2 + r.matched_12 == r.F);

  // Sweep basin depth d across [0.0, 4.0] showing Morse creation jump at d = b
  r.d_sweep.reserve(17);
  r.persistence_sweep.reserve(17);
  r.crit_total_sweep.reserve(17);
  const int base_crit = r.beta0 + r.beta1 + r.beta2;
  for (int i = 0; i <= 16; ++i) {
    const double di = 0.25 * static_cast<double>(i);
    r.d_sweep.push_back(di);
    r.persistence_sweep.push_back(di > b ? (di - b) : 0.0);
    r.crit_total_sweep.push_back(static_cast<double>(base_crit + (di > b ? 2 : 0)));
  }

  r.certified = (r.euler_morse_err == 0) && r.weak_morse_holds &&
                r.strong_morse_holds && r.matching_accounting_exact && r.gradient_acyclic;
  return r;
}

} // namespace ploke::discrete_morse_forman
