#pragma once

#include <hermeneia/facility_location_no_money.hpp>

namespace urban::strategyproof_two_facility_siting {

struct TwoFacilitySitingReport {
  hermeneia::facility_location_no_money::FacilityLocationAudit siting{};
  bool facility_siting_certified = false;
};

inline TwoFacilitySitingReport audit_two_facility_siting(double x1 = 2.0, double x2 = 4.0, double x3 = 10.0) {
  TwoFacilitySitingReport rep{};
  rep.siting = hermeneia::facility_location_no_money::audit_facility_location(x1, x2, x3);
  rep.facility_siting_certified = rep.siting.mechanism_certified;
  return rep;
}

}  // namespace urban::strategyproof_two_facility_siting
