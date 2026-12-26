#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>

#include "hermeneia/coase_theorem_bargaining.hpp"

int main() {
    // 1. Zero transaction cost -> EXACT Coase Theorem invariance
    hermeneia::CoaseBargainingParams p0{};
    p0.benefit_intercept_a = 100.0;
    p0.benefit_slope_b = 2.0;
    p0.private_cost_c = 20.0;
    p0.marginal_damage_d = 30.0;
    p0.transaction_cost_kappa = 0.0;

    const auto r0 = hermeneia::solve_coase_bargaining(p0);
    // q_lf = (100-20)/2 = 40, q_star = (100-20-30)/2 = 25
    assert(std::abs(r0.q_laissez_faire - 40.0) < 1e-12);
    assert(std::abs(r0.q_first_best - 25.0) < 1e-12);
    assert(std::abs(r0.q_pigouvian_tax - 25.0) < 1e-12);
    assert(std::abs(r0.q_polluter_rights - 25.0) < 1e-12);
    assert(std::abs(r0.q_victim_rights - 25.0) < 1e-12);
    assert(std::abs(r0.invariance_wedge) < 1e-12);
    assert(r0.coase_invariance_holds);
    assert(std::abs(r0.welfare_first_best - 625.0) < 1e-12);
    assert(std::abs(r0.dwl_laissez_faire - 225.0) < 1e-12);  // d^2/(2b) = 900/4 = 225
    assert(std::abs(r0.dwl_polluter_rights) < 1e-12);
    assert(std::abs(r0.dwl_victim_rights) < 1e-12);
    // Exact Nash 50/50 transfers: T_P = 3 d^2/(4b) = 337.5, T_V = 30*25 + 312.5 = 1062.5
    assert(std::abs(r0.nash_transfer_polluter_rights - 337.5) < 1e-12);
    assert(std::abs(r0.nash_transfer_victim_rights - 1062.5) < 1e-12);

    // 2. Positive transaction cost kappa = 6 -> exact invariance wedge 2*kappa/b = 6
    hermeneia::CoaseBargainingParams p6 = p0;
    p6.transaction_cost_kappa = 6.0;
    const auto r6 = hermeneia::solve_coase_bargaining(p6);
    assert(!r6.coase_invariance_holds);
    assert(std::abs(r6.q_polluter_rights - 28.0) < 1e-12);
    assert(std::abs(r6.q_victim_rights - 22.0) < 1e-12);
    assert(std::abs(r6.invariance_wedge - 6.0) < 1e-12);
    assert(r6.dwl_polluter_rights > 0.0);
    assert(r6.dwl_victim_rights > 0.0);
    return 0;
}
