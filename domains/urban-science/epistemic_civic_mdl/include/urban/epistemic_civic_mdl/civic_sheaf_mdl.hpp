// Civic Deliberation Aumann Agreement, Sheaf H^0/H^1 Municipal Consensus
// Obstructions, and LZ76/MDL Generativity of Evolving Urban Morphologies
// (`urban::epistemic_civic_mdl`, ADR 0310).
//
// Composes `hermeneia::sheaf_cohomology_games` and `phainein::algorithmic_kolmogorov_mdl`.
// Pure header-only C++20; zero file, console, or network I/O; zero raw new/delete.

#pragma once

#include <hermeneia/sheaf_cohomology_games.hpp>
#include <phainein/algorithmic_kolmogorov_mdl.hpp>

#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

namespace urban::epistemic_civic_mdl {

struct CivicEpistemicMDLAudit {
  // Public deliberation Aumann agreement & sheaf cohomology frustration
  double common_prior_agreement_err{0.0};
  bool deliberation_agreement_holds{false};
  double polarized_prior_gap{0.0};
  std::size_t aligned_coalition_H0{0};
  std::size_t polarized_cycle_H0{0};
  double polarized_frustration_energy{0.0};
  // Algorithmic LZ76 & MDL urban morphology generativity spectrum
  std::size_t grid_lz_phrases{0};
  std::size_t rhythmic_lz_phrases{0};
  std::size_t organic_lz_phrases{0};
  double grid_lz_norm{0.0};
  double rhythmic_lz_norm{0.0};
  double organic_lz_norm{0.0};
  bool morphology_complexity_ordered{false};
  double kt_universal_regret{0.0};
  bool kt_minimax_holds{false};
  std::size_t mdl_selected_order{0};
  bool mdl_recovers_order{false};
  std::vector<double> mdl_curve{};
};

inline CivicEpistemicMDLAudit audit_civic_epistemic_mdl(double prior_w = 0.25,
                                                        double polarization_shift = 0.15,
                                                        double mdl_noise = 0.08) {
  using namespace hermeneia::sheaf_cohomology_games;
  using namespace phainein::algorithmic_kolmogorov_mdl;

  const auto au = audit_aumann_agreement(prior_w, polarization_shift);
  const auto aligned = audit_sheaf_cohomology(
      3, {{0, 1, 1.0, 1.0}, {1, 2, 1.0, 1.0}, {2, 0, 1.0, 1.0}});
  const auto polar = audit_sheaf_cohomology(
      3, {{0, 1, 1.0, 1.0}, {1, 2, 1.0, 1.0}, {2, 0, 1.0, -1.0}});

  const std::string s_grid(64, '0');
  std::string s_rhythm;
  for (int i = 0; i < 32; ++i) s_rhythm += "01";
  const std::string s_organic =
      "0000010001100101001110101101111100010111001001101000111101100001";

  const auto lz_g = compute_lz76(s_grid);
  const auto lz_r = compute_lz76(s_rhythm);
  const auto lz_o = compute_lz76(s_organic);
  const auto kt = audit_krichevsky_trofimov(64, 32);
  const auto mdl = audit_mdl_polynomial_selection(mdl_noise, 4);

  CivicEpistemicMDLAudit out{};
  out.common_prior_agreement_err = au.common_prior_disagreement;
  out.deliberation_agreement_holds = au.agreement_theorem_verified;
  out.polarized_prior_gap = au.hetero_prior_disagreement;
  out.aligned_coalition_H0 = aligned.dim_H0;
  out.polarized_cycle_H0 = polar.dim_H0;
  out.polarized_frustration_energy = polar.frustration_energy;
  out.grid_lz_phrases = lz_g.phrase_count_c;
  out.rhythmic_lz_phrases = lz_r.phrase_count_c;
  out.organic_lz_phrases = lz_o.phrase_count_c;
  out.grid_lz_norm = lz_g.normalized_complexity;
  out.rhythmic_lz_norm = lz_r.normalized_complexity;
  out.organic_lz_norm = lz_o.normalized_complexity;
  out.morphology_complexity_ordered =
      (lz_g.normalized_complexity < lz_r.normalized_complexity) &&
      (lz_r.normalized_complexity < lz_o.normalized_complexity);
  out.kt_universal_regret = kt.universal_regret_bits;
  out.kt_minimax_holds = kt.minimax_bound_holds;
  out.mdl_selected_order = mdl.selected_degree;
  out.mdl_recovers_order = mdl.recovers_true_order;
  out.mdl_curve = mdl.mdl_by_degree;
  return out;
}

}  // namespace urban::epistemic_civic_mdl
