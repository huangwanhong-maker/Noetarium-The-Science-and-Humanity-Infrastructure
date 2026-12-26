#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

namespace ploke::graph_cut_maxflow_mincut {

// Exact Edmonds-Karp Max-Flow = Min-Cut strong duality on a 6-node directed evacuation network:
//   Nodes: 0=source(s), 1=NorthHub, 2=SouthHub, 3=NorthExit, 4=SouthExit, 5=sink(t)
//   Directed edge capacities:
//     0->1: cap_src1 (default 10), 0->2: cap_src2 (default 10)
//     1->3: bridge_cb (default 4), 1->4: 2, 2->3: 2, 2->4: 5
//     3->5: 10, 4->5: 10
//   Exact closed-form cut competition:
//     - Middle bridge cut {0,1,2}|{3,4,5} has capacity cb + 9
//     - Saturated north-source cut {0,2}|{1,3,4,5} has capacity cap_src1 + 7 = 17
//     - Source cut {0}|{1,2,3,4,5} has capacity cap_src1 + cap_src2 = 20
//     - Thus max_flow == min_cut == min(cb + 9, cap_src1 + 7, cap_src1 + cap_src2, 20)!
//   Computes genuine Edmonds-Karp BFS augmenting paths, residual reachable cut S,
//   exact flow conservation, complementary slackness, and bridge capacity sweep.

struct MaxFlowParams {
  double bridge_cb{4.0}; // tunable primary bottleneck bridge 1->3
  double cap_src1{10.0}; // upstream North feeder 0->1
  double cap_src2{10.0}; // upstream South feeder 0->2
};

struct MaxFlowResult {
  double bridge_cb{0.0};
  double max_flow{0.0};
  double min_cut_cap{0.0};
  double duality_gap{0.0};          // |max_flow - min_cut_cap|
  double max_conservation_err{0.0}; // max internal node |inflow - outflow|
  double comp_slackness_err{0.0};   // forward saturation + backward zero-flow error across (S,T)
  int augmenting_paths{0};
  int cut_size_S{0};
  std::array<int, 6> in_cut_S{1, 0, 0, 0, 0, 0};
  double analytic_formula{0.0};
  double bridge_shadow_price{0.0};  // d(max_flow)/d(bridge_cb) in {0, 1}
  std::vector<double> cb_sweep;
  std::vector<double> flow_sweep;
  std::vector<double> cut_sweep;
  bool certified{false};
};

namespace detail {

using CapMat = std::array<std::array<double, 6>, 6>;

struct EkOut {
  double flow{0.0};
  double min_cut{0.0};
  double max_cons_err{0.0};
  double comp_err{0.0};
  int paths{0};
  std::array<int, 6> reach{0, 0, 0, 0, 0, 0};
};

inline EkOut run_edmonds_karp(const CapMat& cap) {
  EkOut out{};
  CapMat f{};
  for (int iter = 0; iter < 64; ++iter) {
    std::array<int, 6> parent{-1, -1, -1, -1, -1, -1};
    std::array<int, 6> q{};
    int qh = 0, qt = 0;
    parent[0] = 0;
    q[static_cast<std::size_t>(qt++)] = 0;
    while (qh < qt && parent[5] == -1) {
      const int u = q[static_cast<std::size_t>(qh++)];
      for (int v = 0; v < 6; ++v) {
        const double res = cap[static_cast<std::size_t>(u)][static_cast<std::size_t>(v)] -
                           f[static_cast<std::size_t>(u)][static_cast<std::size_t>(v)];
        if (parent[static_cast<std::size_t>(v)] == -1 && res > 1e-12) {
          parent[static_cast<std::size_t>(v)] = u;
          q[static_cast<std::size_t>(qt++)] = v;
        }
      }
    }
    if (parent[5] == -1) break;
    double aug = std::numeric_limits<double>::infinity();
    for (int v = 5; v != 0; v = parent[static_cast<std::size_t>(v)]) {
      const int u = parent[static_cast<std::size_t>(v)];
      const double res = cap[static_cast<std::size_t>(u)][static_cast<std::size_t>(v)] -
                         f[static_cast<std::size_t>(u)][static_cast<std::size_t>(v)];
      aug = std::min(aug, res);
    }
    for (int v = 5; v != 0; v = parent[static_cast<std::size_t>(v)]) {
      const int u = parent[static_cast<std::size_t>(v)];
      f[static_cast<std::size_t>(u)][static_cast<std::size_t>(v)] += aug;
      f[static_cast<std::size_t>(v)][static_cast<std::size_t>(u)] -= aug;
    }
    out.flow += aug;
    ++out.paths;
  }

  // BFS on final residual graph to identify exact Min-Cut S
  std::array<int, 6> q{};
  int qh = 0, qt = 0;
  out.reach[0] = 1;
  q[static_cast<std::size_t>(qt++)] = 0;
  while (qh < qt) {
    const int u = q[static_cast<std::size_t>(qh++)];
    for (int v = 0; v < 6; ++v) {
      const double res = cap[static_cast<std::size_t>(u)][static_cast<std::size_t>(v)] -
                         f[static_cast<std::size_t>(u)][static_cast<std::size_t>(v)];
      if (!out.reach[static_cast<std::size_t>(v)] && res > 1e-12) {
        out.reach[static_cast<std::size_t>(v)] = 1;
        q[static_cast<std::size_t>(qt++)] = v;
      }
    }
  }

  // Min-cut capacity & complementary slackness across (S, T)
  double cut_cap = 0.0;
  double comp_err = 0.0;
  for (int u = 0; u < 6; ++u) {
    for (int v = 0; v < 6; ++v) {
      const auto ui = static_cast<std::size_t>(u);
      const auto vi = static_cast<std::size_t>(v);
      if (out.reach[ui] && !out.reach[vi]) {
        cut_cap += cap[ui][vi];
        if (cap[ui][vi] > 0.0) {
          comp_err = std::max(comp_err, std::abs(cap[ui][vi] - f[ui][vi]));
        }
        if (cap[vi][ui] > 0.0) {
          comp_err = std::max(comp_err, std::abs(f[vi][ui]));
        }
      }
    }
  }
  out.min_cut = cut_cap;
  out.comp_err = comp_err;

  // Flow conservation at internal nodes {1, 2, 3, 4}
  double cons_err = 0.0;
  for (int u = 1; u <= 4; ++u) {
    double net = 0.0;
    for (int v = 0; v < 6; ++v) {
      net += f[static_cast<std::size_t>(u)][static_cast<std::size_t>(v)];
    }
    cons_err = std::max(cons_err, std::abs(net));
  }
  out.max_cons_err = cons_err;
  return out;
}

inline CapMat build_corridor_graph(double cb, double s1, double s2) noexcept {
  CapMat c{};
  c[0][1] = s1;
  c[0][2] = s2;
  c[1][3] = cb;
  c[1][4] = 2.0;
  c[2][3] = 2.0;
  c[2][4] = 5.0;
  c[3][5] = 10.0;
  c[4][5] = 10.0;
  return c;
}

} // namespace detail

inline MaxFlowResult analyze_maxflow_mincut(const MaxFlowParams& p) {
  MaxFlowResult r{};
  const double cb = std::clamp(p.bridge_cb, 0.0, 14.0);
  const double s1 = std::clamp(p.cap_src1, 2.0, 15.0);
  const double s2 = std::clamp(p.cap_src2, 2.0, 15.0);

  r.bridge_cb = cb;
  const auto ek = detail::run_edmonds_karp(detail::build_corridor_graph(cb, s1, s2));
  r.max_flow = ek.flow;
  r.min_cut_cap = ek.min_cut;
  r.duality_gap = std::abs(ek.flow - ek.min_cut);
  r.max_conservation_err = ek.max_cons_err;
  r.comp_slackness_err = ek.comp_err;
  r.augmenting_paths = ek.paths;
  r.in_cut_S = ek.reach;
  int scnt = 0;
  for (int b : ek.reach) scnt += b;
  r.cut_size_S = scnt;

  // Exact cut competition formula across all minimal s-t cuts on this graph:
  //   {0}: s1+s2
  //   {0,1}: cb+2+s2
  //   {0,2}: s1+7
  //   {0,1,2}: cb+9
  //   {0,1,2,3}: 10+7 = 17
  //   {0,1,2,4}: cb+2+10 = cb+12
  //   {0,1,3}: 10+2+s2
  //   {0,2,4}: s1+2+10
  //   {0,1,2,3,4}: 20
  r.analytic_formula = std::min({
      s1 + s2,
      cb + 2.0 + s2,
      s1 + 7.0,
      cb + 9.0,
      17.0,
      cb + 12.0,
      12.0 + s2,
      s1 + 12.0,
      20.0,
  });

  // Shadow price of bridge 1->3: forward difference with eps = 0.01
  const auto ek_plus = detail::run_edmonds_karp(detail::build_corridor_graph(cb + 0.01, s1, s2));
  r.bridge_shadow_price = (ek_plus.flow - ek.flow) / 0.01;

  // Sweep bridge capacity cb across [0, 12] in 13 integer steps
  r.cb_sweep.reserve(13);
  r.flow_sweep.reserve(13);
  r.cut_sweep.reserve(13);
  for (int i = 0; i <= 12; ++i) {
    const double w = static_cast<double>(i);
    const auto sw = detail::run_edmonds_karp(detail::build_corridor_graph(w, s1, s2));
    r.cb_sweep.push_back(w);
    r.flow_sweep.push_back(sw.flow);
    r.cut_sweep.push_back(sw.min_cut);
  }

  r.certified = (r.duality_gap < 1e-12) &&
                (r.max_conservation_err < 1e-12) &&
                (r.comp_slackness_err < 1e-12) &&
                (std::abs(r.max_flow - r.analytic_formula) < 1e-12) &&
                (r.in_cut_S[0] == 1 && r.in_cut_S[5] == 0);
  return r;
}

} // namespace ploke::graph_cut_maxflow_mincut
