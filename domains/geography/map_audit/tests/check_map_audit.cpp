#include <geography/map_audit/confidence.hpp>
#include <calx/verification/check.hpp>
#include <array>
#include <bit>
#include <string_view>

namespace {
using namespace geography::map_audit;
using calx::verification::Suite;
constexpr Transition out{0, 0}, in{1, 1}, lost{1, 0}, gained{0, 1};
bool gain(Transition x) { return x == gained; }
bool forest(std::size_t x) { return x == 1; }
bool inc(Transition, Transition r) { return gain(r); }
double net(Transition, Transition r) { return double(r.after) - double(r.before); }
auto indicator = [](Transition m, Transition r, std::span<double> x) {
  x[0] = gain(r);
  x[1] = gain(m);
};
Pixel pixel(std::uint64_t id, Transition map, Transition reference) { return {id, map, {{reference, 1.}}}; }
template <class F> void rejects(Suite& s, std::string_view message, F f) {
  bool threw = false;
  try {
    f();
  } catch (const std::exception&) {
    threw = true;
  }
  s.require(message, threw);
}
double difference(const Vector& x, const Vector& y) {
  if (x.size() != y.size()) return INFINITY;
  double largest = 0;
  for (std::size_t i = 0; i < x.size(); ++i) {
    if (!std::isfinite(x[i] - y[i])) return INFINITY;
    largest = std::max(largest, std::abs(x[i] - y[i]));
  }
  return largest;
}

void paired(Suite& s) {
  const Survey design(2, {{6, 2, {pixel(9, gained, gained), pixel(10, out, lost), pixel(11, gained, in)}},
                          {2, 4, {pixel(12, out, gained), pixel(13, in, in)}}});
  const auto x = transitions(design);
  s.check("area in mixed strata", design.area() - 20, 0);
  s.check("ordered transition areas", difference(x.totals, {0, 8, 4, 8}), 0);
  auto cov = x.covariance();
  for (std::size_t i = 0; i < 4; ++i) {
    double sum = 0;
    for (std::size_t j = 0; j < 4; ++j)
      sum += cov(i, j);
    s.check("fixed-area null direction", sum, 1.e-13);
  }
  s.check("variance in non-census stratum", cov(2, 2) - 8, 1.e-13);
  s.check("negative gain-loss covariance", cov(2, 1) + 4, 1.e-13);
  const auto f = flow(design, forest);
  s.check("opening area", f.opening.value - 12, 0);
  s.check("closing area", f.closing.value - 16, 0);
  s.check("persistence", f.persistence.value - 8, 0);
  s.check("net gain", f.net.value - 4, 0);
  s.check("gross change", f.gross.value - 12, 0);
  s.check("paired net variance", f.net.variance() - 24, 1.e-13);
  s.check("gross change variance", f.gross.variance() - 8, 1.e-13);
  const auto a = accuracy(design, gain);
  s.require("nonnegative estimates", f.feasible && a.feasible);
  s.check("confusion order TN FN FP TP", difference(a.cells.totals, {8, 4, 4, 4}), 0);
  s.check("map event area", a.mapped.value - 8, 0);
  s.check("reference event area", a.reference.value - 8, 0);
  s.check("zero net map bias", a.bias.value, 0);
  s.check("map bias uncertainty", a.bias.variance() - 8, 1.e-13);
  s.check("binary overall agreement", a.overall.value - .6, 1.e-14);
  s.check("user's accuracy", a.user.result->value - .5, 1.e-14);
  s.check("producer's accuracy", a.producer.result->value - .5, 1.e-14);
  s.check("linearized user variance", a.user.result->variance() - 6. / 64, 1.e-14);
  s.check("linearized producer variance", a.producer.result->variance() - 2. / 64, 1.e-14);
  const auto diagnostics = diagnose(design, inc);
  s.require("stratum diagnostics", diagnostics[0].hits == 1 && diagnostics[1].hits == 1 && diagnostics[0].expansion == 4);
  s.check("diagnosed attribution of sampling variance",
          diagnostics[0].variance + diagnostics[1].variance - a.reference.sampling, 1.e-13);
  s.check("design over a singleton", transitions(Survey(2, {{1, 3, {pixel(2, in, out)}}})).totals[0] - 3, 0);
  const auto no = accuracy(Survey(2, {{2, 1, {pixel(1, out, out), pixel(2, in, in)}}}), gain);
  s.require("undefined ratios stay absent", !no.user.result && !no.producer.result);
  const auto vec = estimate(design, 2, indicator);
  s.check("paired reference and map covariance", vec.sampling(0, 1) - 4, 1.e-13);
  s.check("constant contrast", x.contrast(std::array{1., 1., 1., 1.}).se(), 1.e-13);
}

void classes(Suite& s) {
  // The change from one forest type to another counts as persistence
  // at the level of the forest account, but as a subtype transition.
  Survey survey(3, {{13, .2, {pixel(3, {0, 2}, {1, 2}), pixel(4, {1, 1}, {2, 0}), pixel(6, {1, 2}, {1, 0})}},
                    {11, .7, {pixel(2, {0, 1}, {0, 2}), pixel(5, in, {2, 2}), pixel(7, out, out)}}});
  const auto any_forest = [](std::size_t k) { return k != 0; };
  const auto x = transitions(survey);
  const auto grouped = flow(survey, any_forest);
  s.require("full three-class transition covariance", x.totals.size() == 9 && x.sampling.n == 9);
  s.check("partial cell expansion", x.totals[5] - 2.6 / 3, 1.e-13);
  s.check("subtype conversion inside a domain", grouped.persistence.value - (2.6 + 7.7) / 3, 1.e-13);
  const auto net_change = x.contrast(std::array{0., 1., 1., -1., 0., 0., -1., 0., 0.});
  s.check("aggregate transitions before netting", grouped.net.value - net_change.value, 1.e-13);
  s.check("aggregate with cross-covariance", grouped.net.se() - net_change.se(), 1.e-13);
  s.check(
      "same-cell ratio",
      x.ratio(std::array{0., 0., 0., 1., 0., 0., 1., 0., 0.}, std::array{0., 0., 0., 1., 0., 0., 1., 0., 0.}).result->se(),
      0);
  auto detect = accuracy(survey, [](Transition a) { return a.before != a.after; });
  s.check("multiclass change among mapped positives", detect.user.result->value - 1, 1.e-13);
  s.check("same-domain change counted as change", detect.reference.value - 2.6 - 7.7 / 3, 1.e-13);
  const auto collapsed = accuracy(survey, [](Transition a) { return (a.before == 0) != (a.after == 0); });
  s.require("legend aggregation changes accuracy",
            collapsed.reference.value < detect.reference.value && collapsed.overall.value < detect.overall.value);
  auto copy = survey.strata();
  std::reverse(copy.begin(), copy.end());
  for (auto& stratum : copy)
    std::reverse(stratum.sample.begin(), stratum.sample.end());
  const auto reverse = transitions(Survey(3, std::move(copy)));
  s.check("order-independent totals", difference(x.totals, reverse.totals), 1.e-13);
  s.check("order-independent covariance", difference(x.sampling.a, reverse.sampling.a), 1.e-13);
}

void alternatives(Suite& s) {
  const Survey d(2, {{4,
                      1,
                      {{1, gained, {{gained, .5}, {out, .5}}},
                       {2, gained, {{gained, 1}}},
                       {3, out, {{gained, .2}, {lost, .8}}},
                       {4, out, {{out, 1}}}}}});
  const auto a = sensitivity_accuracy(d, gain);
  s.require("sharp reference interval", a.reference.lower == 1 && a.reference.upper == 3);
  s.require("signed bias interval", a.bias.lower == -1 && a.bias.upper == 1);
  s.require("overall agreement range", a.overall.lower == .5 && a.overall.upper == 1);
  s.require("producer denominator remains positive", !a.producer.zero_possible);
  s.require("sharp producer limits", a.producer.defined->lower == .5 && a.producer.defined->upper == 1);
  s.require("sharp user limits", a.user.defined->lower == .5 && a.user.defined->upper == 1);
  const auto bound = sensitivity(d, net);
  s.check("net range lower", bound.lower, 1.e-13);
  s.check("net range upper", bound.upper - 3, 1.e-13);
  const auto expected = flow(d, forest, Method::model);
  s.check("calibrated mean", expected.net.value - .9, 1.e-13);
  s.check("no sampling variance in census", expected.net.sampling, 0);
  s.check("conditional variance within each pixel", expected.net.prediction - (.25 + .16 * 4), 1.e-13);
  s.check("mutually exclusive transitions", expected.gain_loss_covariance + .16, 1.e-13);
  s.check("primary labels remain fixed", flow(d, forest).net.value - 3, 1.e-13);
  s.check("primary labels ignore uncertainty", flow(d, forest).net.se(), 0);
  // Two permissible pairs out -> out and in -> in are both stable.
  const Survey stable(2, {{1, 1, {{1, gained, {{out, .5}, {in, .5}}}}}});
  s.check("no invented cross-date changes", flow(stable, forest, Method::model).gross.value, 0);
  s.check("coherent endpoints cancel", flow(stable, forest, Method::model).net.se(), 0);
  const auto empty = sensitivity_accuracy(stable, gain);
  s.require("always undefined producer", empty.producer.zero_possible && !empty.producer.defined);
  const Survey uncertain(2, {{1, 1, {{1, gained, {{out, 1}, {gained, 0}}}}}});
  const auto upper = sensitivity_accuracy(uncertain, gain);
  s.require("zero mass alternative still admitted", upper.user.defined->lower == 0 && upper.user.defined->upper == 1);
  s.require("producer conditional on definition", upper.producer.zero_possible && upper.producer.defined->lower == 1);
  const auto lower = sensitivity_accuracy(Survey(2, {{1, 1, {{1, out, {{out, 1}, {gained, 0}}}}}}), gain);
  s.require("positive denominator implies zero accuracy",
            lower.producer.defined->upper == 0 && lower.producer.zero_possible);
  s.require("coherent candidate confidence for a census", area_interval(uncertain, inc, Evidence::admissible).upper == 1);
  s.require("confidence conditional on admitted transitions",
            accuracy_interval(d, gain, Evidence::admissible).producer.defined->lower == .5);
}

void nested(Suite& s) {
  constexpr int n = 5;
  const std::array cheap = {out, in, gained, gained, lost};
  const std::array truth = {gained, in, out, gained, in};
  double sum = 0, variance = 0, error = 0, phase = 0, main = 0, average = 0;
  std::size_t draws = 0;
  for (unsigned selected = 0; selected < 32; ++selected)
    if (std::popcount(selected) == 3)
      for (unsigned reviewed = 0; reviewed < 32; ++reviewed)
        if (std::popcount(reviewed) == 2 && (selected & reviewed) == reviewed) {
          Stratum h{n, 2, {}};
          for (int j = 0; j < n; ++j)
            if (selected & (1u << j)) {
              auto p = pixel(j, out, cheap[j]);
              if (reviewed & (1u << j)) p.audit = truth[j];
              h.sample.push_back(p);
            }
          const Survey design(2, {h});
          const auto f = flow(design, forest, Method::audited);
          sum += f.net.value;
          main += f.net.sampling;
          phase += f.net.review;
          variance += f.net.variance();
          error += (f.net.value - 4) * (f.net.value - 4);
          average += f.opening.value + f.net.value - f.closing.value;
          ++draws;
        }
  s.require("enumerated nested samples", draws == 30);
  s.check("nested unbiased change", sum / draws - 4, 1.e-13);
  s.check("mean variance equals exact design MSE", variance / draws - error / draws, 1.e-13);
  s.check("first-phase contribution", main / draws - 4, 1.e-13);
  s.check("second-phase contribution", phase / draws - 35. / 3, 1.e-13);
  s.check("population accounting with double sampling", average, 1.e-13);

  Survey all(2, {{4, 1, {{1, in, {{in, 1}}, gained}, {2, in, {{out, 1}}, lost}}}});
  const auto all_review = flow(all, forest, Method::audited);
  s.check("auditing every sampled pixel removes correction variance", all_review.net.review, 0);
  s.check("review can overturn the primary label", all_review.gain.value - 2, 0);
  const auto audited = area_interval(all, inc, Evidence::audits_only);
  s.require("audit-only interval uses reviewed labels", audited.lower == 1 && audited.upper == 3);
  Survey negative(
      2, {{4, 1, {{1, out, {{gained, 1}}, out}, {2, out, {{gained, 1}}, out}, pixel(3, out, out), pixel(4, out, out)}}});
  auto impossible = accuracy(negative, gain, Method::audited);
  s.require("do not truncate a negative double-sample cell",
            !impossible.feasible && impossible.reference.value == -2 && !impossible.producer.result);
}

void calibrated(Suite& s) {
  // Independent Bernoulli truths at the four sites, observed only through
  // calibrated class probabilities. Integrate over truths and all samples.
  const std::array probabilities = {.1, .2, .8, .9};
  long double mse = 0, prediction = 0, sampling = 0;
  for (int i = 0; i < 4; ++i)
    for (int j = 0; j < i; ++j) {
      Stratum h{4, 2, {}};
      for (int k : {i, j})
        h.sample.push_back({std::uint64_t(k), out, {{gained, probabilities[k]}, {out, 1 - probabilities[k]}}});
      const auto a = flow(Survey(2, {h}), forest, Method::model).gain;
      prediction += a.prediction;
      sampling += a.sampling;
      for (unsigned mask = 0; mask < 16; ++mask) {
        double prob = 1;
        for (int k = 0; k < 4; ++k)
          prob *= (mask & (1u << k)) ? probabilities[k] : 1 - probabilities[k];
        const auto error = a.value - 2 * std::popcount(mask);
        mse += prob * error * error;
      }
    }
  s.check("integrated prediction MSE for realized finite population", double((sampling + prediction - mse) / 6), 1.e-12);
  s.check("prediction label variance scales linearly in expansion", double(prediction / 6) - 2, 1.e-12);
}

double combinations(int n, int k) {
  if (k < 0 || k > n) return 0;
  double v = 1;
  for (int j = 1; j <= k; j++)
    v = v * (n - j + 1) / j;
  return v;
}
void confidence(Suite& s) {
  int misses = 0;
  double discrepancy = 0;
  for (int N = 1; N <= 16; ++N)
    for (int n = 1; n <= N; ++n) {
      std::vector<Counts> intervals;
      for (int x = 0; x <= n; ++x)
        intervals.push_back(count_interval(N, n, {std::uint64_t(x), std::uint64_t(x)}, .93));
      for (int positives = 0; positives <= N; ++positives) {
        double tail = 0, miss = 0;
        for (int x = 0; x <= n; ++x) {
          const auto mass = combinations(positives, x) * combinations(N - positives, n - x) / combinations(N, n);
          tail += mass;
          discrepancy = std::max(discrepancy, std::abs(tail - double(detail::tail(N, n, positives, x, false))));
          if (std::uint64_t(positives) < intervals[x].lower || std::uint64_t(positives) > intervals[x].upper) miss += mass;
        }
        if (miss > .07 + 1.e-14) ++misses;
      }
    }
  s.require("finite-sample coverage across every population through size 16", misses == 0);
  s.check("hypergeometric recurrence against combinatorial enumeration", discrepancy, 1.e-13);
  auto exact = count_interval(10, 10, {3, 5});
  s.require("partial truth in a census", exact.lower == 3 && exact.upper == 5);
  const auto empty = count_interval(9000000000ULL, 100, {0, 0});
  const auto full = count_interval(9000000000ULL, 100, {100, 100});
  s.require("complementary bounds on a very large frame",
            empty.lower == 0 && empty.upper > 0 && empty.upper + full.lower == 9000000000ULL);
  auto zero_probability = [](std::uint64_t k) {
    long double p = 1;
    for (int i = 0; i < 100; ++i)
      p *= 1 - k / (9000000000.L - i);
    return p;
  };
  s.require("large-frame bound is sharp for no hits",
            zero_probability(empty.upper) >= .025 && zero_probability(empty.upper + 1) < .025);
  Survey no_hits(2, {{1000, 1, {pixel(1, in, out), pixel(2, in, out), pixel(3, in, out)}},
                     {2000, .5, {pixel(4, out, out), pixel(5, out, out)}}});
  const auto bounds = area_interval(no_hits, inc);
  s.require("retain both exact 2.5 percent ties",
            count_interval(40, 1, {1, 1}).lower == 1 && count_interval(40, 1, {0, 0}).upper == 39);
  rejects(s, "invalid level before stratification", [&] { area_interval(no_hits, inc, Evidence::primary, 0.); });
  rejects(s, "nonfinite coverage", [&] { accuracy_interval(no_hits, gain, Evidence::primary, NAN); });
  s.check("zero Wald error in unsampled rare category", accuracy(no_hits, gain).reference.se(), 0);
  s.require("rare category retains nonzero upper confidence bound", bounds.upper > 0 && bounds.upper < no_hits.area());
  s.require("partition allowance", bounds.upper == count_interval(1000, 3, {0, 0}, .975).upper +
                                                       .5 * count_interval(2000, 2, {0, 0}, .975).upper);
  const auto status = accuracy_interval(no_hits, gain);
  s.require("joint coverage with unresolved denominator",
            status.producer.zero_possible && status.producer.defined->upper == 1);
}

void invalid(Suite& s) {
  auto x = pixel(1, out, lost), y = pixel(2, gained, in);
  rejects(s, "empty frame", [] { Survey bad(2, {}); });
  rejects(s, "missing stratum", [&] { Survey bad(2, {{7, 1, {}}}); });
  rejects(s, "unsampled singleton", [&] { Survey bad(2, {{1, 1, {}}}); });
  rejects(s, "one pixel without a census", [&] { Survey bad(2, {{3, 1, {x}}}); });
  rejects(s, "no zero area", [&] { Survey bad(2, {{2, 0, {x, y}}}); });
  rejects(s, "sample exceeds frame", [&] { Survey bad(2, {{1, 1, {x, y}}}); });
  rejects(s, "repeated sampled pixel", [&] { Survey bad(2, {{1, 1, {x}}, {1, 1, {x}}}); });
  rejects(s, "unknown class", [&] { Survey bad(1, {{2, 1, {x, y}}}); });
  rejects(s, "empty label set", [] { Survey bad(2, {{1, 1, {{1, in, {}}}}}); });
  rejects(s, "infinite probability", [] { Survey bad(2, {{1, 1, {{1, in, {{in, INFINITY}}}}}}); });
  rejects(s, "negative probability", [] { Survey bad(2, {{1, 1, {{1, in, {{in, -1.}}}}}}); });
  rejects(s, "unnormalized probabilities", [] { Survey bad(2, {{1, 1, {{1, in, {{in, .3}}}}}}); });
  rejects(s, "invalid re-interpretation", [] { Survey bad(2, {{1, 1, {{1, in, {{in, 1.}}, Transition{2, 0}}}}}); });
  const Survey valid(2, {{3, 1, {x, y}}});
  rejects(s, "audit cannot be empty", [&] { transitions(valid, Method::audited); });
  rejects(s, "noncensus single audit", [&] {
    x.audit = in;
    transitions(Survey(2, {{3, 1, {x, y}}}), Method::audited);
  });
  rejects(s, "undefined audit interval", [&] { area_interval(valid, inc, Evidence::audits_only); });
  rejects(s, "invalid probability level", [&] { area_interval(valid, inc, Evidence::primary, 1.); });
  rejects(s, "invalid candidate counts", [] { count_interval(10, 6, {5, 2}); });
  rejects(s, "count exceeds sample", [] { count_interval(10, 6, {0, 7}); });
  rejects(s, "invalid score",
          [&] { estimate(valid, 1, [](Transition, Transition, std::span<double> out) { out[0] = NAN; }); });
  rejects(s, "zero outputs", [&] { estimate(valid, 0, indicator); });
  rejects(s, "contrast has wrong width", [&] { transitions(valid).contrast(std::array{1., 0., -1.}); });
  rejects(s, "invalid flags", [&] { transitions(valid, static_cast<Method>(-1)); });
}
} // namespace
int main() {
  calx::verification::Suite s;
  paired(s);
  classes(s);
  alternatives(s);
  nested(s);
  calibrated(s);
  confidence(s);
  invalid(s);
  return s.done();
}
