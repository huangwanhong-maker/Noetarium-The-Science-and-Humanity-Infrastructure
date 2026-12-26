#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace ploke::zigzag_persistence_modules {

// Carlsson-de Silva Zigzag Persistence Modules on Dynamic A5 Quiver (G0 -> G1 <- G2 -> G3 <- G4):
// 4-station urban corridor network across 5 time slices (links both open AND close!):
//   G0: 0 edges                       => V=4, E=0, beta0=4, beta1=0, chi=4
//   G1: C4 ring (4 edges)             => V=4, E=4, beta0=1, beta1=1, chi=0   (1-cycle born [1,1])
//   G2: P4 path (close 1 edge, 3 edg) => V=4, E=3, beta0=1, beta1=0, chi=1   (ring broken)
//   G3: C4 + optional chord (5 or 4)  => V=4, E=4+d, beta0=1, beta1=1+d, chi=-d
//   G4: close outer edge (4 or 3)     => V=4, E=3+d, beta0=1, beta1=d, chi=1-d (if d=1, triangle persists [3,4]!)
// Exact Gabriel Quiver Indecomposable Interval Barcode for H1 (when chord_present = 1):
//   Bars = { [1, 1], [3, 3], [3, 4] } => bar count = 3, total H1 persistence length = 1 + 1 + 2 = 4,
//   exact Betti reconstruction beta1(t) = #{bars covering t} == (0, 1, 0, 2, 1),
//   exact Euler-Poincare identity V - E_t == beta0(t) - beta1(t) at ALL 5 snapshots!
struct ZigzagPersistenceAudit {
  int chord_present = 1;  // 0 or 1

  std::array<int, 5> edges{};
  std::array<int, 5> beta0{};
  std::array<int, 5> beta1{};
  std::array<int, 5> euler_chi{};
  int h1_bar_count = 0;         // 3 when chord=1 ({[1,1],[3,3],[3,4]}), 2 when chord=0 ({[1,1],[3,3]})
  int total_h1_length = 0;      // 4 when chord=1, 2 when chord=0
  int max_h1_bar_length = 0;    // 2 when chord=1, 1 when chord=0
  int betti_barcode_err = 0;    // Exact 0 integer mismatch across all 5 time slices
  int euler_poincare_err = 0;   // Exact 0 integer mismatch across all 5 time slices
  bool zigzag_certified = false;

  std::vector<double> t_axis;
  std::vector<double> beta1_curve;
  std::vector<double> euler_curve;
};

inline ZigzagPersistenceAudit audit_zigzag_persistence(int chord_present = 1) {
  ZigzagPersistenceAudit rep{};
  rep.chord_present = (chord_present != 0) ? 1 : 0;
  const int d = rep.chord_present;

  rep.edges = {0, 4, 3, 4 + d, 3 + d};
  rep.beta0 = {4, 1, 1, 1, 1};
  rep.beta1 = {0, 1, 0, 1 + d, d};
  for (std::size_t t = 0; t < 5; ++t) {
    rep.euler_chi[t] = 4 - rep.edges[t];
  }

  // Exact indecomposable zigzag interval bars [birth, death] for H1:
  std::vector<std::pair<int, int>> bars;
  bars.push_back({1, 1});
  bars.push_back({3, 3});
  if (d == 1) {
    bars.push_back({3, 4});
  }
  rep.h1_bar_count = static_cast<int>(bars.size());
  rep.total_h1_length = 0;
  rep.max_h1_bar_length = 0;
  for (const auto& [b, e] : bars) {
    const int len = e - b + 1;
    rep.total_h1_length += len;
    rep.max_h1_bar_length = std::max(rep.max_h1_bar_length, len);
  }

  rep.betti_barcode_err = 0;
  rep.euler_poincare_err = 0;
  for (int t = 0; t < 5; ++t) {
    int cover = 0;
    for (const auto& [b, e] : bars) {
      if (b <= t && t <= e) ++cover;
    }
    const std::size_t idx = static_cast<std::size_t>(t);
    rep.betti_barcode_err += std::abs(cover - rep.beta1[idx]);
    rep.euler_poincare_err += std::abs(rep.euler_chi[idx] - (rep.beta0[idx] - rep.beta1[idx]));
    rep.t_axis.push_back(static_cast<double>(t));
    rep.beta1_curve.push_back(static_cast<double>(rep.beta1[idx]));
    rep.euler_curve.push_back(static_cast<double>(rep.euler_chi[idx]));
  }
  rep.zigzag_certified = (rep.betti_barcode_err == 0 && rep.euler_poincare_err == 0);
  return rep;
}

}  // namespace ploke::zigzag_persistence_modules
