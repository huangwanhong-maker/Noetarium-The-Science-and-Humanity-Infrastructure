#include "common.hpp"
#include <economics/principal/earnings.hpp>
#include <array>
#include <numeric>

namespace {
void weighted(Suite& s) {
  const Stratum g{{{0, .25}, {2, .25}}, {{1, .25}, {3, .5}}, 1, {0, 1}};
  const auto y = mean(Study({g}));
  close(s, "lower Lee trim", y.lower.value, 1.);
  close(s, "upper Lee trim", y.upper.value, 2.);
  // A quarter of the population must be retained from a .6 atom.
  const Stratum split{{{8, .45}}, {{20, .6}, {0, .2}}, 1, {0, 1}};
  const auto a = mean(Study({split}));
  close(s, "fractional atom at low trim", a.lower.value, 20. * .25 / .45 - 8.);
  close(s, "fractional atom at high trim", a.upper.value, 12.);
  const auto empirical = Study::plugin({{{4, {0, 2}}, {4, {3, 3, 1}}, 1, {0, 1}}});
  close(s, "raw counts reproduce weighted laws", mean(empirical).lower.value, y.lower.value);
  const Study same({Stratum{{{1, .5}, {0, .5}}, {{1, .5}, {0, .5}}}});
  close(s, "equal marginals pin mean", mean(same).upper.value, 0.);
  const auto positive = benefit(same), nonnegative = benefit(same, 0, true);
  close(s, "strict lower", positive.lower.value, 0.);
  close(s, "strict upper", positive.upper.value, .5);
  close(s, "inclusive lower", nonnegative.lower.value, .5);
  close(s, "inclusive upper", nonnegative.upper.value, 1.);
  close(s, "quantile of differences lower", quantile(same, .5).lower.value, -1.);
  close(s, "quantile of differences upper", quantile(same, .5).upper.value, 0.);
  close(s, "adversarial couplings at maximum", quantile(same, 1.).upper.value, 1.);
  close(s, "best coupling maximum", quantile(same, 1.).lower.value, 0.);
  const Study rare({Stratum{{{0, 1}}, {{0, 1. - 1.e-10}, {5, 1.e-10}}}});
  close(s, "small atoms survive at q one", quantile(rare, 1.).upper.value, 5.);
  close(s, "rare event below top quantile", quantile(rare, 1. - 2.e-10).lower.value, 0.);
  const Study none({Stratum{{}, {{1, 1}}}});
  rejects<std::domain_error>(s, "quantiles need common support", [&] { quantile(none, .5); });
  rejects(s, "disallow q zero", [&] { quantile(same, 0); });
  rejects(s, "finite threshold", [&] { benefit(same, INFINITY); });
  rejects<std::length_error>(s, "pair limit", [&] { quantile(same, .5, 3); });
}

void tipping(Suite& s) {
  // .4 high earnings common if selected either way. At .6 overlap
  // the mean is positive. At .5 the low mean reaches zero.
  const Stratum g{{{2, .6}}, {{1, .4}, {6, .4}}};
  const Study trial({g});
  close(s, "full overlap mean", mean(Study({g}, {.6, .6})).lower.value, 2. / 3.);
  const auto b = mean_at_most(trial).value();
  close(s, "minimum lost mass for a zero lower mean", b.lost, .1);
  close(s, "offer-only mass", b.added, .3);
  close(s, "critical overlap", b.endpoint.fraction, .5);
  close(s, "mean achieved", b.endpoint.value, 0.);
  close(s, "first feasible when already compatible", mean_at_most(trial, 1)->lost, 0.);
  s.require("impossible gain benchmark", !mean_at_most(trial, -2));
  s.require("aggregate restriction respected", !mean_at_most(Study({g}, {.55, 1})));
  const auto gain = benefit_at_most(trial, .2);
  s.require("gain target attainable", gain.has_value());
  close(s, "gain probability breakdown", gain->lost, .1);
  close(s, "equal probability at breakdown", gain->endpoint.value, .2);
  const auto g2 = Stratum{{{0, .5}}, {{1, .5}}};
  s.require("disallow empty target as witness", !mean_at_most(Study({g2}), 0));
  const auto multi = Study({g, Stratum{{{0, .8}}, {{2, .8}}, 1, {0, 0}}});
  const auto bc = mean_at_most(multi, 1.1);
  s.require("joint loss budget reaches benchmark", bc.has_value());
  if (bc) {
    close(s, "joint allocation reaches denominator", selected(multi, bc->endpoint), bc->endpoint.fraction);
    close(s, "first crossing of restricted average", bc->endpoint.value, 1.1);
  }
  rejects(s, "invalid probability threshold", [&] { benefit_at_most(trial, 1.2); });
  rejects(s, "invalid earnings threshold", [&] { mean_at_most(trial, NAN); });
}

void accounting(Suite& s) {
  const Stratum g{{{2, .6}}, {{1, .4}, {6, .4}}};
  const auto levels = earnings(Study({g}));
  close(s, "control per target", levels.control, 1.2);
  close(s, "offer per target", levels.offer, 2.8);
  close(s, "earnings difference", levels.difference(), 1.6);
  close(s, "minimum common contribution", levels.always.lower.value, -.4);
  close(s, "maximum common contribution", levels.always.upper.value, 1.6);
  close(s, "entry less exit upper", levels.switching.upper.value, 2.);
  close(s, "entry less exit lower", levels.switching.lower.value, 0.);
  close(s, "matched decomposition", levels.always.lower.value + levels.switching.upper.value, levels.difference());
  const auto no_common = earnings(Study({Stratum{{}, {{4, .3}}}}));
  close(s, "zero common mass valid for total earnings", no_common.always.lower.value, 0.);
  close(s, "entire gain through entry", no_common.switching.upper.value, 1.2);
  const auto possible = earnings(Study({Stratum{{{1, .25}}, {{3, .25}}}}));
  close(s, "zero overlap may minimize contribution", possible.always.lower.value, 0.);
  close(s, "positive overlap may maximize contribution", possible.always.upper.value, .5);
  rejects(s, "accounting needs specified distributions",
          [] { earnings(Study::confidence({{{3, {1.}}, {3, {1.}}}}, {0, 1}, .05)); });
}

struct Extremes {
  double lo = INFINITY, hi = -INFINITY;
  void add(double x) {
    lo = std::min(lo, x);
    hi = std::max(hi, x);
  }
  double error(const Bounds& b) const { return std::max(std::abs(lo - b.lower.value), std::abs(hi - b.upper.value)); }
};

// For integer overlap limits and uniform atoms each partial matching
// polytope is integral. Enumerate every reassignment of six latent units,
// including the unselected observations. No optimizing routines here.
void permutations(Suite& s) {
  constexpr int n = 6;
  const std::array<double, 4> q = {.25, .5, .75, 1.};
  double em = 0, ep = 0, eq = 0;
  for (int trial = 0; trial < 180; ++trial) {
    const int m = 1 + (trial * 7) % 6, k = 1 + (trial / 6) % 6;
    int min = std::max(1, m + k - n), max = std::min(m, k);
    if (trial / 36 == 1) min = max;
    if (trial / 36 == 2) max = min;
    const auto value = [&](int j, int sign) { return ((j + 1) * (trial * 13 + 17 + sign) * 11 + j * j * 3) % 9 - 4.; };
    Sample sample{{n, {}}, {n, {}}};
    for (int i = 0; i < m; ++i)
      sample.control.selected.push_back(value(i, 1));
    for (int i = 0; i < k; ++i)
      sample.offer.selected.push_back(value(i, -1));
    const auto study = Study::plugin({sample}, {min / double(n), max / double(n)});
    Extremes means;
    std::array<Extremes, 8> fractions{};
    std::array<Extremes, 4> quantiles{};
    std::array<int, n> permutation{};
    std::iota(permutation.begin(), permutation.end(), 0);
    do {
      std::vector<double> diff;
      for (int i = 0; i < m; ++i)
        if (permutation[i] < k) diff.push_back(sample.offer.selected[permutation[i]] - sample.control.selected[i]);
      const int size = static_cast<int>(diff.size());
      if (size < min || size > max) continue;
      std::sort(diff.begin(), diff.end());
      means.add(std::accumulate(diff.begin(), diff.end(), 0.) / size);
      for (std::size_t j = 0; j < q.size(); ++j) {
        const auto threshold = static_cast<double>(j) - 1;
        const auto index = static_cast<std::size_t>(std::ceil(size * q[j]) - 1);
        quantiles[j].add(diff[index]);
        fractions[2 * j].add(static_cast<double>(diff.end() - std::upper_bound(diff.begin(), diff.end(), threshold)) /
                             size);
        fractions[2 * j + 1].add(static_cast<double>(diff.end() - std::lower_bound(diff.begin(), diff.end(), threshold)) /
                                 size);
      }
    } while (std::next_permutation(permutation.begin(), permutation.end()));
    em = std::max(em, means.error(mean(study)));
    for (std::size_t j = 0; j < q.size(); ++j) {
      const auto threshold = static_cast<double>(j) - 1;
      ep = std::max({ep, fractions[2 * j].error(benefit(study, threshold)),
                     fractions[2 * j + 1].error(benefit(study, threshold, true))});
      eq = std::max(eq, quantiles[j].error(quantile(study, q[j])));
    }
  }
  close(s, "mean extrema over 180 exhaustive couplings", em, 0.);
  close(s, "sharp strict and weak gain bounds", ep, 0.);
  close(s, "sharp effect quantiles for all overlaps", eq, 0.);
}
} // namespace
int main() {
  Suite s;
  weighted(s);
  tipping(s);
  accounting(s);
  permutations(s);
  return s.done();
}
