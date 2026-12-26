#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace klimax::gibrat_kesten_zipf_tail {

struct ZipfConfig {
    double min_share_smin = 0.05; // reflecting floor s_min in (0, 0.5) => Gabaix zeta = 1/(1 - s_min)
    double largest_city_pop = 10.0; // millions
    std::size_t rank_count = 16;
};

struct ZipfRankPoint {
    std::size_t rank = 1;
    double size_gabaix = 0.0;
    double size_pure_zipf = 0.0;
};

struct ZipfResult {
    double gabaix_exponent_zeta = 1.0; // 1 / (1 - s_min) >= 1
    double top2_ratio = 0.0;           // (1/2)^(1/zeta)
    double top10_share = 0.0;
    double gini_pareto = 0.0;          // 1 / (2*zeta - 1)
    double mean_over_min = 0.0;        // zeta / (zeta - 1) for zeta > 1
    std::vector<ZipfRankPoint> rank_curve;
};

inline ZipfResult analyze(const ZipfConfig& cfg) {
    const double smin = std::clamp(cfg.min_share_smin, 0.01, 0.45);
    const double s1 = std::max(0.5, cfg.largest_city_pop);
    const std::size_t K = std::clamp<std::size_t>(cfg.rank_count, 5, 40);

    const double zeta = 1.0 / (1.0 - smin);
    ZipfResult out;
    out.gabaix_exponent_zeta = zeta;
    out.top2_ratio = std::pow(2.0, -1.0 / zeta);
    out.gini_pareto = 1.0 / (2.0 * zeta - 1.0);
    out.mean_over_min = zeta / std::max(1e-9, zeta - 1.0);

    double tot = 0.0, top3 = 0.0;
    out.rank_curve.reserve(K);
    for (std::size_t r = 1; r <= K; ++r) {
        const double sg = s1 * std::pow(static_cast<double>(r), -1.0 / zeta);
        const double sz = s1 / static_cast<double>(r);
        tot += sg;
        if (r <= 3) top3 += sg;
        out.rank_curve.push_back({r, sg, sz});
    }
    out.top10_share = top3 / std::max(1e-12, tot);
    return out;
}

} // namespace klimax::gibrat_kesten_zipf_tail
