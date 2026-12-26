#pragma once

#include <phainein/kelly_shannon_side_info.hpp>

namespace economics::value_of_side_information_kelly {

struct SideInfoValueParams {
  double event_prior_p{0.5};
  double forecast_error_q{0.1};
};

struct SideInfoValueReport {
  phainein::kelly_shannon_side_info::KellySideInfoResult ks;
  double growth_rate_gain_bits{0.0};
  double mutual_info_bits{0.0};
  double ten_round_wealth_mult{0.0};
  bool kelly_shannon_certified{false};
};

inline SideInfoValueReport analyze_side_info_value(const SideInfoValueParams& p) {
  SideInfoValueReport rep{};
  phainein::kelly_shannon_side_info::KellySideInfoParams kp{};
  kp.prior_p = p.event_prior_p;
  kp.signal_error_q = p.forecast_error_q;

  rep.ks = phainein::kelly_shannon_side_info::analyze_kelly_side_info(kp);
  rep.growth_rate_gain_bits = rep.ks.kelly_growth_gain;
  rep.mutual_info_bits = rep.ks.mutual_info_bits;
  rep.ten_round_wealth_mult = rep.ks.doubling_factor_10;
  rep.kelly_shannon_certified = rep.ks.certified;
  return rep;
}

} // namespace economics::value_of_side_information_kelly
