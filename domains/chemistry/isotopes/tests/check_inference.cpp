#include <chemistry/isotopes/observation.hpp>
#include <chemistry/isotopes/ratios.hpp>
#include <calx/verification/check.hpp>

#include <array>
#include <string_view>

namespace {
using namespace chemistry::isotopes;
using calx::verification::Suite;
using V = std::vector<double>;
using Counts = std::vector<std::uint64_t>;
using Rows = std::vector<Pair>;
constexpr double bad = std::numeric_limits<double>::quiet_NaN();

template <class E = std::invalid_argument, class F> void rejects(Suite& s, std::string_view name, F f) {
  bool caught = false;
  try {
    f();
  } catch (const E&) {
    caught = true;
  }
  s.require(name, caught);
}

void source(Suite& s) {
  // The second source has only one quarter the transmission of the first.
  const V a{1, 0}, b{0, .25};
  const auto result = mixture(a, b, Counts{80, 20});
  s.require("unique interior estimate", result.status == MixtureStatus::interior);
  s.check("fraction among ions", result.detected.value() - .2, 2e-15);
  s.check("source fraction corrected for transmission", result.second.value() - .5, 2e-15);
  s.check("information under change of fraction", result.standard_error.value() - .0625, 2e-15);
  s.check("disjoint source shapes", result.total_variation - 1, 0);
  for (double f : {result.lower, result.upper}) {
    const double eta = .25 * f / (1 - f + .25 * f);
    s.check("binomial profile deviance", 2 * (80 * std::log(.8 / (1 - eta)) + 20 * std::log(.2 / eta)) - 3.841458820694124,
            4e-14);
  }
  const auto swapped = mixture(b, a, Counts{80, 20});
  s.check("endmember swap", result.lower + swapped.upper - 1, 1e-15);
  const auto more = mixture(a, b, Counts{8000, 2000});
  s.check("count scaling", more.standard_error.value() - .00625, 2e-15);
  s.require("more counts narrow profile", more.lower > result.lower && more.upper < result.upper);
  const auto lower = mixture(V{1, 0}, V{0, 1}, Counts{20, 0}, 2.);
  s.require("boundary suppresses interior precision", lower.status == MixtureStatus::first_only && !lower.standard_error &&
                                                          lower.lower == 0 && lower.second.value() == 0);
  s.check("boundary likelihood endpoint", lower.upper - (1 - std::exp(-.05)), 1e-15);
  const auto upper = mixture(V{1, 0}, V{0, 1}, Counts{0, 20}, 2.);
  s.require("upper boundary", upper.status == MixtureStatus::second_only && upper.upper == 1 && !upper.standard_error);
  const auto overlap = mixture(V{.8, .2}, V{.2, .8}, Counts{62, 38});
  s.check("finite overlap MLE", overlap.second.value() - .3, 1e-15);
  s.check("overlap precision penalty", overlap.standard_error.value() - std::sqrt(.62 * .38 / 100) / .6, 2e-15);
  const auto unresolved = mixture(V{2., 4.}, V{.1, .2}, Counts{5, 7});
  s.require("identical normalized shapes are unidentifiable", unresolved.status == MixtureStatus::same_shape &&
                                                                  !unresolved.second && unresolved.lower == 0 &&
                                                                  unresolved.upper == 1);
  const auto flat = mixture(V{.8, .2, 0}, V{.8, 0, .2}, Counts{10, 0, 0});
  s.require("absent diagnostic counts", flat.status == MixtureStatus::flat_likelihood && !flat.detected);
  // Independent 60-digit roots from differentiating sum n_i log[(1-u) p_i + u q_i].
  const auto multichannel = mixture(V{8, 3, 2, 1}, V{1, 2, 5, 3}, Counts{142, 105, 121, 90});
  s.check("four-bin source likelihood", multichannel.second.value() - .57456309195539618, 3e-15);
  s.check("four-bin detected likelihood", multichannel.detected.value() - .51482844915977772, 3e-15);
  s.check("four-bin lower bound", multichannel.lower - .49143685951450350, 3e-15);
  s.check("four-bin upper bound", multichannel.upper - .65295588856325279, 3e-15);
  const auto rare = mixture(V{1., 1e-20}, V{1., 2e-20}, Counts{0, 1});
  s.require("small probabilities can carry information", rare.status == MixtureStatus::second_only);
}

void separation(Suite& s) {
  const auto N = fine({{element(7, 1, 15), element(8, 3, 16)}, -1});
  const auto O = fine({{element(7, 1, 14), element(8, 2, 16), element(8, 1, 17)}, -1});
  s.require("distinct substitutions coincide nominally", N.peaks.front().nominal == O.peaks.front().nominal);
  const double d = O.peaks.front().mass - N.peaks.front().mass;
  s.check("17O versus 15N mass split", d - .00718224248, 2e-14);
  const V edges{62.5, std::midpoint(N.peaks.front().mass, O.peaks.front().mass), 63.5};
  double last = 0;
  for (double resolution : {1000., 5000., 45000.}) {
    const auto a = observe(N, edges, {resolution}), b = observe(O, edges, {resolution});
    const auto separation = mixture(a.probabilities, b.probabilities, Counts{100, 100});
    s.require("higher resolution separates sources", separation.total_variation > last);
    last = separation.total_variation;
  }
  s.require("resolved line limit", last > .9999999);
  const auto one = observe(N, V{62.5, 63.5}, {45000}), two = observe(O, V{62.5, 63.5}, {45000});
  s.require("a coarse detector loses the same information",
            !mixture(one.probabilities, two.probabilities, Counts{200}).second);
}

void ratios(Suite& s) {
  const auto shifted = delta({.0051, .0001}, {.005, .0002}, .3);
  s.check("delta per mil", shifted.value - 20, 1e-12);
  s.check("correlated reference uncertainty", shifted.sd - std::sqrt(20 * 20 + 40.8 * 40.8 - 2 * .3 * 20 * 40.8), 1e-13);
  s.check("common scale cancellation", delta({.5, .01}, {.25, .005}, 1).sd, 1e-15);
  const auto abund = fractions(V{50., -10.}, V{.00038, .002});
  s.check("normalized atom fractions", std::accumulate(abund.begin(), abund.end(), 0.) - 1, 1e-15);
  s.check("three-isotope inversion", abund[1] / abund[0] - .00038 * 1.05, 1e-17);
  const auto g = enriched(8, 3, abund);
  const auto fine_pattern = fine({{g}}, {1});
  double base = 0, heavy = 0, both = 0;
  for (const auto& p : fine_pattern.peaks) {
    if (p.counts == std::vector{3, 0, 0}) base = p.probability;
    if (p.counts == std::vector{2, 0, 1}) heavy = p.probability;
    if (p.counts == std::vector{1, 1, 1}) both = p.probability;
  }
  s.check("stochastic single substitution", heavy / base - 3 * .002 * .99, 1e-16);
  s.check("stochastic mixed substitution", both / base - 6 * .002 * .99 * .00038 * 1.05, 1e-17);
  const auto oxygen = shared_reference({1000000, 1000}, {400, 20}, {2200, 45}, .0004, .002);
  s.check("common denominator first delta", oxygen.x.value, 1e-12);
  s.check("common denominator second delta", oxygen.y.value - 100, 1e-12);
  s.check("shared delta covariance", oxygen.x.sd * oxygen.y.sd * oxygen.correlation - 1.1, 1e-14);
  const auto linear = anomaly(oxygen, .52, Scale::linear);
  s.check("linear oxygen anomaly", linear.value + 52, 1e-12);
  const double var = 2501 + .52 * .52 * (22.5 * 22.5 + 1.21) - 2 * .52 * 1.1;
  s.check("propagated with covariance", linear.sd - std::sqrt(var), 1e-13);
  const auto log = anomaly(oxygen, .528, Scale::logarithmic);
  s.check("log anomaly", log.value + 528 * std::log(1.1), 1e-12);
  s.check("log standard error", log.sd - std::sqrt(2501 + std::pow(.528 / 1.1, 2) * (22.5 * 22.5 + 1.21) - 2 * .528),
          1e-13);
  const auto only_shared = shared_reference({1., .002}, {.25, 0}, {.2, 0}, .25, .2);
  s.check("shared-only common mode cancels", anomaly(only_shared, 1., Scale::linear).sd, 1e-14);
}

Rows uncertain() {
  return {{{-3, .4}, {2.1, .1}, .2}, {{-.8, .1}, {1.7, .2}, -.6},  {{.1, .5}, {.9, .25}},
          {{1, .3}, {.2, .15}, .3},  {{3.8, .2}, {-1.7, .3}, -.5}, {{4.5, .4}, {-1.2, .4}, .2}};
}

void calibration(Suite& s) {
  // Weighting y only gives the ordinary linear regression through these three standards.
  const Rows fixed{{{0, 0}, {1, .5}}, {{1, 0}, {2, .5}}, {{2, 0}, {4, .5}}};
  const auto line = calibrate(fixed);
  s.require("fixed x converges", line.converged);
  s.check("OLS slope", line.slope - 1.5, 1e-14);
  s.check("OLS intercept", line.intercept - 5. / 6, 1e-14);
  s.check("OLS variance of slope", line.variance_slope - .125, 1e-14);
  s.check("OLS covariance", line.covariance + .125, 1e-14);
  s.check("OLS chi-square", line.chi_square - 2. / 3, 1e-14);
  // Independent root of the profiled score via SciPy brentq on [-1.1,-.1].
  const auto rows = uncertain();
  const auto fit = calibrate(rows);
  s.require("correlated York convergence", fit.converged && fit.iterations > 1);
  s.check("heteroscedastic York slope", fit.slope + .6008844191110478, 1e-12);
  s.check("heteroscedastic York intercept", fit.intercept - .89860636951536, 1e-12);
  s.check("profile residual", fit.chi_square - 11.23711745243382, 1e-12);
  double q = 0;
  Rows swapped;
  for (std::size_t i = 0; i < rows.size(); ++i) {
    const auto r = rows[i];
    swapped.push_back({r.y, r.x, r.correlation});
    const double dx = (fit.adjusted_x[i] - r.x.value) / r.x.sd;
    const double dy = (fit.intercept + fit.slope * fit.adjusted_x[i] - r.y.value) / r.y.sd;
    q += (dx * dx + dy * dy - 2 * r.correlation * dx * dy) / (1 - r.correlation * r.correlation);
  }
  s.check("latent coordinates reconstruct Mahalanobis loss", q - fit.chi_square, 3e-13);
  const auto reverse = calibrate(swapped);
  s.check("exchange of instruments", fit.slope * reverse.slope - 1, 2e-12);
  s.check("inverse intercept", reverse.intercept + fit.intercept / fit.slope, 2e-12);
  const auto short_run = calibrate(rows, {1., 1e-13, 1});
  s.require("calibration budget", !short_run.converged && short_run.iterations == 1);
  rejects(s, "unconverged calibration cannot be inverted", [&] { inverse(short_run, {.2, .1}); });
  const Measurement y{1.5, .12};
  const auto limits = inverse(fit, y, 2.);
  s.require("resolved slope gives one bounded set",
            limits.size() == 1 && std::isfinite(limits[0].lower + limits[0].upper));
  for (double x : {limits.front().lower, limits.front().upper}) {
    const double v = y.sd * y.sd + fit.variance_intercept + 2 * x * fit.covariance + x * x * fit.variance_slope;
    s.check("Fieller endpoint", std::pow(y.value - fit.intercept - fit.slope * x, 2) / v - 4, 1e-12);
  }
  const Calibration weak{0, .1, .01, .25, 0, 1, 1, true, {}};
  const auto rays = inverse(weak, {2, .1}, 1.);
  s.require("uncertain slope gives disjoint intervals", rays.size() == 2 && std::isinf(rays.front().lower) &&
                                                            std::isinf(rays.back().upper) &&
                                                            rays.front().upper < rays.back().lower);
  const auto all = inverse(weak, {.01, .2}, 1.);
  s.require("weak standard gives whole real line",
            all.size() == 1 && std::isinf(all[0].lower) && std::isinf(all[0].upper));
  auto tangent = weak;
  tangent.slope = .5;
  const auto half = inverse(tangent, {1, .2}, 1.);
  s.require("exact threshold gives a ray", half.size() == 1 && std::isfinite(half[0].lower) && std::isinf(half[0].upper));
}

void invalid(Suite& s) {
  rejects(s, "empty spectrum", [] { mixture({}, {}, {}); });
  rejects(s, "negative response", [] { mixture(V{-1, 1}, V{1, 0}, Counts{0, 1}); });
  rejects(s, "unsupported count", [] { mixture(V{0, 1}, V{0, 2}, Counts{1, 0}); });
  rejects(s, "no detection", [] { mixture(V{0, 1}, V{1, 0}, Counts{0, 0}); });
  rejects(s, "zero throughput", [] { mixture(V{0, 0}, V{1, 0}, Counts{1, 0}); });
  rejects(s, "zero deviance", [] { mixture(V{0, 1}, V{1, 0}, Counts{1, 0}, 0); });
  rejects(s, "invalid reference", [] { delta({1, .2}, {0, .2}); });
  rejects(s, "negative isotope fraction", [] { fractions(V{-1000.1}, V{1}); });
  rejects(s, "ratio table size", [] { fractions(V{1., 2.}, V{.001}); });
  rejects(s, "zero common signal", [] { shared_reference({0, 0}, {1, 0}, {2, 0}, .02, .1); });
  rejects(s, "log anomaly needs finite ratio", [] { anomaly({{-1000, 1}, {2, 1}}, .52, Scale::logarithmic); });
  rejects(s, "invalid correlation", [] { anomaly({{2, 1}, {2, 1}, 1.2}, .52, Scale::linear); });
  rejects(s, "singular calibration noise", [] {
    auto r = uncertain();
    r.front().correlation = 1;
    calibrate(r);
  });
  rejects(s, "invalid precision", [] {
    auto r = uncertain();
    r.front().y.sd = bad;
    calibrate(r);
  });
  rejects<std::domain_error>(s, "missing leverage", [] { calibrate(Rows{{{1, .1}, {1, .2}}, {{1, .1}, {2, .2}}}); });
  rejects<std::domain_error>(s, "vertical fit masquerading as horizontal stationary point",
                             [] { calibrate(Rows{{{-1, 1}, {5, 1}}, {{0, 1}, {-10, 1}}, {{1, 1}, {5, 1}}}); });
  rejects(s, "invalid fitted covariance", [] { inverse({0, 1, 1, 1, 2, 0, 1, true, {}}, {2, .3}); });
}
} // namespace

int main() {
  Suite s;
  source(s);
  separation(s);
  ratios(s);
  calibration(s);
  invalid(s);
  return s.done();
}
