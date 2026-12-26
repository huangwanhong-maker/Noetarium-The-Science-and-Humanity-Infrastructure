#pragma once

// urban::redevelopment_real_options — Irreversible Urban Land-Parcel Redevelopment
// Real-Options Free Boundary (Dixit-Pindyck Waiting Hysteresis) & Discrete Binomial
// Snell Envelope Abandonment/Conversion Option Valuation.
// Pure header-only C++20, zero I/O.

#include "klimax/snell_real_options.hpp"

namespace urban::redevelopment_real_options {

struct UrbanRealOptionsReport {
  klimax::snell_real_options::DixitPindyckReport parcel_redevelopment;
  klimax::snell_real_options::SnellBinomialReport conversion_snell;
  bool urban_real_options_certified = false;
};

[[nodiscard]] inline UrbanRealOptionsReport audit_urban_redevelopment_options(
    double rent_volatility = 0.40,
    double rent_drift = 0.00,
    double discount_r = 0.16,
    double construction_cost = 10.0) {
  UrbanRealOptionsReport rep;
  rep.parcel_redevelopment = klimax::snell_real_options::solve_dixit_pindyck_option(
      rent_volatility, rent_drift, discount_r, construction_cost);
  rep.conversion_snell = klimax::snell_real_options::solve_binomial_snell_envelope(
      construction_cost, construction_cost * 1.10, 1.25, 0.80, 0.05, 6);
  rep.urban_real_options_certified = (rep.parcel_redevelopment.free_boundary_certified &&
                                      rep.conversion_snell.snell_certified);
  return rep;
}

}  // namespace urban::redevelopment_real_options
