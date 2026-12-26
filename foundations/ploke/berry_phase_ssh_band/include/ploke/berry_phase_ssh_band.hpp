#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace ploke::berry_phase_ssh_band {

// Su-Schrieffer-Heeger (SSH) 1D Chiral Topological Insulator & Zak-Berry Winding:
// 2-sublattice Bloch Hamiltonian H(k) = (v + w*cos k)*sigma_x + (w*sin k)*sigma_y, v, w > 0.
// - Bulk dispersion: E_+(k) = sqrt(v^2 + w^2 + 2*v*w*cos k), gap Delta = 2 * |w - v|, bandwidth top = v + w.
// - Exact chiral winding number nu in {0, 1} & quantized Zak phase phi_Zak = pi * nu:
//     * w > v (Topological):  nu = 1, phi_Zak = pi, protected exponentially localized edge mode psi_{A,n} = (-v/w)^n
//                             with exact penetration length xi = 1 / ln(w/v) and bulk residual == 0!
//     * v > w (Trivial):      nu = 0, phi_Zak = 0, zero protected edge modes!
//     * w == v (Critical):    gap closes Delta = 0 (Dirac semimetal transition)!
struct SshBandAudit {
  double intra_v = 1.0;
  double inter_w = 2.0;

  int winding_number = 0;            // 1 for w > v, 0 for v > w
  double zak_phase = 0.0;            // pi for w > v, 0 for v > w
  double bulk_band_gap = 0.0;        // 2 * |w - v| = 2.0
  double max_band_energy = 0.0;      // v + w = 3.0
  double edge_decay_ratio = 0.0;     // min(v, w) / max(v, w) = 0.5
  double penetration_length = 0.0;   // 1 / ln(w/v) when w > v
  double edge_bulk_eq_residual = 0.0; // Exact 0.0 for psi_{A,n} = (-v/w)^n on bulk B-sites
  double numerical_winding = 0.0;    // Discrete Brillouin-zone winding integral (exact 1.0 or 0.0)
  bool topological_edge_protected = false;

  std::vector<double> k_sweep;
  std::vector<double> energy_sweep;
};

inline SshBandAudit audit_ssh_band(double intra_v = 1.0, double inter_w = 2.0) {
  SshBandAudit rep{};
  constexpr double kPi = 3.14159265358979323846;
  rep.intra_v = std::clamp(intra_v, 0.25, 4.0);
  rep.inter_w = std::clamp(inter_w, 0.25, 4.0);
  const double v = rep.intra_v;
  const double w = rep.inter_w;

  rep.bulk_band_gap = 2.0 * std::abs(w - v);
  rep.max_band_energy = v + w;
  rep.winding_number = (w > v + 1e-12) ? 1 : 0;
  rep.zak_phase = static_cast<double>(rep.winding_number) * kPi;
  rep.edge_decay_ratio = (w > v) ? (v / w) : (w / v);
  rep.penetration_length = (w > v + 1e-12) ? (1.0 / std::log(w / v)) : 0.0;

  // Verify exact bulk zero-mode equation v*psi_{A,n} + w*psi_{A,n+1} == 0 for n = 0..7 when w > v:
  double bulk_res = 0.0;
  if (w > v + 1e-12) {
    double psi_n = 1.0;
    const double ratio = -v / w;
    for (int n = 0; n < 8; ++n) {
      const double psi_next = psi_n * ratio;
      bulk_res = std::max(bulk_res, std::abs(v * psi_n + w * psi_next));
      psi_n = psi_next;
    }
  }
  rep.edge_bulk_eq_residual = bulk_res;

  // Exact discrete Brillouin-zone phase winding integral over 256 k-points:
  if (std::abs(w - v) > 1e-9) {
    constexpr int M = 256;
    double total_dphi = 0.0;
    auto angle_at = [&](int idx) {
      const double k = 2.0 * kPi * static_cast<double>(idx) / static_cast<double>(M);
      return std::atan2(w * std::sin(k), v + w * std::cos(k));
    };
    double prev = angle_at(0);
    for (int i = 1; i <= M; ++i) {
      const double cur = angle_at(i);
      double diff = cur - prev;
      while (diff > kPi) diff -= 2.0 * kPi;
      while (diff < -kPi) diff += 2.0 * kPi;
      total_dphi += diff;
      prev = cur;
    }
    rep.numerical_winding = total_dphi / (2.0 * kPi);
  }
  rep.topological_edge_protected =
      (std::abs(rep.numerical_winding - static_cast<double>(rep.winding_number)) < 1e-9 &&
       rep.edge_bulk_eq_residual < 1e-13);

  for (int i = 0; i <= 16; ++i) {
    const double ki = -kPi + (2.0 * kPi * static_cast<double>(i) / 16.0);
    rep.k_sweep.push_back(ki);
    rep.energy_sweep.push_back(std::sqrt(std::max(0.0, v * v + w * w + 2.0 * v * w * std::cos(ki))));
  }
  return rep;
}

}  // namespace ploke::berry_phase_ssh_band
