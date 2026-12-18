#include <astronomy/variability/periodogram.hpp>
#include <calx/verification/check.hpp>
#include <array>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {
using namespace astronomy::variability;
using calx::verification::Suite;
constexpr double pi = std::numbers::pi;
constexpr double nan_value = std::numeric_limits<double>::quiet_NaN();
constexpr double infinity = std::numeric_limits<double>::infinity();

template <class Error = std::invalid_argument, class F> bool rejects(F f) {
  try {
    f();
  } catch (const Error&) {
    return true;
  }
  return false;
}

struct Fixture {
  std::vector<Observation> data;
  Model model;
  std::vector<std::size_t> groups;
  Fixture() {
    model.harmonics = 2;
    model.deviation_sigma = .075;
    model.slopes = true;
    model.noise = {.03, .87, .02, {.007, .010, .015}};
    model.regressors.resize(1);
    for (std::size_t i = 0; i < 60; ++i) {
      const auto visit = i / 2, j = i % 2, band = (visit + j) % 3;
      const double t = visit * .617 + .193 * std::sin(.53 * visit) + .014 * j + (visit % 3) * .004;
      const double r = .2 * (visit % 7) - .003 * i;
      const double phase = 2 * pi * .803 * t;
      const double y = 10 + .25 * band + .015 * t + .17 * std::cos(phase - .4 * band) +
                       .07 * std::sin(2 * phase + .2 * band) - .12 * r + .013 * std::sin(.2 * i + .06);
      data.push_back(
          {t, y, .013 + .004 * ((visit + j) % 4), band, .02 + .013 * (i % 10), static_cast<std::int64_t>(visit)});
      model.regressors[0].push_back(r);
      groups.push_back(visit);
    }
  }
};

void external(Suite& s) {
  // Independent dense Cholesky, explicit deletion refits and Astropy 7.0.0
  // in fixtures/reference.py. The dense comparison has no state-space code.
  Fixture fixture;
  const Series gls(fixture.data, fixture.model);
  s.check("NumPy dense log determinant", gls.covariance().log_determinant() + 404.5076905896276, 2.e-11);
  Vector values;
  for (const auto& x : fixture.data)
    values.push_back(x.value);
  double sq = 0;
  for (double v : gls.covariance().whiten(values))
    sq += v * v;
  s.check("SciPy triangular whitening", sq / 1027302.9390433865 - 1, 1.e-13);
  s.check("dense null chi-square", gls.null_chi2() - 631.637692926208, 2.e-10);
  const auto fit = gls.fit(.803);
  s.check("NumPy SVD penalized objective", fit.chi2 + fit.penalty - 2.44590419423163, 1e-10);
  s.check("NumPy SVD penalized power", fit.power - .9961276785384665, 1e-12);
  s.check("NumPy measurement term", fit.chi2 - .8058563750961661, 1e-11);
  s.check("NumPy deviation term", fit.penalty - 1.6400478191354815, 1e-11);
  s.require("conditional frequency error absent with shrinkage", !fit.frequency_error);
  s.check("joint first offset", fit.bands[0].offset - 10.135151466440657, 1e-11);
  s.check("third slope in days", fit.bands[2].slope - .01448628115353748, 1e-12);
  s.check("external regressor coefficient", fit.systematic[0] + .11848713220620605, 1e-11);
  s.check("first cosine term in second filter", fit.bands[1].cosine[0] - .09613771063214757, 1e-11);
  s.check("final sine term", fit.bands[2].sine[1] + .0731564030582644, 1e-11);
  const auto result = gls.scan({.75, .85, 30});
  s.check("SciPy frequency refinement", result.peaks.front().frequency - .8029071746744535, 5.e-9);
  s.check("SciPy refined score", result.peaks.front().power - .9961350281899136, 2.e-12);

  const auto cv = gls.holdout(.803, fixture.groups);
  s.require("withhold whole visits", cv.groups == 30 && cv.predicted.size() == 60 && cv.standard_error.size() == 60);
  s.check("dense conditional mean for first visit member", cv.predicted[16] - 10.440164980615549, 1e-10);
  s.check("dense conditional mean for second visit member", cv.predicted[17] - 10.08436462609447, 1e-10);
  s.check("first predictive uncertainty", cv.standard_error[16] - .046200687791600144, 1e-11);
  s.check("second predictive uncertainty", cv.standard_error[17] - .04369928425689736, 1e-11);
  s.check("joint out-of-sample error against 30 explicit refits", cv.chi2 - .6888799836470442, 5e-10);
  s.check("joint predictive log score", cv.log_score - 136.75494640126735, 1e-9);
  fixture.model.deviation_sigma = infinity;
  const Series free(fixture.data, fixture.model);
  s.check("local frequency uncertainty against numerical Fisher derivative",
          free.fit(.803).frequency_error.value() - .0013592385222281702, 1.e-10);
  for (auto& x : fixture.data)
    x.duration = 0;
  const Series astropy(fixture.data);
  const double frequencies[]{.241, .551, .803, 1.017, 1.933};
  const double powers[]{.11392088830756182, .2091731901123116, .678035832118585, .046406101272613645, .068489404595287};
  double maxdiff = 0;
  for (std::size_t k = 0; k < std::size(powers); ++k)
    maxdiff = std::max(maxdiff, std::abs(astropy.power(frequencies[k]).value() - powers[k]));
  s.check("Astropy per-band Lomb-Scargle combined by null chi-square", maxdiff, 1e-11);
  s.check("NumPy sampling window at offset", astropy.window(.21) - .0008857381161366643, 1.e-14);
}

void signal(Suite& s) {
  std::vector<Observation> data;
  // Cosine plus sine integrated over a centered, 0.25-day exposure.
  constexpr double frequency = 1.25, width = .25;
  const auto a = pi * frequency * width;
  const double reduction = std::sin(a) / a;
  for (int i = -60; i <= 60; ++i) {
    const double t = i * .09375;
    const double value =
        1.e4 + reduction * (.15 * std::cos(2 * pi * frequency * t) - .23 * std::sin(2 * pi * frequency * t));
    data.push_back({t, value, .004, 0, width});
  }
  const Series x(data);
  auto fit = x.fit(frequency);
  s.check("finite exposure cosine", fit.bands.front().cosine[0] - .15, 1e-12);
  s.check("finite exposure sine", fit.bands.front().sine[0] + .23, 1e-12);
  s.check("folded zero phase", fit.bands.front().waveform(0) - 10000.15, 3e-12);
  s.check("folded negative phase", fit.bands.front().waveform(-.75) - 9999.77, 3e-12);
  s.check("exact waveform chi-square", fit.chi2, 1e-14);
  s.check("unit power at true frequency", fit.power - 1, 1e-14);
  s.require("entire cycles average to zero signal", !x.power(4.));
  const auto search = x.scan(x.grid(.8, 1.6, 6));
  s.check("frequency recovered after scanning", search.peaks[0].frequency - frequency, 3e-9);
  s.require("interior maximum bracketed", search.peaks.front().bracketed);
  s.check("unit window at zero", x.window(0) - 1, 1e-14);
  for (auto& o : data) {
    o.time += 2'460'000.;
    o.duration = 0;
  }
  const auto naive = Series(data).fit(frequency);
  s.check("averaging attenuation when duration omitted", naive.bands[0].cosine[0] - .15 * reduction, 1e-12);
  s.check("absolute date translation", naive.epoch - 2'460'000., 0);
  for (auto& o : data)
    o.duration = width;
  s.check("large epoch shift invariance", Series(data).power(.942).value() - x.power(.942).value(), 5e-12);
  const auto bound = x.scan({1.22, 1.24, 8});
  s.require("scan clipped by bound", bound.peaks.front().frequency == 1.24 && !bound.peaks.front().bracketed);
}

void pooling(Suite& s) {
  Fixture f;
  const Series penalized(f.data, f.model);
  const auto fit = penalized.fit(.803);
  s.check("objective split", fit.power + (fit.chi2 + fit.penalty) / penalized.null_chi2() - 1, 1e-13);
  std::reverse(f.data.begin(), f.data.end());
  std::reverse(f.model.regressors[0].begin(), f.model.regressors[0].end());
  const auto reversed = Series(f.data, f.model).fit(.803);
  s.check("whitening unsorted measurements", reversed.power - fit.power, 5e-13);
  s.check("innovation restored to input order", reversed.innovations.back() - fit.innovations.front(), 1e-10);
  for (auto& x : f.data)
    x.value += 200 * (1 + x.band) + .05 * x.time;
  s.check("independent band baselines and trends", Series(f.data, f.model).fit(.803).power - fit.power, 2e-12);
  auto m = f.model;
  m.deviation_sigma = 0;
  const Series shared(f.data, m);
  const auto common = shared.fit(.803);
  s.require("exact common wave across bands",
            common.bands[0].cosine == common.bands[2].cosine && common.bands[1].sine == common.bands[0].sine);
  m.deviation_sigma = infinity;
  const auto independent = Series(f.data, m).fit(.803);
  s.require("nested model power order", common.power < fit.power && fit.power < independent.power);
  m.deviation_sigma = 1e-6;
  s.check("strong shrinkage limit", Series(f.data, m).power(.803).value() - common.power, 1e-8);
  m.deviation_sigma = 1.e6;
  s.check("weak shrinkage limit", Series(f.data, m).power(.803).value() - independent.power, 1e-12);
  s.require("higher harmonic count refines default grid",
            shared.grid(.5, 1.).intervals == static_cast<std::size_t>(std::ceil(.5 * shared.span() * 2 * 5)));

  std::vector<Observation> sparse;
  for (int i = 0; i < 24; ++i)
    sparse.push_back({.1 * i, std::cos(.43 * i), .2, 0});
  sparse.push_back({1., 2., .2, 1});
  s.require("single measurement cannot identify a separate wave", !Series(sparse).power(.73));
  Model regularized;
  regularized.deviation_sigma = .12;
  s.require("partial pooling supports a sparse passband", Series(sparse, regularized).power(.73).value() > .9);
}

void calibration(Suite& s) {
  std::vector<Observation> data;
  for (int i = 0; i < 20; ++i)
    data.push_back({static_cast<double>(i), std::cos(.5 * pi * i), 1.});
  const Series x(data);
  s.require("rank gaps at exact sampling harmonics", !x.power(.5) && !x.power(1.));
  s.require("fit refuses aliased rank deficiency", rejects<std::domain_error>([&] { x.fit(1.); }));
  const auto scan = x.scan({.25, 1.25, 4, 5});
  s.require("gaps retained and counted", scan.grid.size() == 5 && scan.skipped == 2 && scan.peaks.size() == 3);
  s.check("perfect daily alias", scan.grid[0].power.value() - scan.grid[4].power.value(), 1e-13);
  s.check("periodic sampling window", x.window(1.) - 1, 1e-14);
  s.require("explicit absence of calibration", !scan.false_alarm && scan.null_maxima.empty());
  // Three exactly aliased frequencies have the single-frequency null law.
  const Search q{.25, 1.25, 2, 3, 1500, 117};
  const auto a = x.scan(q), b = x.scan(q);
  s.require("seeded null reproducibility", a.null_maxima == b.null_maxima);
  s.require("plus-one Monte Carlo tail", a.exceedances == 0 && a.false_alarm.value() == 1. / 1501.);
  double mean = 0;
  for (const auto v : a.null_maxima)
    mean += v / q.trials;
  s.check("exact aliases share one null peak, beta mean", mean - 2. / 19, .009);
  const auto dense = x.scan({.25, 1.25, 8, 3, q.trials, q.seed});
  bool larger = true;
  for (std::size_t i = 0; i < q.trials; ++i)
    larger = larger && dense.null_maxima[i] + 1e-13 >= a.null_maxima[i];
  s.require("nested search increases trial maxima", larger);
  Fixture f;
  const Series regularized(f.data, f.model);
  const auto simulated = regularized.scan({.35, 1.4, 25, 2, 32, 311});
  s.require("correlated multiband null uses complete grid",
            simulated.false_alarm.has_value() && simulated.null_maxima.size() == 32 && simulated.exceedances == 0);
  const auto other = regularized.scan({.35, 1.4, 25, 2, 32, 312});
  s.require("different random streams", other.null_maxima != simulated.null_maxima);
}

void innovations(Suite& s) {
  std::vector<Observation> data{{1., 0., .1, 0, 0, 1}, {1., 0., .1, 0, 0, 1}, {2., 0., .1, 0, 0, 2}, {3., 0., .1}};
  const Innovations cal(data, {0, 1, .2, {}});
  s.check("block diagonal visit determinant", cal.log_determinant() - std::log(.01 * .09 * .05 * .01), 1.e-13);
  auto a = cal.whiten(std::array{1., 1., 1., 1.});
  s.check("common visit direction", a[0] * a[0] + a[1] * a[1] - 2 / .09, 1.e-12);
  s.check("new visit resets calibration", a[2] - 1 / std::sqrt(.05), 1.e-13);
  s.check("visit -1 has no calibration error", a[3] - 10, 1.e-13);
  const auto opposite = cal.whiten(std::array{1., -1., 0., 0.});
  s.check("within-visit difference cancels calibration", opposite[0] * opposite[0] + opposite[1] * opposite[1] - 200,
          1e-12);
  const Innovations white(data);
  s.check("independent error whitening", white.whiten(std::array{1., -1., 2., 3.})[2] - 20, 1e-14);
  const Innovations same_time(data, {.2, 1., 0., {}});
  const auto v = same_time.whiten(std::array{1., 1., 0., 0.});
  s.check("coincident epochs share the red component", v[1] - a[1], 1e-13);
}

void invalid(Suite& s) {
  const Fixture f;
  const Series x(f.data, f.model);
  auto bad = [&](auto edit) {
    auto g = f;
    edit(g);
    return rejects([&] { Series copy(g.data, g.model); });
  };
  s.require("empty series", rejects([] { Series none({}); }));
  s.require("zero measurement uncertainty", bad([](auto& g) { g.data[0].error = 0; }));
  s.require("nonfinite value", bad([](auto& g) { g.data[0].value = nan_value; }));
  s.require("nonfinite time", bad([](auto& g) { g.data[0].time = infinity; }));
  s.require("negative duration", bad([](auto& g) { g.data[0].duration = -.1; }));
  s.require("all times equal", bad([](auto& g) {
              for (auto& o : g.data)
                o.time = 7;
            }));
  s.require("band code gap", bad([](auto& g) { g.data[0].band = 4; }));
  s.require("invalid visit", bad([](auto& g) { g.data[0].visit = -2; }));
  s.require("a visit cannot resume later", bad([](auto& g) { g.data[10].visit = 0; }));
  s.require("zero decay time", bad([](auto& g) { g.model.noise.decay_days = 0; }));
  s.require("negative jitter", bad([](auto& g) { g.model.noise.jitter[0] = -.01; }));
  s.require("missing band jitter", bad([](auto& g) { g.model.noise.jitter.pop_back(); }));
  s.require("negative common noise", bad([](auto& g) { g.model.noise.visit_sigma = -.01; }));
  s.require("nonfinite red noise", bad([](auto& g) { g.model.noise.red_sigma = infinity; }));
  s.require("wrong nuisance shape", bad([](auto& g) { g.model.regressors[0].pop_back(); }));
  s.require("nonfinite regressor", bad([](auto& g) { g.model.regressors[0][1] = nan_value; }));
  s.require("dependent nuisance columns", bad([](auto& g) { g.model.regressors.push_back(Vector(60, 1)); }));
  s.require("no residual variance", bad([](auto& g) {
              for (auto& o : g.data)
                o.value = o.band;
            }));
  s.require("negative deviation scale", bad([](auto& g) { g.model.deviation_sigma = -.1; }));
  s.require("zero harmonics", bad([](auto& g) { g.model.harmonics = 0; }));
  s.require("insufficient degrees of freedom", bad([](auto& g) { g.model.harmonics = 32; }));
  s.require("mismatched whitening length", rejects([&] { x.covariance().whiten(Vector{1, 2}); }));
  s.require("nonpositive frequency", rejects([&] { x.fit(0.); }));
  s.require("invalid oversampling", rejects([&] { x.grid(.5, 1., 0.); }));
  s.require("empty range", rejects([&] { x.scan({1., 1., 30}); }));
  s.require("collapsed grid", rejects([&] { x.scan({1., std::nextafter(1., 2.), 5}); }));
  s.require("invalid samples", rejects([&] { x.scan({1., 2., 1}); }));
  s.require("no candidates", rejects([&] { x.scan({1., 2., 10, 0}); }));
  s.require("unknown window filter", rejects([&] { x.window(.2, 4); }));
  s.require("missing groups", rejects([&] { x.holdout(.803, std::array<std::size_t, 2>{1, 2}); }));
  s.require("all rows excluded", rejects([&] { x.holdout(.803, std::vector<std::size_t>(60)); }));
  std::vector<std::size_t> filters;
  for (const auto& o : f.data)
    filters.push_back(o.band);
  s.require("held-out passband has no offset", rejects<std::domain_error>([&] { x.holdout(.803, filters); }));
}

void stripe82(Suite& s) {
  const char* path = std::getenv("ASTRONOMY_STRIPE82");
  if (!path) {
    std::cout << "Optional Stripe 82 comparison skipped. Set ASTRONOMY_STRIPE82 to the prepared TSV.\n";
    return;
  }
  std::ifstream src(path);
  std::vector<Observation> data;
  std::vector<std::size_t> nights;
  Observation x{};
  while (src >> x.time >> x.value >> x.error >> x.band) {
    data.push_back(x);
    nights.push_back(static_cast<std::size_t>(std::floor(x.time)));
  }
  s.require("Stripe 82 1019544 input", src.eof() && data.size() == 269);
  if (data.size() != 269) return;
  Model model;
  model.deviation_sigma = 0;
  const Series coarse(data, model);
  auto broad = coarse.scan(coarse.grid(1., 3.5, 4.));
  s.require("Stripe 82 sample count", broad.grid.size() == 29481 && !broad.skipped);
  const auto f = broad.peaks[0].frequency, w = 1. / coarse.span();
  s.check("Stripe 82 daily alias", broad.peaks[1].frequency - f - 1., 2e-5);
  s.check("Stripe 82 yearly alias", f - broad.peaks[2].frequency - 1. / 365.25, 5e-5);
  s.require("strong daily sampling window", coarse.window(1.) > .6);
  model.harmonics = 6;
  model.deviation_sigma = .075;
  const Series local(data, model);
  const auto refined = local.scan({f - w, f + w, 48});
  const auto& best = refined.peaks.front();
  s.check("Stripe 82 RRab period, days vs Sesar et al. (2010)", 1 / best.frequency - .622446825464, 1e-6);
  s.require("six harmonics explain more than 99 percent", best.power > .99);
  const auto predicted = local.holdout(best.frequency, nights);
  s.require("observed night groups", predicted.groups == 54);
  const auto alias = broad.peaks[1].frequency;
  const auto alt = local.scan({alias - w, alias + w, 48});
  const auto alternative = local.holdout(alt.peaks.front().frequency, nights);
  s.require("prefer RRab period over daily alias in fixed-frequency prediction",
            predicted.log_score > alternative.log_score);
  std::cout.precision(12);
  std::cout << "Stripe 82 best period " << 1. / best.frequency << " days, held-out scores " << predicted.log_score
            << " vs " << alternative.log_score << "\n";
}
} // namespace

int main() {
  Suite s;
  external(s);
  innovations(s);
  signal(s);
  pooling(s);
  calibration(s);
  invalid(s);
  stripe82(s);
  return s.done();
}
