#pragma once

#include <hermeneia/gale_shapley_deferred_choice.hpp>

namespace urban::school_choice_boston_vs_da {

struct DistrictChoiceParams {
  int district_mode{0}; // 0 = Boston failure/manipulation, 1 = Lattice polarization
};

struct DistrictChoiceReport {
  hermeneia::gale_shapley_deferred_choice::SchoolChoiceResult choice;
  int boston_justified_envy{0};
  int da_justified_envy{0};
  bool boston_gamable{false};
  bool da_strategyproof{false};
  bool school_choice_certified{false};
};

inline DistrictChoiceReport analyze_district_choice(const DistrictChoiceParams& p) {
  DistrictChoiceReport rep{};
  hermeneia::gale_shapley_deferred_choice::SchoolChoiceParams sp{};
  sp.instance_mode = p.district_mode;

  rep.choice = hermeneia::gale_shapley_deferred_choice::analyze_school_choice(sp);
  rep.boston_justified_envy = rep.choice.boston_blocking_pairs;
  rep.da_justified_envy = rep.choice.student_da_blocking_pairs;
  rep.boston_gamable = (rep.choice.boston_max_manip_gain > 0);
  rep.da_strategyproof = (rep.choice.student_da_max_manip_gain == 0);
  rep.school_choice_certified = rep.choice.certified;
  return rep;
}

} // namespace urban::school_choice_boston_vs_da
