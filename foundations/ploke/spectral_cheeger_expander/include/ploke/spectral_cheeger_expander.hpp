#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace ploke::spectral_cheeger_expander {

struct ExpanderConfig {
    std::size_t degree_d = 6;       // d >= 3
    double second_eig_lam = 4.2;    // |lambda_2| in (0, d)
    std::size_t vertices_n = 1000;  // N >= 16
    double subset_frac_s = 0.25;    // |S|/N in (0, 0.5]
    double subset_frac_t = 0.25;    // |T|/N in (0, 0.5]
};

struct ExpanderSweepPoint {
    double lam_ratio = 0.0; // lambda / d
    double mixing_steps = 0.0;
    double edge_discrepancy = 0.0;
};

struct ExpanderResult {
    double alon_boppana_ramanujan = 0.0; // 2 * sqrt(d - 1)
    bool is_ramanujan = false;
    double spectral_gap_norm = 0.0;      // 1 - lam / d
    double cheeger_lower = 0.0;          // (d - lam) / 2
    double cheeger_upper = 0.0;          // sqrt(2 * d * (d - lam))
    double mixing_time_bound = 0.0;      // ln(N) / ln(d / lam)
    double expected_edges_st = 0.0;      // (d / N) * |S| * |T|
    double eml_discrepancy_bound = 0.0;  // lam * sqrt(|S| * |T|)
    double relative_discrepancy = 0.0;   // eml / expected
    std::vector<ExpanderSweepPoint> spectral_sweep;
};

inline ExpanderResult analyze(const ExpanderConfig& cfg) {
    const std::size_t d = std::clamp<std::size_t>(cfg.degree_d, 3, 24);
    const double dd = static_cast<double>(d);
    const double lam = std::clamp(cfg.second_eig_lam, 0.2, dd - 0.1);
    const double N = static_cast<double>(std::clamp<std::size_t>(cfg.vertices_n, 16, 100000));
    const double fs = std::clamp(cfg.subset_frac_s, 0.05, 0.5);
    const double ft = std::clamp(cfg.subset_frac_t, 0.05, 0.5);
    const double s_sz = fs * N;
    const double t_sz = ft * N;

    ExpanderResult out;
    out.alon_boppana_ramanujan = 2.0 * std::sqrt(dd - 1.0);
    out.is_ramanujan = (lam <= out.alon_boppana_ramanujan + 1e-12);
    out.spectral_gap_norm = 1.0 - lam / dd;
    out.cheeger_lower = 0.5 * (dd - lam);
    out.cheeger_upper = std::sqrt(2.0 * dd * (dd - lam));
    out.mixing_time_bound = std::log(N) / std::log(dd / lam);
    out.expected_edges_st = (dd / N) * s_sz * t_sz;
    out.eml_discrepancy_bound = lam * std::sqrt(s_sz * t_sz);
    out.relative_discrepancy = out.eml_discrepancy_bound / std::max(1e-12, out.expected_edges_st);

    const std::size_t M = 25;
    out.spectral_sweep.reserve(M);
    for (std::size_t i = 0; i < M; ++i) {
        const double lr = 0.30 + 0.65 * static_cast<double>(i) / static_cast<double>(M - 1);
        const double ls = lr * dd;
        const double tmix = std::log(N) / std::log(1.0 / lr);
        const double disc = (ls * std::sqrt(s_sz * t_sz)) / std::max(1e-12, out.expected_edges_st);
        out.spectral_sweep.push_back({lr, tmix, disc});
    }
    return out;
}

} // namespace ploke::spectral_cheeger_expander
