#include "common.hpp"

namespace {
bool covers(const Bounds& outer, const Bounds& inner) {
  return outer.lower.value <= inner.lower.value + 1e-12 && outer.upper.value >= inner.upper.value - 1e-12;
}

void analytic(Suite& s) {
  const Sample data{{10000, std::vector<double>(10000, 20.)}, {10000, std::vector<double>(10000, 30.)}, 1, {0, 1}};
  const auto point = Study::plugin({data});
  const auto band = Study::confidence({data}, {0, 40}, .05);
  const auto e = std::sqrt(std::log(8. / .05) / 20000);
  s.require("confidence and plug-in distinguished", band.is_confidence_region() && !point.is_confidence_region());
  close(s, "point mass at 10", mean(point).lower.value, 10.);
  close(s, "lower overlap respects rate uncertainty", band.common().lower, 1 - e);
  close(s, "upper overlap truncated at one", band.common().upper, 1.);
  close(s, "adverse tail substitutions", mean(band).lower.value, 10 - 50 * e / (1 - e));
  close(s, "favorable tail substitutions", mean(band).upper.value, 10 + 30 * e / (1 - e));
  close(s, "two adverse tails affect gain", benefit(band).lower.value, 1 - 2 * e / (1 - e));
  close(s, "all gains possible", benefit(band).upper.value, 1);
  close(s, "majority unaffected lower", quantile(band, .5).lower.value, 10);
  close(s, "majority unaffected upper", quantile(band, .5).upper.value, 10);
  close(s, "extreme quantile can move", quantile(band, .9999).upper.value, 40);
  s.require("simultaneous cost across groups",
            Study::confidence({data, data}, {0, 40}, .05).common().lower < band.common().lower);
  const auto tighter = Study::confidence({data}, {0, 40}, .1);
  s.require("wider at higher coverage", covers(mean(band), mean(tighter)));
  rejects(s, "point breakdown cannot reinterpret outer envelope", [&] { mean_at_most(band); });
}

void ambiguous(Suite& s) {
  const Sample none{{1, {}}, {1, {}}};
  const auto unknown = Study::confidence({none}, {-5, 15}, .05);
  close(s, "empty empirical arms still allow population selection", unknown.common().upper, 1);
  close(s, "unknown worst mean", mean(unknown).lower.value, -20);
  close(s, "unknown best mean", mean(unknown).upper.value, 20);
  close(s, "outer median lower", quantile(unknown, .5).lower.value, -20);
  close(s, "outer median upper", quantile(unknown, .5).upper.value, 20);
  const Sample reversal{{4, {1., 2., 3.}}, {4, {4.}}, 1, {0, 1}};
  rejects<std::domain_error>(s, "point monotonicity conflict", [&] { Study::plugin({reversal}); });
  const auto band = Study::confidence({reversal}, {0, 5}, .05);
  s.require("sampling error can accommodate conflicting empirical rates", band.common().upper > band.common().lower);
  const Sample conflict{{1000, std::vector<double>(1000, 1.)}, {1000, {}}, 1, {0, 1}};
  rejects<std::domain_error>(s, "confidence region can be empty", [&] { Study::confidence({conflict}, {0, 1}, .05); });
  rejects(s, "missing support", [&] { Study::confidence({none}, {0, INFINITY}, .05); });
  rejects(s, "outcome outside declared support", [&] { Study::confidence({reversal}, {0, 3}, .05); });
  rejects(s, "nonpositive error rate", [&] { Study::confidence({none}, {0, 1}, 0); });
  rejects(s, "certain error rate", [&] { Study::confidence({none}, {0, 1}, 1); });
  rejects(s, "reversed support", [&] { Study::confidence({none}, {1, 0}, .05); });
  rejects(s, "no samples", [] { Study::confidence({}, {0, 1}, .05); });
}

struct Outcome {
  Arm sample;
  double probability;
};
std::vector<Outcome> multinomial(double zero, double one) {
  constexpr int n = 14;
  std::vector<Outcome> out;
  for (int a = 0; a <= n; ++a)
    for (int b = 0; b <= n - a; ++b) {
      const int c = n - a - b;
      std::vector<double> values(a, 0.);
      values.insert(values.end(), b, 1.);
      const double p = std::tgamma(n + 1.) / (std::tgamma(a + 1.) * std::tgamma(b + 1.) * std::tgamma(c + 1.)) *
                       std::pow(zero, a) * std::pow(one, b) * std::pow(1 - zero - one, c);
      out.push_back({{n, std::move(values)}, p});
    }
  return out;
}

void enumerate(Suite& s) {
  // Exact finite-sample coverage of the whole population identified set,
  // with a 3-category law (selected zero, selected one, absent) per arm.
  const Caps caps{0, 1};
  const Study population({Stratum{{{0, .45}, {1, .25}}, {{0, .15}, {1, .7}}, 1, caps}});
  const auto m = mean(population), pos = benefit(population), weak = benefit(population, 0, true),
             med = quantile(population, .5);
  const auto controls = multinomial(.45, .25), offers = multinomial(.15, .7);
  double coverage = 0, total = 0;
  std::size_t checked = 0;
  for (const auto& a : controls)
    for (const auto& b : offers) {
      const auto p = a.probability * b.probability;
      total += p;
      try {
        const auto conf = Study::confidence({{a.sample, b.sample, 1, caps}}, {0, 1}, .1);
        const auto range = conf.common();
        if (range.lower <= .7 && .7 <= range.upper && covers(mean(conf), m) && covers(benefit(conf), pos) &&
            covers(benefit(conf, 0, true), weak) && covers(quantile(conf, .5), med))
          coverage += p;
      } catch (const std::domain_error&) { /* incompatible bands count as noncoverage */
      }
      ++checked;
    }
  s.require("enumerated count pairs", checked == 14400);
  close(s, "exact multinomial mass", total, 1.);
  s.require("simultaneous mean, gain, median and overlap coverage", coverage >= .9 && coverage <= 1 + 1e-12);
  s.require("test includes noncoverage", coverage < 1 - 1e-10);
}
} // namespace
int main() {
  Suite s;
  analytic(s);
  ambiguous(s);
  enumerate(s);
  return s.done();
}
