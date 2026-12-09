// Checks of logic in one cell (gene_logic.hpp).
//
// - The NOR gate is high only with both inputs low, exactly leak + amplitude there and leak with both high;
//   the cooperativity ω₁₂ changes the corner where both inputs are present and nothing else.
// - The logarithmic gain at the threshold is ch46's (n/2) α/(2α₀ + α), held to a central difference.
// - In the cascade the midpoint is an exact fixed point and Φ'(K) = −n(R − 1)/(2(R + 1)), held to a central
//   difference; the two forms of the restoration bound are inverse to each other, and ch46's two worked
//   pairs (n = 2.5 with R = 9, n = 4 with R = 3) sit exactly on it.
// - Above the bound the cascade holds two levels at any depth, which are a 2-cycle of one stage; below it
//   every start runs to one level, so the logic is lost.
// - The shared dCas9 pool is conserved, and the derepression of a gate by other guides is (1 + Σ)/(1 + g_k).
// - Each integrase acts once (a second pulse writes nothing), disjoint intervals commute, strictly
//   interleaved antiparallel ones do not, and a tape depends only on the order of first arrivals.
// - The ordered-subset count is ⌊e·k!⌋ exactly for k ≤ 10; the plain interleaved array of 2k sites reaches
//   k² + 1 of those states, all of them for k ≤ 2 and fewer for k ≥ 3, while disjoint intervals reach 2^k.
// - One output molecule with its messenger costs 6.7 × 10⁴ k_BT, within a factor of 1.5 of ch46's 10⁵.

#include <physical_computing/living/gene_logic.hpp>

#include <calx/verification/check.hpp>

#include <cmath>
#include <numbers>
#include <vector>

using namespace physical_computing;

namespace {

// Every word over {1..k} of length at most `longest`, as a list.
void words(int k, std::size_t longest, std::vector<int>& prefix, std::vector<std::vector<int>>& out) {
  out.push_back(prefix);
  if (prefix.size() == longest) return;
  for (int i = 1; i <= k; i++) {
    prefix.push_back(i);
    words(k, longest, prefix, out);
    prefix.pop_back();
  }
}

std::vector<int> first_arrivals(const std::vector<int>& word) {
  std::vector<int> out;
  for (int i : word)
    if (std::find(out.begin(), out.end(), i) == out.end()) out.push_back(i);
  return out;
}

}  // namespace

int main() {
  calx::verification::Suite s;

  // 1. The NOR gate.
  {
    living::HillGate g;
    g.leak = 0.02, g.amplitude = 1, g.threshold = 1, g.hill = 2;
    s.check("gene logic: NOR(0, 0) = α₀ + α", g.nor(0, 0, 1, 2, 1, 2) - (g.leak + g.amplitude), 1e-15);
    s.require("gene logic: NOR is low with either input high",
              g.nor(100, 0, 1, 2, 1, 2) < 1e-3 + g.leak && g.nor(0, 100, 1, 2, 1, 2) < 1e-3 + g.leak);
    s.require("gene logic: and lowest with both high", g.nor(100, 100, 1, 2, 1, 2) < g.nor(100, 0, 1, 2, 1, 2));
    const double independent = g.nor(1, 1, 1, 2, 1, 2, 1), exclusive = g.nor(1, 1, 1, 2, 1, 2, 0);
    s.require("gene logic: ω₁₂ matters only where both inputs are present",
              exclusive > independent && std::fabs(g.nor(1, 0, 1, 2, 1, 2, 1) - g.nor(1, 0, 1, 2, 1, 2, 0)) < 1e-15);
    // Exactly: with both inputs at their thresholds, 1 + 1 + 1 + ω.
    s.check("gene logic: at both thresholds the sum is 3 + ω", exclusive - (g.leak + g.amplitude / 3), 1e-15);
  }

  // 2. The logarithmic gain at the threshold.
  {
    living::HillGate g;
    g.leak = 0.05, g.amplitude = 1.7, g.threshold = 3, g.hill = 2.4;
    const double h = 1e-6;
    const double numeric = (std::log(g.repressed(g.threshold * std::exp(h))) - std::log(g.repressed(g.threshold * std::exp(-h)))) / (2 * h);
    s.check("gene logic: the gain at K is (n/2) α/(2α₀ + α)", g.log_gain_at_threshold() + numeric, 1e-7);
  }

  // 3. The cascade's midpoint and slope.
  {
    living::InverterCascade c;
    c.low = 1, c.high = 25, c.hill = 2.5;
    s.check("cascade: the midpoint is an exact fixed point of one stage", c.stage(c.midpoint()) - c.midpoint(), 1e-14);
    const double h = 1e-6 * c.midpoint();
    const double numeric = (c.stage(c.midpoint() + h) - c.stage(c.midpoint() - h)) / (2 * h);
    s.check("cascade: Φ'(K) = −n(R − 1)/(2(R + 1))", c.slope_at_midpoint() - numeric, 1e-6);
    s.check("cascade: the two forms of the restoration bound are inverse",
            living::InverterCascade::least_hill(living::InverterCascade::least_range(3.3)) - 3.3, 1e-13);
    // ch46's worked pairs sit exactly on the bound.
    living::InverterCascade a = c, b = c;
    a.hill = 2.5, a.low = 1, a.high = 9;
    b.hill = 4, b.low = 1, b.high = 3;
    s.check("cascade: n = 2.5 with R = 9 is exactly the bound", std::fabs(a.slope_at_midpoint()) - 1, 1e-15);
    s.check("cascade: n = 4 with R = 3 is exactly the bound", std::fabs(b.slope_at_midpoint()) - 1, 1e-15);
  }

  // 4. Restoration with depth, and its loss.
  {
    living::InverterCascade good;
    good.low = 1, good.high = 25, good.hill = 2.5;  // R = 25, the chapter's threefold safety factor
    s.require("cascade: it restores", good.restores());
    const auto [lo, hi] = good.logical_levels();
    s.require("cascade: its two levels straddle the midpoint", lo < good.midpoint() && hi > good.midpoint());
    s.check("cascade: one stage carries one level to the other", good.stage(lo) - hi, 1e-9);
    s.check("cascade: and back", good.stage(hi) - lo, 1e-9);
    double worst_far = 0, worst_ratio = 0;
    for (double start : {1.0, 2.0, 5.0, 12.0}) {  // every start below the midpoint
      worst_far = std::max(worst_far, std::fabs(good.after(start, 200) - lo));
      double previous = std::fabs(start - lo);
      for (std::size_t depth = 1; depth <= 20; depth++) {  // the even iterates, which stay below K
        const double distance = std::fabs(good.after(start, 2 * depth) - lo);
        if (previous > 1e-12) worst_ratio = std::max(worst_ratio, distance / previous);
        previous = distance;
      }
    }
    s.require("cascade: every start below K moves toward the low level, never away", worst_ratio < 1);
    s.check("cascade: and reaches it by a hundred stages", worst_far, 1e-9);
    living::InverterCascade weak;
    weak.low = 1, weak.high = 5, weak.hill = 2.5;  // |Φ'| = 5/6 < 1
    s.require("cascade: below the bound it does not restore", !weak.restores());
    const auto [wlo, whi] = weak.logical_levels();
    s.require("cascade: and the two levels collapse into one", std::fabs(whi - wlo) < 1e-6);
  }

  // 5. The shared pool.
  {
    living::CrisprPool p;
    p.total = 1, p.loads = {0.1, 0.05, 0.02};
    s.check("CRISPRi: the pool is conserved", p.all_bound() + p.free_pool() - p.total, 1e-15);
    s.require("CRISPRi: the budget of ch46's protocol holds here", p.within_budget(0.2));
    const double expected = (1 + p.occupancy()) / (1 + p.loads[0]);
    s.check("CRISPRi: switching the other guides off derepresses gate 1 by (1 + Σ)/(1 + g₁)",
            p.crosstalk(0) - expected, 1e-14);
    living::CrisprPool crowded;
    crowded.total = 1, crowded.loads = std::vector<double>(10, 0.1);
    s.require("CRISPRi: ten guides at a tenth each break that budget", !crowded.within_budget(0.2));
    s.require("CRISPRi: and halve what the first gate holds", crowded.bound(0) < 0.6 * p.bound(0));
  }

  // 6 and 7. The tape.
  {
    const auto interleaved = living::IntegraseTape::interleaved(3);
    const auto disjoint = living::IntegraseTape::disjoint(3);
    s.require("tape: a second pulse of one integrase writes nothing",
              interleaved.act(1).act(1) == interleaved.act(1) && disjoint.act(2).act(2) == disjoint.act(2));
    s.require("tape: disjoint intervals commute", disjoint.act(1).act(2) == disjoint.act(2).act(1));
    s.require("tape: strictly interleaved antiparallel intervals do not",
              !(interleaved.act(1).act(2) == interleaved.act(2).act(1)));
    std::vector<int> prefix;
    std::vector<std::vector<int>> all;
    words(3, 5, prefix, all);
    bool only_order = true;
    for (const auto& w : all)
      if (!(interleaved.act_on_word(w) == interleaved.act_on_word(first_arrivals(w)))) only_order = false;
    s.require("tape: a tape depends only on the order in which the integrases first arrive", only_order);
    s.require("tape: every word of length ≤ 5 over three integrases was tried", all.size() == 364);
  }

  // 8. The count of states.
  {
    double worst = 0;
    for (int k = 1; k <= 10; k++) {
      long double factorial = 1;
      for (int i = 2; i <= k; i++) factorial *= i;
      const long double floor_e = std::floor(static_cast<long double>(std::numbers::e_v<long double>) * factorial);
      worst = std::max(worst, std::fabs(static_cast<double>(living::IntegraseTape::ordered_subsets(k)) - static_cast<double>(floor_e)));
    }
    s.check("tape: the ordered subsets number ⌊e·k!⌋ for k ≤ 10", worst, 0.0);
    s.require("tape: which is 2, 5, 16 and 65 for one to four integrases",
              living::IntegraseTape::ordered_subsets(1) == 2 && living::IntegraseTape::ordered_subsets(2) == 5 &&
                  living::IntegraseTape::ordered_subsets(3) == 16 && living::IntegraseTape::ordered_subsets(4) == 65);
    // The plain interleaved array of 2k sites reaches k² + 1 states, which is ⌊e·k!⌋ only for k ≤ 2: the
    // tape the theorem asserts for larger k is a different arrangement, which the chapter does not give.
    bool square = true, falls_short = true, memoryless = true;
    for (int k = 1; k <= 5; k++) {
      const std::size_t reached = living::IntegraseTape::interleaved(k).reachable(k, static_cast<std::size_t>(2 * k + 2)).size();
      if (reached != static_cast<std::size_t>(k * k + 1)) square = false;
      if (k >= 3 && reached >= living::IntegraseTape::ordered_subsets(k)) falls_short = false;
      if (k <= 2 && reached != living::IntegraseTape::ordered_subsets(k)) falls_short = false;
      if (living::IntegraseTape::disjoint(k).reachable(k, static_cast<std::size_t>(2 * k + 2)).size() !=
          (static_cast<std::size_t>(1) << k))
        memoryless = false;
    }
    s.require("tape: the interleaved array of 2k sites reaches k² + 1 states", square);
    s.require("tape: which is every ordered subset for k ≤ 2 and fewer for k ≥ 3", falls_short);
    s.require("tape: disjoint intervals reach only the 2^k states of a memoryless circuit", memoryless);
  }

  // 9. What a gate's output costs.
  {
    const living::GateCost cost;
    s.check("gene logic: one output molecule with its messenger is 6.7 × 10⁴ k_BT",
            cost.boltzmann_multiple_per_output_molecule() / 1e4 - 6.73, 0.05);
    s.require("gene logic: within a factor of 1.5 of ch46's 10⁵ k_BT a gate",
              cost.boltzmann_multiple_per_output_molecule() > 1e5 / 1.5 && cost.boltzmann_multiple_per_output_molecule() < 1e5 * 1.5);
  }

  // The descriptions.
  {
    const auto d = living::InverterCascade().describe();
    s.require("gene logic: the cascade reports a noise margin in decades",
              d.outputs.size() == 2 && d.outputs[1].unit == "decades");
    const auto e = living::IntegraseTape().describe();
    s.require("tape: it is written once", e.materials.reuse == computer::Reuse::consumed_per_run);
  }

  return s.done();
}
