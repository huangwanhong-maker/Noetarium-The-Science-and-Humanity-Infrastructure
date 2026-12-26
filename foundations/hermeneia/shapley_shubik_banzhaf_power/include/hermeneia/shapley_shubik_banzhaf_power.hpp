#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>
#include <vector>

namespace hermeneia::shapley_shubik_banzhaf_power {

// Exact Exhaustive Enumerative Shapley-Shubik (24 permutations) & Banzhaf (16 coalitions) Power Indices
// for 4-Member Weighted Voting Councils [q; w0, w1, w2, w3]:
// Canonical EEC-Analog Dummy-Player Game [6; 4, 2, 2, 1] (total weight = 9):
//   - Nominal vote shares: (4/9, 2/9, 2/9, 1/9)
//   - Exact Shapley-Shubik power: (2/3, 1/6, 1/6, 0)  [sum = 1, player 3 is exact DUMMY!]
//   - Exact Banzhaf power:        (3/5, 1/5, 1/5, 0)  [sum = 1, exact 1/15 divergence from Shapley-Shubik!]
//   - Player 0 holds exact VETO POWER (no winning coalition excludes player 0).
struct VotingPowerAudit {
  int quota_q = 6;
  std::array<int, 4> weights{4, 2, 2, 1};

  std::array<double, 4> nominal_shares{};
  std::array<double, 4> shapley_shubik{};
  std::array<double, 4> banzhaf{};
  std::array<int, 4> banzhaf_swings{};

  double shapley_sum_err = 0.0;
  double banzhaf_sum_err = 0.0;
  double ss_vs_banzhaf_l1_gap = 0.0;  // |2/3 - 3/5| + 2*|1/6 - 1/5| = 1/15 + 2/30 = 2/15
  double top_player_ss_banzhaf_diff = 0.0;  // 2/3 - 3/5 = 1/15
  bool dummy_player_detected = false;
  bool top_player_has_veto = false;

  std::vector<double> quota_sweep;
  std::vector<double> p0_ss_sweep;
  std::vector<double> p0_bz_sweep;
};

inline std::pair<std::array<double, 4>, std::array<double, 4>>
compute_exact_4player_indices(int q, const std::array<int, 4>& w, std::array<int, 4>& swings_out, bool& p0_veto) {
  // 1. Exact Shapley-Shubik over all 4! = 24 permutations
  std::array<int, 4> perm{0, 1, 2, 3};
  std::array<int, 4> pivots{0, 0, 0, 0};
  do {
    int acc = 0;
    for (int idx : perm) {
      const int next = acc + w[static_cast<std::size_t>(idx)];
      if (acc < q && next >= q) {
        pivots[static_cast<std::size_t>(idx)] += 1;
        break;
      }
      acc = next;
    }
  } while (std::next_permutation(perm.begin(), perm.end()));

  std::array<double, 4> ss{};
  for (std::size_t i = 0; i < 4; ++i) ss[i] = static_cast<double>(pivots[i]) / 24.0;

  // 2. Exact Banzhaf over all 2^4 = 16 coalitions + check Player 0 veto
  swings_out = {0, 0, 0, 0};
  p0_veto = true;
  int total_swings = 0;
  for (int mask = 0; mask < 16; ++mask) {
    int sum = 0;
    for (int i = 0; i < 4; ++i)
      if ((mask >> i) & 1) sum += w[static_cast<std::size_t>(i)];
    if (sum >= q && ((mask & 1) == 0)) p0_veto = false;
    if (sum >= q) {
      for (int i = 0; i < 4; ++i) {
        if (((mask >> i) & 1) && (sum - w[static_cast<std::size_t>(i)] < q)) {
          swings_out[static_cast<std::size_t>(i)] += 1;
          ++total_swings;
        }
      }
    }
  }
  std::array<double, 4> bz{0.0, 0.0, 0.0, 0.0};
  if (total_swings > 0) {
    for (std::size_t i = 0; i < 4; ++i)
      bz[i] = static_cast<double>(swings_out[i]) / static_cast<double>(total_swings);
  }
  return {ss, bz};
}

inline VotingPowerAudit audit_weighted_voting_power(int quota_q = 6,
                                                    int w0 = 4,
                                                    int w1 = 2,
                                                    int w2 = 2,
                                                    int w3 = 1) {
  VotingPowerAudit rep{};
  rep.weights = {std::clamp(w0, 1, 10), std::clamp(w1, 1, 10), std::clamp(w2, 1, 10), std::clamp(w3, 1, 10)};
  const int w_tot = rep.weights[0] + rep.weights[1] + rep.weights[2] + rep.weights[3];
  rep.quota_q = std::clamp(quota_q, (w_tot / 2) + 1, w_tot);

  for (std::size_t i = 0; i < 4; ++i)
    rep.nominal_shares[i] = static_cast<double>(rep.weights[i]) / static_cast<double>(w_tot);

  const auto [ss, bz] = compute_exact_4player_indices(rep.quota_q, rep.weights, rep.banzhaf_swings, rep.top_player_has_veto);
  rep.shapley_shubik = ss;
  rep.banzhaf = bz;

  double ss_s = 0.0, bz_s = 0.0, l1 = 0.0;
  for (std::size_t i = 0; i < 4; ++i) {
    ss_s += ss[i];
    bz_s += bz[i];
    l1 += std::abs(ss[i] - bz[i]);
  }
  rep.shapley_sum_err = std::abs(ss_s - 1.0);
  rep.banzhaf_sum_err = std::abs(bz_s - 1.0);
  rep.ss_vs_banzhaf_l1_gap = l1;
  rep.top_player_ss_banzhaf_diff = ss[0] - bz[0];
  rep.dummy_player_detected = (ss[3] == 0.0 && bz[3] == 0.0 && rep.weights[3] > 0);

  for (int q = (w_tot / 2) + 1; q <= w_tot; ++q) {
    std::array<int, 4> tmp_sw{};
    bool tmp_v = false;
    const auto [sq, bq] = compute_exact_4player_indices(q, rep.weights, tmp_sw, tmp_v);
    rep.quota_sweep.push_back(static_cast<double>(q));
    rep.p0_ss_sweep.push_back(sq[0]);
    rep.p0_bz_sweep.push_back(bq[0]);
  }
  return rep;
}

}  // namespace hermeneia::shapley_shubik_banzhaf_power
