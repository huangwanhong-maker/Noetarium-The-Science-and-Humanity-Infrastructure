#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <economics/fisher_efficiency_macro_est.hpp>

int main() {
    economics::fisher_efficiency_macro_est::MacroEstimatorConfig cfg;
    const auto rep = economics::fisher_efficiency_macro_est::evaluate(cfg);
    assert(std::abs(rep.crlb_std_error - 0.2) < 1e-12);
    return 0;
}
