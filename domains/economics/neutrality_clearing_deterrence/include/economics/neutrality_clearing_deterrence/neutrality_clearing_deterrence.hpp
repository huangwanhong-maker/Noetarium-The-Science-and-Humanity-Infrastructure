#pragma once

// economics::neutrality_clearing_deterrence — Wanhong Huang's "Strategies of Neutrality" (2026-12-01)
// realized on Multilateral Sovereign Clearinghouses & Neutral Market Utilities:
//   1. Pitchfork destabilization of naive neutrality (kappa_c), NESS dissipative stabilization floor
//      E_crit, and cubic fold hysteresis lock-in with critical slowing down
//   2. Leontief-Katz causal deterrence resolvent L = (I - A)^{-1}, shared crash shield K_crash,
//      neutrality-conditioned anti-capture, and Controllability-Gramian vs ISS control-response asymmetry.
//
// Strictly pure header-only C++20: zero file/network/stdout I/O.

#include "phainein/neutrality_dynamical_stability.hpp"
#include "ploke/multilateral_clearing_operators.hpp"

namespace economics::neutrality_clearing_deterrence {

struct NeutralClearingDeterrenceAudit {
  phainein::neutrality_dynamical_stability::NaiveNeutralityReport naive_instability;
  phainein::neutrality_dynamical_stability::DissipativeFloorReport dissipative_floor;
  phainein::neutrality_dynamical_stability::NeutralityHysteresisReport hysteresis;
  phainein::neutrality_dynamical_stability::AntiCaptureReport anti_capture;
  ploke::multilateral_clearing_operators::LeontiefDeterrenceReport deterrence;
  ploke::multilateral_clearing_operators::ControlResponseAsymmetryReport control_asymmetry;
  bool neutrality_clearing_certified{false};
};

inline NeutralClearingDeterrenceAudit audit_neutrality_clearing_deterrence(
    double delta_tight = 0.20, double asym_b0 = 0.05, double r_drift = 0.80) {
  NeutralClearingDeterrenceAudit out;
  out.naive_instability = phainein::neutrality_dynamical_stability::audit_naive_neutrality_instability(0.50, 0.40);
  out.dissipative_floor = phainein::neutrality_dynamical_stability::audit_dissipative_neutrality_floor(
      0.40, 0.25, delta_tight, 1.0);
  out.hysteresis = phainein::neutrality_dynamical_stability::audit_neutrality_hysteresis(1.0, 1.0);
  out.anti_capture = phainein::neutrality_dynamical_stability::audit_neutrality_anti_capture(r_drift, 2.0);
  out.deterrence = ploke::multilateral_clearing_operators::audit_leontief_deterrence(asym_b0, 0.65);
  out.control_asymmetry = ploke::multilateral_clearing_operators::audit_control_response_asymmetry(
      0.50, 0.40, 0.25, delta_tight);

  out.neutrality_clearing_certified = out.naive_instability.pitchfork_verified &&
                                      out.dissipative_floor.tight_strictly_costlier &&
                                      out.hysteresis.hysteresis_lockin_verified &&
                                      out.anti_capture.anti_capture_separated &&
                                      out.deterrence.theorem41_verified &&
                                      out.control_asymmetry.asymmetry_verified;
  return out;
}

}  // namespace economics::neutrality_clearing_deterrence

