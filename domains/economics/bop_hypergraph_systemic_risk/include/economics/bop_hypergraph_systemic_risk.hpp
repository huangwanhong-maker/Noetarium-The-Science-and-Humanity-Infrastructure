#pragma once

// economics::bop_hypergraph_systemic_risk — Spectral Topology of Global Balance-of-Payments
// Imbalances (Perron-Frobenius Margin 1 - rho(A) & Neumann Critical Slowing Down) Coupled
// with Multi-Bank Syndication Hypergraph Laplacian Fiedler & Cheeger Conductance Bounds.
// Pure header-only C++20, zero I/O.

#include "phainein/hypergraph_spectral_stability.hpp"

namespace economics::bop_hypergraph_systemic_risk {

struct GlobalSystemicSpectralReport {
  phainein::hypergraph_spectral_stability::SpectralStabilityReport bop_imbalances;
  phainein::hypergraph_spectral_stability::HypergraphLaplacianReport syndicate_hypergraph;
  bool systemic_spectral_certified = false;
};

[[nodiscard]] inline GlobalSystemicSpectralReport audit_global_systemic_spectra(
    double bop_coupling = 0.75,
    double bridge_weight = 0.40) {
  GlobalSystemicSpectralReport rep;
  rep.bop_imbalances = phainein::hypergraph_spectral_stability::audit_bop_spectral_stability(bop_coupling);
  rep.syndicate_hypergraph = phainein::hypergraph_spectral_stability::audit_hypergraph_laplacian(bridge_weight);
  rep.systemic_spectral_certified = (rep.bop_imbalances.spectral_stability_certified &&
                                     rep.syndicate_hypergraph.hypergraph_certified);
  return rep;
}

}  // namespace economics::bop_hypergraph_systemic_risk
