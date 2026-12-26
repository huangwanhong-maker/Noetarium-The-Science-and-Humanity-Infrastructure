#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <economics/f_divergence_ambiguity_pricing.hpp>

int main() {
    economics::f_divergence_ambiguity_pricing::AmbiguityPricingConfig cfg;
    const auto rep = economics::f_divergence_ambiguity_pricing::evaluate(cfg);
    assert(rep.div.all_inequalities_hold);
    assert(rep.robust_chi2_penalty >= rep.robust_kl_penalty);
    return 0;
}
