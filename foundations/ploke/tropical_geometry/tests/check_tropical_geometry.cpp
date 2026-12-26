#include "ploke/tropical_geometry.hpp"

#include <cmath>
#include <iostream>
#include <vector>

int main() {
    using namespace ploke::tropical_geometry;

    // 1. Karp's exact maximum cycle mean (tropical eigenvalue) & exact eigenvector
    // Directed graph: 0->1 (w=3), 1->2 (w=5), 2->0 (w=4) => cycle mean = (3+5+4)/3 = 4.0!
    // Plus slower 2-cycle 0->1 (3), 1->0 (2) => mean = 2.5 < 4.0!
    // Convention: A[head][tail] = weight(tail -> head)
    const TropMatrix A = {
        {kTropZero, 2.0,       4.0},
        {3.0,       kTropZero, kTropZero},
        {kTropZero, 5.0,       kTropZero}
    };
    const auto eig = karp_tropical_eigen(A);
    if (!eig.has_cycle || std::abs(eig.eigenvalue - 4.0) > 1e-11 || eig.eigen_residual_linf > 1e-11) {
        std::cerr << "Karp tropical eigenvalue/eigenvector failed: lam=" << eig.eigenvalue
                  << " res=" << eig.eigen_residual_linf << "\n";
        return 1;
    }

    // 2. Kleene star fixed point x = B (x) x (+) b when max cycle mean <= 0
    const TropMatrix B = {
        {kTropZero, -2.0,      kTropZero},
        {-1.0,      kTropZero, -3.0},
        {kTropZero, -1.0,      kTropZero}
    };
    const TropMatrix Bstar = trop_kleene_star(B);
    const std::vector<double> rhs = {0.0, 2.0, 1.0};
    const auto x_sol = trop_matvec(Bstar, rhs);
    const auto lhs_check = trop_matvec(B, x_sol);
    for (std::size_t i = 0; i < 3; ++i) {
        const double rhs_check = trop_add(lhs_check[i], rhs[i]);
        if (std::abs(x_sol[i] - rhs_check) > 1e-11) {
            std::cerr << "Kleene star fixed point violated at " << i << "\n";
            return 1;
        }
    }

    // 3. Baldwin-Klemperer 2D unimodularity check: substitutes vectors {(1,0),(0,1),(1,-1)} are unimodular,
    //    whereas {(2,0),(0,1)} has det = 2 (non-unimodular)!
    if (!is_2d_unimodular({{1, 0}, {0, 1}, {1, -1}})) {
        std::cerr << "Valid substitutes demand type failed unimodularity check\n";
        return 1;
    }
    if (is_2d_unimodular({{2, 0}, {0, 1}})) {
        std::cerr << "Non-unimodular demand type falsely passed\n";
        return 1;
    }

    // 4. Multi-item Product-Mix Auction Walrasian clearing over tropical indirect utility
    // Two goods (supply = {1, 1}), two bidders with substitutes preferences:
    // Bidder 0 values (1,0)=10, (0,1)=6, (0,0)=0; Bidder 1 values (1,0)=7, (0,1)=9, (0,0)=0.
    // Optimal welfare = 10 + 9 = 19, exact market-clearing allocation (1,0) to B0 and (0,1) to B1!
    const TropicalBidder b0{{{{0, 0}, 0.0}, {{1, 0}, 10.0}, {{0, 1}, 6.0}, {{1, 1}, 12.0}}};
    const TropicalBidder b1{{{{0, 0}, 0.0}, {{1, 0}, 7.0},  {{0, 1}, 9.0}, {{1, 1}, 11.0}}};
    const auto clr = solve_tropical_walrasian({b0, b1}, {1, 1}, 800);
    if (!clr.market_cleared || std::abs(clr.total_welfare - 19.0) > 1e-6) {
        std::cerr << "Product-mix Walrasian clearing failed: cleared=" << clr.market_cleared
                  << " welfare=" << clr.total_welfare << " ex=" << clr.excess_demand_l1 << "\n";
        return 1;
    }

    std::cout << "check_ploke_tropical_geometry PASSED (Karp lam=4.0, Kleene exact, Walrasian welfare=19)\n";
    return 0;
}
