#include <climate/event_risk/event_risk.hpp>
#include <calx/verification/check.hpp>
#include <array>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {
using namespace climate::event_risk;
using calx::verification::Suite;

template <class F> bool rejects(F f) {
  try {
    f();
  } catch (const std::exception&) {
    return true;
  }
  return false;
}

// Optional held-out and sensitivity checks. Input is one DJF season per
// row with the minimum three-night sum in tenths of a degree Celsius.
int winters() {
  std::vector<Record> rows;
  std::vector<Scenario> target;
  int year, tenths;
  double warming, circulation;
  while (std::cin >> year >> tenths >> warming >> circulation) {
    if (year != 1879 + int(rows.size())) return 2;
    rows.push_back({year, {unsigned(tenths <= -210), 1}, {warming, circulation}});
    target.push_back({{-.25, circulation}, {.50, circulation}});
  }
  if (!std::cin.eof() || rows.size() != 147) return 2;
  const Options options{true};
  const auto model = fit(rows, options);
  const auto contrast = compare(model, target);
  const auto conditional = compare(model, std::array{Scenario{{-.25, -1.5}, {.50, -1.5}}});
  const auto scores = score(model, rows);
  const auto overlap = assess_support(model, target);
  std::cout << std::setprecision(17);
  for (double x : model.coefficients)
    std::cout << x << ' ';
  std::cout << model.intercept_shift << ' ' << scores.log_loss << ' ' << scores.brier << ' ' << scores.deviance << ' '
            << model.variance_inflation[0] << ' ' << overlap.outside_either << '\n';
  for (const auto& pair : {contrast, conditional})
    std::cout << pair.baseline << ' ' << pair.comparison << ' ' << pair.difference << ' ' << *pair.ratio << ' '
              << *pair.fraction << '\n';
  auto unadjusted = rows, with_year = rows;
  for (auto& row : unadjusted)
    row.predictors.pop_back();
  for (auto& row : with_year)
    row.predictors.push_back(row.year);
  const auto single = fit(unadjusted, options), time_adjusted = fit(with_year, options);
  const auto simple = compare(single, std::array{Scenario{{-.25}, {.50}}});
  std::cout << simple.baseline << ' ' << simple.comparison << ' ' << *simple.ratio << ' ' << time_adjusted.coefficients[1]
            << ' ' << time_adjusted.variance_inflation[0] << '\n';
  const auto all = std::span<const Record>(rows);
  const auto historical = fit(all.first(117), options);
  const auto held = score(historical, all.last(30));
  std::size_t unsupported = 0;
  for (const auto& row : all.last(30))
    unsupported += !support(historical, row.predictors).inside();
  std::cout << held.log_loss << ' ' << held.brier << ' ' << unsupported << '\n';
  std::cout << overlap.outside_baseline << ' ' << overlap.outside_comparison << ' ' << overlap.retained_weight << ' '
            << overlap.restricted->ratio.value() << ' ' << overlap.difference.lower << ' ' << overlap.difference.upper
            << '\n';
  for (std::size_t years : {1, 5, 10}) {
    const auto samples = block_bootstrap(rows, target, years, 500, 8675309, options);
    Vector ratios, slopes;
    for (const auto& x : samples.contrasts)
      ratios.push_back(x.ratio.value());
    for (const auto& x : samples.coefficients)
      slopes.push_back(x[1]);
    const auto r = percentile(ratios), b = percentile(slopes);
    std::cout << years << ' ' << samples.blocks << ' ' << r.lower << ' ' << r.upper << ' ' << b.lower << ' ' << b.upper
              << '\n';
  }
  for (const auto& row : rows)
    std::cout << row.year << ' ' << model.probability(row.predictors) << ' ' << historical.probability(row.predictors)
              << '\n';
  return 0;
}

void simple(Suite& s) {
  const auto one = fit(std::array{Record{2000, {0, 4}, {}}});
  s.check("Firth intercept only", one.probability({}) - .1, 1e-10);
  s.require("empty tail diagnostic", one.single_outcome);
  const std::array<Record, 2> separated{{{1, {0, 10}, {0.}}, {2, {10, 10}, {1.}}}};
  const auto result = fit(separated);
  s.check("finite separated baseline", result.probability(std::array{0.}) - .5 / 11, 1e-10);
  s.check("finite separated comparison", result.probability(std::array{1.}) - 10.5 / 11, 1e-10);
  s.require("intercept recalibration needs both outcomes",
            rejects([] { fit(std::array{Record{2000, {0, 4}, {}}}, {true}); }));
}

void identification(Suite& s) {
  // Independent LP on the latent two-by-two tables in tests/reference.py.
  const auto x = standardize(std::array{RiskPair{.1, .4, 1}, RiskPair{.8, .5, 3}});
  s.check("normalized baseline", x.baseline - .625, 1e-14);
  s.check("normalized comparison", x.comparison - .475, 1e-14);
  s.check("risk difference", x.difference + .15, 1e-14);
  s.check("ratio after marginalization", x.ratio.value() - .76, 1e-14);
  s.check("signed fraction need not be a probability", x.fraction.value() + .15 / .475, 1e-14);
  s.check("induced lower", x.induced.lower - .075, 1e-14);
  s.check("induced upper", x.induced.upper - .25, 1e-14);
  s.check("prevented lower", x.prevented.lower - .225, 1e-14);
  s.check("prevented upper", x.prevented.upper - .4, 1e-14);
  s.check("necessity lower", x.necessary.value().lower - .075 / .475, 1e-14);
  s.check("sufficiency upper", x.sufficient.value().upper - .25 / .375, 1e-14);
  s.require("mixed directions preclude monotonicity", !x.compatible_with_no_prevention);
  const auto collapsed = standardize(std::array{RiskPair{x.baseline, x.comparison}});
  s.require("strata sharpen both endpoints",
            collapsed.induced.lower < x.induced.lower && collapsed.induced.upper > x.induced.upper);
  const auto upward = standardize(std::array{RiskPair{.3, .6}});
  s.require("monotone coupling possible", upward.compatible_with_no_prevention);
  s.check("necessity lower bound equals positive fraction", upward.necessary->lower - *upward.fraction, 1e-14);
  s.require("necessity still uncertain absent monotonicity", upward.necessary->upper > upward.necessary->lower);
  const auto both = standardize(std::array{RiskPair{1, 1}});
  const auto neither = standardize(std::array{RiskPair{0, 0}});
  s.require("undefined conditional probabilities and ratios",
            !both.sufficient && !neither.necessary && !neither.ratio && !neither.fraction);
  const auto disjoint = standardize(std::array{RiskPair{0, 1}});
  s.require("certain induction", disjoint.necessary->lower == 1 && disjoint.sufficient->lower == 1);
  s.require("empty target", rejects([] { standardize({}); }));
  for (const auto& bad : {RiskPair{0, 1, 0}, RiskPair{0, 1, -1}, RiskPair{-.1, 1}, RiskPair{0, 1.1}, RiskPair{NAN, 1},
                          RiskPair{0, 1, INFINITY}})
    s.require("invalid stratum", rejects([&] { standardize(std::array{bad}); }));
}

void ensembles(Suite& s) {
  // Independent Clopper-Pearson limits from scipy.stats.binomtest.
  const auto x = compare_ensembles({0, 100}, {9, 80});
  s.require("unseen baseline", x.baseline.lower == 0 && !x.observed.ratio && x.ratio.upper == INFINITY);
  s.check("zero successes upper", x.baseline.upper - .04287403023843849, 1e-12);
  s.check("comparison lower", x.comparison.lower - .046829989005282575, 1e-12);
  s.check("comparison upper", x.comparison.upper - .21644896571455233, 1e-12);
  s.check("joint difference projection", x.difference.lower - (x.comparison.lower - x.baseline.upper), 1e-14);
  s.require("lower RR excludes one", x.ratio.lower > 1 && x.fraction.lower > 0);
  const auto reverse = compare_ensembles({9, 80}, {0, 100});
  s.require("empty comparison",
            reverse.fraction.lower == -INFINITY && !reverse.observed.fraction && reverse.ratio.lower == 0);
  s.check("reciprocal comparison intervals", x.ratio.lower * reverse.ratio.upper - 1, 1e-14);
  const auto y = compare_ensembles({25, 30}, {30, 30});
  s.check("nontrivial baseline lower", y.baseline.lower - .6270446065849039, 1e-12);
  s.check("nontrivial baseline upper", y.baseline.upper - .9527346065380556, 1e-12);
  s.check("all successes lower", y.comparison.lower - .8640993274242714, 1e-12);
  s.check("all successes upper", y.comparison.upper - 1, 1e-14);
  s.require("invalid confidence", rejects([] { compare_ensembles({1, 2}, {2, 2}, 1); }));
  s.require("invalid counts", rejects([] { compare_ensembles({3, 2}, {1, 2}); }));
  s.require("empty ensemble", rejects([] { compare_ensembles({0, 0}, {1, 2}); }));

  // Exhaust every possible outcome of two small independent binomials.
  constexpr std::array binomial4{1, 4, 6, 4, 1};
  constexpr std::array binomial5{1, 5, 10, 10, 5, 1};
  for (const auto& [p, q] : std::array{std::pair{.02, .87}, std::pair{.35, .42}, std::pair{.8, .2}}) {
    double coverage = 0;
    for (unsigned i = 0; i <= 4; ++i)
      for (unsigned j = 0; j <= 5; ++j) {
        const auto pair = compare_ensembles({i, 4}, {j, 5}, .9);
        const auto contains = [](Interval region, double t) { return region.lower <= t && t <= region.upper; };
        if (contains(pair.baseline, p) && contains(pair.comparison, q) && contains(pair.difference, q - p) &&
            contains(pair.ratio, q / p) && contains(pair.fraction, 1 - p / q))
          coverage += binomial4[i] * std::pow(p, i) * std::pow(1 - p, 4 - i) * binomial5[j] * std::pow(q, j) *
                      std::pow(1 - q, 5 - j);
      }
    s.require("joint coverage for finite samples", coverage >= .90 && coverage <= 1 + 1e-13);
  }
}

const std::vector<Record> data{{2000, {0, 5}, {-2, 1}}, {2001, {1, 6}, {-1, -1}}, {2002, {1, 6}, {0, 1}},
                               {2003, {4, 7}, {1, -1}}, {2004, {4, 7}, {2, 1}},   {2005, {8, 8}, {2, -1}}};

void regression(Suite& s) {
  // Compare grouped FLIC against complex differentiation of the
  // penalized log likelihood and an independent scalar intercept solve.
  const auto raw = fit(data), cal = fit(data, {true});
  s.check("FLIC intercept", cal.coefficients[0] + 1.10418086432813, 1e-8);
  s.check("Firth first slope", cal.coefficients[1] - 1.13707807339830, 1e-8);
  s.check("Firth second slope", cal.coefficients[2] + .75056793195800, 1e-8);
  s.check("intercept correction", cal.intercept_shift + .015999448719075333, 1e-8);
  s.check("Firth intercept", cal.coefficients[0] - cal.intercept_shift - raw.coefficients[0], 1e-14);
  s.require("FLIC leaves slopes fixed",
            raw.coefficients[1] == cal.coefficients[1] && raw.coefficients[2] == cal.coefficients[2]);
  s.check("leverage sum", std::accumulate(raw.leverage.begin(), raw.leverage.end(), 0.) - 3, 1e-12);
  s.require("leverage by group",
            std::all_of(raw.leverage.begin(), raw.leverage.end(), [](double h) { return h > 0 && h < 1; }));
  s.require("converged two-outcome model", !cal.single_outcome && cal.iterations > 0);
  const Vector w{.3, 1.2, 2, .5, 1, 1};
  const auto weighted = fit(data, {true}, w);
  s.check("fractional weights intercept", weighted.coefficients[0] + .98916784077443, 1e-8);
  s.check("fractional weights first slope", weighted.coefficients[1] - 1.12955922178786, 1e-8);
  s.check("fractional weights second slope", weighted.coefficients[2] + .78152038528398, 1e-8);
  s.check("weighted FLIC shift", weighted.intercept_shift + .017607450323476725, 1e-8);
  std::vector<Record> individual;
  auto shifted = data, opposite = data;
  double residual = 0, weighted_residual = 0;
  for (std::size_t i = 0; i < data.size(); ++i) {
    const auto& row = data[i];
    const auto [y, n] = row.count;
    residual += n * cal.probability(row.predictors) - y;
    weighted_residual += w[i] * (n * weighted.probability(row.predictors) - y);
    for (unsigned k = 0; k < n; ++k)
      individual.push_back({row.year, {k < y, 1}, row.predictors});
    shifted[i].predictors[0] = 2000 + .25 * row.predictors[0];
    shifted[i].predictors[1] *= -1e-5;
    opposite[i].count.events = n - y;
  }
  s.check("calibrated event total", residual, 1e-12);
  s.check("calibrated weighted event total", weighted_residual, 1e-12);
  const auto expanded = fit(individual, {true}), transformed = fit(shifted, {true}), flipped = fit(opposite, {true});
  for (std::size_t i = 0; i < data.size(); ++i) {
    const auto& x = data[i].predictors;
    const auto p = cal.probability(x);
    s.check("binomial grouping invariance", p - expanded.probability(x), 1e-9);
    s.check("translation and scaling invariance", p - transformed.probability(shifted[i].predictors), 1e-9);
    s.check("outcome complement", p + flipped.probability(x) - 1, 1e-9);
  }
  const auto grouped = score(cal, data), single = score(cal, individual);
  s.check("Brier pooling", grouped.brier - single.brier, 1e-14);
  s.check("log loss pooling", grouped.log_loss - single.log_loss, 1e-14);
  s.check("Bernoulli deviance", single.deviance - 2 * 39 * single.log_loss, 1e-12);
  s.require("saturated grouped likelihood", grouped.deviance > 0 && grouped.deviance < single.deviance);
  const std::array neutral{Record{2000, {3, 6}, {}}};
  const auto scores = score(fit(neutral), neutral);
  s.check("saturated intercept deviance", scores.deviance, 1e-14);
  s.check("neutral Brier", scores.brier - .25, 1e-14);
  s.check("neutral log loss", scores.log_loss - std::log(2.), 1e-14);
}

void overlap(Suite& s) {
  const std::array triangle{Record{2000, {0, 4}, {0, 0}}, Record{2001, {1, 4}, {1, 0}}, Record{2002, {4, 4}, {0, 1}}};
  const auto model = fit(triangle);
  const auto outside = support(model, std::array{.8, .8});
  s.require("marginal ranges miss extrapolation", !outside.inside());
  s.check("minimum standardized slack beyond diagonal", outside.hull_distance - .9 / std::sqrt(2.), 1e-10);
  s.check("Euclidean distance to closest point", outside.nearest - std::hypot(.8, .2) * 3 / std::sqrt(2.), 1e-10);
  s.require("hull edge supported", support(model, std::array{.5, .5}).inside());
  s.require("hull interior supported", support(model, std::array{.2, .5}).inside());
  s.require("sample point exact", support(model, std::array{0., 1.}).nearest == 0);
  s.check("design VIF", model.variance_inflation[0] - 4. / 3, 1e-12);
  s.require("intercept-only support", support(fit(std::array{Record{2000, {1, 4}, {}}}), {}).inside());
  s.require("invalid tolerance", rejects([&] { outside.inside(-1); }));
  const std::array cases{Scenario{{0, 0}, {1, 0}, 2}, Scenario{{1, 0}, {0, 1}, 3}};
  const auto pair = compare(model, cases);
  // Three independent saturated groups give (events+1/2)/(trials+1).
  s.check("standardized saturated group baseline", pair.baseline - (2 * .1 + 3 * .3) / 5, 1e-10);
  s.check("standardized saturated group comparison", pair.comparison - (2 * .3 + 3 * .9) / 5, 1e-10);
  const auto all = assess_support(model, cases);
  s.check("supported set recovers original contrast", all.difference.upper - pair.difference, 1e-14);
  const std::array mixed{Scenario{{0, 0}, {1, 0}, 2}, Scenario{{.8, .8}, {0, 1}, 1}, Scenario{{1, 0}, {1, 1}, 1}};
  const auto audit = assess_support(model, mixed);
  s.require("support by side", audit.outside_baseline == 1 && audit.outside_comparison == 1 && audit.outside_either == 2);
  s.check("weighted retained fraction", audit.retained_weight - .5, 1e-14);
  s.check("restricted target changes denominator", audit.restricted.value().difference - .2, 1e-10);
  s.check("unsupported baseline lower", audit.baseline.lower - .125, 1e-10);
  s.check("unsupported comparison upper", audit.comparison.upper - .625, 1e-10);
  s.check("full target worst-case lower", audit.difference.lower, 1e-10);
  s.check("full target worst-case upper", audit.difference.upper - .5, 1e-10);
  const auto none = assess_support(model, std::array{Scenario{{-1, 0}, {0, -1}}});
  s.require("no supported pair", !none.restricted && none.difference.lower == -1 && none.difference.upper == 1);
  s.require("no target to audit", rejects([&] { assess_support(model, {}); }));
  s.require("invalid target weight", rejects([&] { assess_support(model, std::array{Scenario{{1, 0}, {0, 1}, 0}}); }));
}

void variability(Suite& s) {
  const std::array target{Scenario{{-1, 1}, {0, 1}}, Scenario{{-1, -1}, {0, -1}, 2}};
  const auto draws = block_bootstrap(data, target, 2, 30, 42, {true});
  const auto first = block_bootstrap(data, target, 2, 7, 42, {true});
  const auto second = block_bootstrap(data, target, 2, 7, 43, {true});
  s.require("replicate count", draws.blocks == 3 && draws.coefficients.size() == 30 && draws.contrasts.size() == 30);
  s.require("prefix stable across replicate counts",
            std::equal(first.coefficients.begin(), first.coefficients.end(), draws.coefficients.begin()));
  s.require("seed dependence", first.coefficients != second.coefficients);
  Vector slopes;
  for (const auto& beta : draws.coefficients)
    slopes.push_back(beta[1]);
  const auto ci = percentile(slopes);
  s.require("nonzero spread", ci.lower < ci.upper);
  const auto middle = percentile({4, 0, 1, 3, 2}, .5);
  s.check("linear quantile lower", middle.lower - 1, 1e-14);
  s.check("linear quantile upper", middle.upper - 3, 1e-14);
  s.check("interpolated quantile", percentile({5, 1}, .5).upper - 4, 1e-14);

  // Recover the exact weighted intercept for two full blocks and a singleton.
  const std::array rows{Record{1, {0, 1}, {}}, Record{2, {1, 1}, {}}, Record{3, {1, 1}, {}}, Record{4, {1, 1}, {}},
                        Record{5, {0, 1}, {}}};
  const auto baseline = block_bootstrap(rows, std::array{Scenario{}}, 2, 8, 264);
  s.require("partial final block retained", baseline.blocks == 3);
  for (unsigned i = 0; i < 8; ++i) {
    calx::random::Stream stream(264, 0, 0, i);
    const double a = stream.exponential(), b = stream.exponential(), c = stream.exponential();
    const double y = 5 * (a + 2 * b) / (2 * a + 2 * b + c);
    s.check("annual weights share block multiplier", baseline.contrasts[i].baseline - (y + .5) / 6, 1e-9);
  }
  s.require("too few values", rejects([] { percentile({1}); }));
  s.require("invalid draws", rejects([] { percentile({1, NAN}); }));
  s.require("interval confidence", rejects([] { percentile({1, 2}, 0); }));
  s.require("no replication", rejects([&] { block_bootstrap(data, target, 2, 0, 4); }));
  s.require("single block", rejects([&] { block_bootstrap(data, target, 6, 3, 4); }));
  s.require("zero block", rejects([&] { block_bootstrap(data, target, 0, 3, 4); }));
  auto gap = data;
  gap.back().year += 1;
  s.require("irregular years", rejects([&] { block_bootstrap(gap, target, 2, 3, 4); }));
}

void invalid(Suite& s) {
  s.require("empty fitting data", rejects([] { fit({}); }));
  s.require("constant predictor", rejects([] { fit(std::array{Record{1, {1, 3}, {1}}, Record{2, {0, 4}, {1}}}); }));
  auto linear = data;
  for (auto& row : linear)
    row.predictors.push_back(1 + row.predictors[0] + 3 * row.predictors[1]);
  s.require("linear dependence with intercept", rejects([&] { fit(linear); }));
  s.require("insufficient observations", rejects([] { fit(std::span<const Record>(data).first(2)); }));
  s.require("incorrect weight count", rejects([] { fit(data, {}, std::array{1.}); }));
  s.require("invalid fractional weights", rejects([] { fit(data, {}, Vector(data.size(), -1)); }));
  s.require("invalid tolerance", rejects([] { fit(data, {false, 100, 0}); }));
  s.require("early termination", rejects([] { fit(data, {false, 1}); }));
  const auto model = fit(data);
  s.require("missing testing sample", rejects([&] { score(model, {}); }));
  s.require("missing covariates", rejects([&] { model.probability({}); }));
  s.require("infinite covariate", rejects([&] { model.probability(Vector{1, INFINITY}); }));
  s.require("missing target", rejects([&] { compare(model, {}); }));
  for (const auto& row : {Record{2000, {4, 2}, {1, 2}}, Record{2000, {0, 0}, {1, 2}}, Record{2000, {1, 3}, {1}},
                          Record{2000, {1, 3}, {NAN, 2}}}) {
    auto test = data;
    test.back() = row;
    s.require("refuse malformed training row", rejects([&] { fit(test); }));
    s.require("refuse malformed test row", rejects([&] { score(model, test); }));
  }
}
} // namespace

int main(int argc, char** argv) {
  if (argc == 2 && std::string_view(argv[1]) == "--winters") return winters();
  if (argc != 1) return 2;
  Suite s;
  simple(s);
  identification(s);
  ensembles(s);
  regression(s);
  overlap(s);
  variability(s);
  invalid(s);
  return s.done();
}
