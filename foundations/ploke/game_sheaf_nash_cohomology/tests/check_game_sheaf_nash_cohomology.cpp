#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <ploke/game_sheaf_nash_cohomology.hpp>

int main() {
    using namespace ploke::game_sheaf_nash_cohomology;
    // Frustrated 3-cycle: mu = -1 => det = 4 * w01*w12*w20, H^0 = 0, H^1 = 1
    SheafGameConfig frust{1.0, 1.0, -1.0, 1.0, 1.0, 1.0};
    const auto rf = analyze(frust);
    assert(std::abs(rf.det_laplacian - 4.0) < 1e-11);
    assert(std::abs(rf.det_laplacian - rf.exact_det_formula) < 1e-11);
    assert(rf.h0_dim == 0 && rf.h1_obstruction == 1);
    assert(std::abs(rf.lambda_min - 1.0) < 1e-11);

    // Harmonious 3-cycle: mu = +1 => det = 0, H^0 = 1, H^1 = 0
    SheafGameConfig harm{1.0, 1.0, 1.0, 2.0, 1.5, 0.8};
    const auto rh = analyze(harm);
    assert(std::abs(rh.det_laplacian) < 1e-11);
    assert(rh.h0_dim == 1 && rh.h1_obstruction == 0);
    assert(std::abs(rh.lambda_min) < 1e-11);
    return 0;
}
