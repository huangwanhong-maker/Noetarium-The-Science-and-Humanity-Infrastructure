#pragma once

// urban::neutral_civic_corridors — Dynamical Neutrality & Three-Register Coformation on
// Metropolitan Contested Civic Corridors & Shared Public Squares:
//   1. Tight-corridor dissipative stabilization floor, polarization hysteresis & critical slowing down
//   2. Neutrality-conditioned anti-capture protecting non-appropriable public civic infrastructure
//   3. Center-free distributed neighborhood norm coformation sustaining neutral public space.
//
// Strictly pure header-only C++20: zero file/network/stdout I/O.

#include "klimax/three_register_norms.hpp"
#include "phainein/neutrality_dynamical_stability.hpp"

namespace urban::neutral_civic_corridors {

struct NeutralCivicCorridorAudit {
  phainein::neutrality_dynamical_stability::NaiveNeutralityReport corridor_instability;
  phainein::neutrality_dynamical_stability::DissipativeFloorReport maintenance_floor;
  phainein::neutrality_dynamical_stability::NeutralityHysteresisReport polarization_hysteresis;
  phainein::neutrality_dynamical_stability::AntiCaptureReport plaza_anti_capture;
  klimax::three_register_norms::CoformationReport peer_norm_coformation;
  bool neutral_corridor_certified{false};
};

inline NeutralCivicCorridorAudit audit_neutral_civic_corridors(
    double delta_tight = 0.20, double r_drift = 0.80, double peer_sigma = 1.80) {
  NeutralCivicCorridorAudit out;
  out.corridor_instability = phainein::neutrality_dynamical_stability::audit_naive_neutrality_instability(0.50, 0.40);
  out.maintenance_floor = phainein::neutrality_dynamical_stability::audit_dissipative_neutrality_floor(
      0.40, 0.25, delta_tight, 1.0);
  out.polarization_hysteresis = phainein::neutrality_dynamical_stability::audit_neutrality_hysteresis(1.0, 1.0);
  out.plaza_anti_capture = phainein::neutrality_dynamical_stability::audit_neutrality_anti_capture(r_drift, 2.0);
  out.peer_norm_coformation = klimax::three_register_norms::audit_coformation_theorem1(
      1.6, 1.5, 1.0, 1.0, 0.18, 4.0, peer_sigma);

  out.neutral_corridor_certified = out.corridor_instability.pitchfork_verified &&
                                   out.maintenance_floor.tight_strictly_costlier &&
                                   out.polarization_hysteresis.hysteresis_lockin_verified &&
                                   out.plaza_anti_capture.anti_capture_separated &&
                                   out.peer_norm_coformation.theorem1_certified;
  return out;
}

}  // namespace urban::neutral_civic_corridors
