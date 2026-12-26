#pragma once

// economics::matching_lattice_markets — Decentralized Labor & Affordable-Housing
// Clearinghouses: Knuth-Conway Distributive Lattice Polarization and Rural Hospitals Invariance.
// Pure header-only C++20, zero I/O.

#include "hermeneia/stable_matching_lattice.hpp"

namespace economics::matching_lattice_markets {

struct MatchingClearinghouseReport {
  hermeneia::stable_matching_lattice::StableLatticeReport knuth_lattice;
  hermeneia::stable_matching_lattice::RuralHospitalsReport rural_hospitals;
  double polarization_rank_swing = 0.0;
  bool matching_market_certified = false;
};

[[nodiscard]] inline MatchingClearinghouseReport audit_matching_clearinghouse() {
  MatchingClearinghouseReport rep;
  rep.knuth_lattice = hermeneia::stable_matching_lattice::audit_knuth_stable_lattice();
  rep.rural_hospitals = hermeneia::stable_matching_lattice::audit_rural_hospitals_theorem();
  rep.polarization_rank_swing =
      rep.knuth_lattice.prop_mean_rank_da_r - rep.knuth_lattice.prop_mean_rank_da_p;
  rep.matching_market_certified = (rep.knuth_lattice.da_prop_is_stable &&
                                   rep.knuth_lattice.da_recv_is_stable &&
                                   rep.knuth_lattice.polarization_duality_verified &&
                                   rep.knuth_lattice.lattice_join_meet_closed &&
                                   rep.knuth_lattice.lattice_distributive_verified &&
                                   rep.rural_hospitals.rural_hospitals_verified);
  return rep;
}

}  // namespace economics::matching_lattice_markets

