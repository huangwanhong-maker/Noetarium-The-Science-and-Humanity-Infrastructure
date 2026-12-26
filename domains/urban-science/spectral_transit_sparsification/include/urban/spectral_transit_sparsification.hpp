#pragma once

#include <phainein/spectral_graph_sparsifier.hpp>

namespace urban::spectral_transit_sparsification {

struct TransitSparsifierReport {
  phainein::spectral_graph_sparsifier::SpectralSparsifierAudit sparsifier{};
  bool transit_sparsifier_certified = false;
};

inline TransitSparsifierReport audit_transit_sparsifier(double sparsify_delta = 0.25) {
  TransitSparsifierReport rep{};
  rep.sparsifier = phainein::spectral_graph_sparsifier::audit_spectral_sparsifier(sparsify_delta);
  rep.transit_sparsifier_certified = rep.sparsifier.loewner_sandwich_certified;
  return rep;
}

}  // namespace urban::spectral_transit_sparsification
