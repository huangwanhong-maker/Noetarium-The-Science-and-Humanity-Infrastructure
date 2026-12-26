#pragma once

// hermeneia::open_games — Compositional Open Games (Lenses / Optics),
// Sequential & Parallel Composition, Metric Epsilon-Approximate Nash Equilibria,
// Open Petri Nets with Exact P-Semiflow Invariants, and Bitemporal Event-Complexes.
//
// Pure header-only C++20, zero I/O, -Wall -Wextra -Werror clean.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace hermeneia::open_games {

// Finite-strategy compositional open game G : (X, S) -> (Y, R)
// Players choose discrete strategy indices in [0, n_strategies[p]).
// Given joint profile sigma and incoming state x, play(sigma, x) produces y,
// continuation k(y) returns downstream payoff r, coplay(sigma, x, r) feeds back s,
// and utility(player, sigma, x, r) scores each player.
struct FiniteOpenGame {
    std::vector<std::size_t> player_action_counts;
    std::function<std::vector<double>(const std::vector<std::size_t>&, const std::vector<double>&)> play;
    std::function<std::vector<double>(const std::vector<std::size_t>&,
                                      const std::vector<double>&,
                                      const std::vector<double>&)> coplay;
    std::function<double(std::size_t,
                         const std::vector<std::size_t>&,
                         const std::vector<double>&,
                         const std::vector<double>&)> utility;

    std::size_t num_players() const { return player_action_counts.size(); }
};

// Sequential composition G1 ; G2 : (X, S) -> (Z, Q)
// where G1 : (X, S) -> (Y, R) and G2 : (Y, R) -> (Z, Q).
inline FiniteOpenGame compose_sequential(const FiniteOpenGame& g1, const FiniteOpenGame& g2) {
    FiniteOpenGame comp;
    const std::size_t p1 = g1.num_players();
    const std::size_t p2 = g2.num_players();
    comp.player_action_counts.reserve(p1 + p2);
    comp.player_action_counts.insert(comp.player_action_counts.end(),
                                     g1.player_action_counts.begin(),
                                     g1.player_action_counts.end());
    comp.player_action_counts.insert(comp.player_action_counts.end(),
                                     g2.player_action_counts.begin(),
                                     g2.player_action_counts.end());

    comp.play = [g1, g2, p1](const std::vector<std::size_t>& sigma,
                             const std::vector<double>& x) {
        std::vector<std::size_t> s1(sigma.begin(), sigma.begin() + static_cast<std::ptrdiff_t>(p1));
        std::vector<std::size_t> s2(sigma.begin() + static_cast<std::ptrdiff_t>(p1), sigma.end());
        auto y = g1.play(s1, x);
        return g2.play(s2, y);
    };

    comp.coplay = [g1, g2, p1](const std::vector<std::size_t>& sigma,
                               const std::vector<double>& x,
                               const std::vector<double>& q) {
        std::vector<std::size_t> s1(sigma.begin(), sigma.begin() + static_cast<std::ptrdiff_t>(p1));
        std::vector<std::size_t> s2(sigma.begin() + static_cast<std::ptrdiff_t>(p1), sigma.end());
        auto y = g1.play(s1, x);
        auto r = g2.coplay(s2, y, q);
        return g1.coplay(s1, x, r);
    };

    comp.utility = [g1, g2, p1](std::size_t player,
                                const std::vector<std::size_t>& sigma,
                                const std::vector<double>& x,
                                const std::vector<double>& q) {
        std::vector<std::size_t> s1(sigma.begin(), sigma.begin() + static_cast<std::ptrdiff_t>(p1));
        std::vector<std::size_t> s2(sigma.begin() + static_cast<std::ptrdiff_t>(p1), sigma.end());
        auto y = g1.play(s1, x);
        if (player < p1) {
            auto r = g2.coplay(s2, y, q);
            return g1.utility(player, s1, x, r);
        }
        return g2.utility(player - p1, s2, y, q);
    };

    return comp;
}

// Parallel monoidal tensor G1 (x) G2 : (X1 x X2, S1 x S2) -> (Y1 x Y2, R1 x R2).
inline FiniteOpenGame compose_parallel(
    const FiniteOpenGame& g1,
    const FiniteOpenGame& g2,
    std::size_t x1_dim,
    std::size_t r1_dim) {

    FiniteOpenGame par;
    const std::size_t p1 = g1.num_players();
    const std::size_t p2 = g2.num_players();
    par.player_action_counts.reserve(p1 + p2);
    par.player_action_counts.insert(par.player_action_counts.end(),
                                    g1.player_action_counts.begin(),
                                    g1.player_action_counts.end());
    par.player_action_counts.insert(par.player_action_counts.end(),
                                    g2.player_action_counts.begin(),
                                    g2.player_action_counts.end());

    par.play = [g1, g2, p1, x1_dim](const std::vector<std::size_t>& sigma,
                                    const std::vector<double>& x) {
        std::vector<std::size_t> s1(sigma.begin(), sigma.begin() + static_cast<std::ptrdiff_t>(p1));
        std::vector<std::size_t> s2(sigma.begin() + static_cast<std::ptrdiff_t>(p1), sigma.end());
        std::vector<double> x1(x.begin(), x.begin() + static_cast<std::ptrdiff_t>(x1_dim));
        std::vector<double> x2(x.begin() + static_cast<std::ptrdiff_t>(x1_dim), x.end());
        auto y1 = g1.play(s1, x1);
        auto y2 = g2.play(s2, x2);
        y1.insert(y1.end(), y2.begin(), y2.end());
        return y1;
    };

    par.coplay = [g1, g2, p1, x1_dim, r1_dim](const std::vector<std::size_t>& sigma,
                                              const std::vector<double>& x,
                                              const std::vector<double>& r) {
        std::vector<std::size_t> s1(sigma.begin(), sigma.begin() + static_cast<std::ptrdiff_t>(p1));
        std::vector<std::size_t> s2(sigma.begin() + static_cast<std::ptrdiff_t>(p1), sigma.end());
        std::vector<double> x1(x.begin(), x.begin() + static_cast<std::ptrdiff_t>(x1_dim));
        std::vector<double> x2(x.begin() + static_cast<std::ptrdiff_t>(x1_dim), x.end());
        std::vector<double> r1(r.begin(), r.begin() + static_cast<std::ptrdiff_t>(r1_dim));
        std::vector<double> r2(r.begin() + static_cast<std::ptrdiff_t>(r1_dim), r.end());
        auto c1 = g1.coplay(s1, x1, r1);
        auto c2 = g2.coplay(s2, x2, r2);
        c1.insert(c1.end(), c2.begin(), c2.end());
        return c1;
    };

    par.utility = [g1, g2, p1, x1_dim, r1_dim](std::size_t player,
                                               const std::vector<std::size_t>& sigma,
                                               const std::vector<double>& x,
                                               const std::vector<double>& r) {
        std::vector<std::size_t> s1(sigma.begin(), sigma.begin() + static_cast<std::ptrdiff_t>(p1));
        std::vector<std::size_t> s2(sigma.begin() + static_cast<std::ptrdiff_t>(p1), sigma.end());
        if (player < p1) {
            std::vector<double> x1(x.begin(), x.begin() + static_cast<std::ptrdiff_t>(x1_dim));
            std::vector<double> r1(r.begin(), r.begin() + static_cast<std::ptrdiff_t>(r1_dim));
            return g1.utility(player, s1, x1, r1);
        }
        std::vector<double> x2(x.begin() + static_cast<std::ptrdiff_t>(x1_dim), x.end());
        std::vector<double> r2(r.begin() + static_cast<std::ptrdiff_t>(r1_dim), r.end());
        return g2.utility(player - p1, s2, x2, r2);
    };

    return par;
}

struct EquilibriumEvaluation {
    std::vector<std::size_t> profile;
    std::vector<double> payoffs;
    std::vector<double> unilateral_regrets;
    double max_regret{0.0}; // exact Nash iff max_regret == 0
    bool is_epsilon_nash{false};
};

// Evaluate metric epsilon-Nash regret of a strategy profile in context (x, continuation k).
inline EquilibriumEvaluation evaluate_profile(
    const FiniteOpenGame& game,
    const std::vector<std::size_t>& sigma,
    const std::vector<double>& x,
    const std::function<std::vector<double>(const std::vector<double>&)>& continuation,
    double epsilon = 1e-12) {

    const std::size_t P = game.num_players();
    EquilibriumEvaluation ev;
    ev.profile = sigma;
    ev.payoffs.resize(P, 0.0);
    ev.unilateral_regrets.resize(P, 0.0);

    const auto y0 = game.play(sigma, x);
    const auto r0 = continuation(y0);

    for (std::size_t p = 0; p < P; ++p) {
        const double u0 = game.utility(p, sigma, x, r0);
        ev.payoffs[p] = u0;
        double best_gain = 0.0;
        std::vector<std::size_t> alt = sigma;
        for (std::size_t a = 0; a < game.player_action_counts[p]; ++a) {
            if (a == sigma[p]) continue;
            alt[p] = a;
            const auto ya = game.play(alt, x);
            const auto ra = continuation(ya);
            const double ua = game.utility(p, alt, x, ra);
            best_gain = std::max(best_gain, ua - u0);
        }
        ev.unilateral_regrets[p] = best_gain;
        ev.max_regret = std::max(ev.max_regret, best_gain);
    }
    ev.is_epsilon_nash = (ev.max_regret <= epsilon);
    return ev;
}

// Exhaustive pure epsilon-Nash equilibrium enumeration over finite strategy profiles.
inline std::vector<EquilibriumEvaluation> find_epsilon_equilibria(
    const FiniteOpenGame& game,
    const std::vector<double>& x,
    const std::function<std::vector<double>(const std::vector<double>&)>& continuation,
    double epsilon = 1e-12) {

    std::vector<EquilibriumEvaluation> out;
    const std::size_t P = game.num_players();
    if (P == 0) return out;

    std::size_t total = 1;
    for (std::size_t cnt : game.player_action_counts) {
        if (cnt == 0) return out;
        total *= cnt;
    }

    std::vector<std::size_t> sigma(P, 0);
    for (std::size_t idx = 0; idx < total; ++idx) {
        std::size_t rem = idx;
        for (std::size_t p = P; p-- > 0;) {
            sigma[p] = rem % game.player_action_counts[p];
            rem /= game.player_action_counts[p];
        }
        auto ev = evaluate_profile(game, sigma, x, continuation, epsilon);
        if (ev.is_epsilon_nash) out.push_back(std::move(ev));
    }
    return out;
}

// ============================================================================
// Open Petri Nets with Compositional Interface Gluing & P-Semiflow Conservation
// ============================================================================

struct OpenPetriNet {
    std::size_t n_places{0};
    std::size_t n_transitions{0};
    std::vector<std::vector<int>> input_stoich;  // [place][transition] >= 0
    std::vector<std::vector<int>> output_stoich; // [place][transition] >= 0
    std::vector<std::size_t> input_ports;
    std::vector<std::size_t> output_ports;

    std::vector<std::vector<int>> incidence() const {
        std::vector<std::vector<int>> N(n_places, std::vector<int>(n_transitions, 0));
        for (std::size_t p = 0; p < n_places; ++p) {
            for (std::size_t t = 0; t < n_transitions; ++t) {
                N[p][t] = output_stoich[p][t] - input_stoich[p][t];
            }
        }
        return N;
    }

    bool is_enabled(const std::vector<int>& marking, std::size_t transition) const {
        if (marking.size() != n_places || transition >= n_transitions) return false;
        for (std::size_t p = 0; p < n_places; ++p) {
            if (marking[p] < input_stoich[p][transition]) return false;
        }
        return true;
    }

    bool fire(std::vector<int>& marking, std::size_t transition) const {
        if (!is_enabled(marking, transition)) return false;
        for (std::size_t p = 0; p < n_places; ++p) {
            marking[p] += output_stoich[p][transition] - input_stoich[p][transition];
        }
        return true;
    }

    // Verify whether weight vector c satisfies c^T (O - I) == 0 (exact P-semiflow invariant).
    bool is_p_invariant(const std::vector<int>& weights) const {
        if (weights.size() != n_places) return false;
        for (std::size_t t = 0; t < n_transitions; ++t) {
            long long dot = 0;
            for (std::size_t p = 0; p < n_places; ++p) {
                dot += static_cast<long long>(weights[p]) *
                       static_cast<long long>(output_stoich[p][t] - input_stoich[p][t]);
            }
            if (dot != 0) return false;
        }
        return true;
    }

    long long invariant_value(const std::vector<int>& weights, const std::vector<int>& marking) const {
        long long v = 0;
        for (std::size_t p = 0; p < n_places && p < weights.size() && p < marking.size(); ++p) {
            v += static_cast<long long>(weights[p]) * static_cast<long long>(marking[p]);
        }
        return v;
    }
};

// Compositional gluing of two Open Petri Nets along matching output_ports(A) == input_ports(B).
inline OpenPetriNet compose_open_petri_nets(const OpenPetriNet& a, const OpenPetriNet& b) {
    if (a.output_ports.size() != b.input_ports.size()) {
        throw std::invalid_argument("OpenPetriNet interface arity mismatch");
    }
    const std::size_t k = a.output_ports.size();

    // Map places of B into composite place indices: glued B input ports reuse A output ports.
    std::vector<std::size_t> b_place_map(b.n_places, 0);
    std::size_t next_place = a.n_places;
    for (std::size_t p = 0; p < b.n_places; ++p) {
        bool glued = false;
        for (std::size_t idx = 0; idx < k; ++idx) {
            if (b.input_ports[idx] == p) {
                b_place_map[p] = a.output_ports[idx];
                glued = true;
                break;
            }
        }
        if (!glued) b_place_map[p] = next_place++;
    }

    OpenPetriNet comp;
    comp.n_places = next_place;
    comp.n_transitions = a.n_transitions + b.n_transitions;
    comp.input_stoich.assign(comp.n_places, std::vector<int>(comp.n_transitions, 0));
    comp.output_stoich.assign(comp.n_places, std::vector<int>(comp.n_transitions, 0));

    for (std::size_t p = 0; p < a.n_places; ++p) {
        for (std::size_t t = 0; t < a.n_transitions; ++t) {
            comp.input_stoich[p][t] = a.input_stoich[p][t];
            comp.output_stoich[p][t] = a.output_stoich[p][t];
        }
    }
    for (std::size_t p = 0; p < b.n_places; ++p) {
        const std::size_t cp = b_place_map[p];
        for (std::size_t t = 0; t < b.n_transitions; ++t) {
            comp.input_stoich[cp][a.n_transitions + t] += b.input_stoich[p][t];
            comp.output_stoich[cp][a.n_transitions + t] += b.output_stoich[p][t];
        }
    }
    comp.input_ports = a.input_ports;
    comp.output_ports.reserve(b.output_ports.size());
    for (std::size_t p : b.output_ports) comp.output_ports.push_back(b_place_map[p]);
    return comp;
}

// ============================================================================
// Bitemporal Event-Complex (Valid Time x Transaction Time + Causal DAG)
// ============================================================================

struct BitemporalEvent {
    std::size_t id{0};
    double valid_start{0.0};
    double valid_end{0.0};
    double tx_recorded{0.0};
    double tx_superseded{std::numeric_limits<double>::infinity()};
    std::size_t actor_group{0};
    double value_delta{0.0};
    std::vector<std::size_t> causal_parents;
};

struct BitemporalAudit {
    std::size_t active_events{0};
    double net_value{0.0};
    bool causal_monotone{true};
    std::size_t retroactive_revisions{0};
    std::size_t causal_violations{0};
};

class BitemporalEventComplex {
public:
    void add_event(BitemporalEvent ev) { events_.push_back(std::move(ev)); }
    const std::vector<BitemporalEvent>& events() const { return events_; }

    // As-of slice: events active at world valid time t_valid according to database state at t_tx.
    std::vector<BitemporalEvent> slice(double t_valid, double t_tx) const {
        std::vector<BitemporalEvent> out;
        for (const auto& ev : events_) {
            const bool valid_ok = (ev.valid_start <= t_valid && t_valid < ev.valid_end);
            const bool tx_ok = (ev.tx_recorded <= t_tx && t_tx < ev.tx_superseded);
            if (valid_ok && tx_ok) out.push_back(ev);
        }
        return out;
    }

    // Audit causal monotonicity (parent valid_start <= child valid_start) and retroactive revisions
    // (tx_recorded > valid_start).
    BitemporalAudit audit(double t_valid, double t_tx) const {
        BitemporalAudit rep;
        const auto active = slice(t_valid, t_tx);
        rep.active_events = active.size();
        for (const auto& ev : active) rep.net_value += ev.value_delta;

        for (const auto& ev : events_) {
            if (ev.tx_recorded <= t_tx && ev.tx_recorded > ev.valid_start + 1e-12) {
                ++rep.retroactive_revisions;
            }
            for (std::size_t pid : ev.causal_parents) {
                for (const auto& parent : events_) {
                    if (parent.id == pid && parent.valid_start > ev.valid_start + 1e-12) {
                        rep.causal_monotone = false;
                        ++rep.causal_violations;
                    }
                }
            }
        }
        return rep;
    }

    // Retroactive audit delta between what the institution believed at tx_early vs tx_late for valid time t_valid.
    double revision_delta(double t_valid, double tx_early, double tx_late) const {
        double v_early = 0.0;
        for (const auto& e : slice(t_valid, tx_early)) v_early += e.value_delta;
        double v_late = 0.0;
        for (const auto& e : slice(t_valid, tx_late)) v_late += e.value_delta;
        return v_late - v_early;
    }

private:
    std::vector<BitemporalEvent> events_;
};

} // namespace hermeneia::open_games
