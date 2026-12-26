#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <hermeneia/condorcet_jury_epistemic.hpp>

int main() {
    using namespace hermeneia::condorcet_jury_epistemic;
    CondorcetConfig cfg{5, 0.65, 0.20};
    const auto res = analyze(cfg);
    assert(res.wisdom_of_crowds_active);
    assert(std::abs((res.indep_majority_accuracy + res.complement_accuracy) - 1.0) < 1e-12);
    assert(std::abs(res.next_step_increment - res.exact_increment_formula) < 1e-12);
    assert(res.next_step_increment > 0.0);
    assert(res.correlated_accuracy < res.correlation_ceiling);

    // Anti-wisdom reversal when p < 0.5
    cfg.competence_p = 0.35;
    const auto anti = analyze(cfg);
    assert(!anti.wisdom_of_crowds_active);
    assert(anti.next_step_increment < 0.0);
    return 0;
}
