#pragma once

#include <klimax/schmiedl_seifert_jump_ot.hpp>

namespace economics::finite_time_policy_jump_ot {

struct PolicyTransitionConfig {
    double adjustment_stiffness = 2.0;
    double market_friction = 1.5;
    double policy_shift = 3.0;
    double transition_horizon = 2.0;
};

struct PolicyTransitionReport {
    klimax::schmiedl_seifert_jump_ot::JumpOTResult ot;
    double initial_shock_fraction = 0.0;
    double transition_cost_reduction_pct = 0.0;
};

inline PolicyTransitionReport evaluate(const PolicyTransitionConfig& cfg) {
    klimax::schmiedl_seifert_jump_ot::JumpOTConfig c{
        cfg.adjustment_stiffness, cfg.market_friction, cfg.policy_shift, cfg.transition_horizon};
    PolicyTransitionReport rep;
    rep.ot = klimax::schmiedl_seifert_jump_ot::analyze(c);
    rep.initial_shock_fraction = (std::abs(cfg.policy_shift) > 1e-12)
        ? (rep.ot.endpoint_jump / cfg.policy_shift)
        : 0.0;
    rep.transition_cost_reduction_pct = 100.0 * rep.ot.savings_vs_linear;
    return rep;
}

} // namespace economics::finite_time_policy_jump_ot
