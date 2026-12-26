#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <urban/civic_jury_aggregation_bounds.hpp>

int main() {
    urban::civic_jury_aggregation_bounds::CivicJuryConfig cfg;
    const auto rep = urban::civic_jury_aggregation_bounds::evaluate(cfg);
    assert(rep.jury.wisdom_of_crowds_active);
    assert(rep.correlation_accuracy_loss > 0.0);
    return 0;
}
