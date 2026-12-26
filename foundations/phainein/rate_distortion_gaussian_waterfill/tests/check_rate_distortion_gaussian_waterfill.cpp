#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <phainein/rate_distortion_gaussian_waterfill.hpp>

int main() {
    using namespace phainein::rate_distortion_gaussian_waterfill;
    // vars = [4, 2, 1, 0.4], D = 2.4 => theta = 0.6667? Wait: if theta = 0.8: min = [0.8, 0.8, 0.8, 0.4] => sum = 2.8!
    // Check D = 2.8 => exact theta = 0.8, active modes = 3, R = 0.5*ln(4*2*1 / 0.8^3) = 0.5*ln(8 / 0.512) = 0.5*ln(15.625)
    WaterfillRDConfig cfg{{{4.0, 2.0, 1.0, 0.4}}, 2.8};
    const auto res = analyze(cfg);
    assert(std::abs(res.water_level_theta - 0.8) < 1e-11);
    assert(res.active_encoded_modes == 3);
    assert(res.distortion_kkt_error < 1e-11);
    assert(std::abs(res.rate_nats - 0.5 * std::log(15.625)) < 1e-11);
    return 0;
}
