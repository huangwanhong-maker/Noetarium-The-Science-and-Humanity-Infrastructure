#pragma once

#include <hermeneia/tiebout_fiscal_sorting.hpp>

namespace urban::tiebout_jurisdiction_sorting {

struct JurisdictionParams {
  double high_demand_taste{12.0};
  double low_demand_taste{4.0};
  double public_good_cost{1.0};
};

struct JurisdictionReport {
  hermeneia::tiebout_fiscal_sorting::TieboutResult tiebout;
  double per_capita_sorting_dividend{0.0};
  double taste_heterogeneity_kl{0.0}; // avg_sorting_gain / mean_taste
  double fiscal_divergence_ratio{0.0}; // G_H / G_L = tH / tL
  bool tiebout_certified{false};
};

inline JurisdictionReport analyze_jurisdiction_sorting(const JurisdictionParams& p) {
  JurisdictionReport rep{};
  hermeneia::tiebout_fiscal_sorting::TieboutParams tp{};
  tp.taste_high = p.high_demand_taste;
  tp.taste_low = p.low_demand_taste;
  tp.unit_cost_c = p.public_good_cost;

  rep.tiebout = hermeneia::tiebout_fiscal_sorting::analyze_tiebout_sorting(tp);
  rep.per_capita_sorting_dividend = rep.tiebout.avg_sorting_gain;
  rep.taste_heterogeneity_kl = rep.tiebout.avg_sorting_gain / (0.5 * (rep.tiebout.taste_high + rep.tiebout.taste_low));
  rep.fiscal_divergence_ratio = rep.tiebout.G_sorted_H / rep.tiebout.G_sorted_L;
  rep.tiebout_certified = rep.tiebout.certified;
  return rep;
}

} // namespace urban::tiebout_jurisdiction_sorting
