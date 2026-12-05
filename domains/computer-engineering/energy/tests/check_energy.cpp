// Checks of computer_engineering::energy: the energy of a run as a measure on its actions and states.
//
// - By hand: two components, three actions and two states, the energy, its bounds and its split by grade.
// - Linearity (P3): on 200 random ledgers and pairs of tables, the energy under α A + β B is α E(A) + β E(B), so a run is recosted
//   by a dot product.
// - Exact bounds (P4): under 2,000 tables drawn with every coefficient inside its interval, the energy stays within the bounds,
//   and the bounds are attained by the tables at the ends of the intervals.
// - Pushforwards: the groups' energies sum to the total, and pushing forward along g and then h is pushing forward along h ∘ g.
// - Ledgers merged (as logical processes' are) give the sum of their accounts.
// - Refusals: an action counted that the table does not price, named; a coefficient outside its interval.

#include <computer_engineering/energy/energy.hpp>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <cmath>
#include <string>
#include <vector>

namespace en = computer_engineering::energy;

namespace {

en::Table random_table(calx::random::Stream& g, const en::Vocabulary& v) {
  en::Table t;
  t.name = "random";
  for (const auto& a : v.actions()) {
    const double lo = g.uniform(0, 1e-12), hi = lo + g.uniform(0, 2e-12);
    t.set_action(a, en::Coefficient(g.uniform(lo, hi), lo, hi, static_cast<en::Grade>(g.below(3)), "drawn"));
  }
  for (const auto& st : v.states()) {
    const double lo = g.uniform(0, 1e-3), hi = lo + g.uniform(0, 1e-3);
    t.set_state(st, en::Coefficient(g.uniform(lo, hi), lo, hi, static_cast<en::Grade>(g.below(3)), "drawn"));
  }
  return t;
}

en::Ledger random_ledger(calx::random::Stream& g, std::size_t components, const en::Vocabulary& v) {
  en::Ledger l(components, v.actions().size(), v.states().size());
  for (std::size_t c = 0; c < components; c++) {
    for (std::size_t a = 0; a < v.actions().size(); a++)
      if (g.uniform() < 0.7) l.add(c, a, static_cast<double>(g.below(100000)));
    for (std::size_t s = 0; s < v.states().size(); s++) l.reside(c, s, g.uniform(0, 1e-3));
  }
  return l;
}

double rel(double a, double b) { return std::fabs(a - b) / std::max(1e-300, std::fabs(b)); }

}  // namespace

int main() {
  calx::verification::Suite s;

  // ---- By hand ----------------------------------------------------------------------------------------------------------------------
  {
    en::Vocabulary v;
    const auto read = v.action("sram read"), add = v.action("add"), flit = v.action("flit");
    const auto on = v.state("on"), gated = v.state("gated");
    en::Table t;
    t.name = "by hand";
    t.set_action("sram read", en::Coefficient(10e-12, 8e-12, 14e-12, en::Grade::B, "Horowitz 2014, 8 KB at 45 nm"));
    t.set_action("add", en::Coefficient(0.1e-12, 0.1e-12, 0.1e-12, en::Grade::B, "Horowitz 2014, 32-bit add"));
    t.set_action("flit", en::Coefficient(1e-12, 0.5e-12, 2e-12, en::Grade::C, "assumed"));
    t.set_state("on", en::Coefficient(1e-3, 1e-3, 1e-3, en::Grade::C, "assumed"));
    t.set_state("gated", en::Coefficient(1e-4, 0, 2e-4, en::Grade::C, "assumed"));
    en::Ledger l(2, 3, 2);
    l.add(0, read, 1000), l.add(0, add, 4000), l.add(1, flit, 500);
    l.reside(0, on, 1e-6), l.reside(1, gated, 1e-6);
    const auto a = en::account(l, v, t);
    // dynamic: 1000·10 + 4000·0.1 + 500·1 = 10,900 pJ; leakage: 1 mW·1 µs + 0.1 mW·1 µs = 1100 pJ
    s.check("two components by hand: 10,900 pJ of actions and 1,100 pJ of leakage, relative error of the total", rel(a.total.value, 12000e-12), 1e-12);
    s.check("its lower bound 8,000 + 400 + 250 + 1,000 + 0 = 9,650 pJ", rel(a.total.low, 9650e-12), 1e-12);
    s.check("its upper bound 14,000 + 400 + 1,000 + 1,000 + 200 = 16,600 pJ", rel(a.total.high, 16600e-12), 1e-12);
    s.check("the share resting on grade B: 10,400 of 12,000 pJ", rel(a.by_grade[1], 10400e-12), 1e-12);
    s.require("dynamic and leakage add to the total; components to it too",
              rel(a.dynamic.value + a.leakage.value, a.total.value) < 1e-15 && rel(a.by_component[0].value + a.by_component[1].value, a.total.value) < 1e-15);
  }

  // ---- Linearity, bounds, pushforwards, merging --------------------------------------------------------------------------------------
  {
    calx::random::Stream g(20261206, 12, 0, 0);
    en::Vocabulary v;
    for (const char* a : {"sram read", "sram write", "synop", "neuron update", "flit", "link bit", "packet"}) v.action(a);
    for (const char* st : {"on", "gated", "retention"}) v.state(st);
    double worst_linear = 0;
    for (int t = 0; t < 200; t++) {
      const auto l = random_ledger(g, 1 + g.below(30), v);
      const auto A = random_table(g, v), B = random_table(g, v);
      const double alpha = g.uniform(0, 3), beta = g.uniform(0, 3);
      const auto mixed = en::account(l, v, en::Table::combine(alpha, A, beta, B)).total;
      const auto ea = en::account(l, v, A).total, eb = en::account(l, v, B).total;
      worst_linear = std::max({worst_linear, rel(mixed.value, alpha * ea.value + beta * eb.value), rel(mixed.low, alpha * ea.low + beta * eb.low),
                               rel(mixed.high, alpha * ea.high + beta * eb.high)});
    }
    s.check("200 random ledgers: the energy under α A + β B against α E(A) + β E(B), worst relative error (P3)", worst_linear, 1e-12);

    const auto l = random_ledger(g, 20, v);
    const auto T = random_table(g, v);
    const auto bounds = en::account(l, v, T).total;
    int inside = 0;
    for (int t = 0; t < 2000; t++) {
      en::Table d = T;
      for (const auto& [name, c] : T.actions()) d.set_action(name, en::Coefficient(g.uniform(c.low, c.high), c.low, c.high, c.grade, c.source));
      for (const auto& [name, c] : T.states()) d.set_state(name, en::Coefficient(g.uniform(c.low, c.high), c.low, c.high, c.grade, c.source));
      const double e = en::account(l, v, d).total.value;
      if (e >= bounds.low * (1 - 1e-12) && e <= bounds.high * (1 + 1e-12)) inside++;
    }
    s.require("2,000 tables drawn within the intervals: every energy within the bounds (P4)", inside == 2000);
    en::Table lo = T, hi = T;
    for (const auto& [name, c] : T.actions()) lo.set_action(name, en::Coefficient(c.low, c.low, c.high, c.grade, c.source)), hi.set_action(name, en::Coefficient(c.high, c.low, c.high, c.grade, c.source));
    for (const auto& [name, c] : T.states()) lo.set_state(name, en::Coefficient(c.low, c.low, c.high, c.grade, c.source)), hi.set_state(name, en::Coefficient(c.high, c.low, c.high, c.grade, c.source));
    s.require("and the bounds are attained at the ends of the intervals: they are exact",
              rel(en::account(l, v, lo).total.value, bounds.low) < 1e-12 && rel(en::account(l, v, hi).total.value, bounds.high) < 1e-12);

    const auto a = en::account(l, v, T);
    std::vector<std::size_t> g1(20), g2(5);
    for (std::size_t c = 0; c < 20; c++) g1[c] = c % 5;      // components → 5 tiles
    for (std::size_t k = 0; k < 5; k++) g2[k] = k < 2 ? 0 : 1;  // tiles → 2 chips
    const auto tiles = en::pushforward(a.by_component, g1, 5);
    const auto chips = en::pushforward(tiles, g2, 2);
    std::vector<std::size_t> composed(20);
    for (std::size_t c = 0; c < 20; c++) composed[c] = g2[g1[c]];
    const auto direct = en::pushforward(a.by_component, composed, 2);
    double sum = 0;
    for (const auto& e : tiles) sum += e.value;
    s.require("pushed forward to tiles, the energies sum to the total; to chips through tiles, as directly along the composite",
              rel(sum, a.total.value) < 1e-13 && rel(chips[0].value, direct[0].value) < 1e-13 && rel(chips[1].high, direct[1].high) < 1e-13);

    auto l1 = random_ledger(g, 20, v), l2 = random_ledger(g, 20, v);
    const double e1 = en::account(l1, v, T).total.value, e2 = en::account(l2, v, T).total.value;
    l1.merge(l2);
    s.check("two ledgers merged: the account of the merge against the sum of the accounts", rel(en::account(l1, v, T).total.value, e1 + e2), 1e-13);
  }

  // ---- Refusals ---------------------------------------------------------------------------------------------------------------------
  {
    en::Vocabulary v;
    const auto a = v.action("dram read");
    en::Ledger l(1, 1, 0);
    l.add(0, a, 1);
    en::Table t;
    t.name = "empty";
    std::string what;
    try {
      (void)en::account(l, v, t);
    } catch (const std::invalid_argument& e) {
      what = e.what();
    }
    s.require("an action counted that the table does not price is refused, by name", what.find("dram read") != std::string::npos, what);
    bool refused = false;
    try {
      (void)en::Coefficient(1, 2, 3, en::Grade::C, "x");
    } catch (const std::invalid_argument&) {
      refused = true;
    }
    s.require("a coefficient below its interval is refused", refused);
  }

  return s.done();
}
