#include <astronomy/photometry/photometry.hpp>
#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {
using namespace astronomy::photometry;
using calx::verification::Suite;

template <class F> bool rejects(F f) {
  try {
    f();
  } catch (const std::logic_error&) {
    return true;
  }
  return false;
}

double max_abs(View x) {
  double m = 0;
  for (auto v : x)
    m = std::max(m, std::abs(v));
  return m;
}

// Optional public-data comparison. Only the 24 downloaded pixels enter
// either the profile calibration or the held-out fit.
int kepler() {
  constexpr Shape grid{5, 5};
  std::size_t count;
  if (!(std::cin >> count) || count < 6 || count > 5000) return 2;
  Image scales(grid.size());
  for (auto& x : scales)
    if (!(std::cin >> x)) return 2;
  std::vector<Image> training(count, Image(grid.size()));
  for (auto& stamp : training)
    for (auto& x : stamp)
      if (!(std::cin >> x)) return 2;
  const auto basis = learn_profiles(grid, training, scales, 5);
  std::cout << std::setprecision(17);
  for (;;) {
    std::cin >> std::ws;
    if (std::cin.eof()) break;
    Image values(grid.size()), variance(grid.size());
    for (auto& x : values)
      if (!(std::cin >> x)) return 2;
    for (auto& x : variance)
      if (!(std::cin >> x)) return 2;
    const auto fit = fit_scene(grid, {values, variance}, basis.profiles, Sky::none);
    const auto flux = fit.parameters.at(0);
    std::cout << flux.value << ' ' << flux.error << ' ' << fit.chi_squared << ' ' << fit.dof << '\n';
  }
  return 0;
}

void profiles(Suite& s) {
  Shape shape{7, 5};
  const auto full = gaussian(shape, 3, 2, 1, 1);
  s.check("Gaussian center", full[17] - .14663149630841185, 1e-14);
  const auto clipped = gaussian(shape, -.5, 2, .5, .3);
  s.check("retain half flux outside", std::accumulate(clipped.begin(), clipped.end(), 0.) - .5, 1e-12);
  s.require("sigma must be positive", rejects([&] { gaussian(shape, 0, 0, 1, 0); }));
  const std::array<Image, 4> training{{{1., 3., missing}, {4., 4., missing}, {3., 1., missing}, {6., 6., missing}}};
  const auto basis = learn_profiles({3, 1}, training, std::array{1., 2., 0.}, 1);
  s.check("training mean", basis.profiles[0][0] - .5, 1e-14);
  s.check("masked profile support", basis.profiles[0][2], 1e-14);
  s.check("profile flux preserved", basis.profiles[1][0] + basis.profiles[1][1], 1e-14);
  s.check("weighted profile variance", basis.variances[0] - .125 * 1.25 / 3, 1e-14);
  s.check("one direction suffices", basis.explained_fraction - 1, 1e-14);
  s.require("unsupported modes", rejects([&] { learn_profiles({3, 1}, training, std::array{1., 2., 0.}, 2); }));
  s.require("empty response", rejects([&] { learn_profiles({3, 1}, training, std::array{0., 0., 0.}, 0); }));
  s.require("mode rank",
            rejects([] { learn_profiles({2, 1}, std::array<Image, 2>{{{1, 2}, {1, 2}}}, std::array{1., 1.}, 1); }));
  s.require("no silent masking", rejects([&] { learn_profiles({3, 1}, training, std::array{1., 1., 1.}, 1); }));
  s.require("covariance budget", rejects([&] { learn_profiles({3, 1}, training, std::array{1., 1., 0.}, 1, 1); }));
}

void simple(Suite& s) {
  const Shape shape{7, 6};
  const auto p = gaussian(shape, 3, 3, .9, 1.1);
  const Beam beam{p, 1., 1.};
  ProperDifference pair(shape, beam, beam);
  const auto stamp = pair.point(shape, beam, {3, 2});
  const Image blank(shape.size());
  const auto maps = pair.subtract({blank}, {stamp});
  s.check("unit response", maps.flux[17] - 1., 1e-11);
  s.check("static source cancels", max_abs(pair.subtract({stamp}, {stamp}).image), 1e-12);
}

void crowded(Suite& s) {
  constexpr Shape shape{6, 5};
  const auto n = shape.size();
  std::array<Image, 2> sources{gaussian(shape, 2.1, 2.2, .9, 1.1), gaussian(shape, 2.8, 1.9, 1.2, .8)};
  Image values(n), variance(n);
  Matrix corr(n);
  for (std::size_t i = 0; i < n; ++i) {
    values[i] = std::cos(.41 * i) * 3 + .08 * i * i;
    variance[i] = 1. + .1 * i;
    for (std::size_t j = 0; j < n; ++j) {
      const auto distance = std::abs(double(i % 6) - j % 6) + std::abs(double(i / 6) - j / 6);
      corr(i, j) = std::pow(.2, distance);
    }
  }
  values[8] = values[15] = missing;
  variance[8] = variance[15] = 0;
  const auto out = fit_scene(shape, {values, variance}, sources, Sky::plane, &corr);
  const std::array ref{16.03239888287237, -109.08804645179453, 25.880573893203493, 1.799790624089772, 12.50482500281446};
  for (std::size_t k = 0; k < ref.size(); ++k)
    s.check("finite GLS, two stars and tilted sky", out.parameters.values[k] - ref[k], 1e-10);
  s.check("GLS chi squared", out.chi_squared - 325.0590043964825, 1e-9);
  const auto& c = out.parameters.covariance;
  s.check("blended variance first", c(0, 0) - 248.06426585554536, 1e-9);
  s.check("blended covariance", c(0, 1) + 197.8790494152101, 1e-9);
  s.check("blended variance second", c(1, 1) - 258.4867244026189, 1e-9);
  s.require("ignored residuals", out.used == 28 && out.dof == 23 && std::isnan(out.residual[8]));
  auto total = out.parameters.contrast(std::array{1., 1., 0., 0., 0.});
  s.check("blend sum", total.value - ref[0] - ref[1], 1e-10);
  s.check("sum uncertainty includes anticorrelation", total.error * total.error - c(0, 0) - c(1, 1) - 2 * c(0, 1), 1e-9);
  s.require("smaller total uncertainty", total.error < out.parameters.at(0).error);
  auto bad = corr;
  bad(0, 1) = .6;
  s.require("asymmetric correlation",
            rejects([&] { fit_scene(shape, {values, variance}, sources, Sky::constant, &bad); }));
  bad(0, 1) = bad(1, 0) = 1;
  s.require("singular correlation", rejects([&] { fit_scene(shape, {values, variance}, sources, Sky::constant, &bad); }));
  s.require("template rank", rejects([&] { fit_scene(shape, {values, variance}, std::array{sources[0], sources[0]}); }));
  s.require("missing variance", rejects([&] { fit_scene(shape, {values}, sources); }));
  s.require("unmasked NaN", rejects([&] { fit_scene(shape, {values, Image(n, 1.)}, sources); }));
  s.require("empty stamp", rejects([&] { fit_scene(shape, {values, Image(n)}, sources); }));
  s.require("invalid contrast", rejects([&] { out.parameters.contrast(std::array{1.}); }));
  Image noiseless(n);
  for (std::size_t i = 0; i < n; ++i)
    noiseless[i] = 130. * sources[0][i] + 64. * sources[1][i] + 12.;
  const auto fit = fit_scene(shape, {noiseless, variance}, sources, Sky::constant);
  s.check("masked finite scene primary", fit.parameters.at(0).value - 130, 1e-11);
  s.check("masked finite scene secondary", fit.parameters.at(1).value - 64, 1e-11);
  s.check("constant sky", fit.parameters.at(2).value - 12, 1e-11);
  s.check("perfect scene residual", fit.chi_squared, 1e-18);
  const auto d = differences({10., 2.}, std::array{Estimate{11, 3.}, Estimate{8, 4.}});
  s.check("shared reference off-diagonal covariance", d.covariance(0, 1) - 4, 1e-14);
  s.check("reference variance added", d.at(0).error - std::sqrt(13.), 1e-14);
  const auto contrast = d.contrast(std::array{1., -1.});
  s.check("shared reference difference", contrast.value - 3, 1e-14);
  s.check("repeated baseline cancels", contrast.error - 5, 1e-14);
  s.require("invalid reference", rejects([] { differences({0, 0}, std::array{Estimate{1, 1}}); }));
}

void dense(Suite& suite) {
  constexpr Shape shape{5, 4};
  const auto n = shape.size();
  Image r(n), s(n), x(n), y(n), vx(n), vy(n);
  r[12] = .48;
  r[13] = .17;
  r[11] = .12;
  r[7] = .15;
  r[17] = .08;
  s[12] = .39;
  s[11] = .24;
  s[7] = .14;
  s[17] = .13;
  s[18] = .10;
  for (std::size_t i = 0; i < n; ++i) {
    x[i] = std::cos(i * .5) + .1 * i;
    y[i] = .3 * i + std::sin(.81 * i);
    vx[i] = 1.8 + .17 * i;
    vy[i] = 3.1 + .02 * i * i;
  }
  const Beam ref{r, 1.7, 1.8}, sci{s, .8, 3.1};
  const ProperDifference pair(shape, ref, sci);
  suite.require("offset projection", pair.retained_modes() == 19);
  suite.check("nominal error", pair.nominal_error() - 5.150259440825786, 1e-12);
  const auto out = pair.subtract({x, vx}, {y, vy}), nominal = pair.subtract({x}, {y});
  constexpr std::array<std::size_t, 5> pick{0, 6, 7, 14, 19};
  constexpr std::array flux{-11.837973396268996, -7.534534395819215, -6.518577922602098, 3.112251949558951,
                            8.483087323905629};
  constexpr std::array sd{5.796298678975023, 6.072869100393092, 6.210208543570912, 7.493360233040117, 8.658087973885152};
  constexpr std::array corr{.076398247788658, 1., .29556481277013, -.235973405228405, -.251266560597656};
  const auto reverse = ProperDifference(shape, sci, ref).subtract({y, vy}, {x, vx});
  const auto only = pair.subtract({x, vx}, {y});
  const auto explicit_maps = pair.subtract({x, vx}, {y, Image(n, 3.1)});
  for (std::size_t k = 0; k < pick.size(); ++k) {
    const auto i = pick[k];
    suite.check("dense null projection", out.flux[i] - flux[k], 1e-11);
    suite.check("dense propagated noise", out.error[i] - sd[k], 1e-11);
    suite.check("score normalization", out.significance[i] - flux[k] / sd[k], 1e-11);
    suite.check("nominal variance", nominal.error[i] - pair.nominal_error(), 1e-14);
    suite.check("nominal autocorrelation", pair.correlation({1, 1}, {i % 5, i / 5}) - corr[k], 1e-11);
    suite.check("reverse sign", reverse.flux[i] + out.flux[i], 1e-11);
    suite.check("reverse uncertainty", reverse.error[i] - out.error[i], 1e-11);
    suite.check("one variance field", only.error[i] - explicit_maps.error[i], 1e-12);
  }
  const std::array targets{Pixel{1, 1}, Pixel{2, 1}};
  const auto a = pair.deblend({x}, {y}, targets), b = pair.deblend({x, vx}, {y, vy}, targets);
  suite.check("first variable", a.at(0).value + 6.144660846952997, 1e-11);
  suite.check("second variable", b.at(1).value + 4.702432389836488, 1e-11);
  suite.check("joint variance", a.covariance(0, 0) - 29.064176907865765, 1e-10);
  suite.check("joint covariance", a.covariance(0, 1) + 8.590348006091286, 1e-10);
  suite.check("sandwich variance 1", b.covariance(0, 0) - 39.20999543815076, 1e-10);
  suite.check("sandwich variance 2", b.covariance(1, 1) - 41.058422396987694, 1e-10);
  suite.check("sandwich covariance", b.covariance(0, 1) + 10.009751954290873, 1e-10);
  const auto single = pair.deblend({x, vx}, {y, vy}, std::array{Pixel{1, 1}});
  suite.check("one-source agreement", single.at(0).value - out.flux[6], 1e-12);
  suite.check("one-source error", single.at(0).error - out.error[6], 1e-12);

  // A static crowded scene, a different background in each image and
  // opposing changes one pixel apart. All changes use common flux units.
  x.assign(n, 23.);
  y.assign(n, 11.);
  for (std::size_t k = 0; k < n; ++k) {
    const Pixel pos{k % 5, k / 5};
    const auto fr = pair.point(shape, ref, pos), fs = pair.point(shape, sci, pos);
    for (std::size_t i = 0; i < n; ++i) {
      x[i] += fr[i] * (k * k + 1);
      y[i] += fs[i] * (k * k + 1);
    }
  }
  suite.check("arbitrary static scene cancellation", max_abs(pair.subtract({x}, {y}).image), 1e-10);
  const auto u = pair.point(shape, sci, targets[0]), v = pair.point(shape, sci, targets[1]);
  for (std::size_t i = 0; i < n; ++i)
    y[i] += 21 * u[i] - 12 * v[i];
  const auto fitted = pair.deblend({x}, {y}, targets);
  suite.check("positive change", fitted.at(0).value - 21, 1e-10);
  suite.check("negative change", fitted.at(1).value + 12, 1e-10);
  const auto maps = pair.subtract({x}, {y});
  suite.check("single-source leakage", maps.flux[6] - 21 + 12 * corr[2], 1e-10);
  const auto first = pair.response(targets[0]), second = pair.response(targets[1]);
  auto residue = maps.image;
  for (std::size_t i = 0; i < n; ++i)
    residue[i] -= 21 * first[i] - 12 * second[i];
  suite.check("synthesis from differential templates", max_abs(residue), 1e-10);
  // One shared source calibration perturbation cancels. A single relative
  // mode with opposite responses creates additional anticorrelation.
  const auto shared = pair.point(shape, ref, targets[0]);
  const Image zero(n);
  Image signed_change(n);
  for (std::size_t i = 0; i < n; ++i)
    signed_change[i] = 2 * u[i] - 3 * v[i];
  const std::array errors{Perturbation{shared, u}, Perturbation{zero, signed_change}};
  const auto joint = pair.deblend({x, vx}, {y, vy}, targets, errors);
  suite.check("relative calibration variance 1", joint.covariance(0, 0) - b.covariance(0, 0) - 4, 1e-10);
  suite.check("relative calibration variance 2", joint.covariance(1, 1) - b.covariance(1, 1) - 9, 1e-10);
  suite.check("relative calibration covariance", joint.covariance(0, 1) - b.covariance(0, 1) + 6, 1e-10);
  const auto corrected = pair.subtract({x, vx}, {y, vy}, errors);
  suite.check("relative calibration flux", corrected.flux[6] - maps.flux[6], 1e-13);
  suite.check("relative calibration propagated score", corrected.error[6] - std::hypot(out.error[6], 2 - 3 * corr[2]),
              1e-11);
  const auto one = pair.deblend({x, vx}, {y, vy}, std::array{targets[0]}, errors);
  suite.check("corrected one-source fit uncertainty", one.at(0).error - corrected.error[6], 1e-11);
  suite.require("incomplete nuisance", rejects([&] { pair.subtract({x}, {y}, std::array{Perturbation{{}, u}}); }));
  suite.require("duplicate changes", rejects([&] { pair.deblend({x}, {y}, std::array{targets[0], targets[0]}); }));
  suite.require("unmeasured tile pixels", rejects([&] { pair.subtract({x, Image(n)}, {y}); }));
  suite.require("PSF size", rejects([&] { ProperDifference bad(shape, ref, {Image(n - 1, 1), 1, 1}); }));
  suite.require("invalid scale", rejects([&] { ProperDifference bad(shape, ref, {s, 0, 1}); }));
  suite.require("negative response", rejects([&] { ProperDifference bad(shape, ref, {Image(n, -1), 1, 1}); }));
  suite.require("no response", rejects([&] { ProperDifference bad(shape, ref, {Image(n), 1, 1}); }));
  suite.require("impossible coordinate", rejects([&] { pair.response({5, 2}); }));
  suite.require("wrong signal size", rejects([&] { pair.subtract({x}, {}); }));
  suite.require("frequency tolerance", rejects([&] { ProperDifference bad(shape, ref, sci, {true, 0}); }));
  suite.require("unobservable source",
                rejects([&] { ProperDifference bad(shape, {Image(n, 1.), 1, 1}, {Image(n, 1.), 1, 1}); }));
  suite.require("no resolved frequency overlap", rejects([&] { ProperDifference bad(shape, ref, {Image(n, 1.), 1, 1}); }));
}

void search(Suite& s) {
  const Shape shape{5, 5};
  Image psf(25);
  psf[12] = 1;
  const ProperDifference delta(shape, {psf, 2, 4}, {psf, 1, 3}, {false});
  s.require("no offset projection", delta.retained_modes() == 25);
  s.check("known sky, impulse response", delta.nominal_error() - 2, 1e-14);
  const Image blank(25);
  Image science(25);
  science[6] = -12;
  science[7] = -12;
  science[18] = 10;
  const auto maps = delta.subtract({blank}, {science});
  s.check("unblurred significance", maps.significance[6] + 6, 1e-12);
  auto tied = maps;
  tied.flux[7] = tied.flux[6];
  tied.significance[7] = tied.significance[6];
  const auto found = peaks(shape, tied, {4, 1});
  s.require("8-neighbor ties", found.size() == 2 && found[0].position.x == 1 && found[0].position.y == 1);
  s.check("family bound includes all nine positions", found[0].family_bound - 9 * std::erfc(6 / std::sqrt(2.)), 1e-14);
  s.require("search margin", peaks(shape, tied, {4, 2}).empty());
  const auto negative = evaluate(shape, tied, {4, 1}, {2, 1}, -12.);
  const auto wrong = evaluate(shape, tied, {4, 1}, {2, 1}, 12.);
  s.require("nearest negative", negative.match && negative.separation == 1 && !wrong.match);
  const auto none = summarize(std::array{wrong});
  s.require("empty matched sample", none.recovered.value == 0 && std::isnan(none.mean_separation));
  const auto rate = fraction(5, 10);
  s.check("Wilson lower bound", rate.lower - .236593090512564, 1e-12);
  s.check("Wilson upper bound", rate.upper - .763406909487436, 1e-12);
  s.require("malformed bin", rejects([] { fraction(5, 4); }));
  s.require("no trials", rejects([] { summarize({}); }));
  s.require("missing border", rejects([&] { peaks(shape, maps, {4, 0}); }));
  s.require("outside search", rejects([&] { evaluate(shape, maps, {4, 1}, {0, 2}, 5.); }));
  s.require("zero truth", rejects([&] { evaluate(shape, maps, {4, 1}, {1, 2}, 0.); }));
  s.require("invalid threshold", rejects([&] { peaks(shape, maps, {missing, 1}); }));
}

void injections(Suite& s) {
  constexpr Shape shape{16, 16};
  const auto n = shape.size();
  const auto pr = gaussian(shape, 8, 8, .84, 1.1), ps = gaussian(shape, 8, 8, 1.2, .95);
  const Beam ref{pr, 1.4, 4.}, sci{ps, .9, 9.};
  const ProperDifference pair(shape, ref, sci);
  Image r(n), t(n), vr(n), vt(n);
  for (auto p : std::array{Pixel{7, 8}, Pixel{9, 8}, Pixel{5, 4}}) {
    const auto u = pair.point(shape, ref, p), v = pair.point(shape, sci, p);
    for (std::size_t i = 0; i < n; ++i) {
      r[i] += 800 * u[i];
      t[i] += 800 * v[i];
    }
  }
  for (std::size_t i = 0; i < n; ++i) {
    vr[i] = 4 + .1 * r[i];
    vt[i] = 9 + .1 * t[i];
  }
  const auto base = pair.subtract({r, vr}, {t, vt});
  const Search rule{4., 2};
  std::size_t false_positives = 0;
  constexpr std::size_t repeats = 300;
  for (unsigned snr : {0, 2, 4, 6}) {
    std::vector<Trial> trials;
    for (unsigned j = 0; j < repeats; ++j) {
      calx::random::Stream rng(84103, snr, j, 0);
      const Pixel p{std::size_t(4 + rng.below(8)), std::size_t(4 + rng.below(8))};
      const double truth = (j % 2 ? 1. : -1.) * snr * base.error[shape.index(p)];
      auto a = r, b = t;
      const auto source = pair.point(shape, sci, p);
      for (std::size_t i = 0; i < n; ++i) {
        a[i] += std::sqrt(vr[i]) * rng.normal();
        b[i] += std::sqrt(vt[i]) * rng.normal() + truth * source[i];
      }
      const auto maps = pair.subtract({a, vr}, {b, vt});
      if (snr)
        trials.push_back(evaluate(shape, maps, rule, p, truth, 1.5));
      else
        false_positives += !peaks(shape, maps, rule).empty();
    }
    if (!snr) {
      const auto result = fraction(false_positives, repeats);
      std::cout << "Blank pairs with any candidate " << false_positives << " / " << repeats << ", Wilson " << result.lower
                << " to " << result.upper << '\n';
      s.require("blank field false alarms", false_positives <= 10);
      continue;
    }
    const auto result = summarize(trials);
    std::cout << "SNR " << snr << ", recovered " << result.recovered.successes << " / " << repeats << ", Wilson "
              << result.recovered.lower << " to " << result.recovered.upper << ", covered " << result.coverage95.successes
              << ", forced pull mean " << result.mean_forced_pull << ", RMS " << result.rms_forced_pull
              << ", selected mean " << result.mean_selected_amplitude_pull << '\n';
    s.check("unselected pull mean", result.mean_forced_pull, .2);
    s.check("formal uncertainty scale", result.rms_forced_pull - 1, .15);
    s.check("nominal coverage", result.coverage95.value - .95, .06);
    if (snr == 2) {
      s.require("faint recovery", result.recovered.value < .2);
      s.require("selection inflates detected amplitudes", result.mean_selected_amplitude_pull > 1.0);
    }
    if (snr == 4) s.require("threshold recovery", result.recovered.value > .35 && result.recovered.value < .9);
    if (snr == 6) s.require("bright recovery", result.recovered.value > .93);
  }
}
} // namespace
int main(int argc, char** argv) {
  if (argc == 2 && std::string_view(argv[1]) == "--kepler") return kepler();
  if (argc != 1) return 2;
  Suite s;
  profiles(s);
  simple(s);
  crowded(s);
  dense(s);
  search(s);
  injections(s);
  return s.done();
}
