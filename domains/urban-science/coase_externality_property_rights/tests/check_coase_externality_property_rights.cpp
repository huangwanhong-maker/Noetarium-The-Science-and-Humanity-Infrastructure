#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>

#include "urban/coase_externality_property_rights.hpp"

int main() {
    urban::UrbanCoaseInput in{};
    in.benefit_intercept_a = 100.0;
    in.benefit_slope_b = 2.0;
    in.private_cost_c = 20.0;
    in.marginal_damage_d = 30.0;
    in.transaction_cost_kappa = 6.0;

    const auto r = urban::evaluate_urban_coase_property_rights(in);
    assert(std::abs(r.q_laissez_faire - 40.0) < 1e-12);
    assert(std::abs(r.q_first_best - 25.0) < 1e-12);
    assert(std::abs(r.q_pigouvian_tax - 25.0) < 1e-12);
    assert(std::abs(r.pigouvian_tax_rate - 30.0) < 1e-12);
    assert(std::abs(r.q_polluter_rights - 28.0) < 1e-12);
    assert(std::abs(r.q_victim_rights - 22.0) < 1e-12);
    assert(std::abs(r.invariance_wedge - 6.0) < 1e-12);
    assert(!r.coase_invariance_holds);
    assert(std::abs(r.dwl_laissez_faire - 225.0) < 1e-12);

    in.transaction_cost_kappa = 0.0;
    const auto r0 = urban::evaluate_urban_coase_property_rights(in);
    assert(r0.coase_invariance_holds);
    assert(std::abs(r0.invariance_wedge) < 1e-12);
    return 0;
}
