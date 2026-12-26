// Heyting-Topos Multi-Layer Urban Zoning & Parcel Rights Gluing and
// Coinductive Street-Grammar Bisimulation (`RP10` Inf->Fin Compression)
// (`urban::topos_zoning_coalgebra`, ADR 0306).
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

namespace urban::topos_zoning_coalgebra {

// ============================================================================
// 1. Multi-Layer Urban Zoning Heyting Topos Over a 4-Parcel Urban Block
//    Parcels: 0=Residential Core, 1=Mixed-Use Boundary Strip,
//             2=Commercial Plaza, 3=Transit Easement Buffer
// ============================================================================

struct UrbanZoningToposAudit {
  std::size_t num_open_overlays{0};
  std::size_t residuation_violations{0};
  std::size_t lem_failures{0};
  std::size_t dne_failures{0};
  std::size_t triple_neg_violations{0};
  std::size_t glivenko_violations{0};
  double transitional_boundary_fraction{0.0};
  std::uint32_t mixed_use_permit_mask{7u};  // {0,1,2}
  std::uint32_t pseudocomplement_mask{0u};  // ~{0,1,2} = empty
  std::uint32_t double_neg_mask{15u};       // ~~{0,1,2} = full block
  bool boundary_breaks_boolean_zoning{false};
  bool sheafification_restores_boolean{false};
  std::size_t boolean_zoning_states{0};
  bool district_localization_valid{false};
};

inline UrbanZoningToposAudit audit_urban_zoning_topos(std::uint32_t district_core_open = 5u) {
  using namespace hermeneia::sheaf_logic_topos;
  const auto topo = make_topology(4, {0u, 1u, 4u, 5u, 7u, 13u, 15u});
  if (!topo.is_open(district_core_open)) {
    throw std::invalid_argument("district_core_open must be an open overlay in O(X)");
  }
  const auto h = audit_heyting_topos(topo);
  const auto dn = audit_double_negation_modality(topo);
  const auto loc = audit_open_localization_modality(topo, district_core_open);

  const std::uint32_t U = 7u;
  const std::uint32_t nU = topo.neg(U);
  const std::uint32_t nnU = topo.double_neg(U);

  UrbanZoningToposAudit out{};
  out.num_open_overlays = h.num_opens;
  out.residuation_violations = h.residuation_violations;
  out.lem_failures = h.lem_failure_count;
  out.dne_failures = h.dne_failure_count;
  out.triple_neg_violations = h.triple_neg_violations;
  out.glivenko_violations = h.glivenko_violations;
  out.transitional_boundary_fraction = h.non_classicality_fraction;
  out.mixed_use_permit_mask = U;
  out.pseudocomplement_mask = nU;
  out.double_neg_mask = nnU;
  out.boundary_breaks_boolean_zoning = ((U | nU) != topo.full_space()) && (nnU != U);
  out.sheafification_restores_boolean = dn.is_lawvere_tierney && dn.fixed_points_form_boolean;
  out.boolean_zoning_states = dn.fixed_point_count;
  out.district_localization_valid = loc.is_lawvere_tierney;
  return out;
}

// ============================================================================
// 2. Coinductive Street-Grammar Bisimulation & RP10 Inf->Fin Compression
//    6 diurnal street states -> 3 canonical street archetypes + period-4 Hankel
// ============================================================================

struct StreetGrammarCoalgebraAudit {
  std::size_t raw_street_states{6};
  std::size_t canonical_archetypes{0};
  double bisimulation_compression{1.0};
  double lumpability_residual{0.0};
  bool metric_matches_bisimulation{false};
  double pedestrian_perturbation_dist{0.0};
  std::size_t diurnal_stream_length{20};
  std::size_t hankel_effective_rank{0};
  double rp10_inf_to_fin_compression{1.0};
  std::vector<double> hankel_singular_values{};
};

inline StreetGrammarCoalgebraAudit audit_street_grammar_coalgebra(double street_perturbation = 0.15,
                                                                  double diurnal_amp = 1.0) {
  if (street_perturbation < 0.0 || street_perturbation > 0.40 || diurnal_amp <= 0.0) {
    throw std::invalid_argument("street_perturbation in [0, 0.4] and diurnal_amp > 0 required");
  }
  using namespace phainein::coalgebra_bisimulation;

  auto make_street = [](double eps) {
    ProbabilisticLTS lts{};
    lts.num_states = 6;
    lts.num_actions = 2;
    // {0,1}=Morning Commute, {2,3}=Midday Civic, {4,5}=Evening Nightlife
    lts.labels = {0, 0, 1, 1, 2, 2};
    lts.outputs = {0.20, 0.20, 0.65, 0.65, 0.90, 0.90};
    lts.transitions = {
        // Action 0: Weekday Rhythm
        {
            {0.35, 0.25, 0.20, 0.20, 0.00, 0.00},
            {0.20, 0.40 - eps, 0.20 + eps, 0.20, 0.00, 0.00},
            {0.10, 0.10, 0.30, 0.20, 0.15, 0.15},
            {0.10, 0.10, 0.15, 0.35, 0.15, 0.15},
            {0.25, 0.25, 0.05, 0.05, 0.20, 0.20},
            {0.25, 0.25, 0.05, 0.05, 0.10, 0.30},
        },
        // Action 1: Weekend Civic Event
        {
            {0.20, 0.20, 0.30, 0.30, 0.00, 0.00},
            {0.15, 0.25, 0.25, 0.35, 0.00, 0.00},
            {0.05, 0.05, 0.35, 0.25, 0.15, 0.15},
            {0.05, 0.05, 0.25, 0.35, 0.15, 0.15},
            {0.10, 0.10, 0.20, 0.20, 0.20, 0.20},
            {0.10, 0.10, 0.20, 0.20, 0.15, 0.25},
        },
    };
    return lts;
  };

  const auto lts0 = make_street(0.0);
  const auto b0 = bisimulation_quotient(lts0);
  const auto m0 = behavioral_pseudometric(lts0, 0.85);
  const auto m_eps = behavioral_pseudometric(make_street(street_perturbation), 0.85);

  // Coinductive diurnal period-4 pedestrian stream of length 20 -> exact finite Hankel rank 4 (RP10!)
  std::vector<double> stream(20, 0.0);
  const double pattern[4] = {0.3 * diurnal_amp, 1.0 * diurnal_amp, 0.7 * diurnal_amp, 0.1 * diurnal_amp};
  for (std::size_t t = 0; t < 20; ++t) stream[t] = pattern[t % 4];
  const auto hankel = coinductive_hankel_audit(stream, 8, 1e-6);

  StreetGrammarCoalgebraAudit out{};
  out.raw_street_states = 6;
  out.canonical_archetypes = b0.num_blocks;
  out.bisimulation_compression = b0.compression_ratio;
  out.lumpability_residual = b0.lumpability_residual;
  out.metric_matches_bisimulation = m0.kernel_matches_bisimulation;
  out.pedestrian_perturbation_dist = m_eps.dist[0][1];
  out.diurnal_stream_length = stream.size();
  out.hankel_effective_rank = hankel.effective_rank;
  out.rp10_inf_to_fin_compression = hankel.compression_ratio;
  out.hankel_singular_values = hankel.singular_values;
  return out;
}

}  // namespace urban::topos_zoning_coalgebra
