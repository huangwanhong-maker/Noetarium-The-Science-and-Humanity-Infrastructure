// The energy of a run: a measure on its counted actions and on the time its components spend in their power states.
//
// ACTIONS AND STATES. A component's work is a sequence of actions of declared kinds (an SRAM word read, a synaptic operation, a
// neuron update, a flit through a router, a bit over a millimetre of wire), and between actions it sits in power states (on,
// clock-gated, retention, off). A run's ledger counts, for each component c and action a, the number n(c, a), and for each state s
// the time τ(c, s) spent in it. A coefficient table gives the energy e(a) of one action (joules) and the power p(s) of each state
// (watts), each with an interval [low, high] that contains the true value, a grade and a source:
//
//   A  measured on this design (silicon, or gate-level simulation of its own netlist);
//   B  published for a comparable design, or a model fitted to measurements, carried over with its conditions;
//   C  assumed, or scaled from another technology by a stated rule.
//
// THE MEASURE. E = Σ_{c,a} n(c, a) e(a) + Σ_{c,s} τ(c, s) p(s). Three facts make it useful (the design's §8, Propositions P3, P4):
//
//   - it is linear in the coefficients, so a run is costed under another table by a dot product, without running it again;
//   - since n, τ ≥ 0, the energy under any coefficients within their intervals lies in [Σ n e_low + Σ τ p_low, Σ n e_high + Σ τ p_high],
//     and both ends are attained: exact bounds, never a guess at an error bar;
//   - an account by component pushes forward along any map of components to groups (tiles, chips, kinds): the energy of a group is
//     the sum over its components, sums over groups give the total, and pushing forward along g then h is pushing along h ∘ g.
//
// It also says how much of the estimate rests on each grade, so that an energy resting mostly on assumptions says so.

#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace computer_engineering::energy {

enum class Grade { A = 0, B = 1, C = 2 };

inline std::string_view grade_name(Grade g) { return g == Grade::A ? "A" : g == Grade::B ? "B" : "C"; }
inline Grade parse_grade(std::string_view s) {
  if (s == "A") return Grade::A;
  if (s == "B") return Grade::B;
  if (s == "C") return Grade::C;
  throw std::invalid_argument("computer_engineering::energy: a grade is A, B or C, not \"" + std::string(s) + "\"");
}

struct Coefficient {
  double value = 0, low = 0, high = 0;  // joules per action, or watts in a state
  Grade grade = Grade::C;
  std::string source;
  Coefficient() = default;
  Coefficient(double v, double lo, double hi, Grade g, std::string src) : value(v), low(lo), high(hi), grade(g), source(std::move(src)) {
    if (!(lo >= 0) || !(lo <= v) || !(v <= hi) || !std::isfinite(hi))
      throw std::invalid_argument("computer_engineering::energy::Coefficient: 0 ≤ low ≤ value ≤ high, finite (" + source + ")");
  }
};

// The names of actions and power states, each given a small index once.
class Vocabulary {
 public:
  std::size_t action(std::string_view name) { return intern(actions_, action_index_, name); }
  std::size_t state(std::string_view name) { return intern(states_, state_index_, name); }
  std::size_t find_action(std::string_view name) const { return find(action_index_, name, "action"); }
  std::size_t find_state(std::string_view name) const { return find(state_index_, name, "power state"); }
  const std::vector<std::string>& actions() const { return actions_; }
  const std::vector<std::string>& states() const { return states_; }

 private:
  static std::size_t intern(std::vector<std::string>& names, std::unordered_map<std::string, std::size_t>& index, std::string_view name) {
    const auto it = index.find(std::string(name));
    if (it != index.end()) return it->second;
    names.emplace_back(name);
    index.emplace(std::string(name), names.size() - 1);
    return names.size() - 1;
  }
  static std::size_t find(const std::unordered_map<std::string, std::size_t>& index, std::string_view name, const char* what) {
    const auto it = index.find(std::string(name));
    if (it == index.end()) throw std::invalid_argument("computer_engineering::energy: no " + std::string(what) + " \"" + std::string(name) + "\"");
    return it->second;
  }
  std::vector<std::string> actions_, states_;
  std::unordered_map<std::string, std::size_t> action_index_, state_index_;
};

// A table of coefficients by name: energies of actions, powers of states.
class Table {
 public:
  std::string name, technology;
  void set_action(const std::string& action, Coefficient c) { actions_[action] = std::move(c); }
  void set_state(const std::string& state, Coefficient c) { states_[state] = std::move(c); }
  bool has_action(std::string_view a) const { return actions_.count(std::string(a)) > 0; }
  bool has_state(std::string_view s) const { return states_.count(std::string(s)) > 0; }
  const Coefficient& action(std::string_view a) const {
    const auto it = actions_.find(std::string(a));
    if (it == actions_.end()) throw std::invalid_argument("computer_engineering::energy: the table \"" + name + "\" gives no energy for the action \"" + std::string(a) + "\"");
    return it->second;
  }
  const Coefficient& state(std::string_view s) const {
    const auto it = states_.find(std::string(s));
    if (it == states_.end()) throw std::invalid_argument("computer_engineering::energy: the table \"" + name + "\" gives no power for the state \"" + std::string(s) + "\"");
    return it->second;
  }
  const std::unordered_map<std::string, Coefficient>& actions() const { return actions_; }
  const std::unordered_map<std::string, Coefficient>& states() const { return states_; }

  // α A + β B, coefficient by coefficient (intervals and grades: the worse grade, the sources joined); both must name the same.
  static Table combine(double alpha, const Table& a, double beta, const Table& b) {
    if (alpha < 0 || beta < 0) throw std::invalid_argument("computer_engineering::energy::Table::combine: non-negative weights");
    Table t;
    t.name = "combination";
    auto mix = [&](const Coefficient& x, const Coefficient& y) {
      return Coefficient(alpha * x.value + beta * y.value, alpha * x.low + beta * y.low, alpha * x.high + beta * y.high,
                         static_cast<Grade>(std::max(static_cast<int>(x.grade), static_cast<int>(y.grade))), x.source + "; " + y.source);
    };
    for (const auto& [k, c] : a.actions_) t.actions_[k] = mix(c, b.action(k));
    for (const auto& [k, c] : a.states_) t.states_[k] = mix(c, b.state(k));
    return t;
  }

 private:
  std::unordered_map<std::string, Coefficient> actions_, states_;
};

// A run's counts of actions and times in states, component by component.
class Ledger {
 public:
  Ledger() = default;
  Ledger(std::size_t components, std::size_t actions, std::size_t states)
      : components_(components), actions_(actions), states_(states), counts_(components * actions, 0.0), residence_(components * states, 0.0) {}

  std::size_t components() const { return components_; }
  std::size_t actions() const { return actions_; }
  std::size_t states() const { return states_; }

  void add(std::size_t component, std::size_t action, double n = 1) { counts_[component * actions_ + action] += n; }
  void reside(std::size_t component, std::size_t state, double seconds) { residence_[component * states_ + state] += seconds; }
  double count(std::size_t component, std::size_t action) const { return counts_[component * actions_ + action]; }
  double residence(std::size_t component, std::size_t state) const { return residence_[component * states_ + state]; }
  double total(std::size_t action) const {
    double s = 0;
    for (std::size_t c = 0; c < components_; c++) s += count(c, action);
    return s;
  }
  // Another ledger of the same shape, added in (the ledgers of logical processes joined).
  void merge(const Ledger& o) {
    if (o.components_ != components_ || o.actions_ != actions_ || o.states_ != states_) throw std::invalid_argument("computer_engineering::energy::Ledger::merge: ledgers of one shape");
    for (std::size_t i = 0; i < counts_.size(); i++) counts_[i] += o.counts_[i];
    for (std::size_t i = 0; i < residence_.size(); i++) residence_[i] += o.residence_[i];
  }
  // Room for more actions or states named after the ledger was made.
  void widen(std::size_t actions, std::size_t states) {
    if (actions < actions_ || states < states_) throw std::invalid_argument("computer_engineering::energy::Ledger::widen: only wider");
    std::vector<double> c(components_ * actions, 0.0), r(components_ * states, 0.0);
    for (std::size_t k = 0; k < components_; k++) {
      for (std::size_t a = 0; a < actions_; a++) c[k * actions + a] = counts_[k * actions_ + a];
      for (std::size_t s = 0; s < states_; s++) r[k * states + s] = residence_[k * states_ + s];
    }
    counts_ = std::move(c), residence_ = std::move(r), actions_ = actions, states_ = states;
  }

 private:
  std::size_t components_ = 0, actions_ = 0, states_ = 0;
  std::vector<double> counts_, residence_;
};

struct Energy {
  double value = 0, low = 0, high = 0;  // joules
  Energy& operator+=(const Energy& o) {
    value += o.value, low += o.low, high += o.high;
    return *this;
  }
};

struct Account {
  Energy total, dynamic, leakage;  // dynamic: actions; leakage: residence in states
  std::vector<Energy> by_component, by_action, by_state;
  std::array<double, 3> by_grade{0, 0, 0};  // of total.value, resting on coefficients of grade A, B, C
};

// The energy of a ledger under a table; an action counted or a state occupied that the table does not price is refused, by name.
inline Account account(const Ledger& ledger, const Vocabulary& vocabulary, const Table& table) {
  if (vocabulary.actions().size() > ledger.actions() || vocabulary.states().size() > ledger.states())
    throw std::invalid_argument("computer_engineering::energy::account: the vocabulary names more actions or states than the ledger holds");
  Account a;
  a.by_component.assign(ledger.components(), {});
  a.by_action.assign(vocabulary.actions().size(), {});
  a.by_state.assign(vocabulary.states().size(), {});
  for (std::size_t k = 0; k < vocabulary.actions().size(); k++) {
    bool used = false;
    for (std::size_t c = 0; c < ledger.components() && !used; c++) used = ledger.count(c, k) != 0;
    if (!used) continue;
    const Coefficient& e = table.action(vocabulary.actions()[k]);
    for (std::size_t c = 0; c < ledger.components(); c++) {
      const double n = ledger.count(c, k);
      if (n == 0) continue;
      const Energy x{n * e.value, n * e.low, n * e.high};
      a.by_component[c] += x, a.by_action[k] += x, a.dynamic += x;
      a.by_grade[static_cast<int>(e.grade)] += x.value;
    }
  }
  for (std::size_t k = 0; k < vocabulary.states().size(); k++) {
    bool used = false;
    for (std::size_t c = 0; c < ledger.components() && !used; c++) used = ledger.residence(c, k) != 0;
    if (!used) continue;
    const Coefficient& p = table.state(vocabulary.states()[k]);
    for (std::size_t c = 0; c < ledger.components(); c++) {
      const double t = ledger.residence(c, k);
      if (t == 0) continue;
      const Energy x{t * p.value, t * p.low, t * p.high};
      a.by_component[c] += x, a.by_state[k] += x, a.leakage += x;
      a.by_grade[static_cast<int>(p.grade)] += x.value;
    }
  }
  a.total = a.dynamic;
  a.total += a.leakage;
  return a;
}

// The account by component pushed forward along `group_of` (component → group): each group's energy, the sum of its components'.
inline std::vector<Energy> pushforward(std::span<const Energy> by_component, std::span<const std::size_t> group_of, std::size_t groups) {
  if (group_of.size() != by_component.size()) throw std::invalid_argument("computer_engineering::energy::pushforward: a group for every component");
  std::vector<Energy> out(groups);
  for (std::size_t c = 0; c < by_component.size(); c++) {
    if (group_of[c] >= groups) throw std::out_of_range("computer_engineering::energy::pushforward: no such group");
    out[group_of[c]] += by_component[c];
  }
  return out;
}

}  // namespace computer_engineering::energy
