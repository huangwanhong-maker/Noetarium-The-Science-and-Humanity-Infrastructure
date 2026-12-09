// Checks of the crossover atlas (atlas.hpp), on the table of suite EC14 of *Emerging Computing for Climate Changes*
// (Huang 2026, ch. 70, Table "Complete Sealed 14-Substrate × 12-Climate-Workload Wall-Plug CMOS Advantage Matrix"),
// whose 168 declared ratios are read below as data, and on random tables.
//
// - EC14's partition: 69 wins, 2 ties and 97 strict losses, held to the row and column sums printed in ch. 70's
//   proof (4+2+4+6+4+8+10+10+1+4+4+4+3+5 and 2+3+3+11+11+4+1+12+11+4+4+3); every one of the 168 cells rests only on
//   a declared figure and none on a wall-plug account, so no verdict of the table is settled at the whole boundary.
// - No universal replacement: no substrate wins every workload, at most 10 of 12 (S07, S08), as ch. 70 states; the
//   theorem's margin u* = 1/max_k min_m R = 5 exactly (S08's least ratio 0.20), held to brute force: the table scaled
//   by u*(1 − 10⁻⁹) still has no universal substrate and scaled by u*(1 + 10⁻⁹) has S08.
// - "Every substrate loses at least two workloads" (the theorem's part 1) survives only a factor below 1/0.85 (S08's
//   second-least ratio), held to brute force on the scaled table.
// - Part 3's two maxima, max_{k≠9} R_{k,7} = 0.20 and max_{m≠7} R_{9,m} = 5·10⁻⁴, as printed.
// - Covers: the least cover has three substrates, attained by exactly the four triples ch. 70 names, held to an
//   independent enumeration of all 2^14 subsets on the ratios themselves; the champions are the ten ch. 70 names.
// - Geometric means of S08, S07 and S06 (ch. 70: 9.51, 6.00, 2.19) to the printed rounding.
// - The whole boundary: a core-only ratio of 76 on a substrate whose account puts 1 J in the core of 96 J becomes
//   76/96 at the whole boundary, a loss (held to the hand sum); without the account it is unsettled; a core-only loss
//   stays a loss; the share needed is 1/76.
// - Margins, on 3,000 random cells: a win R keeps under every factor u < R and flips beyond (brute force).
// - The margin u* on 500 random 6 × 5 tables against brute force at u*(1 ∓ 10⁻⁹).
// - Pareto: on 400 random sets of 2-D integer points (ties included) the frontier equals a sort-and-sweep; on 300
//   random 3-D sets the frontier is internally stable (no member dominates another) and externally stable (every
//   other point is dominated by a member), and the unique axis minimisers are members, at most three.
// - The precision crossover: the interval ends are zeros of h = ln E_a − ln E_d to 10⁻¹⁰ and equal the sign changes
//   found by a grid of step 10⁻⁴; with A = M = 0, h'(2) = ln 2 − 1 < 0 (a counterexample to the lemma's
//   monotonicity) yet one crossover; with B/C = e^0.05, h(2) > 0 and the analogue side is cheaper only inside a
//   window; with ch. 70's declared figures (c_th k_B T_eff from 10⁻¹⁶ to 10⁻¹⁴ J against 25 pJ per 16-bit MAC) b_cross
//   lies in [4.77, 8.51], not [6, 11], and with equipartition alone at 300 K (c_th = 9) above 11.

#include <physical_computing/computer/atlas.hpp>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <physis/units/constants.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

using namespace physical_computing;
using computer::Basis;
using computer::Boundary;
using computer::Verdict;

namespace {

// EC14's declared ratios, verbatim from validate_eccc_master.py (suite EC14) and ch. 70's Table (rows S01–S14,
// columns W1–W12). Source: Huang (2026), declared, not measured.
constexpr std::array<std::array<double, 12>, 14> ec14{{
    {0.002, 0.001, 0.05, 42.0, 12.0, 0.01, 0.001, 18.0, 480.0, 0.0001, 0.001, 0.001},
    {0.0001, 0.0001, 0.10, 0.5, 0.2, 0.01, 0.0001, 12000.0, 85.0, 0.0001, 0.05, 0.0001},
    {0.01, 0.002, 0.02, 185.0, 65.0, 0.02, 0.0001, 45.0, 120.0, 0.0001, 0.01, 0.0001},
    {18.0, 9.5, 0.01, 310.0, 95.0, 0.01, 0.0001, 15.0, 10.0, 0.0001, 0.05, 0.0001},
    {0.0001, 0.0001, 0.05, 28.0, 8.0, 0.01, 0.0001, 8500.0, 40.0, 0.0001, 0.02, 0.0001},
    {1.8, 0.65, 76.0, 4.2, 0.8, 1.5, 0.05, 2.0, 15.0, 8.5, 2.4, 0.9},
    {0.45, 24.0, 6.5, 11.0, 18.0, 22.0, 0.15, 14.0, 9.0, 14.0, 6.0, 4.5},
    {0.85, 12.0, 18.0, 26.0, 14.0, 16.0, 0.20, 25.0, 35.0, 11.0, 9.5, 28.0},
    {0.0001, 0.0005, 0.0001, 0.0001, 0.0001, 0.0001, 1.0e6, 0.0001, 0.0001, 0.0001, 0.0001, 0.0001},
    {0.0001, 0.0001, 0.001, 14.0, 19.0, 0.001, 0.0001, 12.0, 4200.0, 0.0001, 0.005, 0.0001},
    {0.0001, 0.0001, 0.001, 22.0, 680.0, 0.001, 0.0001, 350.0, 2900.0, 0.0001, 0.02, 0.0001},
    {0.001, 0.001, 0.001, 0.5, 4.0, 0.01, 0.0001, 5.0, 1.0, 190.0, 145.0, 0.0001},
    {0.0001, 0.0001, 0.001, 2.5, 3.0, 0.5, 0.001, 1.0, 0.5, 0.0001, 0.1, 360.0},
    {0.01, 0.005, 0.01, 88.0, 52.0, 450.0, 0.0001, 220.0, 5.0, 0.01, 0.2, 0.05},
}};

computer::Atlas ec14_atlas(double factor = 1.0) {
  std::vector<std::string> s, w;
  for (int k = 1; k <= 14; k++) s.push_back((k < 10 ? "S0" : "S") + std::to_string(k));
  for (int m = 1; m <= 12; m++) w.push_back("W" + std::to_string(m));
  computer::Atlas a(s, w);
  for (std::size_t k = 0; k < 14; k++)
    for (std::size_t m = 0; m < 12; m++)
      a.at(k, m).reported = computer::ReportedRatio{ec14[k][m] * factor, Basis::declared, "Huang 2026, ch. 70, suite EC14", computer::RatioScope::whole_boundary};
  return a;
}

computer::Atlas random_atlas(calx::random::Stream& rng, std::size_t ns, std::size_t nw, double factor = 1.0, std::vector<double>* store = nullptr) {
  std::vector<std::string> s(ns, "s"), w(nw, "w");
  computer::Atlas a(s, w);
  for (std::size_t k = 0; k < ns; k++)
    for (std::size_t m = 0; m < nw; m++) {
      double r;
      if (store && store->size() == ns * nw) r = (*store)[k * nw + m];
      else {
        r = std::pow(10.0, rng.uniform(-1.5, 1.5));
        if (store) store->push_back(r);
      }
      a.at(k, m).reported = computer::ReportedRatio{r * factor, Basis::declared, "random", computer::RatioScope::whole_boundary};
    }
  return a;
}

}  // namespace

int main() {
  calx::verification::Suite s;
  const auto atlas = ec14_atlas();

  // 1. The partition.
  const auto t = atlas.tally();
  const std::array<int, 14> row_wins{4, 2, 4, 6, 4, 8, 10, 10, 1, 4, 4, 4, 3, 5};
  const std::array<int, 12> col_wins{2, 3, 3, 11, 11, 4, 1, 12, 11, 4, 4, 3};
  bool rows_ok = true, cols_ok = true;
  for (std::size_t k = 0; k < 14; k++) rows_ok = rows_ok && static_cast<int>(atlas.wins_of(k).size()) == row_wins[k];
  for (std::size_t m = 0; m < 12; m++) cols_ok = cols_ok && static_cast<int>(atlas.winners(m).size()) == col_wins[m];
  s.require("EC14: 69 wins, 2 ties, 97 strict losses, with ch. 70's row and column sums",
            t.win == 69 && t.tie == 2 && t.loss == 97 && rows_ok && cols_ok,
            std::to_string(t.win) + " / " + std::to_string(t.tie) + " / " + std::to_string(t.loss));
  s.require("EC14: all 168 cells rest only on declared figures; none on a wall-plug account",
            t.declared_only == 168 && t.from_accounts == 0 && t.boundary_complete == 0);

  // 2. No universal replacement, and its margin.
  std::size_t most = 0;
  for (std::size_t k = 0; k < 14; k++) most = std::max(most, atlas.wins_of(k).size());
  const double u_star = atlas.no_universal_margin();
  const auto below = ec14_atlas(u_star * (1 - 1e-9)).universal(), above = ec14_atlas(u_star * (1 + 1e-9)).universal();
  s.require("no universal replacement: none wins every workload, at most 10 of 12 (S07, S08)",
            atlas.universal().empty() && most == 10 && atlas.wins_of(6).size() == 10 && atlas.wins_of(7).size() == 10);
  s.check("no universal replacement: margin u* = 1/max_k min_m R = 5", u_star - 5.0, 1e-12);
  s.require("no universal replacement: brute force at u*(1 ∓ 10⁻⁹): none below, S08 above",
            below.empty() && above.size() == 1 && above[0] == 7);

  // 3. "Every substrate loses at least two workloads" (part 1).
  double two_loss = std::numeric_limits<double>::infinity();
  for (std::size_t k = 0; k < 14; k++) two_loss = std::min(two_loss, atlas.loss_margin(k, 2));
  auto strict_losses = [](const computer::Atlas& a, std::size_t k) {
    int n = 0;
    for (std::size_t m = 0; m < a.workloads(); m++) n += a.assess(k, m).verdict == Verdict::loss;
    return n;
  };
  const auto lo2 = ec14_atlas(two_loss * (1 - 1e-9)), hi2 = ec14_atlas(two_loss * (1 + 1e-9));
  bool all_two_below = true;
  for (std::size_t k = 0; k < 14; k++) all_two_below = all_two_below && strict_losses(lo2, k) >= 2;
  s.check("part 1: 'at least two losses each' survives factors below 1/0.85", two_loss - 1.0 / 0.85, 1e-12);
  s.require("part 1: brute force: holds at 1/0.85·(1 − 10⁻⁹), S08 loses one workload only beyond",
            all_two_below && strict_losses(hi2, 7) == 1);

  // 4. Part 3's maxima.
  double max_w7 = 0, max_s9 = 0;
  for (std::size_t k = 0; k < 14; k++)
    if (k != 8) max_w7 = std::max(max_w7, atlas.ratio(k, 6));
  for (std::size_t m = 0; m < 12; m++)
    if (m != 6) max_s9 = std::max(max_s9, atlas.ratio(8, m));
  s.require("part 3: max_{k≠9} R_{k,7} = 0.20 and max_{m≠7} R_{9,m} = 5·10⁻⁴, as printed", max_w7 == 0.20 && max_s9 == 0.0005);

  // 5. Covers and champions.
  const auto covers = atlas.minimum_covers(5);
  std::set<std::vector<std::size_t>> brute;
  std::size_t least = 99;
  for (std::uint32_t mask = 1; mask < (1u << 14); mask++) {
    bool ok = true;
    for (std::size_t m = 0; m < 12 && ok; m++) {
      double best = 0;
      for (std::size_t k = 0; k < 14; k++)
        if (mask >> k & 1u) best = std::max(best, ec14[k][m]);
      ok = best > 1.0;
    }
    if (!ok) continue;
    std::vector<std::size_t> set;
    for (std::size_t k = 0; k < 14; k++)
      if (mask >> k & 1u) set.push_back(k);
    if (set.size() < least) { least = set.size(); brute.clear(); }
    if (set.size() == least) brute.insert(set);
  }
  const std::set<std::vector<std::size_t>> named{{3, 6, 8}, {3, 7, 8}, {5, 6, 8}, {5, 7, 8}};  // S04,S07,S09 ...
  const std::set<std::vector<std::size_t>> got(covers.begin(), covers.end());
  s.require("covers: least size 3, exactly ch. 70's four triples, as an enumeration of all 2^14 subsets finds",
            least == 3 && got == brute && got == named);
  const std::vector<std::size_t> champions_named{1, 3, 5, 6, 8, 9, 10, 11, 12, 13};  // S02 S04 S06 S07 S09 S10–S14
  s.require("champions: the ten distinct champions ch. 70 names", atlas.champion_set() == champions_named);

  // 6. Geometric means.
  auto geo = [&](std::size_t k) {
    double l = 0;
    for (double r : ec14[k]) l += std::log(r);
    return std::exp(l / 12);
  };
  s.check("geometric means: S08 9.51, S07 6.00, S06 2.19 (ch. 70, to its rounding)",
          std::max({std::fabs(geo(7) - 9.51), std::fabs(geo(6) - 6.00), std::fabs(geo(5) - 2.19)}), 0.005);

  // 7. The whole boundary (inputs invented for the check).
  computer::AtlasCell cell;
  cell.reported = computer::ReportedRatio{76.0, Basis::declared, "a core-only figure", computer::RatioScope::core_only};
  const auto unsettled = computer::assess(cell);
  computer::WallPlugAccount sub(1.0);
  sub.add({"interferometer", Boundary::core, 1.0, Basis::derived, "model"});
  sub.add({"ADC", Boundary::conversion, 30.0, Basis::declared, "figure of merit"});
  sub.add({"laser", Boundary::drive, 60.0, Basis::declared, "wall-plug efficiency"});
  sub.add({"buffers", Boundary::memory_io, 5.0, Basis::declared, "energy per bit"});
  cell.substrate = sub;
  const auto settled = computer::assess(cell);
  computer::AtlasCell lossy;
  lossy.reported = computer::ReportedRatio{0.4, Basis::declared, "", computer::RatioScope::core_only};
  s.check("whole boundary: core-only 76 with core share 1/96 is 76/96 at the wall", settled.ratio - 76.0 / 96.0, 1e-14);
  s.require("whole boundary: that is a loss; without the account, unsettled; a core-only loss stays a loss; share needed 1/76",
            settled.verdict == Verdict::loss && unsettled.verdict == Verdict::unsettled && computer::assess(lossy).verdict == Verdict::loss &&
                std::fabs(unsettled.core_share_needed - 1.0 / 76.0) < 1e-15 && settled.missing_substrate.size() == 3);

  // 8. Per-cell margins against brute force.
  calx::random::Stream rng(20261210, 70, 1, 0);
  int margin_errors = 0;
  for (int i = 0; i < 3000; i++) {
    computer::AtlasCell c;
    const double r = std::pow(10.0, rng.uniform(-3, 3));
    c.reported = computer::ReportedRatio{r, Basis::declared, "", computer::RatioScope::whole_boundary};
    const auto a = computer::assess(c);
    const double u = a.margin;
    const bool win = a.verdict == Verdict::win;
    // in the adverse direction: a win's ratio divided by u, a loss's multiplied by u
    computer::AtlasCell lo = c, hi = c;
    lo.reported->value = win ? r / (u * (1 - 1e-9)) : r * u * (1 - 1e-9);
    hi.reported->value = win ? r / (u * (1 + 1e-9)) : r * u * (1 + 1e-9);
    margin_errors += computer::assess(lo).verdict != a.verdict;
    margin_errors += computer::assess(hi).verdict == a.verdict;
  }
  s.require("margins: 3,000 random cells keep their verdict below the margin and lose it beyond", margin_errors == 0, std::to_string(margin_errors) + " errors");

  // 9. u* on random tables.
  int ustar_errors = 0;
  for (int i = 0; i < 500; i++) {
    std::vector<double> store;
    const auto a = random_atlas(rng, 6, 5, 1.0, &store);
    const double u = a.no_universal_margin();
    const bool below_ok = random_atlas(rng, 6, 5, u * (1 - 1e-9), &store).universal().empty();
    const bool above_ok = !random_atlas(rng, 6, 5, u * (1 + 1e-9), &store).universal().empty();
    ustar_errors += !(below_ok && above_ok);
  }
  s.require("margin u*: 500 random 6 × 5 tables, brute force at u*(1 ∓ 10⁻⁹)", ustar_errors == 0, std::to_string(ustar_errors) + " errors");

  // 10. Pareto.
  int pareto2 = 0, pareto3 = 0;
  for (int trial = 0; trial < 400; trial++) {
    std::vector<std::vector<double>> pts;
    const int n = 2 + static_cast<int>(rng.uniform(0, 30));
    for (int i = 0; i < n; i++) pts.push_back({std::floor(rng.uniform(0, 8)), std::floor(rng.uniform(0, 8))});
    // sort by (x, y), sweep keeping the least y so far; equal points are all kept
    std::vector<std::size_t> order(pts.size());
    for (std::size_t i = 0; i < order.size(); i++) order[i] = i;
    std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return pts[a] < pts[b]; });
    std::vector<std::size_t> sweep;
    double best_y = std::numeric_limits<double>::infinity();
    std::vector<double> last;
    for (std::size_t i : order) {
      if (pts[i][1] < best_y) { sweep.push_back(i); best_y = pts[i][1]; last = pts[i]; }
      else if (pts[i] == last) sweep.push_back(i);
    }
    std::sort(sweep.begin(), sweep.end());
    pareto2 += computer::non_dominated(pts) != sweep;
  }
  for (int trial = 0; trial < 300; trial++) {
    std::vector<std::vector<double>> pts;
    const int n = 2 + static_cast<int>(rng.uniform(0, 40));
    for (int i = 0; i < n; i++) pts.push_back({rng.uniform(0, 1), std::floor(rng.uniform(0, 6)), rng.uniform(0, 1)});
    const auto f = computer::non_dominated(pts);
    for (std::size_t a : f)
      for (std::size_t b : f) pareto3 += computer::dominates(pts[a], pts[b]);
    for (std::size_t i = 0; i < pts.size(); i++) {
      if (std::find(f.begin(), f.end(), i) != f.end()) continue;
      bool covered = false;
      for (std::size_t a : f) covered = covered || computer::dominates(pts[a], pts[i]);
      pareto3 += !covered;
    }
    const auto ax = computer::axis_minimisers(pts);
    pareto3 += ax.size() > 3;
    for (std::size_t a : ax) pareto3 += std::find(f.begin(), f.end(), a) == f.end();
  }
  s.require("Pareto: 2-D frontiers equal a sort-and-sweep (400 sets, ties included)", pareto2 == 0, std::to_string(pareto2) + " errors");
  s.require("Pareto: 3-D frontiers internally and externally stable; axis minimisers are members, at most 3", pareto3 == 0, std::to_string(pareto3) + " errors");

  // 11. The precision crossover.
  auto grid_changes = [](const computer::PrecisionCosts& c, double lo, double hi) {
    std::vector<double> ch;
    auto h = [&](double b) { return std::log(computer::analogue_energy(c, b)) - std::log(computer::digital_energy(c, b)); };
    double prev = h(lo);
    for (double b = lo + 1e-4; b <= hi; b += 1e-4) {
      const double v = h(b);
      if ((prev < 0) != (v < 0)) ch.push_back(b - 0.5e-4);
      prev = v;
    }
    return ch;
  };
  const double kT300 = physis::units::si::boltzmann * 300.0;
  const double mac16 = 25e-12 / 16.0;  // ch. 70: about 25 pJ per 16-bit MAC, taken as memory energy per operand bit
  computer::PrecisionCosts general{1e-16, 3e-17, 2e-15, mac16};
  const auto pg = computer::precision_crossover(general, 1.0, 64.0);
  const auto gg = grid_changes(general, 1.0, 64.0);
  const double hg = std::log(computer::analogue_energy(general, pg.cheaper_until)) - std::log(computer::digital_energy(general, pg.cheaper_until));
  s.require("precision: the crossover is a zero of h and the grid's one sign change",
            pg.analogue_ever_cheaper && pg.cheaper_from == 1.0 && std::fabs(hg) < 1e-10 && gg.size() == 1 && std::fabs(gg[0] - pg.cheaper_until) < 1e-4);
  // A = M = 0: h(b) = b ln 2 + ln(B/C) − 2 ln b, h'(2) = ln 2 − 1.
  computer::PrecisionCosts adc_alu{0, 1e-15, 1e-14, 0};
  const double d = 1e-5;
  auto hb = [&](const computer::PrecisionCosts& c, double b) { return std::log(computer::analogue_energy(c, b)) - std::log(computer::digital_energy(c, b)); };
  const double h2 = (hb(adc_alu, 2 + d) - hb(adc_alu, 2 - d)) / (2 * d);
  const auto pa = computer::precision_crossover(adc_alu, 1.0, 64.0);
  s.check("precision: with A = M = 0, h'(2) = ln 2 − 1 < 0 (the lemma's monotonicity fails)", h2 - (std::log(2.0) - 1.0), 1e-8);
  s.require("precision: ... yet a single crossover (h convex)", pa.analogue_ever_cheaper && grid_changes(adc_alu, 1.0, 64.0).size() == 1);
  computer::PrecisionCosts window{0, std::exp(0.05), 1.0, 0};
  const auto pw = computer::precision_crossover(window, 2.0, 64.0);
  const auto gw = grid_changes(window, 2.0, 64.0);
  s.require("precision: with B/C = e^0.05, h(2) > 0 and the analogue side is cheaper only in a window (two grid changes)",
            hb(window, 2.0) > 0 && pw.analogue_ever_cheaper && gw.size() == 2 && std::fabs(gw[0] - pw.cheaper_from) < 1e-4 &&
                std::fabs(gw[1] - pw.cheaper_until) < 1e-4);
  const double b_hot = computer::precision_crossover({1e-14, 0, 0, mac16}, 1.0, 64.0).cheaper_until;
  const double b_cold = computer::precision_crossover({1e-16, 0, 0, mac16}, 1.0, 64.0).cheaper_until;
  const double b_eq = computer::precision_crossover({9 * kT300, 0, 0, mac16}, 1.0, 64.0).cheaper_until;
  std::printf("  precision crossover with ch. 70's figures: c_th k T_eff = 1e-14 J: %.3f bits; 1e-16 J: %.3f bits; 9 k_B (300 K): %.3f bits\n", b_hot,
              b_cold, b_eq);
  s.require("precision: with ch. 70's figures b_cross lies in about [4.8, 8.5], not [6, 11]; equipartition alone gives > 11",
            b_hot < 6.0 && b_cold < 11.0 && b_cold > 6.0 && b_eq > 11.0);

  return s.done();
}
