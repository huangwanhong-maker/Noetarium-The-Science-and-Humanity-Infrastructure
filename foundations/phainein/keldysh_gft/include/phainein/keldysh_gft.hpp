#pragma once

// phainein::keldysh_gft — Keldysh Non-Equilibrium Contour Green's Functions,
// Exact Fluctuation-Dissipation Theorem (FDT) Violation Diagnostics,
// Exact 2x2 Uhlmann-Jozsa Quantum Fidelity & Bures Metric, and
// Coupled Plural Attracting Basins / Dead-Attractor Escape Dynamics.
//
// Pure header-only C++20, zero I/O, -Wall -Wextra -Werror clean.

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <numeric>
#include <vector>

namespace phainein::keldysh_gft {

inline constexpr double kPi = 3.141592653589793238462643383279502884;

struct KeldyshTwoBathParams {
    double omega0{1.0};       // natural mode frequency
    double gamma_hot{0.3};    // coupling to bath 1 (> 0)
    double temp_hot{2.0};     // temperature of bath 1 (> 0)
    double gamma_cold{0.3};   // coupling to bath 2 (> 0)
    double temp_cold{2.0};    // temperature of bath 2 (> 0)
};

struct KeldyshSpectralPoint {
    double omega{0.0};
    std::complex<double> g_retarded{0.0, 0.0};
    std::complex<double> g_advanced{0.0, 0.0};
    std::complex<double> g_keldysh{0.0, 0.0};
    double spectral_density{0.0};     // A(w) = -2 Im G^R(w) > 0
    double distribution_fn{0.0};      // F(w) = G^K / (G^R - G^A)
    double eq_fdt_ref{0.0};           // coth(w / (2 T_ref))
    double fdt_violation{0.0};        // |F(w) / coth(w/(2 T_ref)) - 1|
    double effective_temperature{0.0};
};

struct KeldyshAuditSummary {
    double spectral_sum_rule{0.0};     // int A(w) dw / (2 pi) -> 1.0
    double mean_fdt_violation{0.0};
    double max_fdt_violation{0.0};
    double heat_current_hot_to_cold{0.0}; // Landauer-Keldysh non-equilibrium flux
    double entropy_production_rate{0.0};  // J_Q * (1/T_cold - 1/T_hot) >= 0
    bool in_equilibrium{false};
};

inline double safe_coth_half(double omega, double temp) {
    const double x = omega / (2.0 * std::max(temp, 1e-9));
    if (std::abs(x) < 1e-6) return 1.0 / (x >= 0.0 ? std::max(x, 1e-9) : std::min(x, -1e-9));
    if (x > 30.0) return 1.0;
    if (x < -30.0) return -1.0;
    return 1.0 / std::tanh(x);
}

// Evaluate Keldysh retarded, advanced, and Keldysh Green's functions at frequency omega
// for a single driven/dissipative bosonic mode coupled to two thermal reservoirs.
inline KeldyshSpectralPoint evaluate_keldysh_point(
    const KeldyshTwoBathParams& p,
    double omega) {

    KeldyshSpectralPoint pt;
    pt.omega = omega;
    const double gtot = std::max(p.gamma_hot + p.gamma_cold, 1e-12);
    const std::complex<double> i_unit(0.0, 1.0);

    pt.g_retarded = 1.0 / std::complex<double>(omega - p.omega0, gtot);
    pt.g_advanced = 1.0 / std::complex<double>(omega - p.omega0, -gtot);
    pt.spectral_density = -2.0 * pt.g_retarded.imag();

    const double c1 = safe_coth_half(omega, p.temp_hot);
    const double c2 = safe_coth_half(omega, p.temp_cold);
    const double f_eff = (p.gamma_hot * c1 + p.gamma_cold * c2) / gtot;

    // Exact Keldysh matrix identity: G^K = F(w) * (G^R - G^A) = -i * A(w) * F(w)
    pt.g_keldysh = f_eff * (pt.g_retarded - pt.g_advanced);
    pt.distribution_fn = f_eff;

    // Reference equilibrium temperature is conductance-weighted average temperature.
    const double t_ref = (p.gamma_hot * p.temp_hot + p.gamma_cold * p.temp_cold) / gtot;
    pt.eq_fdt_ref = safe_coth_half(omega, t_ref);
    if (std::abs(pt.eq_fdt_ref) > 1e-12) {
        pt.fdt_violation = std::abs(f_eff / pt.eq_fdt_ref - 1.0);
    }

    // Invert coth(w / (2 T_eff)) = f_eff -> T_eff = w / (2 * atanh(1 / f_eff))
    if (std::abs(f_eff) > 1.0 + 1e-12 && std::abs(omega) > 1e-12) {
        pt.effective_temperature = omega / (2.0 * std::atanh(1.0 / f_eff));
    } else {
        pt.effective_temperature = t_ref;
    }
    return pt;
}

// Integrate spectral sum rule, FDT violation, and Landauer-Keldysh heat current & EP rate.
inline KeldyshAuditSummary audit_keldysh_mode(
    const KeldyshTwoBathParams& p,
    double omega_half_width = 30.0,
    std::size_t n_grid = 2000) {

    KeldyshAuditSummary sum;
    const double w_min = p.omega0 - omega_half_width;
    const double w_max = p.omega0 + omega_half_width;
    const double dw = (w_max - w_min) / static_cast<double>(n_grid);

    double integral_a = 0.0;
    double heat_current = 0.0;
    double fdt_sum = 0.0;
    std::size_t fdt_count = 0;

    for (std::size_t k = 0; k < n_grid; ++k) {
        const double w = w_min + (static_cast<double>(k) + 0.5) * dw;
        if (std::abs(w) < 1e-4) continue;
        const auto pt = evaluate_keldysh_point(p, w);
        integral_a += pt.spectral_density * dw / (2.0 * kPi);

        // Evaluate FDT violation in the resonant window around omega0
        if (std::abs(w - p.omega0) <= 3.0 * (p.gamma_hot + p.gamma_cold) && w > 0.05) {
            fdt_sum += pt.fdt_violation;
            sum.max_fdt_violation = std::max(sum.max_fdt_violation, pt.fdt_violation);
            ++fdt_count;
        }

        // Landauer-Meir-Wingreen-Keldysh bosonic heat flux from hot bath to cold bath (w > 0):
        // T(w) = 4 gamma_hot gamma_cold |G^R(w)|^2, n_B(w, T) = 0.5 * (coth(w/(2T)) - 1)
        if (w > 1e-3) {
            const double trans = 4.0 * p.gamma_hot * p.gamma_cold * std::norm(pt.g_retarded);
            const double nb_hot = 0.5 * (safe_coth_half(w, p.temp_hot) - 1.0);
            const double nb_cold = 0.5 * (safe_coth_half(w, p.temp_cold) - 1.0);
            heat_current += (w / (2.0 * kPi)) * trans * (nb_hot - nb_cold) * dw;
        }
    }

    sum.spectral_sum_rule = integral_a;
    sum.mean_fdt_violation = (fdt_count > 0) ? (fdt_sum / static_cast<double>(fdt_count)) : 0.0;
    sum.heat_current_hot_to_cold = heat_current;
    sum.entropy_production_rate = heat_current * (1.0 / std::max(p.temp_cold, 1e-9) - 1.0 / std::max(p.temp_hot, 1e-9));
    sum.in_equilibrium = (sum.max_fdt_violation < 1e-9);
    return sum;
}

// ============================================================================
// Exact 2x2 Uhlmann-Jozsa Quantum Fidelity & Bures Metric
// ============================================================================

struct DensityMatrix2x2 {
    std::complex<double> rho00{0.5, 0.0};
    std::complex<double> rho01{0.0, 0.0};
    std::complex<double> rho10{0.0, 0.0};
    std::complex<double> rho11{0.5, 0.0};

    static DensityMatrix2x2 from_bloch(double rx, double ry, double rz) {
        return {
            std::complex<double>(0.5 * (1.0 + rz), 0.0),
            std::complex<double>(0.5 * rx, -0.5 * ry),
            std::complex<double>(0.5 * rx, 0.5 * ry),
            std::complex<double>(0.5 * (1.0 - rz), 0.0)
        };
    }

    double trace() const { return (rho00 + rho11).real(); }

    double determinant() const {
        return (rho00 * rho11 - rho01 * rho10).real();
    }

    double purity() const {
        return (rho00 * rho00 + rho11 * rho11 + 2.0 * rho01 * rho10).real();
    }

    double von_neumann_entropy() const {
        const double disc = std::max(0.0, 1.0 - 4.0 * std::max(0.0, determinant()));
        const double l1 = 0.5 * (1.0 + std::sqrt(disc));
        const double l2 = 0.5 * (1.0 - std::sqrt(disc));
        double h = 0.0;
        if (l1 > 1e-15) h -= l1 * std::log(l1);
        if (l2 > 1e-15) h -= l2 * std::log(l2);
        return h;
    }
};

// Exact Uhlmann-Jozsa fidelity F(rho, sigma) = Tr(rho sigma) + 2 sqrt(det(rho) det(sigma))
// for 2x2 density matrices (Jozsa 1994, Hubner 1992).
inline double uhlmann_fidelity_2x2(const DensityMatrix2x2& rho, const DensityMatrix2x2& sigma) {
    const double tr_prod = (rho.rho00 * sigma.rho00
                          + rho.rho01 * sigma.rho10
                          + rho.rho10 * sigma.rho01
                          + rho.rho11 * sigma.rho11).real();
    const double d_rho = std::max(0.0, rho.determinant());
    const double d_sig = std::max(0.0, sigma.determinant());
    const double f = tr_prod + 2.0 * std::sqrt(d_rho * d_sig);
    return std::clamp(f, 0.0, 1.0);
}

// Bures metric d_B(rho, sigma) = sqrt(2 * (1 - sqrt(F(rho, sigma)))).
inline double bures_distance_2x2(const DensityMatrix2x2& rho, const DensityMatrix2x2& sigma) {
    const double f = uhlmann_fidelity_2x2(rho, sigma);
    return std::sqrt(std::max(0.0, 2.0 * (1.0 - std::sqrt(f))));
}

// ============================================================================
// Coupled Plural Attracting Basins & Dead-Attractor Escape Dynamics
// ============================================================================

struct AttractorWell {
    double center{0.0};
    double depth{1.0};
    double width{0.5};
    bool is_dead_attractor{false};
};

struct PluralBasinReport {
    std::vector<std::size_t> basin_counts;
    double dead_capture_fraction{0.0};
    double plural_shannon_diversity{0.0};
    double dead_escape_barrier{0.0};
    bool escaped_dead_attractor{false};
};

inline double evaluate_landscape_potential(
    double x,
    const std::vector<AttractorWell>& wells,
    double confining_quad = 0.05) {

    double u = confining_quad * x * x;
    for (const auto& w : wells) {
        const double z = (x - w.center) / std::max(w.width, 1e-6);
        u -= w.depth * std::exp(-0.5 * z * z);
    }
    return u;
}

inline double evaluate_landscape_gradient(
    double x,
    const std::vector<AttractorWell>& wells,
    double confining_quad = 0.05) {

    double g = 2.0 * confining_quad * x;
    for (const auto& w : wells) {
        const double inv_w2 = 1.0 / (std::max(w.width, 1e-6) * std::max(w.width, 1e-6));
        const double dx = x - w.center;
        g += w.depth * dx * inv_w2 * std::exp(-0.5 * dx * dx * inv_w2);
    }
    return g;
}

// Simulate deterministic + controlled exploration kick ensemble across coupled attracting basins.
inline PluralBasinReport analyze_plural_basins(
    const std::vector<AttractorWell>& wells,
    const std::vector<double>& initial_states,
    double exploration_impulse = 0.0,
    double dt = 0.02,
    std::size_t steps = 400) {

    PluralBasinReport rep;
    const std::size_t K = wells.size();
    if (K == 0 || initial_states.empty()) return rep;
    rep.basin_counts.assign(K, 0);

    // Compute exact energy barrier separating the first dead attractor from the nearest live attractor.
    std::size_t dead_idx = K;
    std::size_t live_idx = K;
    for (std::size_t k = 0; k < K; ++k) {
        if (wells[k].is_dead_attractor && dead_idx == K) dead_idx = k;
        if (!wells[k].is_dead_attractor && live_idx == K) live_idx = k;
    }
    if (dead_idx < K && live_idx < K) {
        const double x0 = wells[dead_idx].center;
        const double x1 = wells[live_idx].center;
        const double u_dead = evaluate_landscape_potential(x0, wells);
        double u_saddle = u_dead;
        for (std::size_t s = 0; s <= 400; ++s) {
            const double t = static_cast<double>(s) / 400.0;
            const double x = x0 + t * (x1 - x0);
            u_saddle = std::max(u_saddle, evaluate_landscape_potential(x, wells));
        }
        rep.dead_escape_barrier = std::max(0.0, u_saddle - u_dead);
    }

    // Evolve ensemble with optional directional escape impulse applied at t = 0.
    for (double x_init : initial_states) {
        double x = x_init + exploration_impulse;
        for (std::size_t s = 0; s < steps; ++s) {
            x -= dt * evaluate_landscape_gradient(x, wells);
        }
        std::size_t best_k = 0;
        double best_dist = std::abs(x - wells[0].center);
        for (std::size_t k = 1; k < K; ++k) {
            const double d = std::abs(x - wells[k].center);
            if (d < best_dist) {
                best_dist = d;
                best_k = k;
            }
        }
        ++rep.basin_counts[best_k];
    }

    const double total = static_cast<double>(initial_states.size());
    std::size_t dead_captured = 0;
    std::size_t live_total = 0;
    for (std::size_t k = 0; k < K; ++k) {
        if (wells[k].is_dead_attractor) dead_captured += rep.basin_counts[k];
        else live_total += rep.basin_counts[k];
    }
    rep.dead_capture_fraction = static_cast<double>(dead_captured) / total;

    if (live_total > 0) {
        double h = 0.0;
        for (std::size_t k = 0; k < K; ++k) {
            if (!wells[k].is_dead_attractor && rep.basin_counts[k] > 0) {
                const double p = static_cast<double>(rep.basin_counts[k]) / static_cast<double>(live_total);
                h -= p * std::log(p);
            }
        }
        rep.plural_shannon_diversity = h;
    }
    rep.escaped_dead_attractor = (rep.dead_capture_fraction < 0.25);
    return rep;
}

} // namespace phainein::keldysh_gft
