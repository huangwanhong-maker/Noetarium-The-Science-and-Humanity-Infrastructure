#pragma once

// economics::four_formalism_market_tomography — Realizing Wanhong Huang's Four Universal
// Formalisms (ADR 0280 v1.1, ADR 0281 v1.1, ADR 0282 v1.4, ADR 0250) on Financial & Clearing Markets:
//   1. Boolean Mobius 2-Simplex Order-Book Tomography (exact 3-asset systemic K_012 recovery)
//   2. Four-Quadrature Classical FX Holonomy Tomography (exact U(1) arbitrage flux from intensities >= 0)
//   3. Eigenvalue-Only Rank-1 Spectral Clearing Probe (4x4 Hermitian H = K + iA + cospectrality breaking)
//   4. Dual-Place Arithmetic Clearing (exact 2-adic LTE valuation + mod-210 CRT + F_p rank-probe defect).
//
// Strictly pure header-only C++20: zero file/network/stdout I/O.

#include "phainein/universality_tomography.hpp"
#include "ploke/arithmetic_tensor_probes.hpp"

namespace economics::four_formalism_market_tomography {

struct MarketTomographyAudit {
  phainein::universality_tomography::Mobius2SimplexReport orderbook_mobius;
  phainein::universality_tomography::FourQuadratureGaugeReport fx_quadrature_holonomy;
  phainein::universality_tomography::SpectralProbeReport clearing_spectral_probe;
  ploke::arithmetic_tensor_probes::LteValuationReport dual_place_lte;
  ploke::arithmetic_tensor_probes::Crt210Audit clearing_crt_210;
  ploke::arithmetic_tensor_probes::FiniteFieldProbeReport clearing_fp_probe;
  bool all_four_formalisms_exact{false};
};

inline MarketTomographyAudit audit_four_formalism_market_tomography(
    double k012_systemic = 0.75,
    double fx_holonomy_total = 1.65,
    double clearing_flux = 1.75,
    std::uint64_t lte_exp_n = 8,
    int prime_p = 5) {
  MarketTomographyAudit out;
  out.orderbook_mobius = phainein::universality_tomography::audit_boolean_mobius_2simplex(
      0.40, -0.25, 0.35, 0.55, -0.45, 0.30, k012_systemic);
  const double third_ang = fx_holonomy_total / 3.0;
  out.fx_quadrature_holonomy = phainein::universality_tomography::audit_four_quadrature_u1_holonomy(
      third_ang + 0.08, third_ang - 0.03, third_ang - 0.05);
  out.clearing_spectral_probe = phainein::universality_tomography::audit_rank1_spectral_probe_hermitian(
      clearing_flux);
  out.dual_place_lte = ploke::arithmetic_tensor_probes::audit_2adic_lte(7, lte_exp_n);
  out.clearing_crt_210 = ploke::arithmetic_tensor_probes::audit_crt_210_bijection();
  out.clearing_fp_probe = ploke::arithmetic_tensor_probes::audit_fp_rank_probe(prime_p);

  out.all_four_formalisms_exact = out.orderbook_mobius.exact_recovery &&
                                  out.fx_quadrature_holonomy.exact_recovery &&
                                  out.clearing_spectral_probe.exact_recovery &&
                                  out.dual_place_lte.lte_matches_exact &&
                                  out.clearing_crt_210.bijection_exact &&
                                  out.clearing_fp_probe.defect_detected;
  return out;
}

}  // namespace economics::four_formalism_market_tomography
