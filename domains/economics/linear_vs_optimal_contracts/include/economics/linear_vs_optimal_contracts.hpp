#pragma once

#include <hermeneia/algorithmic_contract_design.hpp>

namespace economics::linear_vs_optimal_contracts {

struct ContractComparisonReport {
  hermeneia::algorithmic_contract_design::ContractDesignAudit contract{};
  bool contract_design_certified = false;
};

inline ContractComparisonReport audit_linear_vs_optimal_contracts(double reward_R = 20.0,
                                                                  double effort_cost_c = 3.0,
                                                                  double prob_shirk_p0 = 0.25,
                                                                  double prob_effort_p1 = 0.75) {
  ContractComparisonReport rep{};
  rep.contract = hermeneia::algorithmic_contract_design::audit_algorithmic_contracts(
      reward_R, effort_cost_c, prob_shirk_p0, prob_effort_p1);
  rep.contract_design_certified =
      (rep.contract.ic_binding_err < 1e-13 && rep.contract.agent_info_rent > 0.0 &&
       rep.contract.opt_over_linear_ratio > 1.0);
  return rep;
}

}  // namespace economics::linear_vs_optimal_contracts
