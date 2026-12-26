#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace klimax::constitutive_reentry_helix {

struct ReentryConfig {
    double retention_rho = 0.72;       // memory retention rho in (0, 1)
    double coupling_kappa = 0.55;      // constitutive feedback kappa >= 0
    double e_act = 1.0;                // activation energy barrier
    double e_cyc = 3.0;                // cyclic driving energy
    double e_erase = 5.0;              // thermal/erosive erasure threshold > e_act
    double info_inflow = 1.0;          // per-cycle structural novelty I_0 > 0
    double initial_complexity = 1.0;   // initial state complexity C_0 >= 0
    std::size_t cycles = 12;           // number of re-entry cycles N >= 1
};

struct ReentrySweepPoint {
    double e_cyc = 0.0;
    double goldilocks_factor = 0.0;
    double growth_factor = 0.0;
    double helix_complexity = 0.0;
    double archive_complexity = 0.0;
};

struct ReentryResult {
    bool in_goldilocks_band = false;
    bool anti_arrest_active = false;
    bool remelt_erased = false;
    double e_optimal = 0.0;
    double goldilocks_factor = 0.0;
    double effective_coupling_g = 0.0;
    double growth_factor_lambda = 0.0;
    double anti_arrest_margin = 0.0;
    double passive_archive_ceiling = 0.0;
    double passive_archive_cn = 0.0;
    double helix_complexity_cn = 0.0;
    double remelt_complexity_cn = 0.0;
    double expansion_ratio = 1.0;
    std::vector<double> cycle_helix;
    std::vector<double> cycle_archive;
    std::vector<ReentrySweepPoint> energy_sweep;
};

inline double goldilocks_dome(double e_cyc, double e_act, double e_erase) noexcept {
    if (e_erase <= e_act) return 0.0;
    if (e_cyc <= e_act || e_cyc >= e_erase) return 0.0;
    const double span = e_erase - e_act;
    const double num = (e_cyc - e_act) * (e_erase - e_cyc);
    return 4.0 * num / (span * span);
}

inline double iterate_closed_form(double lam, double c0, double i0, std::size_t n) noexcept {
    if (n == 0) return c0;
    if (std::abs(lam - 1.0) < 1e-12) {
        return c0 + static_cast<double>(n) * i0;
    }
    const double p = std::pow(lam, static_cast<double>(n));
    return p * c0 + i0 * (p - 1.0) / (lam - 1.0);
}

inline ReentryResult analyze(const ReentryConfig& cfg) {
    const double rho = std::clamp(cfg.retention_rho, 0.01, 0.995);
    const double kappa = std::max(0.0, cfg.coupling_kappa);
    const double e_act = std::max(0.05, cfg.e_act);
    const double e_erase = std::max(e_act + 0.2, cfg.e_erase);
    const double e_cyc = std::max(0.0, cfg.e_cyc);
    const double i0 = std::max(1e-6, cfg.info_inflow);
    const double c0 = std::max(0.0, cfg.initial_complexity);
    const std::size_t N = std::clamp<std::size_t>(cfg.cycles, 1, 40);

    ReentryResult out;
    out.e_optimal = 0.5 * (e_act + e_erase);
    out.in_goldilocks_band = (e_cyc > e_act) && (e_cyc < e_erase);
    out.remelt_erased = (e_cyc >= e_erase);
    out.goldilocks_factor = goldilocks_dome(e_cyc, e_act, e_erase);
    out.effective_coupling_g = kappa * rho * out.goldilocks_factor;

    const double eff_rho = out.remelt_erased ? 0.0 : rho;
    out.growth_factor_lambda = eff_rho + out.effective_coupling_g;
    out.anti_arrest_margin = out.growth_factor_lambda - 1.0;
    out.anti_arrest_active = out.growth_factor_lambda > 1.0;

    out.passive_archive_ceiling = i0 / (1.0 - rho);
    out.passive_archive_cn = iterate_closed_form(rho, c0, i0, N);
    out.helix_complexity_cn = iterate_closed_form(out.growth_factor_lambda, c0, i0, N);
    out.remelt_complexity_cn = i0;
    out.expansion_ratio = out.helix_complexity_cn / std::max(1e-12, out.passive_archive_cn);

    out.cycle_helix.reserve(N + 1);
    out.cycle_archive.reserve(N + 1);
    for (std::size_t k = 0; k <= N; ++k) {
        out.cycle_helix.push_back(iterate_closed_form(out.growth_factor_lambda, c0, i0, k));
        out.cycle_archive.push_back(iterate_closed_form(rho, c0, i0, k));
    }

    const double e_lo = 0.4 * e_act;
    const double e_hi = 1.25 * e_erase;
    const std::size_t M = 33;
    out.energy_sweep.reserve(M);
    for (std::size_t i = 0; i < M; ++i) {
        const double t = static_cast<double>(i) / static_cast<double>(M - 1);
        const double ec = e_lo + t * (e_hi - e_lo);
        const double gf = goldilocks_dome(ec, e_act, e_erase);
        const double g_loc = kappa * rho * gf;
        const double lam_loc = (ec >= e_erase ? 0.0 : rho) + g_loc;
        ReentrySweepPoint pt;
        pt.e_cyc = ec;
        pt.goldilocks_factor = gf;
        pt.growth_factor = lam_loc;
        pt.helix_complexity = iterate_closed_form(lam_loc, c0, i0, N);
        pt.archive_complexity = out.passive_archive_cn;
        out.energy_sweep.push_back(pt);
    }
    return out;
}

} // namespace klimax::constitutive_reentry_helix
