#pragma once

#include <phainein/sinkhorn_barycenter_wasserstein.hpp>

namespace urban::wasserstein_multimodal_barycenter {

struct MultimodalBaryParams {
  double rail_mean_min{2.0};
  double rail_std_min{1.0};
  double bus_mean_min{8.0};
  double bus_std_min{3.0};
  double bus_mode_share{0.5};
};

struct MultimodalBaryReport {
  phainein::sinkhorn_barycenter_wasserstein::WassersteinBaryResult bary;
  double fused_travel_mean_min{0.0};
  double fused_w2_dispersion_min{0.0};
  double naive_mixture_dispersion_min{0.0};
  double spurious_blurring_var{0.0};
  bool multimodal_barycenter_certified{false};
};

inline MultimodalBaryReport analyze_multimodal_barycenter(const MultimodalBaryParams& p) {
  MultimodalBaryReport rep{};
  phainein::sinkhorn_barycenter_wasserstein::WassersteinBaryParams wp{};
  wp.mean1 = p.rail_mean_min;
  wp.std1 = p.rail_std_min;
  wp.mean2 = p.bus_mean_min;
  wp.std2 = p.bus_std_min;
  wp.weight_lambda = p.bus_mode_share;

  rep.bary = phainein::sinkhorn_barycenter_wasserstein::analyze_wasserstein_barycenter(wp);
  rep.fused_travel_mean_min = rep.bary.bary_mean;
  rep.fused_w2_dispersion_min = rep.bary.bary_std;
  rep.naive_mixture_dispersion_min = rep.bary.mixture_std;
  rep.spurious_blurring_var = rep.bary.variance_inflation;
  rep.multimodal_barycenter_certified = rep.bary.certified;
  return rep;
}

} // namespace urban::wasserstein_multimodal_barycenter
