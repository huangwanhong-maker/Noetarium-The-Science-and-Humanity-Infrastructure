#pragma once

// hermeneia::causal_quantum_games — Eisert-Wilkens-Lewenstein (EWL) Entangled
// Quantum Games (Quantum Resolution of Social Dilemmas), Exact Discrete Pearl
// do(X=x) Backdoor Causal Adjustment, Simpson's Paradox Reversal Auditor, and
// Schreiber Directed Transfer Entropy.
//
// Pure header-only C++20, zero I/O, -Wall -Wextra -Werror clean.

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <numeric>
#include <vector>

namespace hermeneia::causal_quantum_games {

inline constexpr double kPi = 3.141592653589793238462643383279502884;

// ============================================================================
// Eisert-Wilkens-Lewenstein (EWL) 2-Player Quantum Game Protocol
// ============================================================================

struct EwlStrategy {
    double theta{0.0}; // in [0, pi]
    double phi{0.0};   // in [0, pi/2]

    static EwlStrategy cooperate() { return {0.0, 0.0}; }        // I
    static EwlStrategy defect() { return {kPi, 0.0}; }           // i sigma_y
    static EwlStrategy quantum_miracle() { return {0.0, 0.5 * kPi}; } // diag(i, -i)
};

struct PayoffBimatrix2x2 {
    // Outcomes indexed (CC, CD, DC, DD)
    std::array<double, 4> alice{3.0, 0.0, 5.0, 1.0};
    std::array<double, 4> bob{3.0, 5.0, 0.0, 1.0};
};

struct EwlOutcome {
    std::array<double, 4> outcome_probs{}; // P(CC), P(CD), P(DC), P(DD)
    double prob_sum{0.0};
    double alice_payoff{0.0};
    double bob_payoff{0.0};
};

inline EwlOutcome evaluate_ewl_game(
    const PayoffBimatrix2x2& game,
    const EwlStrategy& strat_a,
    const EwlStrategy& strat_b,
    double entanglement_gamma) {

    using C = std::complex<double>;
    const C I(0.0, 1.0);

    auto su2 = [&](const EwlStrategy& s) -> std::array<std::array<C, 2>, 2> {
        const double ct = std::cos(0.5 * s.theta);
        const double st = std::sin(0.5 * s.theta);
        const C eip(std::cos(s.phi), std::sin(s.phi));
        const C emip(std::cos(s.phi), -std::sin(s.phi));
        return {{{eip * ct, C(st, 0.0)}, {C(-st, 0.0), emip * ct}}};
    };

    const auto UA = su2(strat_a);
    const auto UB = su2(strat_b);

    // 1. Initial entangled state |psi_0> = J(gamma)|00> = cos(g/2)|00> + i sin(g/2)|11>
    const double cg = std::cos(0.5 * entanglement_gamma);
    const double sg = std::sin(0.5 * entanglement_gamma);
    std::array<C, 4> psi = {C(cg, 0.0), C(0.0, 0.0), C(0.0, 0.0), I * sg};

    // 2. Apply local unitary tensor product (UA (x) UB) |psi_0>
    std::array<C, 4> phi{};
    for (std::size_t a = 0; a < 2; ++a) {
        for (std::size_t b = 0; b < 2; ++b) {
            C sum(0.0, 0.0);
            for (std::size_t a0 = 0; a0 < 2; ++a0) {
                for (std::size_t b0 = 0; b0 < 2; ++b0) {
                    sum += UA[a][a0] * UB[b][b0] * psi[2 * a0 + b0];
                }
            }
            phi[2 * a + b] = sum;
        }
    }

    // 3. Apply disentangling gate J(gamma)^dagger:
    //    |00> -> c|00> - i s|11>, |11> -> -i s|00> + c|11>,
    //    |01> -> c|01> + i s|10>, |10> -> i s|01> + c|10>
    // Wait: J = exp(i (gamma/2) D (x) D) where D = [[0, 1], [-1, 0]], so (D (x) D) acts on basis:
    //   (D x D)|00> = +|11>, (D x D)|11> = +|00>, (D x D)|01> = -|10>, (D x D)|10> = -|01>.
    // Therefore J(g) = cos(g/2) I + i sin(g/2) (D x D), and J(g)^dag = cos(g/2) I - i sin(g/2) (D x D):
    //   J^dag |00> = c|00> - i s|11>
    //   J^dag |11> = c|11> - i s|00>
    //   J^dag |01> = c|01> + i s|10>
    //   J^dag |10> = c|10> + i s|01>
    std::array<C, 4> fin{};
    fin[0] = cg * phi[0] - I * sg * phi[3];
    fin[1] = cg * phi[1] + I * sg * phi[2];
    fin[2] = cg * phi[2] + I * sg * phi[1];
    fin[3] = cg * phi[3] - I * sg * phi[0];

    EwlOutcome out;
    for (std::size_t k = 0; k < 4; ++k) {
        out.outcome_probs[k] = std::norm(fin[k]);
        out.prob_sum += out.outcome_probs[k];
        out.alice_payoff += out.outcome_probs[k] * game.alice[k];
        out.bob_payoff += out.outcome_probs[k] * game.bob[k];
    }
    return out;
}

struct EwlDilemmaAudit {
    double classical_dd_payoff{0.0};
    double quantum_qq_payoff{0.0};
    double max_unilateral_deviation_from_qq{0.0};
    double qq_regret{0.0};
    double unitarity_drift{0.0};
    bool qq_is_pareto_quantum_nash{false};
};

// Verify that at entanglement gamma = pi/2, the quantum miracle profile (Q, Q)
// escapes the classical (D, D) dilemma and forms a Pareto-optimal Quantum Nash Equilibrium.
inline EwlDilemmaAudit audit_ewl_prisoners_dilemma(
    const PayoffBimatrix2x2& pd,
    double entanglement_gamma = 0.5 * kPi) {

    const auto dd = evaluate_ewl_game(pd, EwlStrategy::defect(), EwlStrategy::defect(), 0.0);
    const auto qq = evaluate_ewl_game(pd, EwlStrategy::quantum_miracle(), EwlStrategy::quantum_miracle(), entanglement_gamma);

    double best_dev = qq.alice_payoff;
    double max_u_drift = std::abs(qq.prob_sum - 1.0);
    for (int it = 0; it <= 24; ++it) {
        const double th = kPi * static_cast<double>(it) / 24.0;
        for (int ip = 0; ip <= 24; ++ip) {
            const double ph = 0.5 * kPi * static_cast<double>(ip) / 24.0;
            const auto alt = evaluate_ewl_game(pd, {th, ph}, EwlStrategy::quantum_miracle(), entanglement_gamma);
            best_dev = std::max(best_dev, alt.alice_payoff);
            max_u_drift = std::max(max_u_drift, std::abs(alt.prob_sum - 1.0));
        }
    }

    EwlDilemmaAudit rep;
    rep.classical_dd_payoff = dd.alice_payoff;
    rep.quantum_qq_payoff = qq.alice_payoff;
    rep.max_unilateral_deviation_from_qq = best_dev;
    rep.qq_regret = std::max(0.0, best_dev - qq.alice_payoff);
    rep.unitarity_drift = max_u_drift;
    rep.qq_is_pareto_quantum_nash = (rep.qq_regret < 1e-9) && (rep.quantum_qq_payoff > rep.classical_dd_payoff);
    return rep;
}

// ============================================================================
// Exact Pearl do(X=x) Backdoor Adjustment & Simpson's Paradox Reversal Auditor
// ============================================================================

struct ConfoundedStratum {
    double p_z{0.0};            // P(Z = z), sums to 1
    double p_x1_given_z{0.5};   // P(X = 1 | Z = z)
    double p_y1_given_x1_z{0.5};// P(Y = 1 | X = 1, Z = z)
    double p_y1_given_x0_z{0.5};// P(Y = 1 | X = 0, Z = z)
};

struct PearlCausalReport {
    double p_y1_given_x1_obs{0.0};
    double p_y1_given_x0_obs{0.0};
    double observational_diff{0.0};      // P(Y=1|X=1) - P(Y=1|X=0)
    double p_y1_do_x1{0.0};              // sum_z P(Y=1|X=1,Z=z) P(Z=z)
    double p_y1_do_x0{0.0};              // sum_z P(Y=1|X=0,Z=z) P(Z=z)
    double average_causal_effect{0.0};   // ACE = P(Y=1|do(X=1)) - P(Y=1|do(X=0))
    double confounding_bias{0.0};        // observational_diff - ACE
    bool simpsons_reversal{false};       // observational and causal signs strictly oppose
};

inline PearlCausalReport audit_pearl_backdoor(const std::vector<ConfoundedStratum>& strata) {
    PearlCausalReport rep;
    double sum_pz = 0.0;
    for (const auto& st : strata) sum_pz += st.p_z;
    if (sum_pz <= 0.0) return rep;

    double p_x1 = 0.0, p_x0 = 0.0;
    double p_y1_x1 = 0.0, p_y1_x0 = 0.0;
    double do_x1 = 0.0, do_x0 = 0.0;

    for (const auto& st : strata) {
        const double pz = st.p_z / sum_pz;
        const double px1 = st.p_x1_given_z;
        const double px0 = 1.0 - px1;
        p_x1 += pz * px1;
        p_x0 += pz * px0;
        p_y1_x1 += pz * px1 * st.p_y1_given_x1_z;
        p_y1_x0 += pz * px0 * st.p_y1_given_x0_z;
        do_x1 += pz * st.p_y1_given_x1_z;
        do_x0 += pz * st.p_y1_given_x0_z;
    }

    rep.p_y1_given_x1_obs = (p_x1 > 0.0) ? (p_y1_x1 / p_x1) : 0.0;
    rep.p_y1_given_x0_obs = (p_x0 > 0.0) ? (p_y1_x0 / p_x0) : 0.0;
    rep.observational_diff = rep.p_y1_given_x1_obs - rep.p_y1_given_x0_obs;
    rep.p_y1_do_x1 = do_x1;
    rep.p_y1_do_x0 = do_x0;
    rep.average_causal_effect = do_x1 - do_x0;
    rep.confounding_bias = rep.observational_diff - rep.average_causal_effect;
    rep.simpsons_reversal = (rep.observational_diff * rep.average_causal_effect < -1e-12);
    return rep;
}

// ============================================================================
// Exact Schreiber (2000) Directed Transfer Entropy T_{X -> Y} (bits)
// ============================================================================

inline double compute_transfer_entropy_binary(
    const std::vector<int>& x_series,
    const std::vector<int>& y_series) {

    const std::size_t T = std::min(x_series.size(), y_series.size());
    if (T < 2) return 0.0;

    double c_y1_y0_x0[2][2][2] = {{{0.0}}};
    double c_y0_x0[2][2] = {{0.0}};
    double c_y1_y0[2][2] = {{0.0}};
    double c_y0[2] = {0.0};

    const double N = static_cast<double>(T - 1);
    for (std::size_t t = 0; t + 1 < T; ++t) {
        const int x0 = (x_series[t] != 0) ? 1 : 0;
        const int y0 = (y_series[t] != 0) ? 1 : 0;
        const int y1 = (y_series[t + 1] != 0) ? 1 : 0;
        c_y1_y0_x0[y1][y0][x0] += 1.0;
        c_y0_x0[y0][x0] += 1.0;
        c_y1_y0[y1][y0] += 1.0;
        c_y0[y0] += 1.0;
    }

    double te = 0.0;
    for (int y1 = 0; y1 < 2; ++y1) {
        for (int y0 = 0; y0 < 2; ++y0) {
            for (int x0 = 0; x0 < 2; ++x0) {
                const double joint = c_y1_y0_x0[y1][y0][x0];
                if (joint <= 0.0) continue;
                const double p_joint = joint / N;
                const double p_cond_xy = joint / c_y0_x0[y0][x0];
                const double p_cond_y = c_y1_y0[y1][y0] / c_y0[y0];
                te += p_joint * std::log2(p_cond_xy / p_cond_y);
            }
        }
    }
    return std::max(0.0, te);
}

} // namespace hermeneia::causal_quantum_games
