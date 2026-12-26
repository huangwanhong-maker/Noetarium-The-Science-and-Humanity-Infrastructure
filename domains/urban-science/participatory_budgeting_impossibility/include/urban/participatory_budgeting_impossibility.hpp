#pragma once

#include <hermeneia/arrow_gibbard_obstruction.hpp>

namespace urban::participatory_budgeting_impossibility {

struct ParticipatoryBudgetingReport {
  hermeneia::arrow_gibbard_obstruction::SocialChoiceObstructionAudit social_choice{};
  bool social_choice_certified = false;
};

inline ParticipatoryBudgetingReport audit_participatory_budgeting(double peak0 = 1.0,
                                                                  double peak1 = 4.0,
                                                                  double peak2 = 9.0) {
  ParticipatoryBudgetingReport rep{};
  rep.social_choice = hermeneia::arrow_gibbard_obstruction::audit_social_choice_obstructions(peak0, peak1, peak2);
  rep.social_choice_certified =
      (rep.social_choice.condorcet_cycle_detected &&
       rep.social_choice.sen_liberal_paradox_witnessed &&
       rep.social_choice.gibbard_manipulation_witnessed &&
       rep.social_choice.black_max_manipulation_gain < 1e-13 &&
       rep.social_choice.black_condorcet_winner_verified);
  return rep;
}

}  // namespace urban::participatory_budgeting_impossibility
