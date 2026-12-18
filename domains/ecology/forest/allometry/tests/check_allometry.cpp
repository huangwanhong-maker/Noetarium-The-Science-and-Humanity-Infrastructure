#include <ecology/forest/allometry/allometry.hpp>
#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>
#include "harvest.hpp"

#include <string>
#include <string_view>

namespace {
using namespace ecology::forest::allometry;
using calx::verification::Suite;
using enum Equation;

template <typename Exception = std::invalid_argument, typename F> void rejects(Suite& s, std::string_view label, F f) {
  bool raised = false;
  try {
    f();
  } catch (const Exception&) {
    raised = true;
  }
  s.require(label, raised);
}

void equations(Suite& s) {
  const Stem oak{2, 12, 2002, {28, 17, .63}};
  const ecology::forest::Power power{-2.3, 2.5, .79};
  const auto standard = predict(Model::from_power(power), oak);
  s.check("preserve explicit power-law adjustment", standard.mean / power.at(28) - 1, 1e-14);
  s.require("fixed equation has neither implicit scatter nor inferred range",
            standard.variance.total() == 0 && !standard.outside_range && !standard.known_site);

  // Chave et al. 2014 equation 4 in declared units, with no second bias correction.
  const double target = .0673 * std::pow(.63 * 28 * 28 * 17, .976);
  const Model constrained(volume, {std::log(.0673), .976});
  const Model free(separate, {std::log(.0673), 1.952, .976, .976});
  s.check("published height and density equation", predict(constrained, oak).mean - target, 2e-11);
  s.check("equal exponents with squared diameter", predict(free, oak).mean - target, 2e-11);
  s.check("separate wood exponent and missing unused height",
          predict(Model(diameter_wood, {0, 1, 2}), {0, 2, 1, {25, NAN, .8}}).mean - 16, 1e-14);
  s.check("omitted dimensions have no effect",
          predict(Model(diameter, {0, 1}), {0, 2, 1, {25}, {{1, 0, .8, .5}}}).mean - 25, 1e-14);
  const auto tiny = predict(Model(diameter, {0, 1}), {0, 1, 0, {10}, {{1, 1e-10}}});
  s.check("small measurement variance survives rounding", tiny.variance.total() / 1.e-18 - 1., 1.e-14);
  const Stem supplied{0, 1, 0, {12, 23, 1.08}, {{1, .03, .01, -.02}, {2, 0, .04, .03}}};
  const double v = .976 * .976 * (.05 * .05 + .07 * .07);
  auto ans = predict(constrained, supplied);
  s.check("one instrument can perturb several dimensions",
          ans.mean / predict(constrained, {0, 1, 0, supplied.size}).mean - std::exp(v / 2), 3e-15);
  s.check("independent keys add log variances", ans.variance.measurements / (ans.mean * ans.mean) - std::expm1(v), 3e-15);
}

void joint(Suite& s) {
  const Model model(diameter, {std::log(2.), 1}, {}, .09, .04);
  const std::array stems{Stem{9, 1, 2001, {25}, {{5, .1}}}, Stem{9, 1, 2003, {28}, {{5, .1}}},
                         Stem{9, 2, 2003, {18}, {{5, -.1}}}, Stem{10, 1, 2003, {16}, {{6, .1}}}};
  const std::array weights{Vector{1, 0, 0, 0}, Vector{0, 1, 0, 0},        Vector{0, 0, 1, 0},
                           Vector{0, 0, 0, 1}, Vector{-.004, .004, 0, 0}, Vector{0, .004, .004, .004}};
  const StockOptions settings{.5, .05, .8};
  const auto all = stock(model, stems, weights, settings);
  const double ratio = .01;
  auto recov = [&](int i, int j) { return all.covariance(i, j).total() / (all.mean[i] * all.mean[j]); };
  auto moment = [&](double log_cov) { return std::expm1(log_cov) + ratio * std::exp(log_cov); };
  s.check("retransformation of log mass", all.mean[0] - 25 * std::exp(.07), 1e-13);
  s.check("individual marginal", recov(0, 0) - moment(.14), 2e-15);
  s.check("two-year residual persistence", recov(0, 1) - moment(.05 + .09 * .64), 2e-15);
  s.check("opposing loadings on a common factor", recov(0, 2) - moment(.03), 2e-15);
  s.check("different sites share fraction only", recov(0, 3) - ratio, 2e-15);
  s.check("negative prediction covariance component",
          all.covariance(0, 2).measurements / (all.mean[0] * all.mean[2]) - std::expm1(-.01), 2e-15);
  s.check("time contrasts with plot expansion", all.mean[4] - .004 * 3 * std::exp(.07), 1e-15);
  auto var = [&](int i, int j) { return all.covariance(i, j).total(); };
  s.check("variance of change", var(4, 4) - .004 * .004 * (var(0, 0) + var(1, 1) - 2 * var(0, 1)), 1e-17);
  s.check("bilinear covariance of two arbitrary contrasts",
          var(5, 4) - .004 * .004 * (var(1, 1) + var(2, 1) + var(3, 1) - var(1, 0) - var(2, 0) - var(3, 0)), 1e-17);
  s.check("symmetry", var(5, 4) - var(4, 5), 0);
  s.check("stand retains individual variances", all.stems[2].variance.total() - var(2, 2), 0);

  auto later = stems[0];
  later.year = 2012;
  const auto same = std::array{stems[0], later};
  const auto w = std::array{Vector{-1, 1}};
  auto fixed = stock(model, same, w, {.48, .04, 1});
  s.check("identical visits cancel exactly", fixed.covariance(0, 0).total(), 0);
  auto fresh = stock(model, same, w, {.48, .04, 0});
  s.check("fresh tree scatter contributes twice", fresh.covariance(0, 0).residual - 2 * fresh.stems[0].variance.residual,
          1e-12);
  s.check("common site drops out of equal-dimension contrast", fresh.covariance(0, 0).site, 0);
  auto none = stock(model, same, std::array{Vector{0, 0}});
  s.require("zero-weight output is defined", none.mean[0] == 0 && none.covariance(0, 0).total() == 0);
}

void products(Suite& s) {
  // A scalar product normal gives a closed form independent of matrix code.
  Matrix variance(2);
  variance(0, 0) = .03;
  variance(1, 1) = .25;
  const Model fit(diameter, {.4, 1.2}, variance);
  const auto stem = Stem{0, 1, 0, {1}, {{0, .5}}};
  const auto result = predict(fit, stem);
  auto transform = [](double k) {
    const double den = 1 - k * k * .25 * .25;
    return std::exp(.4 * k + .5 * .03 * k * k + .5 * k * k * 1.44 * .25 / den) / std::sqrt(den);
  };
  s.check("Gaussian coefficient times Gaussian predictor", result.mean - transform(1), 1e-13);
  s.check("second moment", result.variance.total() + result.mean * result.mean - transform(2), 1e-13);
  rejects<std::domain_error>(s, "finite mean but infinite second moment",
                             [&] { predict(fit, {0, 1, 0, {1}, {{0, 1.2}}}); });
  rejects<std::domain_error>(s, "infinite first moment", [&] { predict(fit, {0, 1, 0, {1}, {{0, 2.3}}}); });

  variance(0, 0) = .01;
  variance(0, 1) = variance(1, 0) = -.002;
  variance(1, 1) = .002;
  const Model survey(diameter, {-.5, 1.7}, variance, .04, .01);
  const std::array pair{Stem{0, 1, 0, {12}, {{0, .03}, {1, .04}}}, Stem{0, 1, 2, {15}, {{0, .05}, {2, .04}}}};
  const auto estimate = stock(survey, pair, std::array{Vector{1, 0}, Vector{0, 1}}, {.47, .03, .8});
  calx::random::Stream rng(125, 3, 4, 6);
  constexpr int n = 200000;
  double ma = 0, mb = 0, aa = 0, ab = 0, bb = 0;
  for (int i = 0; i < n; ++i) {
    const double u = rng.normal(), v = rng.normal(), b0 = -.5 + .1 * u, b1 = 1.7 - .02 * u + .04 * v;
    const double site = .1 * rng.normal(), z = rng.normal();
    const double xa = std::log(12.) + .03 * z + .04 * rng.normal();
    const double xb = std::log(15.) + .05 * z + .04 * rng.normal();
    const double ea = .2 * rng.normal(), eb = .64 * ea + .2 * std::sqrt(1 - .64 * .64) * rng.normal();
    const double c = rng.bernoulli(.5) ? .44 : .50;
    const double a = c * std::exp(b0 + b1 * xa + site + ea);
    const double b = c * std::exp(b0 + b1 * xb + site + eb);
    ma += a;
    mb += b;
    aa += a * a;
    ab += a * b;
    bb += b * b;
  }
  ma /= n;
  mb /= n;
  s.check("simulation first mean", ma / estimate.mean[0] - 1, .004);
  s.check("simulation second mean", mb / estimate.mean[1] - 1, .004);
  s.check("simulation first variance", (aa / n - ma * ma) / estimate.covariance(0, 0).total() - 1, .025);
  s.check("simulation second variance", (bb / n - mb * mb) / estimate.covariance(1, 1).total() - 1, .025);
  s.check("simulation joint covariance", (ab / n - ma * mb) / estimate.covariance(0, 1).total() - 1, .025);
  const auto& c = estimate.covariance(0, 1);
  s.require("positive shared channels",
            c.coefficients > 0 && c.measurements > 0 && c.site > 0 && c.residual > 0 && c.fraction > 0);
}

std::vector<Harvest> example(bool noise = true) {
  std::vector<Harvest> data;
  for (Id g = 0; g < 5; ++g)
    for (int j = 0; j < 4; ++j) {
      const double x = 3 + .5 * (j - 1.5);
      const double error = noise ? (j == 0 || j == 3 ? .1 : -.1) : 0;
      data.push_back({g, {std::exp(x), 20, .5}, std::exp(-1 + 2 * x + .2 * (double(g) - 2) + error)});
    }
  return data;
}

void calibration(Suite& s) {
  const auto rows = example();
  const Model fit = Model::fit(diameter, rows);
  s.require("five fitted sites", fit.sites() == 5 && fit.known(4) && !fit.known(5));
  s.check("balanced REML intercept", fit.coefficients()[0] + 1, 1e-9);
  s.check("balanced REML slope", fit.coefficients()[1] - 2, 1e-10);
  // Balanced orthogonal contrasts separate the classical ANOVA estimates.
  const double tree = .2 / (5 * 3 - 1), site = .4 / 4 - tree / 4;
  s.check("within-site residual mean square", fit.tree_variance() - tree, 1e-7);
  s.check("between-site mean square", fit.site_variance() - site, 2e-6);
  const auto& cov = fit.covariance();
  const double slope = tree / (5 * 1.25);
  s.check("slope variance", cov(1, 1) - slope, 1e-8);
  s.check("intercept variance", cov(0, 0) - (.1 / 5 + 9 * slope), 1e-6);
  s.check("covariance restored after pivoting", cov(0, 1) + 3 * slope, 1e-7);

  const double gain = 4 * site / (tree + 4 * site);
  const Tree avg{std::exp(3.)};
  const auto observed = fit.linear(0, avg);
  s.check("BLUP shrinkage in intercept", observed.design[0] - 1 + gain, 1e-6);
  s.check("BLUP shift from site mean", observed.offset - gain * 4.6, 1e-6);
  s.check("conditional site variance", observed.site_variance - site * (1 - gain), 1e-7);
  const auto local = predict(fit, {0, 445, 0, avg});
  const double local_var = .02 * (1 - gain) * (1 - gain) + site * (1 - gain) + tree;
  s.check("conditional lognormal mean", std::log(local.mean) - 5 + .4 * gain - .5 * local_var, 1e-6);
  s.check("conditional site and fixed effects dependence",
          local.variance.total() / (local.mean * local.mean) - std::expm1(local_var), 1e-6);
  const auto independent = predict(fit, {8, 445, 0, avg});
  s.check("fresh site retains between-site scatter", std::log(independent.mean) - 5 - .5 * (.02 + site + tree), 2e-6);
  s.require("known-site prediction metadata", local.known_site && !independent.known_site &&
                                                  local.outside_range == false && independent.outside_range == false);
  s.require("only used variables count for extrapolation",
            fit.linear(0, {20, .5, 2}).outside_range == false && fit.linear(0, {99}).outside_range == true);
  auto permuted = rows;
  std::reverse(permuted.begin(), permuted.end());
  const auto reordered = Model::fit(diameter, permuted);
  s.check("order-invariant local forecast", predict(reordered, {0, 445, 0, avg}).mean / local.mean - 1, 1e-6);

  auto same = rows;
  for (std::size_t i = 0; i < same.size(); ++i)
    same[i].dry_kg = rows[i % 4].dry_kg;
  const auto boundary = Model::fit(diameter, same);
  s.check("no simulated between-site signal", boundary.site_variance(), 1e-8);

  const auto loo = validate(diameter, rows);
  s.require("hold out once per site", loo.sites.size() == 5 && loo.trees == 20 && loo.outside == 0);
  s.require("score all three levels",
            loo.tree_rmse > 0 && loo.median_absolute_site_fraction > 0 && std::isfinite(loo.relative_total_error));
  std::vector<Harvest> left(rows.begin() + 4, rows.end()), test(rows.begin(), rows.begin() + 4);
  const auto separate_fit = evaluate(Model::fit(diameter, left), test);
  s.check("LOO perfectly excludes held labels", loo.sites[0].predicted - separate_fit.sites[0].predicted, 1e-10);
  const auto blocked = validate(diameter, rows, {{0, 0}, {1, 0}, {2, 1}, {3, 1}, {4, 1}});
  s.require("spatial folds hold several sites",
            blocked.sites.size() == 5 && blocked.trees == 20 && std::abs(blocked.tree_rmse - loo.tree_rmse) > 1);
  rejects(s, "no missing fold assignments", [&] { validate(diameter, rows, {{0, 0}, {1, 0}, {2, 1}}); });
  rejects(s, "no transfer to a calibration site", [&] { evaluate(fit, rows); });
  rejects(s, "require multiple folds", [] { validate(diameter, {}); });
  rejects(s, "no replication", [] {
    auto data = example();
    for (std::size_t i = 0; i < data.size(); ++i)
      data[i].site = i;
    Model::fit(diameter, data);
  });
  rejects(s, "no between-site residual contrasts", [] {
    auto data = example();
    for (auto& row : data) {
      row.site %= 2;
      row.size.dbh_cm = row.site + 2;
    }
    Model::fit(diameter, data);
  });
  rejects(s, "no within-site residual contrasts", [] {
    auto data = example();
    data.resize(5);
    data[0].site = 2;
    data[1].site = 3;
    Model::fit(diameter, data);
  });
  rejects(s, "no positive within-site variance", [] { Model::fit(diameter, example(false)); });
  rejects(s, "collinear design", [&] { Model::fit(separate, rows); });
  rejects(s, "empty training", [] { Model::fit(diameter, {}); });
  rejects(s, "negative response", [&] {
    auto data = rows;
    data[0].dry_kg = -1;
    Model::fit(diameter, data);
  });
}

void intervals(Suite& s) {
  const Model constant(diameter, {-.5 * std::log(2.), 0}, {}, std::log(2.));
  std::vector<Harvest> trials;
  for (Id id = 0; id < 10; ++id)
    trials.push_back({id, {1}, 1 + .1 * (id + 1)});
  auto score = evaluate(constant, trials);
  s.check("relative error of pooled totals", score.relative_total_error + 5.5 / 15.5, 1e-14);
  s.check("median site fraction", score.median_absolute_site_fraction - .5 * (.5 / 1.5 + .6 / 1.6), 1e-14);
  s.check("tree RMSE", score.tree_rmse - std::sqrt(3.85 / 10), 1e-14);
  s.check("studentization", score.sites[6].score() - .7, 1e-14);
  const SiteBands bands(constant, trials, .80);
  s.check("ceil of eleven times 0.8 selects ninth", bands.factor() - .9, 1e-14);
  const auto one = bands.interval(100, std::array{Tree{1}});
  s.check("lower limit", one.low - .1, 1e-14);
  s.check("upper limit", one.high - 1.9, 1e-14);
  s.require("inclusive limits", one.covers(one.high) && one.covers(one.low) && !one.covers(2));
  auto two = bands.interval(100, std::array{Tree{1}, Tree{2}});
  s.check("fresh-site interval uses site-total SD", two.high - 2 - .9 * std::sqrt(2.), 1e-14);
  const auto unbounded = SiteBands(constant, trials, .95).interval(100, std::array{Tree{1}});
  s.require("insufficient exchangeable groups", unbounded.low == 0 && std::isinf(unbounded.high));
  trials[0].dry_kg = 5;
  const auto wide = SiteBands(constant, trials, .90).interval(100, std::array{Tree{1}});
  s.require("interval respects nonnegative mass", wide.low == 0 && std::isfinite(wide.high));
  rejects(s, "no label reuse during testing", [&] { bands.interval(1, std::array{Tree{1}}); });
  rejects(s, "empty targets", [&] { bands.interval(100, {}); });
  rejects(s, "invalid coverage", [&] { SiteBands bad(constant, trials, 1); });
  rejects<std::domain_error>(s, "deterministic equation has no score",
                             [&] { SiteBands bad(Model(diameter, {1, 0}), trials); });
  rejects(s, "empty independent test", [&] { evaluate(constant, {}); });
  rejects(s, "nonpositive independent response", [&] {
    trials[0].dry_kg = 0;
    evaluate(constant, trials);
  });
}

void alternatives(Suite& s) {
  // Two equations give (1,3) or (2,2) kg in expectation. Their contrast
  // changes but their sum has no between-equation uncertainty.
  const std::array models{Candidate{3, Model(diameter, {0, 1})},
                          Candidate{1, Model(diameter, {.5 * std::log(2.), 0}, {}, std::log(2.))}};
  const std::array visits{Stem{9, 1, 2001, {1}}, Stem{9, 1, 2002, {3}}};
  const std::array weights{Vector{1, 0}, Vector{0, 1}, Vector{-1, 1}, Vector{1, 1}};
  const auto report = mixture(models, visits, weights);
  s.check("mixture weighted mean", report.mean[2] - 1.5, 1e-14);
  s.check("within-model covariance", report.within(2, 2) - 2., 1e-14);
  s.check("opposite deviations from model average", report.between(0, 1) + .1875, 1e-14);
  s.check("common equation draw across dates", report.between(2, 2) - .75, 1e-14);
  s.check("sum insensitive to equation", report.between(3, 3), 1e-26);
  s.check("law of total covariance", report.covariance(2, 2) - 2.75, 1e-14);
  rejects(s, "empty equation set", [&] { mixture({}, visits, weights); });
  rejects(s, "invalid equation weight", [&] {
    auto m = models;
    m[1].weight = -1;
    mixture(m, visits, weights);
  });
  rejects<std::out_of_range>(s, "invalid mixture index", [&] { report.covariance(2, 4); });
}

void invalid(Suite& s) {
  const Model model(volume, {-2, .9});
  const Stem a{1, 3, 1999, {8, 12, .48}};
  const auto targets = std::array{a};
  const auto weights = std::array{Vector{1}};
  rejects(s, "missing height", [&] { model.linear(0, {5, NAN, .7}); });
  rejects(s, "missing density", [&] { model.linear(0, {5, 1}); });
  rejects(s, "zero diameter", [&] { model.linear(0, {0, 3, .5}); });
  rejects(s, "invalid power adjustment", [] { Model::from_power({1, 1, 0}); });
  rejects(s, "wrong coefficient size", [] { Model bad(separate, {1, 2}); });
  rejects(s, "nonfinite coefficient", [] { Model bad(volume, {1, NAN}); });
  rejects(s, "negative residual variance", [] { Model bad(volume, {1, 2}, {}, -1); });
  rejects(s, "negative site variance", [] { Model bad(volume, {1, 2}, {}, 0, -.1); });
  rejects(s, "wrong covariance order", [] { Model bad(volume, {1, 2}, Matrix(3)); });
  rejects(s, "malformed empty covariance", [] {
    Matrix c;
    c.a.push_back(1);
    Model bad(volume, {1, 2}, c);
  });
  rejects(s, "asymmetric covariance", [] {
    auto c = Matrix::identity(2);
    c(1, 0) = .1;
    Model bad(volume, {1, 2}, c);
  });
  rejects(s, "indefinite covariance", [] {
    auto c = Matrix::identity(2);
    c(1, 1) = -1;
    Model bad(volume, {1, 2}, c);
  });
  rejects(s, "invalid carbon fraction", [&] { predict(model, a, {1.1}); });
  rejects(s, "impossible carbon variance", [&] { predict(model, a, {.99, .2}); });
  rejects(s, "invalid correlation", [&] { predict(model, a, {1, 0, -.1}); });
  rejects(s, "duplicate key", [&] { predict(model, {0, 0, 0, a.size, {{1, .1}, {1, .15}}}); });
  rejects(s, "unknown date", [&] { predict(model, {0, 0, NAN, a.size}); });
  rejects(s, "nonfinite uncertainty", [&] { predict(model, {0, 0, 0, a.size, {{1, 0, INFINITY}}}); });
  rejects(s, "empty sample", [&] { stock(model, {}, weights); });
  rejects(s, "empty outputs", [&] { stock(model, targets, {}); });
  rejects(s, "missing expansion", [&] { stock(model, targets, std::array{Vector{}}); });
  rejects(s, "invalid expansion", [&] { stock(model, targets, std::array{Vector{NAN}}); });
  rejects(s, "duplicate tag visit", [&] { stock(model, std::array{a, a}, std::array{Vector{1, 1}}); });
  rejects<std::overflow_error>(s, "overflowing mean", [&] { predict(Model(volume, {800, 0}), a); });
  rejects<std::overflow_error>(s, "overflowing variance", [&] { predict(Model(volume, {400, 0}, {}, .1), a); });
  rejects<std::out_of_range>(s, "invalid output index", [&] { stock(model, targets, weights).covariance(0, 1); });
}
} // namespace

int main(int argc, char** argv) {
  if (argc == 2 && std::string_view(argv[1]) == "--harvest") return harvest_example::run();
  if (argc != 1) return 2;
  calx::verification::Suite s;
  equations(s);
  joint(s);
  products(s);
  calibration(s);
  intervals(s);
  alternatives(s);
  invalid(s);
  return s.done();
}
