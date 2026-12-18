#include "common.hpp"

#include <array>
#include <random>

namespace {
void cross_sections(Suite& s) {
  const auto a = sample(), b = revalue(a, alternative());
  const std::array cuts{.1, .4, .5, .9, 1.};
  const auto result = growth_incidence(a, b, 2, cuts);
  s.check("baseline bottom 40 mean", result.bottom40.first - 4.5576923076923075, 1e-13);
  s.check("later bottom 40 mean", result.bottom40.last - 4.596153846153846, 1e-13);
  s.check("annual mean growth", result.all.annual - (std::sqrt(251. / 231) - 1), 1e-13);
  s.check("shared prosperity premium", result.premium - (std::sqrt(47.8 / 47.4) - std::sqrt(251. / 231)), 1e-13);
  s.check("p10 first", result.points[0].quantile.first - 4, 0);
  s.check("p10 later", result.points[0].quantile.last - 4, 0);
  s.check("first band", result.points[0].band.first - 6.4 / 2.6, 1e-13);
  s.check("median first", result.points[2].quantile.first - 8, 0);
  s.check("median later", result.points[2].quantile.last - 9, 0);
  s.check("growth of maximum", result.points.back().quantile.annual - (std::sqrt(1.25) - 1), 1e-13);
  double previous = 0, sum = 0;
  for (const auto& v : result.points) {
    sum += (v.percentile - previous) * v.band.last;
    previous = v.percentile;
  }
  s.check("fractional mass recombines", sum - result.all.last, 1e-13);
  const auto zero = revalue(a, totals({0, 0, 0, 0, 1, 1, 1, 1}));
  s.require("zero initial welfare", std::isnan(growth_incidence(zero, b, 1, cuts).bottom40.annual));
  s.check("zero final level", growth_incidence(a, zero, 1, cuts).bottom40.annual + 1, 0);
  const Survey small({{"one", 1, 1, 1, {}}, {"two", 1, 3, 1, {}}}, Design{{1, 1}, {}, {}, {}});
  s.check("left inverse at CDF knot", growth_incidence(small, a, 1, cuts).points[2].quantile.first - 1, 0);
}

void decompositions(Suite& s) {
  const auto a = sample(), b = revalue(a, alternative());
  const auto gap = poverty_change(a, b, 6, 1);
  s.check("FGT gap growth", gap.growth + .0171972781535, 1e-12);
  s.check("FGT gap redistribution", gap.redistribution - .0236075345637, 1e-12);
  s.check("headcount change", poverty_change(a, b, 6).redistribution - 2. / 26, 1e-13);
  s.check("severity growth", poverty_change(a, b, 6, 2).growth + .009728047511, 1e-12);
  auto twice = alternative();
  for (auto& [id, v] : twice)
    v *= 2;
  const auto scale = poverty_change(b, revalue(a, twice), 6, 1);
  s.check("pure growth", scale.redistribution, 1e-13);
  auto y = revalue(a, totals({4, 2, 5, 6, 8, 10, 12, 20}));
  s.check("equal means", poverty_change(a, y, 6, 1).growth, 0);

  std::mt19937 gen(345);
  double error = 0;
  for (int round = 0; round < 100; ++round) {
    auto amounts = alternative();
    for (auto& [id, v] : amounts)
      v = 1 + gen() % 40;
    const auto alt = revalue(a, amounts);
    for (double alpha : {0., 1., 2.}) {
      const auto f = poverty_change(a, alt, 6, alpha);
      const auto r = poverty_change(alt, a, 6, alpha);
      error = std::max({error, std::abs(f.last - f.first - f.growth - f.redistribution), std::abs(f.growth + r.growth),
                        std::abs(f.redistribution + r.redistribution)});
    }
  }
  s.check("exact decomposition and time reversal", error, 1e-12);
}

void paired(Suite& s) {
  const auto a = sample();
  const auto p = paired_change(a, alternative(), 6);
  s.check("mean change", p.mean.value - 20. / 26, 1e-13);
  s.check("headcount change", p.headcount.value - 2. / 26, 1e-13);
  s.check("Gini change", p.gini->value - .0255269299094, 1e-12);
  s.check("entry joint share", p.entry.value - 4. / 26, 1e-13);
  s.check("exit joint share", p.exit.value - 2. / 26, 1e-13);
  s.check("transition partition", p.stay_poor.value + p.stay_above.value + p.entry.value + p.exit.value - 1, 1e-13);
  s.check("transition identity", p.headcount.value - p.entry.value + p.exit.value, 1e-13);
  s.check("paired mean SE", p.mean.se - .2295379457188, 1e-9);
  s.check("paired inequality SE", p.gini->se - .020678594458, 1e-9);
  s.check("paired headcount SE", p.headcount.se - .1218866689663, 1e-9);
  s.check("paired gap SE", p.gap.se - .0524894663936, 1e-9);
  s.check("paired severity SE", p.severity.se - .0298245707424, 1e-9);
  const auto same = paired_change(a, scenarios()[2].amounts, 6, local);
  s.require("common shocks cancel", same.gini->se == 0 && !same.gini->value && !same.mean.se && !same.headcount.se);
  const auto d = paired_change(a, alternative(), 6, local);
  s.check("local entry", d.entry.value - 4. / 12, 1e-13);
}

void invalid(Suite& s) {
  const auto a = sample();
  auto amounts = alternative();
  amounts.erase("h");
  s.require("missing household", rejects([&] { revalue(a, amounts); }));
  amounts["x"] = 10;
  s.require("unknown ID", rejects([&] { paired_change(a, amounts, 6); }));
  amounts = alternative();
  amounts["h"] = NAN;
  s.require("missing amount", rejects([&] { revalue(a, amounts); }));
  amounts["h"] = -1;
  const auto debt = revalue(a, amounts);
  s.require("growth on signed data", rejects([&] { growth_incidence(a, debt, 1, {}); }));
  s.require("decomposition on signed data", rejects([&] { poverty_change(a, debt, 6); }));
  s.require("invalid interval", rejects([&] { growth_incidence(a, a, 0, {}); }));
  s.require("descending ranks", rejects([&] { growth_incidence(a, a, 1, std::array{.5, .3}); }));
  s.require("invalid percentile", rejects([&] { growth_incidence(a, a, 1, std::array{1.1}); }));
  s.require("invalid exponent", rejects([&] { poverty_change(a, a, 6, -1); }));
}
} // namespace
int main() {
  Suite s;
  cross_sections(s);
  decompositions(s);
  paired(s);
  invalid(s);
  return s.done();
}
