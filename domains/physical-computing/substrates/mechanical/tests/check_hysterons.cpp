// Checks of the hysteron substrates (hysterons.hpp).
//
// - The parallel bank's force equals Σ k_i (x − a_i s_i) with each element followed on its own by its force
//   thresholds, on 100 random histories.
// - The bank keeps return-point memory: after a rise from m to a, an excursion inside [m, a] returning to a
//   restores the branches exactly (Mayergoyz 1991).
// - The bank's loop area over a full cycle, ∮ F dx by fine quadrature, equals Σ_i a_i(f_up,i − f_down,i) − k_i a_i².
// - The series chain's states are mechanical equilibria: Σ ε_i = L with ε_i = f/k_i + s_i a_i, and every
//   element lies inside its own branch's range (f < f_up on branch 0, f > f_down on branch 1), on random chains.
// - Identical elements in series snap one at a time: N snaps on loading at f = f_up, each dropping the force by
//   a/C, and N on unloading at f_down (Puglisi and Truskinovsky 2000).
// - The work of a full cycle equals N a (f_up − f_down) − N a²/C.
// - A chain with f_up − f_down < a/C is refused: its elements are not bistable in it (h⁺ < h⁻).
// - The declared counter reads 0, 1, 2, 3 cycles as 000, 001, 100, 110 and then stays; the toggle settles
//   into a period-2 orbit after one cycle; both are reproduced by an independent method, the field stepped
//   by 10⁻⁴ with full relaxation at every step.
// - Both designs keep their sequences under 200 random perturbations of every parameter by up to 10⁻³.

#include <cmath>
#include <vector>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>
#include <physical_computing/mechanical/hysterons.hpp>

using calx::verification::Suite;
namespace mech = physical_computing::mechanical;
namespace sm = physis::statistical_mechanics;

namespace {

std::vector<mech::BistableElement> random_elements(calx::random::Stream& rng, std::size_t n) {
  std::vector<mech::BistableElement> e(n);
  for (auto& x : e) {
    x.stiffness = rng.uniform(50, 200);
    x.shift = rng.uniform(0.002, 0.01);
    x.f_down = rng.uniform(-1.0, 0.5);
    x.f_up = x.f_down + x.stiffness * x.shift + rng.uniform(0.2, 1.5);  // f_up - f_down > k a: bistable alone
  }
  return e;
}

// The field stepped by `step` with full relaxation at every step: an independent way to cycle a design.
std::vector<sm::Bits> stepped(const mech::CyclicDesign& d, std::size_t cycles, double step) {
  const auto m = d.model();
  sm::Bits s = 0;
  for (double H = d.low - 3; H < d.low; H += step) s = *m.relax(s, H);
  s = *m.relax(s, d.low);
  std::vector<sm::Bits> out{s};
  for (std::size_t k = 0; k < cycles; k++) {
    for (double H = d.low; H <= d.high; H += step) s = *m.relax(s, H);
    s = *m.relax(s, d.high);
    for (double H = d.high; H >= d.low; H -= step) s = *m.relax(s, H);
    s = *m.relax(s, d.low);
    out.push_back(s);
  }
  return out;
}

}  // namespace

int main() {
  Suite s;
  calx::random::Stream rng(20261209, 61, 0, 0);

  // ---- the parallel bank -----------------------------------------------------------------------------------------------------------
  {
    double worst = 0;
    for (int t = 0; t < 100; t++) {
      const auto e = random_elements(rng, 8);
      mech::ParallelBank bank(e);
      std::vector<int> branch(8, 0);
      for (int k = 0; k < 40; k++) {
        const double x = rng.uniform(-0.03, 0.04);
        bank.drive(x);
        double F = 0;
        for (std::size_t i = 0; i < 8; i++) {
          if (branch[i] == 0 && e[i].stiffness * x >= e[i].f_up) branch[i] = 1;
          else if (branch[i] == 1 && e[i].stiffness * (x - e[i].shift) <= e[i].f_down) branch[i] = 0;
          F += e[i].stiffness * (x - e[i].shift * branch[i]);
        }
        worst = std::max(worst, std::abs(bank.force() - F));
      }
    }
    s.check("bank force = sum k (x - a s), elements followed alone (N)", worst, 1e-12);

    int broken = 0;
    for (int t = 0; t < 200; t++) {
      mech::ParallelBank bank(random_elements(rng, 8));
      for (int k = 0; k < 10; k++) bank.drive(rng.uniform(-0.03, 0.04));
      const double m = rng.uniform(-0.03, 0.0), a = m + rng.uniform(0.005, 0.05);
      bank.drive(m - 0.05);
      bank.drive(a);
      const auto at_a = bank.preisach().state();
      for (int k = 0; k < 12; k++) bank.drive(rng.uniform(m, a));
      bank.drive(a);
      broken += bank.preisach().state() != at_a;
    }
    s.require("the bank keeps return-point memory", broken == 0);

    const auto e = random_elements(rng, 6);
    mech::ParallelBank bank(e);
    double lo = 0, hi = 0;
    for (const auto& x : e) {
      lo = std::min(lo, x.f_down / x.stiffness + x.shift - 0.01);
      hi = std::max(hi, x.f_up / x.stiffness + 0.01);
    }
    bank.drive(lo);
    const int n = 400000;
    const double dx = (hi - lo) / n;
    double area = 0, F = bank.force();
    for (int pass = 0; pass < 2; pass++)
      for (int k = 1; k <= n; k++) {
        const double x = pass == 0 ? lo + k * dx : hi - k * dx;
        bank.drive(x);
        const double G = bank.force();
        area += 0.5 * (F + G) * (pass == 0 ? dx : -dx);
        F = G;
      }
    double want = 0, jumps = 0;
    for (std::size_t i = 0; i < e.size(); i++) {
      want += bank.loop_area(i);
      jumps += 2 * e[i].stiffness * e[i].shift;
    }
    s.check("bank loop area = sum a (f_up - f_down) - k a^2 (J)", std::abs(area - want), jumps * dx);
  }

  // ---- the series chain ------------------------------------------------------------------------------------------------------------
  {
    int bad = 0, snaps = 0;
    for (int t = 0; t < 50; t++) {
      auto e = random_elements(rng, 6);
      for (auto& x : e) x.f_up = x.f_down + 2.0 + rng.uniform(0, 1);  // wide enough to hold every snap
      mech::SeriesChain chain(e);
      double L0 = -1;
      for (const auto& x : e) L0 = std::min(L0, chain.compliance() * x.f_down - 0.5);
      chain.reset(L0);
      for (int k = 0; k < 20; k++) {
        const double L = rng.uniform(-0.2, 0.3);
        snaps += static_cast<int>(chain.drive(L).size());
        const double f = chain.force();
        double sum = 0;
        for (std::size_t i = 0; i < e.size(); i++) {
          const int b = sm::bit(chain.state(), i);
          sum += f / e[i].stiffness + b * e[i].shift;
          if (b == 0 && !(f < e[i].f_up)) bad++;
          if (b == 1 && !(f > e[i].f_down)) bad++;
        }
        if (std::abs(sum - L) > 1e-12) bad++;
      }
    }
    s.require("series chain states are equilibria inside every element's branch", bad == 0 && snaps > 100);

    const std::size_t N = 8;
    const mech::BistableElement el{100.0, 0.01, 1.0, 0.2};  // a/C = 0.125 N < f_up - f_down = 0.8 N
    mech::SeriesChain chain(std::vector<mech::BistableElement>(N, el));
    const double C = chain.compliance();
    chain.reset(-0.5);
    const double start = chain.extension();
    const auto up = chain.drive(1.0);
    int wrong = 0;
    sm::Bits prev = 0;
    for (const auto& [L, after] : up) {
      wrong += std::abs(chain.force(L, prev) - el.f_up) > 1e-12;
      wrong += std::abs(chain.force(L, prev) - chain.force(L, after) - el.shift / C) > 1e-12;
      prev = after;
    }
    const auto down = chain.drive(start);
    for (const auto& [L, after] : down) {
      wrong += std::abs(chain.force(L, prev) - el.f_down) > 1e-12;
      prev = after;
    }
    s.require("identical elements: N snaps at f_up dropping a/C, N at f_down", up.size() == N && down.size() == N && wrong == 0);

    chain.reset(-0.5);
    const double w = chain.work(1.0) + chain.work(-0.5);
    s.check("cycle work = N a (f_up - f_down) - N a^2/C (J)", std::abs(w - chain.identical_cycle_dissipation()), 1e-12);

    const mech::BistableElement narrow{100.0, 0.01, 1.0, 0.95};  // a/C = 0.125 N > f_up - f_down = 0.05 N
    bool refused = false;
    try {
      mech::SeriesChain bad_chain(std::vector<mech::BistableElement>(N, narrow));
    } catch (const std::invalid_argument&) {
      refused = true;
    }
    s.require("f_up - f_down < a/C: the element is not bistable in the chain, refused", refused);
  }

  // ---- the counter and the toggle --------------------------------------------------------------------------------------------------
  {
    const auto counter = mech::three_cycle_counter();
    const auto seq = counter.run(6);
    const std::vector<sm::Bits> want{0, 1, 4, 6, 6, 6, 6};
    s.require("counter: 000, 001, 100, 110 after 0..3 cycles, then 110", seq == want);
    s.require("counter reproduced with the field stepped by 1e-4", stepped(counter, 6, 1e-4) == want);

    const auto toggle = mech::period_two_toggle();
    const auto tq = toggle.run(9);
    const auto per = sm::periodicity(tq);
    s.require("toggle: period 2 after one cycle (states 100 and 001)",
              per.period == 2 && per.transient == 1 && tq[1] == 4 && tq[2] == 1);
    s.require("toggle reproduced with the field stepped by 1e-4", stepped(toggle, 9, 1e-4) == tq);

    int kept = 0;
    for (const auto* d : {&counter, &toggle}) {
      const auto ref = d->run(8);
      for (int t = 0; t < 200; t++) {
        auto p = *d;
        const double del = 1e-3;
        p.low += rng.uniform(-del, del);
        p.high += rng.uniform(-del, del);
        for (auto& h : p.hysterons) {
          h.up += rng.uniform(-del, del);
          h.down += rng.uniform(-del, del);
        }
        for (std::size_t i = 0; i < 3; i++)
          for (std::size_t j = 0; j < 3; j++)
            if (i != j) p.couplings[i][j] += rng.uniform(-del, del);
        kept += p.run(8) == ref;
      }
    }
    s.require("both designs survive 200 perturbations of 1e-3 each", kept == 400);
  }

  return s.done();
}
