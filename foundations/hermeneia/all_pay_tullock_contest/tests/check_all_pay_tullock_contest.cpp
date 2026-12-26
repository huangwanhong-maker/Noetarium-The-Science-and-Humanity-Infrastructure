#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <hermeneia/all_pay_tullock_contest.hpp>

int main() {
    using namespace hermeneia::all_pay_tullock_contest;
    TullockConfig cfg{4, 100.0, 1.0, 120.0, 80.0};
    const auto res = analyze(cfg);
    assert(std::abs(res.dissipation_ratio - 0.75) < 1e-12);
    assert(std::abs(res.total_dissipation - 75.0) < 1e-12);
    assert(std::abs(res.total_net_surplus - 25.0) < 1e-12);
    assert(std::abs(res.asym_total_dissipation - 48.0) < 1e-12);

    // Exact 100% dissipation limit r = n/(n-1)
    cfg.decisiveness_r = 4.0 / 3.0;
    const auto full = analyze(cfg);
    assert(std::abs(full.dissipation_ratio - 1.0) < 1e-12);
    assert(std::abs(full.per_player_surplus) < 1e-12);
    return 0;
}
