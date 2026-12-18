#include <geography/disaggregation/disaggregation.hpp>
#include <calx/verification/check.hpp>
#include "melbourne.hpp"

#include <array>
#include <cmath>
#include <numeric>
#include <string_view>

namespace {
using namespace geography::disaggregation;
using calx::verification::Suite;

template <class F> bool rejects(F attempt) {
  try {
    attempt();
  } catch (const std::logic_error&) {
    return true;
  }
  return false;
}

void laws(Suite& s) {
  s.check("negative binomial with shape two", std::exp(log_count_probability(3, 2, 1)) - .125, 1e-14);
  s.check("near Poisson limit", log_count_probability(4, 1.8, 1.e12) - (4 * std::log(1.8) - 1.8 - std::log(24)), 1e-10);
  s.check("deterministic zero", log_count_probability(0, 0, 1), 1e-15);
  s.require("structural zero", log_count_probability(1, 0, 1) == -std::numeric_limits<double>::infinity());
  double sum = 0, mean = 0, moment = 0;
  for (Count n = 0; n < 400; ++n) {
    const auto p = std::exp(log_count_probability(n, 7.5, .4));
    sum += p;
    mean += n * p;
    moment += n * n * p;
  }
  s.check("count mass normalizes", sum - 1, 1e-12);
  s.check("count mean", mean - 7.5, 1e-11);
  s.check("count overdispersion", moment - mean * mean - 7.5 * 3.5, 1e-10);

  const Parameters shared{{1}, 1};
  // Conditional on n=4, two gamma shapes 2 and 3 give the exact
  // beta-binomial probabilities 15,20,18,12,5 divided by 70.
  std::array<double, 5> exact{15, 20, 18, 12, 5};
  double error = 0;
  for (Count n = 0; n <= 4; ++n) {
    Record row{{{5}, 4}, {{{2}, n}, {{3}, 4 - n}, {{0}, 0}}};
    const double logp = log_split_probability(row, shared);
    error = std::max(error, std::abs(std::exp(logp) - exact[n] / 70));
    // With one precision the joint law agrees with independent child counts.
    const double direct = log_count_probability(n, 2, 1) + log_count_probability(4 - n, 3, 1);
    error = std::max(error, std::abs(log_probability(row, shared) - direct));
    double marginal = 0;
    for (Count a = 0; a <= n; ++a) {
      Record fine{{{5}, 4}, {{{.6}, a}, {{1.4}, n - a}, {{3}, 4 - n}}};
      marginal += std::exp(log_split_probability(fine, shared));
    }
    error = std::max(error, std::abs(marginal - exact[n] / 70));
  }
  s.check("exact split, independent counts and refinement", error, 1e-12);
  const Record observed{{{5}, 4}, {{{2}, 0}, {{3}, 4}}};
  const Parameters changed{{1}, 1, .05};
  s.require("separate precision changes allocation",
            log_split_probability(observed, changed) > log_split_probability(observed, shared));
  s.check("source unaffected", log_probability({observed.source}, changed) - log_probability({observed.source}, shared),
          1e-15);
}

void controlled(Suite& s) {
  std::vector<Source> source{{{2, 2}, 12}, {{3, 1}, 9}, {{0, 0}, 0}};
  std::vector<Part> parts{{0, 0, {1, 0}}, {1, 2, {3, 0}}, {0, 1, {.25, .9}},
                          {2, 3, {0, 0}}, {1, 1, {0, 1}}, {0, 1, {.75, 1.1}}};
  const Plan plan(source, 4, parts);
  const Ensemble e(Parameters{{2, 1}, .5});
  const auto map = plan.predict(e);
  s.require("repeated fragments pooled", plan.parts().size() == 5);
  s.check("benchmark mean", map.mean[0] - 4, 1e-14);
  s.check("cross-boundary target", map.mean[1] - 8 - 9. / 7, 1e-14);
  s.check("all sources conserved", std::accumulate(map.mean.begin(), map.mean.end(), 0.) - 21, 1e-14);
  s.check("conditional variance", map.variance(0) - 10, 1e-13);
  s.require("structural zero map", map.mean[3] == 0 && map.variance(3) == 0);
  s.require("fixed intensity", map.parameters[0] == 0);
  const std::array contrasts{Vector{1, 0, 0, 0}, Vector{0, 1, 0, 0}, Vector{0, 0, 1, 0}, Vector{1, 1, 1, 1},
                             Vector{.5, -.5, 0, 0}};
  const auto joint = plan.project(e, contrasts);
  s.check("joint marginal agrees", joint.covariance(1, 1) - map.variance(1), 1e-13);
  s.check("competition between targets", joint.covariance(0, 1) + 10, 1e-13);
  s.check("independent disjoint sources", joint.covariance(0, 2), 1e-14);
  s.check("conservation removes sum variance", joint.covariance(3, 3), 1e-25);
  s.check("weighted difference", joint.covariance(4, 4) - .25 * (map.variance(1) + 30), 1e-12);
  s.check("joint symmetry", joint.covariance(4, 2) - joint.covariance(2, 4), 1e-12);

  calx::random::Stream rng(319, 1, 2, 3);
  bool exact = true;
  for (unsigned i = 0; i < 1000; ++i) {
    auto a = plan.draw(e, rng);
    std::vector<Count> by_source(3), by_target(4);
    for (std::size_t j = 0; j < a.intersection.size(); ++j) {
      const auto& piece = plan.parts()[j];
      by_source[piece.source] += a.intersection[j];
      by_target[piece.target] += a.intersection[j];
    }
    exact = exact && a.source == std::vector<Count>{12, 9, 0} && a.source == by_source && a.target == by_target;
  }
  s.require("every integer allocation closes", exact);
  auto bands = plan.intervals(e, 400, 42);
  s.require("interval reproducibility", bands.low == plan.intervals(e, 400, 42).low);
  s.require("marginal intervals", bands.high[3] == 0 && bands.low[0] < 4 && bands.high[0] > 4);
  const Ensemble sparse(Parameters{{2, 1}, 1, 1.e-25});
  auto spike = plan.draw(sparse, rng);
  s.require("small-shape Dirichlet avoids simultaneous underflow", spike.target[0] == 0 || spike.target[0] == 12);
}

void uncertain(Suite& s) {
  const Plan plan({{{1, 1}, 20}}, 2, {{0, 0, {1, 0}}, {0, 1, {0, 1}}});
  const Parameters a{{3, 1}, 1}, b{{1, 3}, 1};
  const Ensemble posterior(std::vector<Draw>{{a, 1}, {b, 3}});
  const auto map = plan.predict(posterior);
  s.check("mixture expectation", map.mean[0] - 7.5, 1.e-12);
  s.check("mixture process term", map.process[0] - 18, 1.e-12);
  s.check("mixture parameter term", map.parameters[0] - 18.75, 1.e-12);
  const auto joint = plan.project(posterior, std::array{Vector{1, 0}, Vector{0, 1}});
  s.check("posterior competition", joint.covariance(0, 1) + 36.75, 1.e-12);
  const auto update = condition(posterior, std::array{Record{{{1, 0}, 0}}});
  // P(N=0 | a)=1/8, P(N=0 | b)=1/2.
  s.check("predictive mass", std::exp(update.log_predictive) - .40625, 1.e-12);
  s.check("posterior reweighting", update.posterior.draws()[0].weight - 1. / 13, 1.e-12);
  s.check("importance weight concentration", update.posterior.weight_ess() - 169. / 145, 1.e-12);
  const auto second = condition(update.posterior, std::array{Record{{{0, 1}, 0}}});
  s.check("sequential update", second.posterior.draws()[0].weight - .25, 1.e-12);

  // Learning one rate from repeated areas couples their predictions.
  const Plan shared({{{1, 0}}, {{2, 0}}}, 2, {{0, 0, {1, 0}}, {1, 1, {2, 0}}});
  auto coupled = shared.project(posterior, std::array{Vector{1, 0}, Vector{0, 1}});
  s.check("common parameter draw", coupled.parameters(0, 1) - 1.5, 1.e-12);
  s.check("independent process terms", coupled.process(0, 1), 1.e-12);
}

void raster(Suite& s) {
  using geography::overlay::Grid;
  const Grid coarse(2, 1, {0, 0}, {3, 0}, {0, 1}, "equal-area");
  const Grid fine(3, 1, {0, 0}, {2, 0}, {0, 1}, "equal-area");
  const geography::overlay::Plan overlay(coarse, fine);
  const std::array<std::optional<Count>, 2> totals{12, 6};
  const std::array features{Vector{2}, Vector{4}, Vector{6}};
  const auto raster = from_overlay(overlay, totals, features);
  s.require("complete target support", raster.fraction == Vector{1, 1, 1});
  s.require("source calibration rows", raster.observations.size() == 2 &&
                                           raster.observations[0].source.exposure == Vector{4} &&
                                           raster.observations[1].source.exposure == Vector{8});
  const auto mapped = raster.plan.predict(Ensemble(Parameters{{1}, 3}));
  s.check("partial source overlap", mapped.mean[1] - 7.5, 1e-14);
  const std::array<double, 2> population{12, 6};
  const auto ordinary = overlay.counts({population}, std::array<double, 3>{2, 4, 6});
  for (std::size_t t = 0; t < 3; ++t)
    s.check("single class agrees with deterministic overlay", mapped.mean[t] - ordinary.cells[t].count.to_double(), 1e-14);

  const Grid wider(4, 1, {-4, 0}, {3, 0}, {0, 1}, "equal-area");
  const std::array support{Vector{1}, Vector{1}, Vector{1}, Vector{1}};
  auto clipped = from_overlay(geography::overlay::Plan(coarse, wider), totals, support);
  s.require("skip exterior pixels", clipped.cell == std::vector<std::size_t>{1, 2, 3});
  s.check("target coverage fraction", clipped.fraction[2] - 1. / 3, 1e-15);
  const Grid cropped(1, 1, {0, 0}, {4, 0}, {0, 1}, "equal-area");
  s.require("no silent source normalization",
            rejects([&] { from_overlay(geography::overlay::Plan(coarse, cropped), totals, std::array{Vector{1}}); }));
  s.require("incomplete ancillary grid", rejects([&] { from_overlay(overlay, totals, support); }));
}

void random_total(Suite& s) {
  const Plan plan({{{5}}}, 2, {{0, 0, {2}}, {0, 1, {3}}});
  const auto identity = std::array{Vector{1, 0}, Vector{0, 1}, Vector{1, 1}};
  auto shared = plan.project(Ensemble(Parameters{{1}, .5}), identity);
  s.check("shared precision independent children", shared.covariance(0, 1), 1.e-13);
  s.check("marginal negative binomial", shared.covariance(0, 0) - 6, 1.e-13);
  const Ensemble nested(Parameters{{1}, .5, 3});
  const auto joint = plan.project(nested, identity);
  // Var[Y]=15. E[Y(Y+15)]/16=(25+15+75)/16.
  s.check("random total shared fluctuation", joint.covariance(0, 1) - .4 * .6 * (15 - 115. / 16), 1.e-12);
  s.check("reaggregation", joint.covariance(2, 2) - 15, 1.e-12);
  s.check("individual marginal", joint.covariance(0, 0) - plan.predict(nested).variance(0), 1.e-12);
  calx::random::Stream rng(208, 0, 0, 5);
  constexpr int n = 45000;
  double mx = 0, my = 0, xx = 0, xy = 0;
  bool exact = true;
  for (int i = 0; i < n; ++i) {
    const auto a = plan.draw(nested, rng);
    const double x = a.target[0], y = a.target[1];
    mx += x;
    my += y;
    xx += x * x;
    xy += x * y;
    exact = exact && a.target[0] + a.target[1] == a.source[0];
  }
  s.require("unknown source conserved after sampling", exact);
  s.check("gamma-Poisson simulation mean", mx / n - 2, .05);
  s.check("gamma-Poisson simulation variance", xx / n - (mx / n) * (mx / n) - joint.covariance(0, 0), .18);
  s.check("nested simulation covariance", xy / n - (mx / n) * (my / n) - joint.covariance(0, 1), .16);
}

void fit(Suite& s) {
  const Calibration model({{{{2}, 5}}, {{{5}, 14}}, {{{3}, 2}}, {{{1.5}, 4}}}, Prior{{{2, .7}}, {1, .9}});
  auto scale = model.local_scale();
  const Vector log{.7, -1.8};
  const auto roundtrip = scale.to_log(scale.to_scaled(log));
  s.check("proposal coordinates invert", roundtrip[0] - log[0], 1.e-12);
  s.check("joint conditioning transform", roundtrip[1] - log[1], 1.e-12);
  s.require("mode improves prior median", model.log_density(scale.mode) > model.log_density(model.log_medians()));
  tyche::bayes::McmcOptions options;
  options.seed = 9857;
  options.chains = 4;
  options.warmup = 1000;
  options.draws = 4000;
  const auto chains = model.sample(options);
  // Independent 240x240 Gauss-Hermite integration of SciPy's nbinom
  // likelihood under the two independent normal log priors.
  s.check("quadrature log rate", chains.mean[0] - .7564956854997985, .025);
  s.check("quadrature log precision", chains.mean[1] - .16039191704448347, .07);
  s.check("quadrature rate spread", chains.sd[0] - .26635927541206705, .017);
  s.check("quadrature precision spread", chains.sd[1] - .8043570410847938, .05);
  s.require("diagnostic mixing", *std::max_element(chains.rhat.begin(), chains.rhat.end()) < 1.03 &&
                                     *std::min_element(chains.ess.begin(), chains.ess.end()) > 600);
  auto states = model.states(chains);
  const auto future = Plan({{{1}}}, 1, {{0, 0, {1}}}).predict(states);
  s.check("posterior mean rate", future.mean[0] - 2.206138391873303, .05);
  s.check("uncertainty in mean rate", std::sqrt(future.parameters[0]) - .5818433967791349, .04);
  s.check("all posterior weights equal", states.weight_ess() / 16000 - 1, 1.e-10);
  options.draws = 24;
  options.warmup = 80;
  options.init.assign(options.chains, model.log_medians());
  s.require("explicit unscaled initialization", model.sample(options, false).draws[0].size() == 24);
  s.require("explicit scaled initialization", model.sample(options).draws[0].size() == 24);
  s.require("reject invalid stride", rejects([&] { model.states(chains, 0); }));

  // An unseen third class remains at its prior. Fine calibration splits
  // can resolve a direction lost on aggregation.
  const Record source{{{1, 1, 0}, 3}, {{{0, 1, 0}, 1}, {{1, 0, 0}, 2}}};
  const Prior prior{{{2, .5}, {2, .5}, {2, .5}}, {1, .7}, LogNormal{2, .4}};
  const Calibration pilot({source}, prior);
  const auto& d = pilot.support();
  s.require("rank change with support", d.source_rank == 1 && d.finest_rank == 2 && d.informative_splits == 1 &&
                                            d.unseen == std::vector<std::size_t>{2});
  const auto p = pilot.decode(pilot.log_medians());
  s.check("aggregate and split likelihood", pilot.log_density(pilot.log_medians()) - log_probability(source, p), 1.e-13);
  auto shifted = pilot.log_medians();
  shifted[2] += .5;
  s.check("unseen class prior only", pilot.log_density(shifted) - pilot.log_density(pilot.log_medians()) + .5, 1.e-12);
  s.require("invalid range in trial", !std::isfinite(model.log_density(Vector{1000, 0})));
}

void malformed(Suite& s) {
  const double bad = std::numeric_limits<double>::quiet_NaN();
  const Ensemble e(Parameters{{1}, 1});
  const Plan plan({{{1}, 5}}, 1, {{0, 0, {1}}});
  s.require("positive control with no exposure", rejects([] { Plan({{{0}, 1}}, 1, {{0, 0, {0}}}); }));
  s.require("source exposure ledger", rejects([] { Plan({{{1}, 1}}, 1, {{0, 0, {.98}}}); }));
  s.require("excess repeated parts", rejects([] { Plan({{{1}, 1}}, 1, {{0, 0, {1}}, {0, 0, {.5}}}); }));
  s.require("bad source index", rejects([] { Plan({{{1}, 0}}, 1, {{1, 0, {1}}}); }));
  s.require("bad target index", rejects([] { Plan({{{1}, 0}}, 1, {{0, 1, {1}}}); }));
  s.require("target missing", rejects([] { Plan({{{1}, 0}}, 2, {{0, 0, {1}}}); }));
  s.require("source missing", rejects([] { Plan({{{1}, 0}, {{0}, 0}}, 1, {{0, 0, {1}}}); }));
  s.require("negative exposure", rejects([] { Plan({{{1}, 0}}, 1, {{0, 0, {-1}}}); }));
  s.require("invalid control", rejects([] { Plan({{{1}, -1}}, 1, {{0, 0, {1}}}); }));
  s.require("no NaN exposures", rejects([&] { Plan({{{1}, 0}}, 1, {{0, 0, {bad}}}); }));
  s.require("empty ensemble", rejects([] { Ensemble(std::vector<Draw>{}); }));
  s.require("zero ensemble weight", rejects([] { Ensemble(std::vector<Draw>{{{{1}, 1}, 0}}); }));
  s.require("invalid precision", rejects([] { Ensemble(Parameters{{1}, 1, 0}); }));
  s.require("zero rate", rejects([] { Ensemble(Parameters{{0}, 1}); }));
  s.require("wrong classes", rejects([&] { plan.predict(Ensemble(Parameters{{1, 1}, 1})); }));
  s.require("invalid projection", rejects([&] { plan.project(e, std::array{Vector{1, 2}}); }));
  s.require("invalid probability", rejects([&] { e.quantile(1); }));
  s.require("invalid interval", rejects([&] { plan.intervals(e, 3, 2, 1.1); }));
  s.require("interval memory budget", rejects([&] { plan.intervals(e, 8, 2, .95, 4); }));
  s.require("split without counts", rejects([] { log_split_probability({{{1}, 3}}, Parameters{{1}, 1}); }));
  s.require("nonconserving observed counts", rejects([] { log_probability({{{1}, 4}, {{{1}, 3}}}, Parameters{{1}, 1}); }));
  s.require("nonconserving observed exposures",
            rejects([] { log_probability({{{1}, 4}, {{{2}, 4}}}, Parameters{{1}, 1}); }));
  s.require("invalid count precision", rejects([] { log_count_probability(2, 2, -1); }));
  s.require("empty update", rejects([&] { condition(e, {}); }));
  s.require("invalid prior", rejects([] { Calibration({{{{1}, 1}}}, Prior{{{1, 0}}, {1, 1}}); }));
}
} // namespace

int main(int argc, char** argv) {
  if (argc == 2 && std::string_view(argv[1]) == "--melbourne") return melbourne::run();
  if (argc != 1) return 2;
  Suite s;
  laws(s);
  controlled(s);
  uncertain(s);
  raster(s);
  random_total(s);
  fit(s);
  malformed(s);
  return s.done();
}
