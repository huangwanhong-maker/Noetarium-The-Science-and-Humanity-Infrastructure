#pragma once

// klimax::optimal_transport — Log-Domain Stabilized Sinkhorn-Knopp Entropic
// Optimal Transport, Kantorovich Dual Potentials, Debiased Sinkhorn Divergence,
// Maas Discrete Wasserstein-2 / JKO Free-Energy Gradient Flows, and Finite-State
// Potential Mean-Field Games (Coupled Backward HJB + Forward FPK).
//
// Pure header-only C++20, zero I/O, -Wall -Wextra -Werror clean.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <vector>

namespace klimax::optimal_transport {

struct SinkhornResult {
    std::vector<std::vector<double>> plan;
    std::vector<double> f_dual; // source Kantorovich potential
    std::vector<double> g_dual; // target Kantorovich potential
    double transport_cost{0.0};       // <C, Pi*>
    double entropic_objective{0.0};   // <C, Pi*> + eps * sum Pi*(ln Pi* - 1)
    double dual_objective{0.0};       // <f, mu> + <g, nu> - eps * sum exp((f+g-C)/eps)
    double duality_gap{0.0};
    double row_marginal_l1{0.0};
    double col_marginal_l1{0.0};
    std::size_t iterations{0};
    bool converged{false};
};

struct FreeEnergyFlowSnapshot {
    std::size_t step{0};
    std::vector<double> density;
    double free_energy{0.0};
    double dissipation_rate{0.0}; // -dF/dt >= 0
    double total_mass{1.0};
};

struct FreeEnergyFlowResult {
    std::vector<FreeEnergyFlowSnapshot> trajectory;
    std::vector<double> final_density;
    double initial_free_energy{0.0};
    double final_free_energy{0.0};
    double max_mass_drift{0.0};
    bool strictly_monotone{true};
};

struct PotentialMFGConfig {
    std::vector<double> initial_density;             // m_0 in Delta_N
    std::vector<double> base_potential;              // V_i (amenity/cost)
    std::vector<std::vector<double>> move_cost;      // c(i, j) >= 0
    double congestion_gamma{1.0};                    // >0 congestion, <0 agglomeration
    double temperature{0.25};                        // entropic logit scale tau > 0
    std::size_t horizon{12};
    std::size_t max_fp_iters{400};
    double damping{0.35};
    double tol{1e-9};
};

struct PotentialMFGResult {
    std::vector<std::vector<double>> densities; // [t][i], size horizon + 1
    std::vector<std::vector<double>> values;    // [t][i], size horizon + 1
    std::vector<double> terminal_density;
    double fixed_point_residual{0.0};
    double terminal_entropy{0.0};
    double terminal_herfindahl{0.0};
    double social_cost{0.0};
    double mass_drift{0.0};
    std::size_t iterations{0};
    bool converged{false};
};

namespace detail {

inline double log_sum_exp(const std::vector<double>& xs) {
    if (xs.empty()) return -std::numeric_limits<double>::infinity();
    double m = *std::max_element(xs.begin(), xs.end());
    if (!std::isfinite(m)) return m;
    double s = 0.0;
    for (double x : xs) s += std::exp(x - m);
    return m + std::log(s);
}

// Logarithmic mean theta(a, b) = (a - b) / (ln a - ln b), smooth at a == b.
inline double log_mean(double a, double b) {
    const double aa = std::max(a, 1e-15);
    const double bb = std::max(b, 1e-15);
    if (std::abs(aa - bb) < 1e-12 * std::max(aa, bb)) {
        return 0.5 * (aa + bb);
    }
    return (aa - bb) / (std::log(aa) - std::log(bb));
}

} // namespace detail

// Log-domain stabilized Sinkhorn-Knopp solver for entropic optimal transport.
inline SinkhornResult sinkhorn_ot(
    const std::vector<double>& mu_in,
    const std::vector<double>& nu_in,
    const std::vector<std::vector<double>>& cost,
    double epsilon = 0.05,
    std::size_t max_iters = 2000,
    double tol = 1e-11) {

    SinkhornResult res;
    const std::size_t n = mu_in.size();
    const std::size_t m = nu_in.size();
    if (n == 0 || m == 0 || cost.size() != n || epsilon <= 0.0) return res;

    // Normalize marginals cleanly to probability simplices.
    std::vector<double> mu = mu_in;
    std::vector<double> nu = nu_in;
    double smu = std::accumulate(mu.begin(), mu.end(), 0.0);
    double snu = std::accumulate(nu.begin(), nu.end(), 0.0);
    if (smu <= 0.0 || snu <= 0.0) return res;
    for (double& x : mu) x = std::max(x / smu, 1e-30);
    for (double& x : nu) x = std::max(x / snu, 1e-30);
    smu = std::accumulate(mu.begin(), mu.end(), 0.0);
    snu = std::accumulate(nu.begin(), nu.end(), 0.0);
    for (double& x : mu) x /= smu;
    for (double& x : nu) x /= snu;

    std::vector<double> log_mu(n), log_nu(m);
    for (std::size_t i = 0; i < n; ++i) log_mu[i] = std::log(mu[i]);
    for (std::size_t j = 0; j < m; ++j) log_nu[j] = std::log(nu[j]);

    std::vector<double> f(n, 0.0), g(m, 0.0);
    std::vector<double> buf_m(m), buf_n(n);

    for (std::size_t it = 1; it <= max_iters; ++it) {
        double max_diff = 0.0;
        for (std::size_t i = 0; i < n; ++i) {
            for (std::size_t j = 0; j < m; ++j) {
                buf_m[j] = (g[j] - cost[i][j]) / epsilon;
            }
            const double f_new = epsilon * (log_mu[i] - detail::log_sum_exp(buf_m));
            max_diff = std::max(max_diff, std::abs(f_new - f[i]));
            f[i] = f_new;
        }
        for (std::size_t j = 0; j < m; ++j) {
            for (std::size_t i = 0; i < n; ++i) {
                buf_n[i] = (f[i] - cost[i][j]) / epsilon;
            }
            const double g_new = epsilon * (log_nu[j] - detail::log_sum_exp(buf_n));
            max_diff = std::max(max_diff, std::abs(g_new - g[j]));
            g[j] = g_new;
        }

        // Gauge-fix shift (f - c, g + c) to keep potentials centered.
        const double mean_f = std::accumulate(f.begin(), f.end(), 0.0) / static_cast<double>(n);
        for (double& fi : f) fi -= mean_f;
        for (double& gj : g) gj += mean_f;

        res.iterations = it;
        if (max_diff < tol) {
            res.converged = true;
            break;
        }
    }

    res.f_dual = f;
    res.g_dual = g;
    res.plan.assign(n, std::vector<double>(m, 0.0));

    std::vector<double> row_sum(n, 0.0), col_sum(m, 0.0);
    double transport_cost = 0.0;
    double ent_term = 0.0;
    double exp_sum = 0.0;

    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = 0; j < m; ++j) {
            const double exponent = (f[i] + g[j] - cost[i][j]) / epsilon;
            const double pij = std::exp(exponent);
            res.plan[i][j] = pij;
            row_sum[i] += pij;
            col_sum[j] += pij;
            transport_cost += pij * cost[i][j];
            if (pij > 1e-300) {
                ent_term += pij * (std::log(pij) - 1.0);
            }
            exp_sum += pij;
        }
    }

    double row_err = 0.0;
    for (std::size_t i = 0; i < n; ++i) row_err += std::abs(row_sum[i] - mu[i]);
    double col_err = 0.0;
    for (std::size_t j = 0; j < m; ++j) col_err += std::abs(col_sum[j] - nu[j]);

    double dual_lin = 0.0;
    for (std::size_t i = 0; i < n; ++i) dual_lin += f[i] * mu[i];
    for (std::size_t j = 0; j < m; ++j) dual_lin += g[j] * nu[j];

    res.transport_cost = transport_cost;
    res.entropic_objective = transport_cost + epsilon * ent_term;
    res.dual_objective = dual_lin - epsilon * exp_sum;
    res.duality_gap = std::abs(res.entropic_objective - res.dual_objective);
    res.row_marginal_l1 = row_err;
    res.col_marginal_l1 = col_err;
    return res;
}

// Debiased Sinkhorn divergence S_eps(mu, nu) = OT_eps(mu, nu) - 0.5*OT_eps(mu, mu) - 0.5*OT_eps(nu, nu).
// Exact metric property: S_eps(mu, mu) == 0 and S_eps(mu, nu) >= 0 for positive-definite kernels.
inline double sinkhorn_divergence(
    const std::vector<double>& mu,
    const std::vector<double>& nu,
    const std::vector<std::vector<double>>& cost_xy,
    const std::vector<std::vector<double>>& cost_xx,
    const std::vector<std::vector<double>>& cost_yy,
    double epsilon = 0.05) {

    const auto xy = sinkhorn_ot(mu, nu, cost_xy, epsilon);
    const auto xx = sinkhorn_ot(mu, mu, cost_xx, epsilon);
    const auto yy = sinkhorn_ot(nu, nu, cost_yy, epsilon);
    return xy.entropic_objective - 0.5 * xx.entropic_objective - 0.5 * yy.entropic_objective;
}

// Evaluate McCann / JKO discrete free energy F[rho] = sum rho_i V_i + T sum rho_i ln rho_i + 0.5 rho^T K rho.
inline double evaluate_free_energy(
    const std::vector<double>& rho,
    const std::vector<double>& potential,
    const std::vector<std::vector<double>>& interaction_k,
    double temperature) {

    const std::size_t n = rho.size();
    double f = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        const double ri = std::max(rho[i], 1e-30);
        f += ri * potential[i] + temperature * ri * std::log(ri);
        for (std::size_t j = 0; j < n; ++j) {
            f += 0.5 * interaction_k[i][j] * ri * rho[j];
        }
    }
    return f;
}

// Maas (2011) discrete Wasserstein-2 gradient flow on a symmetric weighted graph W:
//   drho_i/dt = sum_j W_{ij} * log_mean(rho_i, rho_j) * (mu_j - mu_i)
// where mu_i = dF/drho_i = V_i + T*(1 + ln rho_i) + (K rho)_i.
// Conserves total mass exactly and monotonically dissipates free energy F[rho].
inline FreeEnergyFlowResult discrete_wasserstein_flow(
    std::vector<double> rho,
    const std::vector<double>& potential,
    const std::vector<std::vector<double>>& interaction_k,
    const std::vector<std::vector<double>>& graph_weights,
    double temperature = 0.25,
    double dt = 0.01,
    std::size_t steps = 200) {

    FreeEnergyFlowResult out;
    const std::size_t n = rho.size();
    if (n == 0) return out;

    const double sum0 = std::accumulate(rho.begin(), rho.end(), 0.0);
    if (sum0 > 0.0) {
        for (double& x : rho) x /= sum0;
    }

    auto compute_mu_and_flux = [&](const std::vector<double>& r,
                                   std::vector<double>& dr,
                                   double& dissipation) {
        std::vector<double> mu(n, 0.0);
        for (std::size_t i = 0; i < n; ++i) {
            double ksum = 0.0;
            for (std::size_t j = 0; j < n; ++j) ksum += interaction_k[i][j] * r[j];
            mu[i] = potential[i] + temperature * (1.0 + std::log(std::max(r[i], 1e-30))) + ksum;
        }
        dr.assign(n, 0.0);
        dissipation = 0.0;
        for (std::size_t i = 0; i < n; ++i) {
            for (std::size_t j = i + 1; j < n; ++j) {
                const double w = graph_weights[i][j];
                if (w <= 0.0) continue;
                const double mob = detail::log_mean(r[i], r[j]);
                const double dmu = mu[j] - mu[i];
                const double flux = w * mob * dmu;
                dr[i] += flux;
                dr[j] -= flux;
                dissipation += w * mob * dmu * dmu;
            }
        }
    };

    double prev_f = evaluate_free_energy(rho, potential, interaction_k, temperature);
    out.initial_free_energy = prev_f;

    for (std::size_t t = 0; t <= steps; ++t) {
        std::vector<double> dr;
        double diss = 0.0;
        compute_mu_and_flux(rho, dr, diss);
        const double f_now = evaluate_free_energy(rho, potential, interaction_k, temperature);
        const double mass = std::accumulate(rho.begin(), rho.end(), 0.0);
        out.max_mass_drift = std::max(out.max_mass_drift, std::abs(mass - 1.0));
        if (t > 0 && f_now > prev_f + 1e-11) out.strictly_monotone = false;
        prev_f = f_now;

        out.trajectory.push_back({t, rho, f_now, diss, mass});
        if (t == steps) break;

        // Adaptive step guard to preserve positivity without breaking conservation.
        double dt_eff = dt;
        for (std::size_t i = 0; i < n; ++i) {
            if (dr[i] < 0.0 && rho[i] + dt_eff * dr[i] < 1e-12) {
                dt_eff = std::min(dt_eff, 0.5 * (rho[i] - 1e-12) / (-dr[i]));
            }
        }
        for (std::size_t i = 0; i < n; ++i) rho[i] += dt_eff * dr[i];
    }

    out.final_density = rho;
    out.final_free_energy = prev_f;
    return out;
}

// Finite-state Potential Mean-Field Game (Coupled Backward HJB + Forward FPK).
// congestion_gamma > 0 produces congestion-driven polycentric dispersion;
// congestion_gamma < 0 produces agglomeration-driven monocentric concentration.
inline PotentialMFGResult solve_potential_mfg(const PotentialMFGConfig& cfg) {
    PotentialMFGResult res;
    const std::size_t n = cfg.initial_density.size();
    const std::size_t T = cfg.horizon;
    if (n == 0 || T == 0 || cfg.base_potential.size() != n || cfg.move_cost.size() != n) return res;

    std::vector<double> m0 = cfg.initial_density;
    const double s0 = std::accumulate(m0.begin(), m0.end(), 0.0);
    if (s0 > 0.0) for (double& x : m0) x /= s0;

    std::vector<std::vector<double>> m(T + 1, m0);
    std::vector<std::vector<double>> u(T + 1, std::vector<double>(n, 0.0));
    std::vector<std::vector<std::vector<double>>> policy(
        T, std::vector<std::vector<double>>(n, std::vector<double>(n, 0.0)));

    const double tau = std::max(cfg.temperature, 1e-6);
    // Contraction-safe damping for strong congestion/agglomeration coupling |gamma|/tau
    const double coupling_ratio = std::abs(cfg.congestion_gamma) / tau;
    double step_damp = std::min(cfg.damping, 1.0 / (1.0 + 1.2 * coupling_ratio));
    double prev_diff = std::numeric_limits<double>::infinity();

    for (std::size_t it = 1; it <= cfg.max_fp_iters; ++it) {
        // 1. Backward Hamilton-Jacobi-Bellman (entropic soft-min)
        for (std::size_t i = 0; i < n; ++i) {
            u[T][i] = cfg.base_potential[i] + cfg.congestion_gamma * m[T][i];
        }
        std::vector<double> logits(n);
        for (std::size_t step = T; step-- > 0;) {
            for (std::size_t i = 0; i < n; ++i) {
                for (std::size_t j = 0; j < n; ++j) {
                    logits[j] = -(cfg.move_cost[i][j] + u[step + 1][j]) / tau;
                }
                const double lse = detail::log_sum_exp(logits);
                u[step][i] = cfg.base_potential[i] + cfg.congestion_gamma * m[step][i] - tau * lse;
                for (std::size_t j = 0; j < n; ++j) {
                    policy[step][i][j] = std::exp(logits[j] - lse);
                }
            }
        }

        // 2. Forward Fokker-Planck-Kolmogorov pushforward
        std::vector<std::vector<double>> m_new(T + 1, std::vector<double>(n, 0.0));
        m_new[0] = m0;
        for (std::size_t t = 0; t < T; ++t) {
            for (std::size_t i = 0; i < n; ++i) {
                for (std::size_t j = 0; j < n; ++j) {
                    m_new[t + 1][j] += m_new[t][i] * policy[t][i][j];
                }
            }
        }

        // 3. Adaptive contraction-damped fixed-point update
        double diff = 0.0;
        for (std::size_t t = 1; t <= T; ++t) {
            for (std::size_t i = 0; i < n; ++i) {
                diff = std::max(diff, std::abs(m_new[t][i] - m[t][i]));
            }
        }
        if (diff > prev_diff * 1.001) {
            step_damp = std::max(0.01, step_damp * 0.6);
        }
        prev_diff = diff;
        for (std::size_t t = 1; t <= T; ++t) {
            for (std::size_t i = 0; i < n; ++i) {
                m[t][i] = (1.0 - step_damp) * m[t][i] + step_damp * m_new[t][i];
            }
        }
        res.iterations = it;
        res.fixed_point_residual = diff;
        if (diff < cfg.tol) {
            res.converged = true;
            break;
        }
    }

    res.densities = m;
    res.values = u;
    res.terminal_density = m[T];

    double hhi = 0.0;
    double ent = 0.0;
    for (double p : m[T]) {
        hhi += p * p;
        if (p > 1e-30) ent -= p * std::log(p);
    }
    res.terminal_herfindahl = hhi;
    res.terminal_entropy = ent;

    double drift = 0.0;
    double social = 0.0;
    for (std::size_t t = 0; t <= T; ++t) {
        const double mt = std::accumulate(m[t].begin(), m[t].end(), 0.0);
        drift = std::max(drift, std::abs(mt - 1.0));
        for (std::size_t i = 0; i < n; ++i) {
            social += m[t][i] * (cfg.base_potential[i] + cfg.congestion_gamma * m[t][i]);
        }
        if (t < T) {
            for (std::size_t i = 0; i < n; ++i) {
                for (std::size_t j = 0; j < n; ++j) {
                    social += m[t][i] * policy[t][i][j] * cfg.move_cost[i][j];
                }
            }
        }
    }
    res.mass_drift = drift;
    res.social_cost = social;
    return res;
}

} // namespace klimax::optimal_transport
