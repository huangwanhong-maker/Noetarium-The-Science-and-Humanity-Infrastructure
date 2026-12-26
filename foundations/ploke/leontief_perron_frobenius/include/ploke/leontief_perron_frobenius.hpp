#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace ploke::leontief_perron_frobenius {

struct LeontiefConfig {
    // 3-sector input-output technical coefficients A (non-negative, rho(A) < 1)
    double a_diag = 0.20;
    double a_off = 0.15;
    std::array<double, 3> final_demand{{100.0, 80.0, 60.0}};
};

struct LeontiefResult {
    double perron_root = 0.0;        // exact a_diag + 2*a_off for symmetric 3x3!
    bool hawkins_simon_holds = false; // rho(A) < 1
    double det_i_minus_a = 0.0;
    double total_demand = 0.0;
    double total_gross_output = 0.0;
    double aggregate_multiplier = 0.0;
    double neumann_series_error = 0.0; // ||(I-A)^(-1) d - sum_{k=0}^{30} A^k d||_1
    std::array<double, 3> gross_output{{0.0, 0.0, 0.0}};
    std::array<double, 3> sector_multipliers{{0.0, 0.0, 0.0}};
};

inline LeontiefResult analyze(const LeontiefConfig& cfg) {
    const double ad = std::clamp(cfg.a_diag, 0.01, 0.45);
    const double ao = std::clamp(cfg.a_off, 0.01, 0.24);
    const double rho = ad + 2.0 * ao; // exact Perron-Frobenius eigenvalue of circulant 3x3 A!
    const double p = 1.0 - ad;
    const double q = -ao;
    // M = I - A has diagonal p, off-diagonal q.
    // Exact inverse of symmetric 3x3 circulant: eigenvalues are (p + 2q) = 1 - rho and (p - q) = 1 - ad + ao (mult 2)!
    const double ev1 = p + 2.0 * q; // 1 - rho > 0
    const double ev2 = p - q;       // 1 - ad + ao > 0
    const double detM = ev1 * ev2 * ev2;
    const double inv_diag = (1.0 / (3.0 * ev1)) + (2.0 / (3.0 * ev2));
    const double inv_off  = (1.0 / (3.0 * ev1)) - (1.0 / (3.0 * ev2));

    LeontiefResult out;
    out.perron_root = rho;
    out.hawkins_simon_holds = (rho < 1.0);
    out.det_i_minus_a = detM;

    const auto& d = cfg.final_demand;
    const double dsum = d[0] + d[1] + d[2];
    out.total_demand = dsum;
    for (std::size_t i = 0; i < 3; ++i) {
        out.gross_output[i] = inv_diag * d[i] + inv_off * (dsum - d[i]);
        out.total_gross_output += out.gross_output[i];
        out.sector_multipliers[i] = inv_diag + 2.0 * inv_off; // == 1 / (1 - rho)!
    }
    out.aggregate_multiplier = out.total_gross_output / std::max(1e-12, dsum);

    // Verify 40-term Neumann series sum_{k=0}^{39} A^k d matches exact (I-A)^(-1) d
    std::array<double, 3> cur = d, acc = d;
    for (int k = 1; k < 40; ++k) {
        const double cs = cur[0] + cur[1] + cur[2];
        std::array<double, 3> nxt{};
        for (std::size_t i = 0; i < 3; ++i) {
            nxt[i] = ad * cur[i] + ao * (cs - cur[i]);
            acc[i] += nxt[i];
        }
        cur = nxt;
    }
    double err = 0.0;
    for (std::size_t i = 0; i < 3; ++i) err += std::abs(acc[i] - out.gross_output[i]);
    out.neumann_series_error = err;
    return out;
}

} // namespace ploke::leontief_perron_frobenius
