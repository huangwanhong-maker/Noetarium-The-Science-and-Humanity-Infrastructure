#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <urban/expander_transit_mixing.hpp>

int main() {
    urban::expander_transit_mixing::TransitExpanderConfig cfg;
    const auto rep = urban::expander_transit_mixing::evaluate(cfg);
    assert(rep.exp.is_ramanujan);
    assert(rep.ramanujan_margin > 0.0);
    return 0;
}
