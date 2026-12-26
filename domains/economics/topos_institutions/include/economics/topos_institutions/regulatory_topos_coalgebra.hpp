// Heyting-Topos Multi-Jurisdiction Regulatory Logic, Lawvere-Tierney Treaty
// Harmonization, and Coalgebraic Institutional Bisimulation Quotients
// (`economics::topos_institutions`, ADR 0306).
//
// Composes `hermeneia::sheaf_logic_topos` and `phainein::coalgebra_bisimulation`.
// Pure header-only C++20; zero file, console, or network I/O; zero raw new/delete.

#pragma once

#include <hermeneia/sheaf_logic_topos.hpp>
#include <phainein/coalgebra_bisimulation.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace economics::topos_institutions {

// ============================================================================
// 1. Cross-Border Multi-Jurisdiction Regulatory Heyting Topos
//    4 Zones: 0=Home Core, 1=Border Corridor, 2=Foreign Core, 3=Offshore Bridge
//    Open Regulatory Domains O(X): {0, {0}, {2}, {0,2}, {0,1,2}, {0,2,3}, {0,1,2,3}}
// ============================================================================

struct RegulatoryToposAudit {
  std::size_t num_open_jurisdictions{0};
  std::size_t residuation_violations{0};
  std::size_t lem_failures{0};             // grey-zone predicates failing U \/ ~U == X
  std::size_t dne_failures{0};             // predicates failing ~~U == U
  double grey_zone_fraction{0.0};
  std::uint32_t cross_border_mask{0u};     // U = {0,1,2} (mask 7)
  std::uint32_t neg_cross_border{0u};      // ~U = empty (0)
  std::uint32_t double_neg_cross_border{0u};  // ~~U = full space (15 != 7)
  bool excluded_middle_fails{false};
  bool double_negation_modality_valid{false};
  bool double_negation_restores_boolean{false};
  std::size_t boolean_sheaf_size{0};
  bool treaty_localization_valid{false};
  bool treaty_restores_boolean{false};
  std::uint32_t treaty_harmonized_mask{0u};  // j_W(U) = (W => U) for W = {0,2}
};

inline RegulatoryToposAudit audit_regulatory_topos(std::uint32_t treaty_core_mask = 5u) {
  using namespace hermeneia::sheaf_logic_topos;
  // 4-point cross-border open topology (7 opens)
  const auto topo = make_topology(4, {0u, 1u, 4u, 5u, 7u, 13u, 15u});
  if (!topo.is_open(treaty_core_mask)) {
    throw std::invalid_argument("treaty_core_mask must be an open jurisdiction in O(X)");
  }
  const auto h = audit_heyting_topos(topo);
  const auto dn = audit_double_negation_modality(topo);
  const auto tr = audit_open_localization_modality(topo, treaty_core_mask);

  const std::uint32_t U = 7u;  // {0, 1, 2}: Home + Border + Foreign, unverified Offshore
  const std::uint32_t nU = topo.neg(U);
  const std::uint32_t nnU = topo.double_neg(U);
  const std::uint32_t jW_U = topo.implies(treaty_core_mask, U);

  RegulatoryToposAudit out{};
  out.num_open_jurisdictions = h.num_opens;
  out.residuation_violations = h.residuation_violations;
  out.lem_failures = h.lem_failure_count;
  out.dne_failures = h.dne_failure_count;
  out.grey_zone_fraction = h.non_classicality_fraction;
  out.cross_border_mask = U;
  out.neg_cross_border = nU;
  out.double_neg_cross_border = nnU;
  out.excluded_middle_fails = ((U | nU) != topo.full_space()) && (nnU != U);
  out.double_negation_modality_valid = dn.is_lawvere_tierney;
  out.double_negation_restores_boolean = dn.fixed_points_form_boolean;
  out.boolean_sheaf_size = dn.fixed_point_count;
  out.treaty_localization_valid = tr.is_lawvere_tierney;
  out.treaty_restores_boolean = tr.fixed_points_form_boolean;
  out.treaty_harmonized_mask = jW_U;
  return out;
}

// ============================================================================
// 2. Coalgebraic Institutional Bureaucracy Bisimulation Compression
//    6 institutional states (3 mirrored tracks) collapsing to 3 exact classes
//    when enforcement drift == 0, and splitting continuously under drift > 0.
// ============================================================================

struct InstitutionalBisimulationAudit {
  std::size_t raw_states{6};
  std::size_t harmonized_classes{0};
  double compression_ratio{1.0};
  double harmonized_lump_residual{0.0};
  bool harmonized_kernel_exact{false};
  std::size_t drifted_classes{0};
  double drift_behavioral_distance{0.0};  // d_beh(office_0, office_1)
  bool drift_kernel_exact{false};
  std::vector<double> drift_grid{};
  std::vector<double> d_beh_curve{};
};

inline InstitutionalBisimulationAudit audit_institutional_bisimulation(double enforcement_drift = 0.20,
                                                                       double discount = 0.85) {
  if (enforcement_drift < 0.0 || enforcement_drift > 0.45) {
    throw std::invalid_argument("enforcement_drift must lie in [0, 0.45]");
  }
  using namespace phainein::coalgebra_bisimulation;

  auto make_institution = [](double drift) {
    ProbabilisticLTS lts{};
    lts.num_states = 6;
    lts.num_actions = 2;
    // 3 tracks: {0,1}=Compliant, {2,3}=Review, {4,5}=Sanctioned
    lts.labels = {0, 0, 1, 1, 2, 2};
    lts.outputs = {0.10, 0.10, 0.50, 0.50, 0.95, 0.95};
    lts.transitions = {
        // Action 0: Routine Settlement
        {
            {0.40, 0.30, 0.15, 0.15, 0.00, 0.00},
            {0.25, 0.45 - drift, 0.15 + drift, 0.15, 0.00, 0.00},
            {0.20, 0.20, 0.25, 0.15, 0.10, 0.10},
            {0.20, 0.20, 0.10, 0.30, 0.10, 0.10},
            {0.05, 0.05, 0.15, 0.15, 0.35, 0.25},
            {0.05, 0.05, 0.15, 0.15, 0.20, 0.40},
        },
        // Action 1: Regulatory Audit
        {
            {0.50, 0.40, 0.05, 0.05, 0.00, 0.00},
            {0.30, 0.60, 0.05, 0.05, 0.00, 0.00},
            {0.10, 0.10, 0.30, 0.20, 0.15, 0.15},
            {0.10, 0.10, 0.20, 0.30, 0.15, 0.15},
            {0.00, 0.00, 0.10, 0.10, 0.50, 0.30},
            {0.00, 0.00, 0.10, 0.10, 0.40, 0.40},
        },
    };
    return lts;
  };

  const auto lts0 = make_institution(0.0);
  const auto b0 = bisimulation_quotient(lts0);
  const auto m0 = behavioral_pseudometric(lts0, discount);

  const auto lts_d = make_institution(enforcement_drift);
  const auto bd = bisimulation_quotient(lts_d);
  const auto md = behavioral_pseudometric(lts_d, discount);

  InstitutionalBisimulationAudit out{};
  out.raw_states = 6;
  out.harmonized_classes = b0.num_blocks;
  out.compression_ratio = b0.compression_ratio;
  out.harmonized_lump_residual = b0.lumpability_residual;
  out.harmonized_kernel_exact = m0.kernel_matches_bisimulation;
  out.drifted_classes = bd.num_blocks;
  out.drift_behavioral_distance = md.dist[0][1];
  out.drift_kernel_exact = md.kernel_matches_bisimulation;

  for (int i = 0; i <= 8; ++i) {
    const double dval = 0.05 * static_cast<double>(i);
    const auto mi = behavioral_pseudometric(make_institution(dval), discount);
    out.drift_grid.push_back(dval);
    out.d_beh_curve.push_back(mi.dist[0][1]);
  }
  return out;
}

}  // namespace economics::topos_institutions
