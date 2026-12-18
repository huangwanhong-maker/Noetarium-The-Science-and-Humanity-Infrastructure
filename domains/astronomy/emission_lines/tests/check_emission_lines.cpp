#include <astronomy/emission_lines/emission_lines.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {
using namespace astronomy::emission_lines;
using calx::verification::Suite;

template <class F> bool rejects(F f) {
  try {
    f();
  } catch (const std::logic_error&) {
    return true;
  }
  return false;
}

// Optional comparison to public observations. The only input is the
// calibrated coadd bins, their masks, uncertainties and resolution.
int sdss() {
  std::size_t group, n;
  if (!(std::cin >> group >> n) || group > 2 || n != 2160) return 2;
  std::vector<Arm> arms(n / 120);
  for (auto& arm : arms) {
    arm.degree = 2;
    arm.bins.resize(120);
    for (auto& b : arm.bins)
      if (!(std::cin >> b.lower_nm >> b.upper_nm >> b.density >> b.error >> b.instrument_mps >> b.masked)) return 2;
  }
  auto catalogue = optical_nebular();
  if (group == 1) catalogue.resize(2);
  if (group == 2) catalogue.erase(catalogue.begin(), catalogue.begin() + 2);
  Model model(std::move(arms), catalogue);
  Search settings{0, 0.13};
  auto result = search(model, settings);
  std::cout << std::setprecision(17);
  const auto& grid = result.grid;
  std::cout << "grid " << grid.evaluated << ' ' << grid.insufficient_response << ' ' << grid.rank_deficient << ' '
            << grid.maximum << ' ' << model.continuum_chi_squared() << '\n';
  for (const auto& mode : result.modes)
    std::cout << "peak " << mode.profile.z << ' ' << mode.profile.dispersion_mps << ' ' << mode.profile.improvement
              << '\n';
  auto& peak = result.modes.at(0);
  auto fit = model.diagnose(peak.profile.z, peak.profile.dispersion_mps);
  std::cout << "fit " << fit.used_bins << ' ' << fit.nuisance_count << ' ' << fit.chi_squared << '\n';
  for (auto v : fit.profile.flux)
    std::cout << "flux " << v << '\n';
  const auto& cov = fit.covariance.value();
  std::cout << "covariance";
  for (auto v : cov.matrix.a)
    std::cout << ' ' << v;
  std::cout << '\n';
  for (std::size_t j = 0; j < catalogue.size(); ++j) {
    auto contour = model.flux_limits(peak.profile.z, peak.profile.dispersion_mps, j);
    std::cout << "conditional " << contour.low << " " << contour.high << " " << contour.zero_penalty << '\n';
  }
  auto limits = profile_intervals(model, settings, peak);
  for (auto edge : {limits.z_low, limits.z_high, limits.dispersion_low_mps, limits.dispersion_high_mps})
    std::cout << "limit " << edge.value << ' ' << static_cast<int>(edge.kind) << '\n';
  return 0;
}

double z_from_shift(double q) { return std::expm1(q / c_mps); }

Arm panel(double centre = 500, std::size_t count = 91, double step = 30000, double instrument = 39000) {
  auto wavelength = [&](double i) { return centre * std::exp(step * (i - 0.5 * count) / c_mps); };
  Arm arm;
  for (std::size_t i = 0; i < count; ++i) {
    const auto a = wavelength(i), b = wavelength(i + 1);
    arm.bins.push_back({a, b, 10 + 0.8 * (a + b - 2 * centre), 1 + 0.1 * std::sin(i), instrument});
  }
  return arm;
}

void inject(Arm& arm, const Family& lines, double flux, double z = 0, double dispersion = 0) {
  const auto col = line_response(arm, lines, z, dispersion);
  for (std::size_t i = 0; i < arm.bins.size(); ++i)
    arm.bins[i].density += flux * col.density[i];
}

void responses(Suite& s) {
  const double sigma = 42000, step = 36000;
  auto arm = panel(500, 60, step, sigma);
  const Family line{{500}};
  auto response = line_response(arm, line, 0, 0);
  s.check("unit integrated flux", response.captured - 1, 1e-13);
  double left = 0;
  for (std::size_t i = 0; i < 30; ++i)
    left += response.density[i] * (arm.bins[i].upper_nm - arm.bins[i].lower_nm);
  s.check("line on a bin edge", left - 0.5, 1e-13);
  auto tail = panel(500, 40, sigma, sigma);
  double mass = line_response(tail, line, 0, 0).density[28] * (tail.bins[28].upper_nm - tail.bins[28].lower_nm);
  s.check("normal mass from 8 to 9 sigma", mass / 6.219831985865830e-16 - 1, 2e-10);

  // Independently integrate the log-Gaussian density in linear wavelength
  // with Simpson's rule, including its Jacobian. Instrument sigma varies.
  arm.kernel = {{3, -4200, 0.85}, {1, 12600, 1.45}};
  for (std::size_t i = 0; i < arm.bins.size(); ++i)
    arm.bins[i].instrument_mps += 400 * (i - 29.5);
  constexpr double q = 12510, sig = 21345;
  const auto z = z_from_shift(q);
  response = line_response(arm, line, z, sig);
  double worst = 0, worst_q = 0, worst_v = 0;
  const auto dp = line_response(arm, line, z_from_shift(q + 2), sig);
  const auto dm = line_response(arm, line, z_from_shift(q - 2), sig);
  const auto vp = line_response(arm, line, z, std::sqrt(sig * sig + 20000));
  const auto vm = line_response(arm, line, z, std::sqrt(sig * sig - 20000));
  for (std::size_t i = 0; i < arm.bins.size(); ++i) {
    const auto& b = arm.bins[i];
    double density = 0;
    for (int k = 0; k <= 128; ++k) {
      const double l = std::lerp(b.lower_nm, b.upper_nm, k / 128.);
      for (auto lobe : arm.kernel) {
        const double inst = sigma + 400 * q / step;
        const auto width = std::hypot(inst * lobe.sigma_scale, sig);
        const auto x = (c_mps * std::log(l / 500) - q - lobe.offset_mps) / width;
        const auto y = std::exp(-0.5 * x * x) * c_mps / (l * width * std::sqrt(2 * std::numbers::pi));
        density += lobe.weight / 4 * y * ((k == 0 || k == 128) ? 1 : (k % 2 ? 4 : 2)) / (3 * 128.);
      }
    }
    worst = std::max(worst, std::abs(density - response.density[i]));
    worst_q = std::max(worst_q, std::abs((dp.density[i] - dm.density[i]) / 4 - response.d_shift[i]));
    worst_v = std::max(worst_v, std::abs((vp.density[i] - vm.density[i]) / 40000 - response.d_variance[i]));
  }
  s.check("linear-wavelength quadrature", worst, 3e-9);
  s.check("shift derivative with LSF slope", worst_q, 2e-12);
  s.check("variance derivative", worst_v, 1e-17);
  arm.bins[31].masked = true;
  auto crop = line_response(arm, line, z, sig);
  s.check("no masked-flux renormalization",
          crop.captured - 1 + crop.density[31] * (arm.bins[31].upper_nm - arm.bins[31].lower_nm), 1e-13);
  s.check("tied doublet companion outside band",
          line_response(arm, {{500, 1}, {520, 3}}, z, sig).captured - crop.captured / 4, 1e-13);
}

void multi_arm(Suite& s) {
  const double q = 77321, sig = 47654, z = z_from_shift(q);
  const Catalogue families{{{500}, {660, 3}}, {{500.164}}, {{660.135}}};
  auto a = panel();
  auto b = panel(660, 71, 44000, 58000);
  a.degree = 3;
  a.kernel = {{5, 0, 1}, {1, -31500, 1.3}};
  a.templates.resize(1);
  for (std::size_t i = 0; i < a.bins.size(); ++i) {
    auto& bin = a.bins[i];
    const double lo = a.bins.front().lower_nm, width = a.bins.back().upper_nm - lo;
    const double u = 2 * (bin.lower_nm - lo) / width - 1, v = 2 * (bin.upper_nm - lo) / width - 1;
    auto primitive = [](double x) { return 0.625 * std::pow(x, 4) - 0.75 * x * x; };
    a.templates[0].push_back(std::cos(i * .37));
    bin.density += 4 * (primitive(v) - primitive(u)) / (v - u) - 2.75 * a.templates[0].back();
  }
  for (auto arm : {&a, &b}) {
    inject(*arm, families[0], 17, z, sig);
    inject(*arm, families[1], 6, z, sig);
    inject(*arm, families[2], 11, z, sig);
  }
  a.bins[46].masked = true;
  a.bins[46].error = a.bins[46].density = std::numeric_limits<double>::quiet_NaN();
  Model model({a, b}, families);
  auto fit = model.diagnose(z, sig);
  s.check("blended tied flux across arms", fit.profile.flux[0] - 17, 2e-11);
  s.check("blue blended flux", fit.profile.flux[1] - 6, 2e-11);
  s.check("red blended flux", fit.profile.flux[2] - 11, 2e-11);
  s.check("bin-integrated cubic", fit.arms[0].coefficients[3] - 4, 2e-11);
  s.check("signed sky column", fit.arms[0].coefficients[4] + 2.75, 2e-11);
  s.check("zero noiseless residual", fit.chi_squared, 1e-19);
  s.require("bookkeeping", fit.nuisance_count == 7 && fit.used_bins == 161 && fit.arms[0].residuals.size() == 90);
  s.require("covariance dynamic coordinates", fit.covariance && fit.covariance->matrix.n == 5);
  Model duplicate({a, b, a, b}, families);
  auto second = duplicate.diagnose(z, sig);
  s.check("independent repeat shift precision",
          second.redshift_error().value() / fit.redshift_error().value() - std::sqrt(0.5), 1e-10);
  s.check("independent repeat ratio precision",
          second.log10_ratio(2, 0)->error / fit.log10_ratio(2, 0)->error - std::sqrt(0.5), 1e-10);
  s.check("log ratio", fit.log10_ratio(2, 0)->value - std::log10(11. / 17), 1e-11);

  Search options{z_from_shift(-180000), z_from_shift(280000), 30000, 130000, 35000, 400000, 2};
  auto found = search(model, options);
  const auto& mode = found.modes.at(0);
  s.check("off-grid velocity", shift_mps(mode.profile.z) - q, 0.05);
  s.check("off-grid intrinsic dispersion", mode.profile.dispersion_mps - sig, 0.05);
  s.require("refinement improves grid", mode.profile.improvement > found.grid.maximum);
  // Approach the quadratic limit at an interior point.
  auto interval = profile_intervals(model, options, mode, .04);
  s.require("interior contour", interval.z_low.kind == LimitKind::crossing &&
                                    interval.z_high.kind == LimitKind::crossing &&
                                    interval.dispersion_low_mps.kind == LimitKind::crossing &&
                                    interval.dispersion_high_mps.kind == LimitKind::crossing);
  s.check("local shift interval and curvature",
          (interval.z_high.value - interval.z_low.value) / .4 / fit.redshift_error().value() - 1, 0.005);
  s.check("local width interval and curvature",
          (interval.dispersion_high_mps.value - interval.dispersion_low_mps.value) / .4 / fit.dispersion_error().value() -
              1,
          0.005);
}

void correlated(Suite& s) {
  auto arm = panel(500, 15, 33000, 38000);
  const Family line{{500}};
  const auto z = z_from_shift(-11025);
  constexpr double width = 39000;
  arm.degree = 0;
  arm.correlations = {Vector(14, .25), Vector(13, -.18)};
  for (std::size_t i = 0; i < 15; ++i) {
    arm.bins[i].density = 3 + std::sin(i * 2.7);
    if (i < 14) arm.correlations[0][i] += .005 * i;
  }
  inject(arm, line, 5, z, width);
  arm.bins[6].masked = arm.bins[10].masked = true;
  Model model({arm}, {line});
  auto fit = model.diagnose(z, width);
  // Independent dense generalized least squares of the full active
  // covariance, including lag-two pairs across gaps.
  using calx::linalg::Matrix;
  auto response = line_response(arm, line, z, width).density;
  std::vector<std::size_t> rows;
  for (std::size_t i = 0; i < 15; ++i)
    if (!arm.bins[i].masked) rows.push_back(i);
  const auto n = rows.size();
  Matrix covariance(n);
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j <= i; ++j) {
      const auto k = rows[i], l = rows[j];
      const double corr = (k == l) ? 1 : (k - l <= 2 ? arm.correlations[k - l - 1][l] : 0);
      covariance(i, j) = covariance(j, i) = arm.bins[k].error * arm.bins[l].error * corr;
    }
  const auto precision = calx::linalg::inverse(covariance);
  double a = 0, b = 0, d = 0, e = 0, f = 0, g = 0;
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j < n; ++j) {
      const auto k = rows[i], l = rows[j];
      const double w = precision(i, j);
      a += w;
      b += w * response[k];
      d += w * response[k] * response[l];
      e += w * arm.bins[l].density;
      f += w * response[k] * arm.bins[l].density;
      g += w * arm.bins[k].density * arm.bins[l].density;
    }
  double continuum = (e * d - b * f) / (a * d - b * b), flux = (f * a - b * e) / (a * d - b * b);
  s.check("GLS continuum", fit.arms[0].coefficients[0] - continuum, 1e-11);
  s.check("GLS flux", fit.profile.flux[0] - flux, 1e-11);
  s.check("direct GLS residual", fit.chi_squared - (g - continuum * e - flux * f), 1e-10);
  s.check("GLS profile gain", fit.profile.improvement - (model.continuum_chi_squared() - fit.chi_squared), 1e-10);
  s.require("decorrelated innovations", fit.arms[0].innovations != fit.arms[0].residuals);
  arm.correlations[0].assign(14, .98);
  s.require("indefinite correlation matrix", rejects([&] { Model({arm}, {line}); }));
  arm.correlations[0].pop_back();
  s.require("incomplete lag", rejects([&] { Model({arm}, {line}); }));
}

void censored(Suite& s) {
  auto arm = panel();
  const Family line{{500}};
  const auto density = line_response(arm, line, 0, 0).density;
  const double mean = std::accumulate(density.begin(), density.end(), 0.) / density.size();
  double power = 0;
  for (std::size_t i = 0; i < arm.bins.size(); ++i) {
    auto& b = arm.bins[i];
    b.density = 100 - 2 * density[i];
    b.error = 1;
    power += (density[i] - mean) * (density[i] - mean);
  }
  arm.degree = 0;
  Model inactive({arm}, {line});
  auto interval = inactive.flux_limits(0, 0, 0, 4);
  s.require("inactive flux contour at zero", interval.estimate == 0 && interval.low == 0 && interval.zero_penalty == 0);
  s.check("absorption gives one-sided upper limit", interval.high - (std::sqrt(4 + 4 / power) - 2), 1e-12);
  inject(arm, line, 3);
  auto independent = Model({arm}, {line}).flux_limits(0, 0, 0, 4);
  s.check("positive scale contour", independent.low - 1 + 2 / std::sqrt(power), 1e-12);
  s.check("single line null penalty", independent.zero_penalty - power, 1e-10);
  const Family nearby{{500.08}};
  inject(arm, nearby, 2);
  Model blended({arm}, {nearby, line});
  auto bound = blended.flux_limits(0, 0, 1, 4);
  auto fixed = blended.diagnose(0, 0);
  inject(arm, line, -bound.high);
  auto refit = Model({arm}, {nearby}).diagnose(0, 0);
  s.check("blended profile reoptimizes neighbor", refit.chi_squared - fixed.chi_squared - 4, 1e-11);
  s.require("broader with blending", bound.high > independent.high);
  s.require("unknown component", rejects([&] { inactive.flux_limits(0, 0, 1); }));
}

void constraints(Suite& s) {
  const auto tied = bounded_doublet(500, 500.41, .4, 1.6);
  auto a = panel();
  inject(a, {{500}}, 10);
  inject(a, {{500.41}}, 11);
  auto fit = Model({a}, tied).diagnose(0, 0);
  const auto& x = fit.profile.flux;
  s.check("interior of ratio cone", x[0] / 1.4 + x[1] / 2.6 - 10, 1e-10);
  s.check("second component of cone", x[0] * .4 / 1.4 + x[1] * 1.6 / 2.6 - 11, 1e-10);
  inject(a, {{500.41}}, 20);
  auto bound = Model({a}, tied).diagnose(0, 0);
  s.require("one boundary active", bound.profile.flux[0] == 0 && bound.profile.flux[1] > 0);
  s.require("no uncertainty for inactive coordinate",
            !bound.flux(0) && !bound.log10_ratio(0, 1) && !bound.dispersion_error());
  auto negative = panel();
  inject(negative, {{500}}, -9);
  auto clipped = Model({negative}, {{{500}}}).diagnose(0, 0);
  s.require("pure absorption has zero emission", clipped.profile.flux.front() == 0 && clipped.profile.improvement == 0 &&
                                                     !clipped.covariance && !clipped.redshift_error());
  auto duplicate = Model({a}, {{{500}}, {{500}}}).evaluate(0, 0);
  s.require("spectrally identical families", duplicate.support == Support::rank_deficient);
  a.templates.push_back(line_response(a, {{500}}, 0, 0).density);
  s.require("line mimicked by signed column", Model({a}, {{{500}}}).evaluate(0, 0).support == Support::rank_deficient);
}

void aliases(Suite& s) {
  auto arm = panel(500, 121, 41000, 36000);
  const double separation = 1000000;
  const auto secondary = 500 * std::exp(separation / c_mps);
  const Family line{{500}};
  inject(arm, line, 20);
  Model model({arm}, {line, {{secondary}}});
  Search options{z_from_shift(-1.25 * separation), z_from_shift(.25 * separation), 30000, 130000, 45000, 460000, 3};
  auto result = search(model, options);
  s.require("single feature admits two redshifts", result.alias_gap() && *result.alias_gap() < 1e-7);
  const auto& first = result.modes.at(0);
  const auto& second = result.modes.at(1);
  s.check("alias separation", std::abs(shift_mps(first.profile.z) - shift_mps(second.profile.z)) - separation, .1);
  auto interval = profile_intervals(model, options, first);
  s.require("unresolved variance profile", interval.dispersion_low_mps.kind == LimitKind::search_boundary &&
                                               interval.dispersion_low_mps.value == 0 &&
                                               interval.dispersion_high_mps.kind == LimitKind::crossing);
  auto no_support = Model({arm}, {{{495}}}, .9);
  s.require("lost support", no_support.evaluate(0, 0).support == Support::insufficient_response);
  s.require("no usable trial", rejects([&] { scan(Model({arm}, {{{310}}}), options); }));
  // At the red edge of this search the one-sided contour ends rather
  // than crossing the requested threshold.
  Model edge({arm}, {line});
  options.z_max = 0;
  options.z_min = z_from_shift(-160000);
  auto edge_result = search(edge, options);
  auto edge_limits = profile_intervals(edge, options, edge_result.modes.at(0));
  s.require("one-sided scan edge", edge_limits.z_high.kind == LimitKind::search_boundary && edge_limits.z_high.value == 0);
}

void support_boundaries(Suite& s) {
  auto arm = panel(500, 21, 31000, 50000);
  const Family line{{500}};
  inject(arm, line, 7);
  Model model({arm}, {line}, 1.);
  Search options{z_from_shift(-310000), z_from_shift(310000), 22000, 110000, 42000, 700000, 2};
  // A fully captured profile needs a wider panel than this one.
  s.require("complete coverage cannot be assumed", !model.evaluate(0, 0).valid());
  Model restricted({arm}, {line}, .95);
  auto results = search(restricted, options);
  s.require("masked support cells tracked", results.grid.insufficient_response > 0);
  const auto& peak = results.modes.at(0);
  auto broad = profile_intervals(restricted, options, peak, 2 * peak.profile.improvement);
  s.require("profile support boundary", broad.z_high.kind == LimitKind::loss_of_support &&
                                            broad.z_low.kind == LimitKind::loss_of_support && broad.z_low.value < 0 &&
                                            broad.z_high.value > 0);
  s.require("reject peak from different spectrum", rejects([&] {
              auto altered = arm;
              inject(altered, line, 3);
              profile_intervals(Model({altered}, {line}), options, peak);
            }));
  auto smaller = options;
  smaller.step_mps /= 2;
  smaller.dispersion_step_mps /= 2;
  const auto refined = search(restricted, smaller);
  s.check("halve grid spacing", shift_mps(refined.modes.at(0).profile.z) - shift_mps(peak.profile.z), .1);
}

void statistics(Suite& s) {
  auto arm = panel(500, 45, 36000, 47000);
  arm.degree = 0;
  for (auto& b : arm.bins) {
    b.density = 0;
    b.error = 1;
  }
  const Family line{{500}};
  inject(arm, line, .30);
  Search settings{z_from_shift(-120000), z_from_shift(120000), 40000, 0, 40000};
  constexpr std::uint64_t seed = 5241;
  const auto result = calibrate_scan(Model({arm}, {line}), settings, 127, seed);
  // For one line and a constant offset the nonnegative gain has the
  // closed form max(0, dot(y,t-centred))^2 / norm(t-centred)^2.
  std::vector<Vector> templates;
  const auto grid = scan(Model({arm}, {line}), settings);
  for (const auto& trial : grid.ridge) {
    auto t = line_response(arm, line, trial.z, 0).density;
    const double mean = std::accumulate(t.begin(), t.end(), 0.) / t.size();
    for (auto& y : t)
      y -= mean;
    const double norm = std::sqrt(std::inner_product(t.begin(), t.end(), t.begin(), 0.));
    for (auto& y : t)
      y /= norm;
    templates.push_back(std::move(t));
  }
  double max_diff = 0;
  std::size_t count = 0;
  for (std::uint32_t i = 0; i < result.null_maxima.size(); ++i) {
    calx::random::Stream rng(seed, 0, 0, i);
    Vector y(arm.bins.size());
    for (auto& value : y)
      value = rng.normal();
    double best = 0;
    for (const auto& t : templates)
      best = std::max(best, std::inner_product(t.begin(), t.end(), y.begin(), 0.));
    max_diff = std::max(max_diff, std::abs(best * best - result.null_maxima[i]));
    count += (best * best >= result.observed);
  }
  s.check("null distribution against analytic matched filters", max_diff, 1e-12);
  s.check("finite Monte Carlo probability", result.probability - (1. + count) / 128, 1e-14);
  s.require("nontrivial blind search", count > 0 && count < 127);
  s.require("null probability reproducible",
            calibrate_scan(Model({arm}, {line}), settings, 127, seed).null_maxima == result.null_maxima);

  // Independent Gaussian realizations of a resolved high-SNR line.
  const double q = 12763, sig = 55225;
  settings.max_dispersion_mps = 140000;
  settings.candidates = 1;
  std::array<double, 3> mean{}, rms{};
  constexpr unsigned draws = 96;
  auto noiseless = panel(500, 35, 41000, 41000);
  inject(noiseless, line, 9, z_from_shift(q), sig);
  for (unsigned i = 0; i < draws; ++i) {
    auto noisy = noiseless;
    calx::random::Stream rng(seed, 3, 0, i);
    for (auto& b : noisy.bins)
      b.density += rng.normal() * b.error;
    Model model({noisy}, {line});
    const auto peak = search(model, settings).modes.at(0).profile;
    const auto fit = model.diagnose(peak.z, peak.dispersion_mps);
    std::array<double, 3> zscores{(shift_mps(peak.z) - q) / fit.covariance->shift_error(),
                                  (peak.dispersion_mps - sig) / fit.dispersion_error().value(),
                                  (peak.flux[0] - 9) / fit.flux(0)->error};
    for (unsigned j = 0; j < 3; ++j) {
      mean[j] += zscores[j] / draws;
      rms[j] += zscores[j] * zscores[j] / draws;
    }
  }
  for (unsigned j = 0; j < 3; ++j) {
    s.check("injected fit bias in error units", mean[j], .32);
    s.check("injected fit RMS in error units", std::sqrt(rms[j]) - 1, .25);
  }
}

void malformed(Suite& s) {
  auto arm = panel();
  const Family line{{500}};
  const Model model({arm}, {line});
  const double nan = std::numeric_limits<double>::quiet_NaN();
  s.require("redshift above -1", rejects([&] { model.evaluate(-1, 0); }));
  s.require("finite width", rejects([&] { model.evaluate(0, nan); }));
  s.require("positive rest wavelength", rejects([&] { line_response(arm, {{0}}, 0, 0); }));
  s.require("positive family weights", rejects([&] { Model({arm}, {{{500, -1}}}); }));
  s.require("positive kernel weights", rejects([&] {
              auto a = arm;
              a.kernel[0].weight = -1;
              Model({a}, {line});
            }));
  s.require("instrument widths positive", rejects([&] {
              auto a = arm;
              a.bins[2].instrument_mps = 0;
              Model({a}, {line});
            }));
  s.require("ordered bins", rejects([&] {
              auto a = arm;
              std::swap(a.bins[1], a.bins[2]);
              Model({a}, {line});
            }));
  s.require("nonfinite active bin", rejects([&] {
              auto a = arm;
              a.bins[0].density = nan;
              Model({a}, {line});
            }));
  s.require("rank deficient continuum", rejects([&] {
              auto a = arm;
              a.templates = {Vector(a.bins.size(), 1)};
              Model({a}, {line});
            }));
  s.require("unavailable template", rejects([&] {
              auto a = arm;
              a.templates = {{1}};
              Model({a}, {line});
            }));
  s.require("active bin count", rejects([&] { Model({panel(500, 2)}, {line}); }));
  s.require("empty catalogue", rejects([&] { Model({arm}, {}); }));
  s.require("invalid ratio cone", rejects([&] { bounded_doublet(500, 501, 2, 1); }));
  s.require("duplicate endpoints", rejects([&] { search(model, {0, 0}); }));
  s.require("grid budget", rejects([&] { scan(model, {0, 0.1, 0.001}); }));
  s.require("nonempty null", rejects([&] { calibrate_scan(model, {0, .01}, 0, 0); }));
  s.require("no intervals without peak", rejects([&] { profile_intervals(model, {0, .01}, {}); }));
}
} // namespace

int main(int argc, char** argv) {
  if (argc == 2 && std::string_view(argv[1]) == "--sdss") return sdss();
  if (argc != 1) return 2;
  Suite s;
  responses(s);
  multi_arm(s);
  correlated(s);
  censored(s);
  constraints(s);
  aliases(s);
  support_boundaries(s);
  statistics(s);
  malformed(s);
  return s.done();
}
