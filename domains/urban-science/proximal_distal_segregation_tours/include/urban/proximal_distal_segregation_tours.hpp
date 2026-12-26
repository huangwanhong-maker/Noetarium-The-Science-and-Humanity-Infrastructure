#pragma once

#include <ploke/tour_scaling_heaps_zipf.hpp>

namespace urban::proximal_distal_segregation_tours {

struct SegregationTourReport {
  ploke::tour_scaling_heaps_zipf::TourScalingAudit tours{};
  bool segregation_tours_certified = false;
};

inline SegregationTourReport audit_segregation_tours(double zipf_zeta = 1.25,
                                                     double distal_weight = 0.30,
                                                     double medial_weight = 0.30) {
  SegregationTourReport rep{};
  rep.tours = ploke::tour_scaling_heaps_zipf::audit_tour_scaling_heaps(zipf_zeta, distal_weight, medial_weight);
  rep.segregation_tours_certified = rep.tours.tour_scaling_certified;
  return rep;
}

}  // namespace urban::proximal_distal_segregation_tours
