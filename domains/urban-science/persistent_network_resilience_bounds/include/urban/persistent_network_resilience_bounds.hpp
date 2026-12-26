#pragma once

#include <phainein/bottleneck_wasserstein_stability.hpp>

namespace urban::persistent_network_resilience_bounds {

struct PersistentResilienceReport {
  phainein::bottleneck_wasserstein_stability::BottleneckStabilityAudit stability{};
  bool resilience_stability_certified = false;
};

inline PersistentResilienceReport audit_persistent_resilience(double noise_eps = 0.60) {
  PersistentResilienceReport rep{};
  rep.stability = phainein::bottleneck_wasserstein_stability::audit_bottleneck_stability(noise_eps);
  rep.resilience_stability_certified = rep.stability.stability_theorem_holds;
  return rep;
}

}  // namespace urban::persistent_network_resilience_bounds
