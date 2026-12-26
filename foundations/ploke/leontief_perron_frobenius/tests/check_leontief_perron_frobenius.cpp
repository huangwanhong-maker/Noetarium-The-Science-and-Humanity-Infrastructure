#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <ploke/leontief_perron_frobenius.hpp>
int main() {
    const auto r = ploke::leontief_perron_frobenius::analyze({0.20, 0.15, {{100.0, 80.0, 60.0}}});
    assert(r.hawkins_simon_holds);
    assert(std::abs(r.perron_root - 0.50) < 1e-12);
    assert(std::abs(r.aggregate_multiplier - 2.0) < 1e-12);
    assert(r.neumann_series_error < 1e-9);
    return 0;
}
