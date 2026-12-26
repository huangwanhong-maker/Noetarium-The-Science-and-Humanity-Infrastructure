#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>
#include <vector>

namespace hermeneia::kidney_exchange_cycles {

// Shapley-Scarf Housing Market & Gale's Top Trading Cycles (TTC) Unique Core Theorem:
// 4 agents {0, 1, 2, 3} with initial endowments h_i = i and strict preferences over {0, 1, 2, 3}.
// Mode 0 (3-cycle + singleton):
//   0: [1, 2, 0, 3], 1: [2, 0, 1, 3], 2: [0, 1, 2, 3], 3: [0, 1, 2, 3]
//   => TTC Round 1 clears 3-cycle (0->1->2->0), Round 2 clears self-loop (3->3) => alloc = (1, 2, 0, 3)!
// Mode 1 (Full 4-cycle):
//   0: [1, 2, 0, 3], 1: [2, 0, 1, 3], 2: [3, 0, 1, 2], 3: [0, 1, 2, 3]
//   => TTC Round 1 clears 4-cycle (0->1->2->3->0) => alloc = (1, 2, 3, 0), all 4 get top choice!
// Exhaustively checks ALL 24 permutations (4!) and ALL 15 nonempty coalitions (2^4 - 1) to certify:
//   1. Exact Core membership (0 blocking coalitions)
//   2. Exact Core uniqueness (unique_core_count == 1 out of 24 allocations! Roth-Postlewaite 1977)
//   3. Exact Pareto efficiency (0 Pareto-dominating allocations)
//   4. Exact Individual Rationality (every agent weakly improves over initial endowment)
struct KidneyTtcAudit {
  int cycle_mode = 0;  // 0 = 3-cycle + singleton, 1 = full 4-cycle

  std::array<int, 4> ttc_allocation{};
  std::array<int, 4> achieved_ranks{};  // 1-indexed rank achieved (1 = top choice)
  int ttc_rounds = 0;                   // 2 in mode 0, 1 in mode 1
  int blocking_coalitions = 0;          // 0 exact
  int total_core_allocations = 0;       // 1 exact (unique Core!)
  int pareto_dominating_count = 0;      // 0 exact
  int welfare_rank_gain = 0;            // sum(endow_rank - achieved_rank) > 0
  bool individually_rational = false;
  bool ttc_unique_core_certified = false;

  std::vector<double> agent_axis;
  std::vector<double> endow_rank_curve;
  std::vector<double> ttc_rank_curve;
};

inline int rank_of(const std::array<int, 4>& pref, int house) noexcept {
  for (int r = 0; r < 4; ++r) {
    if (pref[static_cast<std::size_t>(r)] == house) return r + 1;
  }
  return 4;
}

inline int count_blocking_coalitions(const std::array<std::array<int, 4>, 4>& prefs,
                                     const std::array<int, 4>& alloc) noexcept {
  int blockers = 0;
  for (int mask = 1; mask < 16; ++mask) {
    std::vector<int> S;
    for (int i = 0; i < 4; ++i) {
      if ((mask >> i) & 1) S.push_back(i);
    }
    // Check if there exists a permutation of S's endowments that strictly helps at least one and weakly helps all in S:
    std::vector<int> perm = S;
    std::sort(perm.begin(), perm.end());
    bool blocks = false;
    do {
      bool all_weak = true;
      bool some_strict = false;
      for (std::size_t idx = 0; idx < S.size(); ++idx) {
        const int ag = S[idx];
        const int r_new = rank_of(prefs[static_cast<std::size_t>(ag)], perm[idx]);
        const int r_cur = rank_of(prefs[static_cast<std::size_t>(ag)], alloc[static_cast<std::size_t>(ag)]);
        if (r_new > r_cur) { all_weak = false; break; }
        if (r_new < r_cur) some_strict = true;
      }
      if (all_weak && some_strict) { blocks = true; break; }
    } while (std::next_permutation(perm.begin(), perm.end()));
    if (blocks) ++blockers;
  }
  return blockers;
}

inline KidneyTtcAudit audit_kidney_ttc(int cycle_mode = 0) {
  KidneyTtcAudit rep{};
  rep.cycle_mode = (cycle_mode != 0) ? 1 : 0;

  std::array<std::array<int, 4>, 4> prefs{};
  prefs[0] = {1, 2, 0, 3};
  prefs[1] = {2, 0, 1, 3};
  prefs[2] = (rep.cycle_mode == 0) ? std::array<int, 4>{0, 1, 2, 3}
                                   : std::array<int, 4>{3, 0, 1, 2};
  prefs[3] = {0, 1, 2, 3};

  // Run Gale's Top Trading Cycles algorithm:
  std::array<bool, 4> active{true, true, true, true};
  rep.ttc_rounds = 0;
  while (active[0] || active[1] || active[2] || active[3]) {
    ++rep.ttc_rounds;
    std::array<int, 4> ptr{-1, -1, -1, -1};
    for (int i = 0; i < 4; ++i) {
      if (!active[static_cast<std::size_t>(i)]) continue;
      for (int h : prefs[static_cast<std::size_t>(i)]) {
        if (active[static_cast<std::size_t>(h)]) {
          ptr[static_cast<std::size_t>(i)] = h;
          break;
        }
      }
    }
    // Find and clear all directed cycles in ptr:
    std::array<bool, 4> cleared{false, false, false, false};
    for (int start = 0; start < 4; ++start) {
      if (!active[static_cast<std::size_t>(start)] || cleared[static_cast<std::size_t>(start)]) continue;
      std::array<int, 4> seen{-1, -1, -1, -1};
      std::vector<int> path;
      int cur = start;
      while (cur != -1 && seen[static_cast<std::size_t>(cur)] == -1) {
        seen[static_cast<std::size_t>(cur)] = static_cast<int>(path.size());
        path.push_back(cur);
        cur = ptr[static_cast<std::size_t>(cur)];
      }
      if (cur != -1 && seen[static_cast<std::size_t>(cur)] != -1) {
        for (std::size_t k = static_cast<std::size_t>(seen[static_cast<std::size_t>(cur)]); k < path.size(); ++k) {
          const int node = path[k];
          rep.ttc_allocation[static_cast<std::size_t>(node)] = ptr[static_cast<std::size_t>(node)];
          cleared[static_cast<std::size_t>(node)] = true;
        }
      }
    }
    for (int i = 0; i < 4; ++i) {
      if (cleared[static_cast<std::size_t>(i)]) active[static_cast<std::size_t>(i)] = false;
    }
  }

  rep.blocking_coalitions = count_blocking_coalitions(prefs, rep.ttc_allocation);

  // Exhaustively check all 24 matchings for Core uniqueness and Pareto dominance:
  std::array<int, 4> perm{0, 1, 2, 3};
  rep.total_core_allocations = 0;
  rep.pareto_dominating_count = 0;
  do {
    if (count_blocking_coalitions(prefs, perm) == 0) ++rep.total_core_allocations;
    bool all_weak = true;
    bool some_strict = false;
    for (int i = 0; i < 4; ++i) {
      const std::size_t idx = static_cast<std::size_t>(i);
      const int r_p = rank_of(prefs[idx], perm[idx]);
      const int r_t = rank_of(prefs[idx], rep.ttc_allocation[idx]);
      if (r_p > r_t) { all_weak = false; break; }
      if (r_p < r_t) some_strict = true;
    }
    if (all_weak && some_strict) ++rep.pareto_dominating_count;
  } while (std::next_permutation(perm.begin(), perm.end()));

  rep.individually_rational = true;
  rep.welfare_rank_gain = 0;
  for (int i = 0; i < 4; ++i) {
    const std::size_t idx = static_cast<std::size_t>(i);
    const int r_e = rank_of(prefs[idx], i);
    const int r_t = rank_of(prefs[idx], rep.ttc_allocation[idx]);
    rep.achieved_ranks[idx] = r_t;
    if (r_t > r_e) rep.individually_rational = false;
    rep.welfare_rank_gain += (r_e - r_t);
    rep.agent_axis.push_back(static_cast<double>(i));
    rep.endow_rank_curve.push_back(static_cast<double>(r_e));
    rep.ttc_rank_curve.push_back(static_cast<double>(r_t));
  }
  rep.ttc_unique_core_certified =
      (rep.blocking_coalitions == 0 && rep.total_core_allocations == 1 &&
       rep.pareto_dominating_count == 0 && rep.individually_rational);
  return rep;
}

}  // namespace hermeneia::kidney_exchange_cycles
