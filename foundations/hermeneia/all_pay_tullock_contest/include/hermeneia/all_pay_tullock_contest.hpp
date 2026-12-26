#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace hermeneia::all_pay_tullock_contest {

struct TullockConfig {
    std::size_t contestants_n = 4;     // n >= 2
    double prize_v = 100.0;            // V > 0
    double decisiveness_r = 1.0;       // r in (0, n/(n-1)]
    double asym_v1 = 120.0;            // 2-player asymmetric prize V1
    double asym_v2 = 80.0;             // 2-player asymmetric prize V2
};

struct TullockSweepPoint {
    double r = 0.0;
    double dissipation_ratio = 0.0;
    double net_player_surplus = 0.0;
};

struct TullockResult {
    double r_max_pure_nash = 0.0;       // n / (n - 1)
    double effective_r = 0.0;
    double individual_effort = 0.0;     // r(n-1)V / n^2
    double total_dissipation = 0.0;     // r(n-1)V / n
    double dissipation_ratio = 0.0;     // r(n-1) / n in (0, 1]
    double per_player_surplus = 0.0;    // (V/n)*(1 - r(n-1)/n)
    double total_net_surplus = 0.0;     // V*(1 - dissipation_ratio)
    double asym_x1 = 0.0;
    double asym_x2 = 0.0;
    double asym_p1 = 0.0;
    double asym_total_dissipation = 0.0;
    std::vector<TullockSweepPoint> r_sweep;
};

inline TullockResult analyze(const TullockConfig& cfg) {
    const std::size_t n = std::clamp<std::size_t>(cfg.contestants_n, 2, 32);
    const double dn = static_cast<double>(n);
    const double V = std::max(1.0, cfg.prize_v);
    const double r_max = dn / (dn - 1.0);
    const double r = std::clamp(cfg.decisiveness_r, 0.05, r_max);

    TullockResult out;
    out.r_max_pure_nash = r_max;
    out.effective_r = r;
    out.individual_effort = r * (dn - 1.0) * V / (dn * dn);
    out.total_dissipation = dn * out.individual_effort;
    out.dissipation_ratio = r * (dn - 1.0) / dn;
    out.per_player_surplus = (V / dn) - out.individual_effort;
    out.total_net_surplus = V - out.total_dissipation;

    const double v1 = std::max(1.0, cfg.asym_v1);
    const double v2 = std::max(1.0, cfg.asym_v2);
    const double vsum = v1 + v2;
    out.asym_x1 = (v1 * v1 * v2) / (vsum * vsum);
    out.asym_x2 = (v1 * v2 * v2) / (vsum * vsum);
    out.asym_p1 = v1 / vsum;
    out.asym_total_dissipation = out.asym_x1 + out.asym_x2; // == v1*v2/(v1+v2)

    const std::size_t M = 25;
    out.r_sweep.reserve(M);
    for (std::size_t i = 0; i < M; ++i) {
        const double rs = 0.05 + (r_max - 0.05) * static_cast<double>(i) / static_cast<double>(M - 1);
        const double dr = rs * (dn - 1.0) / dn;
        const double ps = (V / dn) * (1.0 - dr);
        out.r_sweep.push_back({rs, dr, ps});
    }
    return out;
}

} // namespace hermeneia::all_pay_tullock_contest
