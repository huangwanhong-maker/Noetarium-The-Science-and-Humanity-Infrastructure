#pragma once

#include <phainein/quantum_wasserstein_ot.hpp>

namespace economics::noncommutative_quantum_risk_ot {

struct QuantumRiskOtReport {
  phainein::quantum_wasserstein_ot::QuantumOtAudit qot{};
  bool quantum_risk_ot_certified = false;
};

inline QuantumRiskOtReport audit_quantum_risk_ot(double bloch_rx = 0.60, double bloch_sz = 0.80) {
  QuantumRiskOtReport rep{};
  rep.qot = phainein::quantum_wasserstein_ot::audit_quantum_ot(bloch_rx, bloch_sz);
  rep.quantum_risk_ot_certified = rep.qot.fvg_sandwich_certified;
  return rep;
}

}  // namespace economics::noncommutative_quantum_risk_ot
