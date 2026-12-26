#pragma once

#include <klimax/brusselator_hopf_bifurcation.hpp>

namespace economics::kaldor_hopf_business_cycle {

struct KaldorHopfParams {
  double baseline_output_a{1.0};
  double accelerator_b{2.5};
};

struct KaldorHopfReport {
  klimax::brusselator_hopf_bifurcation::BrusselatorResult hopf;
  double critical_accelerator_bc{0.0};
  double cycle_amplitude{0.0};
  bool self_sustaining_cycle{false};
  bool kaldor_hopf_certified{false};
};

inline KaldorHopfReport analyze_kaldor_hopf(const KaldorHopfParams& p) {
  KaldorHopfReport rep{};
  klimax::brusselator_hopf_bifurcation::BrusselatorParams bp{};
  bp.param_a = p.baseline_output_a;
  bp.param_b = p.accelerator_b;

  rep.hopf = klimax::brusselator_hopf_bifurcation::analyze_brusselator_hopf(bp);
  rep.critical_accelerator_bc = rep.hopf.hopf_threshold_bc;
  rep.cycle_amplitude = rep.hopf.limit_cycle_amp_x;
  rep.self_sustaining_cycle = rep.hopf.in_limit_cycle_regime;
  rep.kaldor_hopf_certified = rep.hopf.certified;
  return rep;
}

} // namespace economics::kaldor_hopf_business_cycle
