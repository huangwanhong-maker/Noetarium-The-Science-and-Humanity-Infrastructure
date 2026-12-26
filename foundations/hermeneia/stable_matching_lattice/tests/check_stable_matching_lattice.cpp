#include <cstdlib>
#include <iostream>

#include "hermeneia/stable_matching_lattice.hpp"

namespace {
void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::abort();
  }
}
}  // namespace

int main() {
  using namespace hermeneia::stable_matching_lattice;

  const auto lat = audit_knuth_stable_lattice();
  require(lat.da_prop_is_stable && lat.da_recv_is_stable, "DA endpoints stable");
  require(lat.total_stable_matchings == 10, "4x4 Knuth lattice has exactly 10 stable matchings");
  require(lat.polarization_duality_verified, "polarization duality verified");
  require(lat.lattice_join_meet_closed, "join & meet closed in stable set");
  require(lat.lattice_distributive_verified, "distributive lattice verified");

  const auto rh = audit_rural_hospitals_theorem();
  require(rh.rural_hospitals_verified, "Rural Hospitals Theorem verified");
  require(rh.total_stable_matchings == 10, "10 stable matchings in 5x4 market");
  require(rh.invariant_unmatched_applicant == 4, "applicant 4 universally unmatched");

  std::cout << "check_stable_matching_lattice passed: stables=" << lat.total_stable_matchings
            << " prop_rank=" << lat.prop_mean_rank_da_p << "->" << lat.prop_mean_rank_da_r << "\n";
  return 0;
}
