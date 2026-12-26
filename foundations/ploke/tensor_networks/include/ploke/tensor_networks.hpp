#pragma once

// ploke::tensor_networks — Exact 1D Matrix Product States (MPS), Schmidt
// Bipartite Entanglement Entropy & 1D Area-Law Bound (S <= ln chi), and Exact
// Transfer-Matrix Partition Function / Correlation Length for Socio-Spatial
// Ising Credit & Urban Phase Chains.
//
// Pure header-only C++20, zero I/O, -Wall -Wextra -Werror clean.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <vector>

namespace ploke::tensor_networks {

// Local MPS tensor at site i: A[phys_d][alpha_left][alpha_right]
struct MPSSiteTensor {
    std::size_t d_phys{2};
    std::size_t chi_left{1};
    std::size_t chi_right{1};
    std::vector<double> data; // size d_phys * chi_left * chi_right

    double& at(std::size_t s, std::size_t l, std::size_t r) {
        return data[(s * chi_left + l) * chi_right + r];
    }
    double at(std::size_t s, std::size_t l, std::size_t r) const {
        return data[(s * chi_left + l) * chi_right + r];
    }
};

struct MPSChain {
    std::vector<MPSSiteTensor> sites;

    // Exact contraction of open-boundary MPS into full 2^L state vector (for L <= 12).
    std::vector<double> contract_full_state() const {
        const std::size_t L = sites.size();
        if (L == 0) return {};
        const std::size_t dim = std::size_t{1} << L;
        std::vector<double> psi(dim, 0.0);

        for (std::size_t bits = 0; bits < dim; ++bits) {
            std::vector<double> v = {1.0};
            for (std::size_t i = 0; i < L; ++i) {
                const std::size_t s = (bits >> (L - 1 - i)) & 1U;
                const auto& T = sites[i];
                std::vector<double> nxt(T.chi_right, 0.0);
                for (std::size_t l = 0; l < T.chi_left && l < v.size(); ++l) {
                    for (std::size_t r = 0; r < T.chi_right; ++r) {
                        nxt[r] += v[l] * T.at(s, l, r);
                    }
                }
                v = std::move(nxt);
            }
            psi[bits] = v.empty() ? 0.0 : v[0];
        }
        return psi;
    }

    std::size_t max_bond_dim() const {
        std::size_t m = 1;
        for (const auto& st : sites) m = std::max({m, st.chi_left, st.chi_right});
        return m;
    }
};

// Construct exact product state |00...0> with bond dimension chi = 1 (zero entanglement).
inline MPSChain make_product_mps(std::size_t L, double theta = 0.0) {
    MPSChain mps;
    mps.sites.resize(L);
    const double c = std::cos(theta);
    const double s = std::sin(theta);
    for (std::size_t i = 0; i < L; ++i) {
        MPSSiteTensor T{2, 1, 1, {c, s}};
        mps.sites[i] = std::move(T);
    }
    return mps;
}

// Construct exact L-site GHZ state (|00...0> + |11...1>) / sqrt(2) with bond dimension chi = 2!
// Independent of chain length L, bipartite entanglement entropy is identically S_vN = ln 2!
inline MPSChain make_ghz_mps(std::size_t L) {
    MPSChain mps;
    if (L < 2) return make_product_mps(L);
    mps.sites.resize(L);
    const double inv_rt2 = 1.0 / std::sqrt(2.0);

    // Site 0: (1 x 2): A[0] = [1/sqrt(2), 0], A[1] = [0, 1/sqrt(2)]
    {
        MPSSiteTensor T{2, 1, 2, std::vector<double>(4, 0.0)};
        T.at(0, 0, 0) = inv_rt2;
        T.at(1, 0, 1) = inv_rt2;
        mps.sites[0] = std::move(T);
    }
    // Bulk sites: (2 x 2): A[0] = diag(1, 0), A[1] = diag(0, 1)
    for (std::size_t i = 1; i + 1 < L; ++i) {
        MPSSiteTensor T{2, 2, 2, std::vector<double>(8, 0.0)};
        T.at(0, 0, 0) = 1.0;
        T.at(1, 1, 1) = 1.0;
        mps.sites[i] = std::move(T);
    }
    // Last site: (2 x 1): A[0] = [1; 0], A[1] = [0; 1]
    {
        MPSSiteTensor T{2, 2, 1, std::vector<double>(4, 0.0)};
        T.at(0, 0, 0) = 1.0;
        T.at(1, 1, 0) = 1.0;
        mps.sites[L - 1] = std::move(T);
    }
    return mps;
}

namespace detail {

inline std::vector<double> symm_eigs_jacobi(std::vector<std::vector<double>> A) {
    const std::size_t n = A.size();
    const std::size_t max_sw = n * n * 25 + 64;
    for (std::size_t sw = 0; sw < max_sw; ++sw) {
        std::size_t p = 0, q = 0;
        double mx = 0.0;
        for (std::size_t i = 0; i < n; ++i) {
            for (std::size_t j = i + 1; j < n; ++j) {
                if (std::abs(A[i][j]) > mx) { mx = std::abs(A[i][j]); p = i; q = j; }
            }
        }
        if (mx < 1e-14) break;
        const double app = A[p][p], aqq = A[q][q], apq = A[p][q];
        const double tau = (aqq - app) / (2.0 * apq);
        const double t = (tau >= 0.0) ? (1.0 / (tau + std::sqrt(1.0 + tau * tau)))
                                      : (-1.0 / (-tau + std::sqrt(1.0 + tau * tau)));
        const double c = 1.0 / std::sqrt(1.0 + t * t);
        const double s = t * c;
        A[p][p] = app - t * apq;
        A[q][q] = aqq + t * apq;
        A[p][q] = A[q][p] = 0.0;
        for (std::size_t k = 0; k < n; ++k) {
            if (k == p || k == q) continue;
            const double akp = A[k][p], akq = A[k][q];
            A[k][p] = A[p][k] = c * akp - s * akq;
            A[k][q] = A[q][k] = s * akp + c * akq;
        }
    }
    std::vector<double> ev(n);
    for (std::size_t i = 0; i < n; ++i) ev[i] = std::max(0.0, A[i][i]);
    std::sort(ev.begin(), ev.end(), std::greater<double>());
    return ev;
}

} // namespace detail

struct MPSEntanglementReport {
    double state_norm_sq{0.0};
    std::size_t bond_dim_chi{1};
    double von_neumann_entropy{0.0}; // S(rho_A) in nats
    double area_law_cap{0.0};        // ln(chi)
    bool area_law_satisfied{false};
    std::vector<double> schmidt_weights; // eigenvalues of rho_A
};

// Compute exact bipartite reduced density matrix rho_A = Tr_B(|psi><psi|) across cut [0..cut-1] | [cut..L-1]
// and certify exact 1D MPS area-law bound S_vN(rho_A) <= ln(chi).
inline MPSEntanglementReport audit_mps_entanglement(const MPSChain& mps, std::size_t cut_sites) {
    MPSEntanglementReport rep;
    const std::size_t L = mps.sites.size();
    if (L < 2 || cut_sites == 0 || cut_sites >= L) return rep;

    const auto psi = mps.contract_full_state();
    double norm2 = 0.0;
    for (double a : psi) norm2 += a * a;
    rep.state_norm_sq = norm2;
    rep.bond_dim_chi = mps.max_bond_dim();
    rep.area_law_cap = std::log(static_cast<double>(rep.bond_dim_chi));

    const std::size_t dA = std::size_t{1} << cut_sites;
    const std::size_t dB = std::size_t{1} << (L - cut_sites);
    std::vector<std::vector<double>> rhoA(dA, std::vector<double>(dA, 0.0));
    const double inv_n = (norm2 > 0.0) ? (1.0 / norm2) : 1.0;

    for (std::size_t i = 0; i < dA; ++i) {
        for (std::size_t j = i; j < dA; ++j) {
            double s = 0.0;
            for (std::size_t b = 0; b < dB; ++b) {
                s += psi[i * dB + b] * psi[j * dB + b];
            }
            rhoA[i][j] = rhoA[j][i] = s * inv_n;
        }
    }

    rep.schmidt_weights = detail::symm_eigs_jacobi(rhoA);
    double ent = 0.0;
    for (double lam : rep.schmidt_weights) {
        if (lam > 1e-14) ent -= lam * std::log(lam);
    }
    rep.von_neumann_entropy = ent;
    rep.area_law_satisfied = (ent <= rep.area_law_cap + 1e-10);
    return rep;
}

// ============================================================================
// Exact 1D Tensor-Network Transfer Matrix for Socio-Spatial Ising Chains
//   H = -J sum s_i s_{i+1} - h sum s_i,   T = [[e^{b(J+h)}, e^{-bJ}], [e^{-bJ}, e^{b(J-h)}]]
// ============================================================================

struct TransferMatrixIsingReport {
    double lambda_plus{0.0};
    double lambda_minus{0.0};
    double partition_function_Z{0.0};    // Tr(T^L) = lam_+^L + lam_-^L
    double free_energy_per_site{0.0};    // -(1/(beta*L)) ln Z
    double correlation_length_xi{0.0};   // 1 / ln(lam_+ / |lam_-|)
    double exact_magnetization{0.0};     // sinh(bh) / sqrt(sinh^2(bh) + e^{-4bJ})
};

inline TransferMatrixIsingReport solve_1d_ising_transfer_matrix(
    double beta,
    double coupling_J,
    double field_h,
    std::size_t chain_length_L = 16) {

    const double bJ = beta * coupling_J;
    const double bh = beta * field_h;
    const double e_p = std::exp(bJ);
    const double e_m = std::exp(-bJ);
    const double disc = std::sqrt(e_p * e_p * std::sinh(bh) * std::sinh(bh) + e_m * e_m);
    const double lam_p = e_p * std::cosh(bh) + disc;
    const double lam_m = e_p * std::cosh(bh) - disc;

    const double Z = std::pow(lam_p, static_cast<double>(chain_length_L))
                   + std::pow(lam_m, static_cast<double>(chain_length_L));
    const double fe = -(1.0 / (std::max(beta, 1e-12) * static_cast<double>(chain_length_L))) * std::log(std::max(Z, 1e-300));
    const double ratio = std::abs(lam_m) / std::max(lam_p, 1e-300);
    const double xi = (ratio > 1e-15 && ratio < 1.0 - 1e-15) ? (-1.0 / std::log(ratio)) : 0.0;
    const double mag = std::sinh(bh) / std::sqrt(std::sinh(bh) * std::sinh(bh) + std::exp(-4.0 * bJ));

    return {lam_p, lam_m, Z, fe, xi, mag};
}

} // namespace ploke::tensor_networks
