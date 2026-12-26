#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/finite_time_policy_jump_ot.hpp>

int main() {
    economics::finite_time_policy_jump_ot::PolicyTransitionConfig cfg;
    const auto rep = economics::finite_time_policy_jump_ot::evaluate(cfg);
    assert(rep.ot.w_opt < rep.ot.w_linear);
    assert(rep.transition_cost_reduction_pct > 0.0);
    return 0;
}
