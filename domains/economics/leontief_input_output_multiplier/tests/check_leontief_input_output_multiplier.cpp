#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <economics/leontief_input_output_multiplier.hpp>
int main() {
    const auto rep = economics::leontief_input_output_multiplier::evaluate({});
    assert(std::abs(rep.intermediate_output_share - 0.5) < 1e-12);
    return 0;
}
