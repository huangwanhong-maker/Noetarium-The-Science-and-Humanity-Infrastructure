#include "hermeneia/open_games.hpp"

#include <cmath>
#include <iostream>
#include <vector>

int main() {
    using namespace hermeneia::open_games;

    // 1. Sequential Open Game composition: Stackelberg Leader (price p in {1, 2, 3})
    //    followed by Follower (quantity q in {1, 2, 3}) facing inverse demand.
    const std::vector<double> prices = {1.0, 2.0, 3.0};
    const std::vector<double> quantities = {1.0, 2.0, 3.0};

    FiniteOpenGame leader;
    leader.player_action_counts = {3};
    leader.play = [prices](const std::vector<std::size_t>& s, const std::vector<double>&) {
        return std::vector<double>{prices[s[0]]};
    };
    leader.coplay = [](const std::vector<std::size_t>&,
                       const std::vector<double>&,
                       const std::vector<double>& r) {
        return r;
    };
    leader.utility = [](std::size_t,
                        const std::vector<std::size_t>&,
                        const std::vector<double>&,
                        const std::vector<double>& r) {
        // Leader profit returned via coplay r[0] = (p - c) * q
        return r[0];
    };

    FiniteOpenGame follower;
    follower.player_action_counts = {3};
    follower.play = [quantities](const std::vector<std::size_t>& s, const std::vector<double>& y) {
        // Output (price, quantity)
        return std::vector<double>{y[0], quantities[s[0]]};
    };
    follower.coplay = [](const std::vector<std::size_t>&,
                         const std::vector<double>& y,
                         const std::vector<double>& z_payoff) {
        // Feed back upstream profit = (p - 0.5) * q using follower quantity from z_payoff[1]
        const double p = y[0];
        const double q = z_payoff[1];
        return std::vector<double>{(p - 0.5) * q};
    };
    follower.utility = [quantities](std::size_t,
                                    const std::vector<std::size_t>& s,
                                    const std::vector<double>& y,
                                    const std::vector<double>& z_payoff) {
        // Follower net surplus = (5.0 - 0.8*q - p) * q + downstream subsidy z_payoff[0]
        const double p = y[0];
        const double q = quantities[s[0]];
        return (5.0 - 0.8 * q - p) * q + z_payoff[0];
    };

    const auto stackelberg = compose_sequential(leader, follower);
    auto market_cont = [](const std::vector<double>& pq) {
        return std::vector<double>{0.0, pq[1]}; // zero subsidy, report quantity
    };
    const auto eqs = find_epsilon_equilibria(stackelberg, {}, market_cont, 1e-12);
    if (eqs.empty()) {
        std::cerr << "Sequential Stackelberg open game produced zero Nash equilibria\n";
        return 1;
    }

    // 2. Metric epsilon-Nash Lipschitz bound: perturbing continuation by delta <= 0.15
    //    turns exact Nash equilibrium into at most 2*delta = 0.30-Nash equilibrium!
    const double delta = 0.15;
    auto perturbed_cont = [delta](const std::vector<double>& pq) {
        const double bump = (pq[1] > 1.5) ? delta : -delta;
        return std::vector<double>{bump, pq[1]};
    };
    const auto pert_ev = evaluate_profile(stackelberg, eqs[0].profile, {}, perturbed_cont, 2.0 * delta + 1e-9);
    if (!pert_ev.is_epsilon_nash || pert_ev.max_regret > 2.0 * delta + 1e-9) {
        std::cerr << "Metric epsilon-Nash Lipschitz bound violated: regret=" << pert_ev.max_regret << "\n";
        return 1;
    }

    // 3. Parallel tensor composition G1 (x) G2 preserves independent equilibria
    const auto par_game = compose_parallel(leader, leader, 0, 1);
    auto par_cont = [](const std::vector<double>& y) {
        // Each player gets payoff = -(price - 2.0)^2
        return std::vector<double>{-(y[0] - 2.0) * (y[0] - 2.0), -(y[1] - 2.0) * (y[1] - 2.0)};
    };
    const auto par_eqs = find_epsilon_equilibria(par_game, {}, par_cont, 1e-12);
    if (par_eqs.size() != 1 || par_eqs[0].profile != std::vector<std::size_t>{1, 1}) {
        std::cerr << "Parallel open game unique Nash (1,1) failed\n";
        return 1;
    }

    // 4. Open Petri Net compositional gluing & exact P-semiflow conservation
    // Net A: Place 0 -> Place 1 (1 transition), output port = {1}
    OpenPetriNet net_a;
    net_a.n_places = 2;
    net_a.n_transitions = 1;
    net_a.input_stoich = {{1}, {0}};
    net_a.output_stoich = {{0}, {1}};
    net_a.input_ports = {0};
    net_a.output_ports = {1};

    // Net B: Place 0 -> Place 1 (1 transition), input port = {0}, output port = {1}
    OpenPetriNet net_b = net_a;
    const auto net_ab = compose_open_petri_nets(net_a, net_b);
    if (net_ab.n_places != 3 || net_ab.n_transitions != 2) {
        std::cerr << "Open Petri net composition dimensions mismatch\n";
        return 1;
    }
    const std::vector<int> p_inv = {1, 1, 1};
    if (!net_ab.is_p_invariant(p_inv)) {
        std::cerr << "Composite Open Petri net failed P-semiflow conservation check\n";
        return 1;
    }
    std::vector<int> marking = {5, 0, 0};
    const long long inv0 = net_ab.invariant_value(p_inv, marking);
    if (!net_ab.fire(marking, 0) || !net_ab.fire(marking, 1) || !net_ab.fire(marking, 0)) {
        std::cerr << "Enabled transitions failed to fire\n";
        return 1;
    }
    if (net_ab.invariant_value(p_inv, marking) != inv0) {
        std::cerr << "P-semiflow token conservation violated after firing\n";
        return 1;
    }

    // 5. Bitemporal Event-Complex: valid-time vs transaction-time revision delta & causality audit
    BitemporalEventComplex bte;
    bte.add_event({1, 0.0, 10.0, 0.0, 5.0, 0, 100.0, {}});       // original assessment, superseded at tx=5
    bte.add_event({2, 0.0, 10.0, 5.0, 1e9, 0, 125.0, {1}});      // retroactive revision recorded at tx=5
    bte.add_event({3, 2.0, 10.0, 2.0, 1e9, 1, 50.0, {1}});       // causally subsequent event

    const double rev_delta = bte.revision_delta(3.0, 3.0, 6.0);
    if (std::abs(rev_delta - 25.0) > 1e-12) {
        std::cerr << "Bitemporal retroactive revision delta mismatch: " << rev_delta << "\n";
        return 1;
    }
    const auto audit = bte.audit(3.0, 6.0);
    if (!audit.causal_monotone || audit.retroactive_revisions != 1 || std::abs(audit.net_value - 175.0) > 1e-12) {
        std::cerr << "Bitemporal audit failed: mono=" << audit.causal_monotone
                  << " rev=" << audit.retroactive_revisions << " val=" << audit.net_value << "\n";
        return 1;
    }

    std::cout << "check_hermeneia_open_games PASSED (Stackelberg Nash, 2*delta Lipschitz, Petri P-inv, Bitemporal)\n";
    return 0;
}
