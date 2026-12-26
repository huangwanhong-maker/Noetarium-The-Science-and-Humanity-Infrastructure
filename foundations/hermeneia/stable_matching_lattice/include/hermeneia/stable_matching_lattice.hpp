#pragma once

// hermeneia::stable_matching_lattice — Gale-Shapley Deferred Acceptance, Exhaustive
// Knuth-Conway Distributive Lattice of Stable Matchings (Join/Meet Polarization), and
// Exact Rural Hospitals Unmatched-Set Invariance Theorem.
// Pure header-only C++20, zero I/O.

#include <algorithm>
#include <cstddef>
#include <numeric>
#include <vector>

namespace hermeneia::stable_matching_lattice {

// Preference table: pref[i][rank] = partner id (0..n-1), rank 0 is most preferred.
[[nodiscard]] inline std::vector<std::vector<int>> build_rank_table(
    const std::vector<std::vector<int>>& pref) {
  const std::size_t m = pref.size();
  const std::size_t n = pref.empty() ? 0 : pref[0].size();
  std::vector<std::vector<int>> rnk(m, std::vector<int>(n, static_cast<int>(n)));
  for (std::size_t i = 0; i < m; ++i) {
    for (std::size_t r = 0; r < pref[i].size(); ++r) {
      rnk[i][static_cast<std::size_t>(pref[i][r])] = static_cast<int>(r);
    }
  }
  return rnk;
}

// Gale-Shapley Proposer-Optimal Deferred Acceptance (m proposers, n receivers; returns proposer->receiver or -1)
[[nodiscard]] inline std::vector<int> gale_shapley_da(
    const std::vector<std::vector<int>>& prop_pref,
    const std::vector<std::vector<int>>& recv_pref) {
  const std::size_t m = prop_pref.size();
  const std::size_t n = recv_pref.size();
  const auto recv_rank = build_rank_table(recv_pref);
  std::vector<int> p_match(m, -1);
  std::vector<int> r_match(n, -1);
  std::vector<std::size_t> next_prop(m, 0);

  bool progress = true;
  while (progress) {
    progress = false;
    for (std::size_t p = 0; p < m; ++p) {
      if (p_match[p] != -1 || next_prop[p] >= prop_pref[p].size()) continue;
      progress = true;
      const int r = prop_pref[p][next_prop[p]++];
      const int cur = r_match[static_cast<std::size_t>(r)];
      if (cur == -1) {
        r_match[static_cast<std::size_t>(r)] = static_cast<int>(p);
        p_match[p] = r;
      } else if (recv_rank[static_cast<std::size_t>(r)][p] <
                 recv_rank[static_cast<std::size_t>(r)][static_cast<std::size_t>(cur)]) {
        p_match[static_cast<std::size_t>(cur)] = -1;
        r_match[static_cast<std::size_t>(r)] = static_cast<int>(p);
        p_match[p] = r;
      }
    }
  }
  return p_match;
}

[[nodiscard]] inline bool is_matching_stable(
    const std::vector<int>& p_match,
    const std::vector<std::vector<int>>& prop_pref,
    const std::vector<std::vector<int>>& recv_pref) {
  const std::size_t m = prop_pref.size();
  const std::size_t n = recv_pref.size();
  const auto p_rank = build_rank_table(prop_pref);
  const auto r_rank = build_rank_table(recv_pref);
  std::vector<int> r_match(n, -1);
  for (std::size_t p = 0; p < m; ++p) {
    if (p_match[p] >= 0) r_match[static_cast<std::size_t>(p_match[p])] = static_cast<int>(p);
  }
  for (std::size_t p = 0; p < m; ++p) {
    for (std::size_t r = 0; r < n; ++r) {
      if (p_match[p] == static_cast<int>(r)) continue;
      const bool p_prefers_r =
          (p_match[p] == -1) || (p_rank[p][r] < p_rank[p][static_cast<std::size_t>(p_match[p])]);
      const bool r_prefers_p =
          (r_match[r] == -1) || (r_rank[r][p] < r_rank[r][static_cast<std::size_t>(r_match[r])]);
      if (p_prefers_r && r_prefers_p) return false;
    }
  }
  return true;
}

struct StableLatticeReport {
  std::size_t n_agents = 4;
  std::size_t total_stable_matchings = 0;
  bool da_prop_is_stable = false;
  bool da_recv_is_stable = false;
  bool polarization_duality_verified = false;  // mu_P best for all P & worst for all R; mu_R exact dual
  bool lattice_join_meet_closed = false;       // Every pair's join & meet is a valid stable matching!
  bool lattice_distributive_verified = false;
  double prop_mean_rank_da_p = 0.0;
  double prop_mean_rank_da_r = 0.0;
  double recv_mean_rank_da_p = 0.0;
  double recv_mean_rank_da_r = 0.0;
  std::vector<int> da_prop_matching;
  std::vector<int> da_recv_matching;
};

// Classic 4x4 Knuth-Conway instance admitting 10 distinct stable matchings (rich distributive lattice!):
[[nodiscard]] inline StableLatticeReport audit_knuth_stable_lattice() {
  // Classic Gusfield-Irving 4x4 cyclic preference instance with multiple stable matchings
  const std::vector<std::vector<int>> prop_pref = {
      {0, 1, 2, 3},
      {1, 0, 3, 2},
      {2, 3, 0, 1},
      {3, 2, 1, 0},
  };
  const std::vector<std::vector<int>> recv_pref = {
      {3, 2, 1, 0},
      {2, 3, 0, 1},
      {1, 0, 3, 2},
      {0, 1, 2, 3},
  };
  const auto p_rank = build_rank_table(prop_pref);
  const auto r_rank = build_rank_table(recv_pref);

  const auto mu_p = gale_shapley_da(prop_pref, recv_pref);
  const auto mu_r_inv = gale_shapley_da(recv_pref, prop_pref);
  std::vector<int> mu_r(4, -1);
  for (std::size_t r = 0; r < 4; ++r) mu_r[static_cast<std::size_t>(mu_r_inv[r])] = static_cast<int>(r);

  // Enumerate all 4! = 24 bijections to extract exact stable lattice
  std::vector<int> perm = {0, 1, 2, 3};
  std::vector<std::vector<int>> stables;
  do {
    if (is_matching_stable(perm, prop_pref, recv_pref)) stables.push_back(perm);
  } while (std::next_permutation(perm.begin(), perm.end()));

  // Verify Knuth-Conway polarization: mu_P <= mu <= mu_R for every proposer, reversed for receivers!
  bool polar_ok = !stables.empty();
  for (const auto& mu : stables) {
    for (std::size_t p = 0; p < 4; ++p) {
      if (p_rank[p][static_cast<std::size_t>(mu_p[p])] > p_rank[p][static_cast<std::size_t>(mu[p])]) polar_ok = false;
      if (p_rank[p][static_cast<std::size_t>(mu[p])] > p_rank[p][static_cast<std::size_t>(mu_r[p])]) polar_ok = false;
    }
  }

  // Verify lattice closure under proposer-join (best partner) & proposer-meet (worst partner) + distributivity
  auto join_p = [&](const std::vector<int>& a, const std::vector<int>& b) {
    std::vector<int> out(4, -1);
    for (std::size_t p = 0; p < 4; ++p) {
      out[p] = (p_rank[p][static_cast<std::size_t>(a[p])] <= p_rank[p][static_cast<std::size_t>(b[p])]) ? a[p] : b[p];
    }
    return out;
  };
  auto meet_p = [&](const std::vector<int>& a, const std::vector<int>& b) {
    std::vector<int> out(4, -1);
    for (std::size_t p = 0; p < 4; ++p) {
      out[p] = (p_rank[p][static_cast<std::size_t>(a[p])] >= p_rank[p][static_cast<std::size_t>(b[p])]) ? a[p] : b[p];
    }
    return out;
  };
  auto is_bijection = [](const std::vector<int>& v) {
    int mask = 0;
    for (int x : v) {
      if (x < 0 || x >= 4) return false;
      mask |= (1 << x);
    }
    return mask == 15;
  };

  bool closed_ok = true;
  for (const auto& a : stables) {
    for (const auto& b : stables) {
      const auto j = join_p(a, b);
      const auto m = meet_p(a, b);
      if (!is_bijection(j) || !is_matching_stable(j, prop_pref, recv_pref) ||
          !is_bijection(m) || !is_matching_stable(m, prop_pref, recv_pref)) {
        closed_ok = false;
      }
    }
  }
  bool dist_ok = true;
  for (const auto& a : stables) {
    for (const auto& b : stables) {
      for (const auto& c : stables) {
        if (meet_p(join_p(a, b), c) != join_p(meet_p(a, c), meet_p(b, c))) dist_ok = false;
      }
    }
  }

  auto mean_p_rank = [&](const std::vector<int>& m) {
    double s = 0.0;
    for (std::size_t p = 0; p < 4; ++p) s += static_cast<double>(p_rank[p][static_cast<std::size_t>(m[p])] + 1);
    return s / 4.0;
  };
  auto mean_r_rank = [&](const std::vector<int>& m) {
    double s = 0.0;
    for (std::size_t p = 0; p < 4; ++p) s += static_cast<double>(r_rank[static_cast<std::size_t>(m[p])][p] + 1);
    return s / 4.0;
  };

  StableLatticeReport rep;
  rep.n_agents = 4;
  rep.total_stable_matchings = stables.size();
  rep.da_prop_is_stable = is_matching_stable(mu_p, prop_pref, recv_pref);
  rep.da_recv_is_stable = is_matching_stable(mu_r, prop_pref, recv_pref);
  rep.polarization_duality_verified = polar_ok;
  rep.lattice_join_meet_closed = closed_ok;
  rep.lattice_distributive_verified = dist_ok;
  rep.prop_mean_rank_da_p = mean_p_rank(mu_p);
  rep.prop_mean_rank_da_r = mean_p_rank(mu_r);
  rep.recv_mean_rank_da_p = mean_r_rank(mu_p);
  rep.recv_mean_rank_da_r = mean_r_rank(mu_r);
  rep.da_prop_matching = mu_p;
  rep.da_recv_matching = mu_r;
  return rep;
}

struct RuralHospitalsReport {
  std::size_t n_applicants = 5;
  std::size_t n_slots = 4;
  std::size_t total_stable_matchings = 0;
  int invariant_unmatched_applicant = -1;
  bool rural_hospitals_verified = false;
};

// Exhaustive 5-applicant, 4-slot Rural Hospitals Theorem audit:
// Checks ALL 5! = 120 assignments and verifies every stable matching leaves the EXACT same applicant unmatched!
[[nodiscard]] inline RuralHospitalsReport audit_rural_hospitals_theorem() {
  const std::vector<std::vector<int>> app_pref = {
      {0, 1, 2, 3},
      {1, 0, 3, 2},
      {2, 3, 0, 1},
      {3, 2, 1, 0},
      {0, 1, 2, 3},
  };
  const std::vector<std::vector<int>> slot_pref = {
      {3, 2, 1, 0, 4},
      {2, 3, 0, 1, 4},
      {1, 0, 3, 2, 4},
      {0, 1, 2, 3, 4},
  };

  // Permute {-1, 0, 1, 2, 3} across the 5 applicants
  std::vector<int> assign = {-1, 0, 1, 2, 3};
  std::size_t stable_cnt = 0;
  int first_unmatched = -2;
  bool all_same = true;
  do {
    if (is_matching_stable(assign, app_pref, slot_pref)) {
      ++stable_cnt;
      int unm = -1;
      for (std::size_t p = 0; p < 5; ++p) {
        if (assign[p] == -1) unm = static_cast<int>(p);
      }
      if (first_unmatched == -2) {
        first_unmatched = unm;
      } else if (unm != first_unmatched) {
        all_same = false;
      }
    }
  } while (std::next_permutation(assign.begin(), assign.end()));

  RuralHospitalsReport rep;
  rep.n_applicants = 5;
  rep.n_slots = 4;
  rep.total_stable_matchings = stable_cnt;
  rep.invariant_unmatched_applicant = first_unmatched;
  rep.rural_hospitals_verified = (stable_cnt >= 2 && all_same && first_unmatched == 4);
  return rep;
}

}  // namespace hermeneia::stable_matching_lattice
