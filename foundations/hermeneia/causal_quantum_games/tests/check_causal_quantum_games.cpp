#include "hermeneia/causal_quantum_games.hpp"

#include <cmath>
#include <iostream>
#include <vector>

int main() {
    using namespace hermeneia::causal_quantum_games;

    // 1. EWL Quantum Prisoner's Dilemma: at gamma = pi/2, (Q, Q) achieves Pareto payoff (3, 3)
    //    with zero unilateral deviation regret (exact Quantum Nash Equilibrium escaping DD=(1,1)!)
    const PayoffBimatrix2x2 pd;
    const auto ewl = audit_ewl_prisoners_dilemma(pd, 0.5 * kPi);
    if (!ewl.qq_is_pareto_quantum_nash ||
        std::abs(ewl.classical_dd_payoff - 1.0) > 1e-12 ||
        std::abs(ewl.quantum_qq_payoff - 3.0) > 1e-12 ||
        ewl.qq_regret > 1e-9 || ewl.unitarity_drift > 1e-12) {
        std::cerr << "EWL Quantum Prisoner's Dilemma failed: DD=" << ewl.classical_dd_payoff
                  << " QQ=" << ewl.quantum_qq_payoff << " regret=" << ewl.qq_regret << "\n";
        return 1;
    }

    // 2. Classic Simpson's Paradox & Pearl do(X=x) Backdoor Adjustment:
    //    Two strata (Dense vs Sparse district, p_z = 0.5 each):
    //    In BOTH strata, policy X=1 strictly improves outcome Y by +0.10 (+10% causal effect = +0.10):
    //      Stratum 0 (hard): p_x1 = 0.8, Y|X=1 = 0.40, Y|X=0 = 0.30
    //      Stratum 1 (easy): p_x1 = 0.2, Y|X=1 = 0.80, Y|X=0 = 0.70
    //    Naive observational P(Y=1|X=1) = (0.4*0.4 + 0.1*0.8)/0.5 = 0.48,
    //    while P(Y=1|X=0) = (0.1*0.3 + 0.4*0.7)/0.5 = 0.62 -> naive diff = -0.14 (WRONG SIGN!),
    //    whereas exact Pearl ACE = 0.5*(0.40-0.30) + 0.5*(0.80-0.70) = +0.10!
    const std::vector<ConfoundedStratum> simpson = {
        {0.5, 0.8, 0.40, 0.30},
        {0.5, 0.2, 0.80, 0.70}
    };
    const auto pearl = audit_pearl_backdoor(simpson);
    if (!pearl.simpsons_reversal ||
        std::abs(pearl.observational_diff - (-0.14)) > 1e-12 ||
        std::abs(pearl.average_causal_effect - 0.10) > 1e-12) {
        std::cerr << "Pearl do-calculus Simpson reversal mismatch: obs=" << pearl.observational_diff
                  << " ace=" << pearl.average_causal_effect << "\n";
        return 1;
    }

    // 3. Schreiber Directed Transfer Entropy on deterministic 1-step lag Y_{t+1} = X_t:
    //    T_{X -> Y} == 1.0 bit (for balanced pseudo-random X), T_{Y -> X} << T_{X -> Y}!
    std::vector<int> xs(128), ys(128, 0);
    for (std::size_t t = 0; t < xs.size(); ++t) {
        xs[t] = static_cast<int>(((t * 37 + 13) / 7) % 2);
        if (t > 0) ys[t] = xs[t - 1];
    }
    const double te_xy = compute_transfer_entropy_binary(xs, ys);
    const double te_yx = compute_transfer_entropy_binary(ys, xs);
    if (te_xy <= 0.7 || te_xy <= te_yx + 0.4) {
        std::cerr << "Transfer entropy directionality failed: T_{X->Y}=" << te_xy
                  << " T_{Y->X}=" << te_yx << "\n";
        return 1;
    }

    std::cout << "check_hermeneia_causal_quantum_games PASSED (EWL QQ=3>DD=1, Pearl ACE=+0.10 vs obs=-0.14, TE="
              << te_xy << " vs " << te_yx << " bits)\n";
    return 0;
}
