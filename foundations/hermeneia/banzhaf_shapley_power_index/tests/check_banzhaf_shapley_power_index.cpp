#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <hermeneia/banzhaf_shapley_power_index.hpp>

int main() {
    using namespace hermeneia::banzhaf_shapley_power_index;
    // Classic UN/EEC dummy-player test: weights [4, 4, 4, 1], quota 7 => voter 3 is a pure dummy (0 swings!)
    VotingGameConfig cfg{{{4, 4, 4, 1}}, 7};
    const auto res = analyze(cfg);
    assert(std::abs(res.shapley_sum - 1.0) < 1e-12);
    assert(std::abs(res.banzhaf_sum - 1.0) < 1e-12);
    assert(res.dummy_count == 1);
    assert(res.banzhaf_swings[3] == 0);
    return 0;
}
