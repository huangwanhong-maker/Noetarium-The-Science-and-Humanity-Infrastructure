#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace phainein {

struct Markowitz2AssetParams {
    double mu1 = 0.08;
    double mu2 = 0.14;
    double sigma1 = 0.12;
    double sigma2 = 0.24;
    double rho = 0.20;
    double risk_free_rate = 0.03;
    double target_return = 0.11;
};

struct Markowitz2AssetResult {
    double merton_A = 0.0;
    double merton_B = 0.0;
    double merton_C = 0.0;
    double merton_Delta = 0.0;
    double w_gmv_1 = 0.0;
    double w_gmv_2 = 0.0;
    double mu_gmv = 0.0;
    double sigma_gmv = 0.0;
    double w_tan_1 = 0.0;
    double w_tan_2 = 0.0;
    double mu_tan = 0.0;
    double sigma_tan = 0.0;
    double max_sharpe = 0.0;
    double target_w1 = 0.0;
    double target_w2 = 0.0;
    double target_sigma = 0.0;
    double two_fund_alpha = 0.0;
    double hyperbola_residual = 0.0;
    double tangency_kkt_residual = 0.0;
    bool gmv_dominates_individuals = false;
    std::array<double, 9> frontier_sigma{};
    std::array<double, 9> frontier_mu{};
};

[[nodiscard]] inline Markowitz2AssetResult solve_markowitz_2asset(
    const Markowitz2AssetParams& p) noexcept {
    const double s1 = std::max(1e-4, p.sigma1);
    const double s2 = std::max(1e-4, p.sigma2);
    const double rho = std::clamp(p.rho, -0.95, 0.95);
    const double mu1 = p.mu1;
    const double mu2 = (std::abs(p.mu2 - p.mu1) < 1e-6) ? (p.mu1 + 0.01) : p.mu2;
    const double rf = p.risk_free_rate;

    const double v11 = s1 * s1;
    const double v22 = s2 * s2;
    const double v12 = rho * s1 * s2;
    const double det = v11 * v22 - v12 * v12;

    // Exact inverse of 2x2 covariance matrix
    const double inv11 = v22 / det;
    const double inv22 = v11 / det;
    const double inv12 = -v12 / det;

    // Merton scalars: A = 1^T S^-1 1, B = 1^T S^-1 mu, C = mu^T S^-1 mu
    const double A = inv11 + 2.0 * inv12 + inv22;
    const double B = (inv11 + inv12) * mu1 + (inv12 + inv22) * mu2;
    const double C = inv11 * mu1 * mu1 + 2.0 * inv12 * mu1 * mu2 + inv22 * mu2 * mu2;
    const double Delta = A * C - B * B;

    // Exact GMV portfolio
    const double wg1 = (inv11 + inv12) / A;
    const double wg2 = (inv12 + inv22) / A;
    const double mu_gmv = B / A;
    const double var_gmv = 1.0 / A;
    const double sig_gmv = std::sqrt(std::max(0.0, var_gmv));

    // Exact Tangency portfolio for excess returns e = mu - rf * 1
    const double e1 = mu1 - rf;
    const double e2 = mu2 - rf;
    const double z1 = inv11 * e1 + inv12 * e2;
    const double z2 = inv12 * e1 + inv22 * e2;
    const double z_sum = z1 + z2;
    const double safe_z_sum = (std::abs(z_sum) < 1e-12) ? (z_sum >= 0.0 ? 1e-12 : -1e-12) : z_sum;
    const double wt1 = z1 / safe_z_sum;
    const double wt2 = z2 / safe_z_sum;
    const double mu_tan = wt1 * mu1 + wt2 * mu2;
    const double var_tan = wt1 * wt1 * v11 + 2.0 * wt1 * wt2 * v12 + wt2 * wt2 * v22;
    const double sig_tan = std::sqrt(std::max(1e-16, var_tan));
    const double max_sharpe = (mu_tan - rf) / sig_tan;

    // KKT check: Sigma * w_tan == (1 / z_sum) * (mu - rf * 1)
    const double sw1 = v11 * wt1 + v12 * wt2;
    const double sw2 = v12 * wt1 + v22 * wt2;
    const double scale = 1.0 / safe_z_sum;
    const double kkt_res = std::max(std::abs(sw1 - scale * e1), std::abs(sw2 - scale * e2));

    // Target portfolio via Two-Fund Separation
    const double denom_sep = mu_tan - mu_gmv;
    const double alpha =
        (std::abs(denom_sep) > 1e-12) ? ((p.target_return - mu_gmv) / denom_sep) : 0.0;
    const double tw1 = (1.0 - alpha) * wg1 + alpha * wt1;
    const double tw2 = (1.0 - alpha) * wg2 + alpha * wt2;
    const double tvar_direct = tw1 * tw1 * v11 + 2.0 * tw1 * tw2 * v12 + tw2 * tw2 * v22;
    const double tvar_hyper =
        (A * p.target_return * p.target_return - 2.0 * B * p.target_return + C) / Delta;

    Markowitz2AssetResult out{};
    out.merton_A = A;
    out.merton_B = B;
    out.merton_C = C;
    out.merton_Delta = Delta;
    out.w_gmv_1 = wg1;
    out.w_gmv_2 = wg2;
    out.mu_gmv = mu_gmv;
    out.sigma_gmv = sig_gmv;
    out.w_tan_1 = wt1;
    out.w_tan_2 = wt2;
    out.mu_tan = mu_tan;
    out.sigma_tan = sig_tan;
    out.max_sharpe = max_sharpe;
    out.target_w1 = tw1;
    out.target_w2 = tw2;
    out.target_sigma = std::sqrt(std::max(0.0, tvar_direct));
    out.two_fund_alpha = alpha;
    out.hyperbola_residual = std::abs(tvar_direct - tvar_hyper);
    out.tangency_kkt_residual = kkt_res;
    out.gmv_dominates_individuals = (sig_gmv <= std::min(s1, s2) + 1e-12);

    const double mu_lo = std::min({mu1, mu2, mu_gmv});
    const double mu_hi = std::max({mu1, mu2, mu_tan, p.target_return});
    for (std::size_t i = 0; i < 9; ++i) {
        const double frac = static_cast<double>(i) / 8.0;
        const double m = mu_lo + frac * (mu_hi - mu_lo);
        const double v = std::max(0.0, (A * m * m - 2.0 * B * m + C) / Delta);
        out.frontier_mu[i] = m;
        out.frontier_sigma[i] = std::sqrt(v);
    }
    return out;
}

}  // namespace phainein
