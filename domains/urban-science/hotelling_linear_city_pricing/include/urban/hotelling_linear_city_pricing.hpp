#pragma once

#include <hermeneia/hotelling_spatial_differentiation.hpp>

namespace urban::hotelling_linear_city_pricing {

struct LinearCityParams {
  double quadratic_transport_t{12.0};
  double retail_cost_c{2.0};
  double store_inward_a{0.0};
};

struct LinearCityReport {
  hermeneia::hotelling_spatial_differentiation::HotellingResult hotelling;
  double equilibrium_markup{0.0};        // p_active - c = t*(1 - 2a)
  double excess_commute_cost{0.0};       // T(a) - T_min
  double spe_vs_social_ratio{0.0};       // exact 4.0
  bool hotelling_city_certified{false};
};

inline LinearCityReport analyze_linear_city(const LinearCityParams& p) {
  LinearCityReport rep{};
  hermeneia::hotelling_spatial_differentiation::HotellingParams hp{};
  hp.transport_t = p.quadratic_transport_t;
  hp.marginal_cost_c = p.retail_cost_c;
  hp.active_loc_a = p.store_inward_a;

  rep.hotelling = hermeneia::hotelling_spatial_differentiation::analyze_hotelling_spatial(hp);
  rep.equilibrium_markup = rep.hotelling.active_price - rep.hotelling.marginal_cost_c;
  rep.excess_commute_cost = rep.hotelling.active_transport_cost - rep.hotelling.social_min_transport;
  rep.spe_vs_social_ratio = rep.hotelling.transport_poa_ratio;
  rep.hotelling_city_certified = rep.hotelling.certified;
  return rep;
}

} // namespace urban::hotelling_linear_city_pricing
