#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <vector>

namespace hermeneia::gale_shapley_deferred_choice {

// Exact 4-student, 3-school assignment comparing:
//   1. Boston Mechanism (Immediate Acceptance) — unstable & strategically manipulable
//   2. Student-Proposing Deferred Acceptance (DA) — stable, student-optimal, strategyproof
//   3. School-Proposing Deferred Acceptance (School-DA) — stable, school-optimal
//
// Two canonical modes:
//   mode = 0 (Abdulkadiroglu-Sonmez 2003):
//     caps = (1, 1, 2)
//     s0: A>B>C, s1: A>B>C, s2: B>A>C, s3: A>B>C
//     A: s2>s1>s0>s3, B: s0>s1>s2>s3, C: s3>s2>s1>s0
//     Boston truth = (C, A, B, C) -> 1 blocking pair (s0, B), manipulable by s0 (+1 rank)
//     Student-DA   = (B, C, A, C) -> 0 blocking pairs, 0 manipulation gain across all 24 misreports!
//   mode = 1 (Knuth-Conway Stable Lattice Polarization):
//     caps = (1, 1, 2)
//     s0: A>B>C, s1: B>A>C, s2: C>A>B, s3: C>B>A
//     A: s1>s0>s2>s3, B: s0>s1>s3>s2, C: s2>s3>s0>s1
//     Student-DA = (A, B, C, C) [ranks 1,1,1,1] vs School-DA = (B, A, C, C) [ranks 2,2,1,1]
//     Certifies exact polarization: every student weakly prefers Student-DA to School-DA,
//     and every school weakly prefers School-DA to Student-DA!

struct SchoolChoiceParams {
  int instance_mode{0}; // 0 = Boston instability/manipulation, 1 = Lattice polarization
};

struct SchoolChoiceResult {
  int instance_mode{0};
  std::array<int, 4> boston_assign{0, 0, 0, 0};
  std::array<int, 4> student_da_assign{0, 0, 0, 0};
  std::array<int, 4> school_da_assign{0, 0, 0, 0};
  std::array<int, 4> boston_ranks{0, 0, 0, 0};
  std::array<int, 4> student_da_ranks{0, 0, 0, 0};
  std::array<int, 4> school_da_ranks{0, 0, 0, 0};
  int boston_blocking_pairs{0};
  int student_da_blocking_pairs{0};
  int school_da_blocking_pairs{0};
  int boston_max_manip_gain{0};     // max rank improvement from unilateral lie under Boston
  int student_da_max_manip_gain{0}; // always 0 (strategyproofness!)
  int da_rounds{0};
  int lattice_student_advantage{0}; // sum(school_da_rank - student_da_rank) >= 0
  int lattice_school_advantage{0};  // sum(student_da_school_rank - school_da_school_rank) >= 0
  bool boston_unstable_or_manip{false};
  bool da_stable_and_strategyproof{false};
  bool lattice_polarization_holds{false};
  std::vector<double> student_axis;
  std::vector<double> boston_rank_curve;
  std::vector<double> da_rank_curve;
  std::vector<double> school_da_rank_curve;
  bool certified{false};
};

namespace detail {

using Prefs = std::array<std::array<int, 3>, 4>;
using Prios = std::array<std::array<int, 4>, 3>;
using Caps  = std::array<int, 3>;

inline int student_rank_of(const std::array<int, 3>& pref, int school) noexcept {
  for (int r = 0; r < 3; ++r) {
    if (pref[static_cast<std::size_t>(r)] == school) return r + 1; // 1 = best
  }
  return 4;
}

inline int school_rank_of(const std::array<int, 4>& prio, int student) noexcept {
  for (int r = 0; r < 4; ++r) {
    if (prio[static_cast<std::size_t>(r)] == student) return r + 1; // 1 = highest priority
  }
  return 5;
}

inline int count_blocking_pairs(const std::array<int, 4>& assign,
                                const Prefs& prefs,
                                const Prios& prios,
                                const Caps& caps) noexcept {
  int blocks = 0;
  for (int s = 0; s < 4; ++s) {
    const int cur_sc = assign[static_cast<std::size_t>(s)];
    const int cur_r = student_rank_of(prefs[static_cast<std::size_t>(s)], cur_sc);
    for (int sc = 0; sc < 3; ++sc) {
      if (student_rank_of(prefs[static_cast<std::size_t>(s)], sc) >= cur_r) continue;
      // Check if sc has empty seat OR holds some student t with lower priority than s
      int count_held = 0;
      bool can_displace = false;
      const int s_pr = school_rank_of(prios[static_cast<std::size_t>(sc)], s);
      for (int t = 0; t < 4; ++t) {
        if (assign[static_cast<std::size_t>(t)] == sc) {
          ++count_held;
          if (s_pr < school_rank_of(prios[static_cast<std::size_t>(sc)], t)) {
            can_displace = true;
          }
        }
      }
      if (count_held < caps[static_cast<std::size_t>(sc)] || can_displace) {
        ++blocks;
      }
    }
  }
  return blocks;
}

inline std::array<int, 4> run_boston(const Prefs& prefs, const Prios& prios, const Caps& caps) {
  std::array<int, 4> assign{-1, -1, -1, -1};
  std::array<int, 3> rem = caps;
  for (int round = 0; round < 3; ++round) {
    std::array<std::vector<int>, 3> apps{};
    for (int s = 0; s < 4; ++s) {
      if (assign[static_cast<std::size_t>(s)] == -1) {
        const int sc = prefs[static_cast<std::size_t>(s)][static_cast<std::size_t>(round)];
        apps[static_cast<std::size_t>(sc)].push_back(s);
      }
    }
    for (int sc = 0; sc < 3; ++sc) {
      auto& vec = apps[static_cast<std::size_t>(sc)];
      std::sort(vec.begin(), vec.end(), [&](int a, int b) {
        return school_rank_of(prios[static_cast<std::size_t>(sc)], a) <
               school_rank_of(prios[static_cast<std::size_t>(sc)], b);
      });
      int take = std::min(static_cast<int>(vec.size()), rem[static_cast<std::size_t>(sc)]);
      for (int i = 0; i < take; ++i) {
        assign[static_cast<std::size_t>(vec[static_cast<std::size_t>(i)])] = sc;
      }
      rem[static_cast<std::size_t>(sc)] -= take;
    }
  }
  return assign;
}

inline std::array<int, 4> run_student_da(const Prefs& prefs,
                                         const Prios& prios,
                                         const Caps& caps,
                                         int& out_rounds) {
  std::array<int, 4> next_idx{0, 0, 0, 0};
  std::array<int, 4> held_by{-1, -1, -1, -1};
  out_rounds = 0;
  for (int iter = 0; iter < 20; ++iter) {
    bool any_proposed = false;
    std::array<std::vector<int>, 3> pool{};
    for (int s = 0; s < 4; ++s) {
      if (held_by[static_cast<std::size_t>(s)] != -1) {
        pool[static_cast<std::size_t>(held_by[static_cast<std::size_t>(s)])].push_back(s);
      } else if (next_idx[static_cast<std::size_t>(s)] < 3) {
        const int sc = prefs[static_cast<std::size_t>(s)][static_cast<std::size_t>(next_idx[static_cast<std::size_t>(s)]++)];
        pool[static_cast<std::size_t>(sc)].push_back(s);
        any_proposed = true;
      }
    }
    if (!any_proposed) break;
    ++out_rounds;
    held_by.fill(-1);
    for (int sc = 0; sc < 3; ++sc) {
      auto& vec = pool[static_cast<std::size_t>(sc)];
      std::sort(vec.begin(), vec.end(), [&](int a, int b) {
        return school_rank_of(prios[static_cast<std::size_t>(sc)], a) <
               school_rank_of(prios[static_cast<std::size_t>(sc)], b);
      });
      int keep = std::min(static_cast<int>(vec.size()), caps[static_cast<std::size_t>(sc)]);
      for (int i = 0; i < keep; ++i) {
        held_by[static_cast<std::size_t>(vec[static_cast<std::size_t>(i)])] = sc;
      }
    }
  }
  return held_by;
}

inline std::array<int, 4> run_school_da(const Prefs& prefs,
                                        const Prios& prios,
                                        const Caps& caps) {
  std::array<int, 3> next_ptr{0, 0, 0};
  std::array<int, 4> student_held{-1, -1, -1, -1};
  for (int iter = 0; iter < 20; ++iter) {
    bool any_proposed = false;
    std::array<int, 3> cur_count{0, 0, 0};
    for (int s = 0; s < 4; ++s) {
      if (student_held[static_cast<std::size_t>(s)] != -1) {
        ++cur_count[static_cast<std::size_t>(student_held[static_cast<std::size_t>(s)])];
      }
    }
    for (int sc = 0; sc < 3; ++sc) {
      while (cur_count[static_cast<std::size_t>(sc)] < caps[static_cast<std::size_t>(sc)] &&
             next_ptr[static_cast<std::size_t>(sc)] < 4) {
        const int s = prios[static_cast<std::size_t>(sc)][static_cast<std::size_t>(next_ptr[static_cast<std::size_t>(sc)]++)];
        any_proposed = true;
        const int cur = student_held[static_cast<std::size_t>(s)];
        if (cur == -1) {
          student_held[static_cast<std::size_t>(s)] = sc;
          ++cur_count[static_cast<std::size_t>(sc)];
        } else if (student_rank_of(prefs[static_cast<std::size_t>(s)], sc) <
                   student_rank_of(prefs[static_cast<std::size_t>(s)], cur)) {
          --cur_count[static_cast<std::size_t>(cur)];
          student_held[static_cast<std::size_t>(s)] = sc;
          ++cur_count[static_cast<std::size_t>(sc)];
        }
      }
    }
    if (!any_proposed) break;
  }
  return student_held;
}

} // namespace detail

inline SchoolChoiceResult analyze_school_choice(const SchoolChoiceParams& p) {
  SchoolChoiceResult res{};
  const int mode = (p.instance_mode == 1) ? 1 : 0;
  res.instance_mode = mode;

  detail::Prefs prefs{};
  detail::Prios prios{};
  const detail::Caps caps{1, 1, 2};

  if (mode == 0) {
    // Abdulkadiroglu-Sonmez canonical Boston failure
    prefs = {{{0, 1, 2}, {0, 1, 2}, {1, 0, 2}, {0, 1, 2}}};
    prios = {{{2, 1, 0, 3}, {0, 1, 2, 3}, {3, 2, 1, 0}}};
  } else {
    // Knuth-Conway stable lattice polarization
    prefs = {{{0, 1, 2}, {1, 0, 2}, {2, 0, 1}, {2, 1, 0}}};
    prios = {{{1, 0, 2, 3}, {0, 1, 3, 2}, {2, 3, 0, 1}}};
  }

  res.boston_assign = detail::run_boston(prefs, prios, caps);
  res.student_da_assign = detail::run_student_da(prefs, prios, caps, res.da_rounds);
  res.school_da_assign = detail::run_school_da(prefs, prios, caps);

  res.boston_blocking_pairs = detail::count_blocking_pairs(res.boston_assign, prefs, prios, caps);
  res.student_da_blocking_pairs = detail::count_blocking_pairs(res.student_da_assign, prefs, prios, caps);
  res.school_da_blocking_pairs = detail::count_blocking_pairs(res.school_da_assign, prefs, prios, caps);

  for (int s = 0; s < 4; ++s) {
    const auto si = static_cast<std::size_t>(s);
    res.boston_ranks[si] = detail::student_rank_of(prefs[si], res.boston_assign[si]);
    res.student_da_ranks[si] = detail::student_rank_of(prefs[si], res.student_da_assign[si]);
    res.school_da_ranks[si] = detail::student_rank_of(prefs[si], res.school_da_assign[si]);
  }

  // Exhaustive unilateral manipulation search over all 6 permutations of {0,1,2} for all 4 students
  const std::array<std::array<int, 3>, 6> perms{{{0,1,2},{0,2,1},{1,0,2},{1,2,0},{2,0,1},{2,1,0}}};
  int b_gain = 0;
  int da_gain = 0;
  for (int s = 0; s < 4; ++s) {
    const auto si = static_cast<std::size_t>(s);
    for (const auto& perm : perms) {
      auto fake = prefs;
      fake[si] = perm;
      const auto b_alt = detail::run_boston(fake, prios, caps);
      const int b_alt_rank = detail::student_rank_of(prefs[si], b_alt[si]);
      b_gain = std::max(b_gain, res.boston_ranks[si] - b_alt_rank);

      int dummy_r = 0;
      const auto da_alt = detail::run_student_da(fake, prios, caps, dummy_r);
      const int da_alt_rank = detail::student_rank_of(prefs[si], da_alt[si]);
      da_gain = std::max(da_gain, res.student_da_ranks[si] - da_alt_rank);
    }
  }
  res.boston_max_manip_gain = b_gain;
  res.student_da_max_manip_gain = da_gain;

  // Verify Knuth-Conway Lattice Polarization
  bool every_student_prefers_sda = true;
  int stu_adv = 0;
  for (int s = 0; s < 4; ++s) {
    const auto si = static_cast<std::size_t>(s);
    if (res.student_da_ranks[si] > res.school_da_ranks[si]) every_student_prefers_sda = false;
    stu_adv += (res.school_da_ranks[si] - res.student_da_ranks[si]);
  }
  int sch_adv = 0;
  for (int s = 0; s < 4; ++s) {
    const auto si = static_cast<std::size_t>(s);
    const int sc_sda = res.student_da_assign[si];
    const int sc_sch = res.school_da_assign[si];
    sch_adv += detail::school_rank_of(prios[static_cast<std::size_t>(sc_sda)], s) -
               detail::school_rank_of(prios[static_cast<std::size_t>(sc_sch)], s);
  }
  res.lattice_student_advantage = stu_adv;
  res.lattice_school_advantage = sch_adv;
  res.lattice_polarization_holds = every_student_prefers_sda && (stu_adv >= 0) && (sch_adv >= 0);

  res.boston_unstable_or_manip = (res.boston_blocking_pairs > 0) || (res.boston_max_manip_gain > 0);
  res.da_stable_and_strategyproof =
      (res.student_da_blocking_pairs == 0) &&
      (res.school_da_blocking_pairs == 0) &&
      (res.student_da_max_manip_gain == 0);

  res.student_axis = {0.0, 1.0, 2.0, 3.0};
  res.boston_rank_curve.reserve(4);
  res.da_rank_curve.reserve(4);
  res.school_da_rank_curve.reserve(4);
  for (std::size_t i = 0; i < 4; ++i) {
    res.boston_rank_curve.push_back(static_cast<double>(res.boston_ranks[i]));
    res.da_rank_curve.push_back(static_cast<double>(res.student_da_ranks[i]));
    res.school_da_rank_curve.push_back(static_cast<double>(res.school_da_ranks[i]));
  }

  res.certified = res.da_stable_and_strategyproof && res.lattice_polarization_holds;
  return res;
}

} // namespace hermeneia::gale_shapley_deferred_choice
