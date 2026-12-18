#include <chemistry/transients/clusters.hpp>
#include <calx/verification/check.hpp>

#include <array>

namespace {
using namespace chemistry::transients;
using calx::verification::Suite;
using Data = std::vector<Trace>;
using Variables = std::vector<Variable>;
constexpr double bad = std::numeric_limits<double>::quiet_NaN();
template <class E = std::invalid_argument, class F> bool rejected(F f) {
  try {
    f();
  } catch (const E&) {
    return true;
  }
  return false;
}

// Simpson integration directly over the elapsed lifetime of the excitation.
// Derivatives are obtained by differentiating the integrand.
Response integral(double t, double center, double sigma, double tau) {
  constexpr int steps = 12000;
  long double upper = std::min(50 * tau, std::max(0., t - center + 12 * sigma));
  std::array<long double, 4> sums{};
  for (int i = 0; i <= steps; ++i) {
    long double elapsed = i * upper / steps, u = (t - center - elapsed) / sigma;
    long double weight = (i == 0 || i == steps) ? 1 : i % 2 ? 4 : 2;
    long double term = weight * std::exp(-elapsed / tau - u * u / 2) * upper /
                       (3 * steps * sigma * std::sqrt(2 * std::numbers::pi_v<long double>));
    sums[0] += term;
    sums[1] += term * elapsed / tau;
    sums[2] += term * (u * u - 1);
    sums[3] += term * u / sigma;
  }
  return {double(sums[0]), double(sums[1]), double(sums[2]), double(sums[3])};
}

void kernels(Suite& s) {
  std::array<double, 4> error{};
  for (double tau : {1e-8, .0005, .008, .025, .1, .7, 2., 100.})
    for (double t : {-.6, -.15, 0., .07, .19, .9, 2.3}) {
      auto [f, ft, fs, fc] = decay(t, .03, .1, tau);
      auto [a, at, as, ac] = integral(t, .03, .1, tau);
      auto diffs = std::array{f - a, ft - at, fs - as, fc - ac};
      for (int i = 0; i < 4; ++i)
        error[i] = std::max(error[i], std::abs(diffs[i]));
    }
  s.check("Gaussian convolution versus 56 direct integrals", error[0], 2e-11);
  s.check("integrated log lifetime derivative", error[1], 2e-11);
  s.check("integrated log width derivative", error[2], 2e-11);
  s.check("integrated center derivative", error[3], 1e-10);
  auto fast = decay(0, 0, 1, 1e-10);
  const double limit = 1 / std::sqrt(2 * std::numbers::pi);
  s.check("sub-pulse limit", fast.value * 1e10 - limit, 1e-13);
  s.check("stable rate sensitivity at scale ratio 1e10", fast.d_log_tau * 1e10 - limit, 1e-13);
  s.check("tiny time shift derivative", fast.d_zero * 1e20 + limit, 1e-13);
  s.check("tiny width derivative", fast.d_log_sigma * 1e10 + limit, 1e-13);
  s.check("pre-pulse tail", decay(-200, 0, 1, .05).value, 0);
  s.check("late tail without overflow", decay(1000, 0, .001, 1000).value - std::exp(-1 + 5e-13), 1e-14);
  s.check("step midpoint", step(2, 2, .5).value - .5, 0);
  s.check("step derivative", step(2, 2, .5).d_zero + 2 * limit, 1e-13);
  s.check("prompt midpoint", prompt(2, 2, .5).value - 1, 0);
  s.check("prompt FWHM", prompt(std::sqrt(2 * std::log(2.)), 0, 1).value - .5, 1e-15);
  s.check("saturated late tail", decay(1.7e308, 0, 1, 1e-308).value, 0);
  auto equal = sequential(1.5, 0, .05, 2, 2);
  s.check("equal-rate convolution limit", equal.second - integral(1.5, 0, .05, 2).d_log_tau, 1e-12);
  s.check("nearly equal rates", sequential(1.5, 0, .05, 2, 2 + 1e-12).second - equal.second, 1e-12);
  double worst = 0;
  for (double t : {-1., 0., 1., 5., 15.})
    for (double a : {1., 4.}) {
      auto b = 5 - a;
      auto c = sequential(t, .03, .2, a, b);
      Pair d{1.3, -2.};
      auto transformed = species(d, a, b);
      double direct = decay(t, .03, .2, a).value * d.first + decay(t, .03, .2, b).value * d.second;
      worst = std::max(worst, std::abs(c.first * transformed.first + c.second * transformed.second - direct));
    }
  s.check("different mechanisms yield the very same trace", worst, 2e-15);
}

Model known() { return {{.48, 3.2}, .13, {.07, -.032, .014}, true, true, true}; }
Variables free_all() { return {{0, .12, 1}, {1, 1.2, 12}, {2, .06, .22}, {3, -.2, .2}, {4, -.15, .15}, {5, -.1, .1}}; }
std::vector<double> spectrum(double x) { return {1 + x * .5, -.7 + x * .2, .3 + x * .15, .26 - .5 * x, .05 - .2 * x}; }
Data synthetic(double noise = 0) {
  Data data;
  for (double x : {-1., -.5, .25, 1.}) {
    Trace t{x, {}};
    for (int i = 0; i < 84; ++i) {
      if ((x < 0 && i % 13 == 4) || (x > 0 && i % 11 == 1)) continue;
      auto time = i < 54 ? -.5 + .035 * i : 1.4 + .36 * (i - 54);
      auto y = evaluate(known(), x, time, spectrum(x));
      double sd = .01 * (1 + .2 * std::cos(i + 3 * x));
      t.points.push_back({time, y + noise * sd * std::sin(i * .37 + x), sd});
    }
    data.push_back(std::move(t));
  }
  return data;
}
Model perturb(Model m, std::size_t j, double amount) {
  if (j < m.lifetimes.size())
    m.lifetimes[j] *= std::exp(amount);
  else if (j == m.lifetimes.size())
    m.sigma *= std::exp(amount);
  else
    m.zero[j - m.lifetimes.size() - 1] += amount;
  return m;
}

void projection(Suite& s) {
  auto data = synthetic(.2);
  Model trial{{.38, 2.7}, .15, {.1, -.02, .03}, true, true, true};
  auto state = project(data, trial);
  double largest = 0, gradient = 0, correction = 0;
  for (std::size_t j = 0; j < trial.parameters(); ++j) {
    constexpr double h = 1e-6;
    auto upper = project(data, perturb(trial, j, h));
    auto lower = project(data, perturb(trial, j, -h));
    double derivative = 0;
    for (std::size_t i = 0; i < state.residual.size(); ++i) {
      auto numeric = (upper.residual[i] - lower.residual[i]) / (2 * h);
      largest = std::max(largest, std::abs(numeric - state.jacobian(i, j)));
      correction = std::max(correction, std::abs(state.jacobian(i, j) - state.sensitivity(i, j)));
      derivative += state.sensitivity(i, j) * state.residual[i];
    }
    gradient = std::max(gradient, std::abs(derivative - (upper.sum_squares - lower.sum_squares) / (4 * h)));
  }
  s.check("full Golub-Pereyra Jacobian by centered differences", largest, 1e-6);
  s.require("nonzero residual changes the exact derivative", correction > .1);
  s.check("objective gradient with projected derivative", gradient, 1e-4);
  auto exact = fit(synthetic(), trial, free_all(), {.absolute_sd = true});
  s.require("joint recovery converges", exact.converged && exact.at_limit.empty() && exact.rank == 6 && exact.covariance);
  s.check("joint recovery residual", exact.profile.sum_squares, 1e-18);
  auto goal = parameters(known()), actual = parameters(exact.profile.model);
  for (std::size_t j = 0; j < goal.size(); ++j)
    s.check("kinetic or IRF coordinate recovered", actual[j] - goal[j], 2e-10);
  double error = 0;
  for (auto& b : exact.profile.bands) {
    auto c = spectrum(b.coordinate);
    for (std::size_t i = 0; i < c.size(); ++i)
      error = std::max(error, std::abs(c[i] - b.amplitudes[i]));
  }
  s.check("signed spectral amplitudes recovered", error, 1e-10);
  s.require("ragged observations preserve order",
            exact.profile.residual.size() == data[0].points.size() * 2 + data[2].points.size() * 2);
  auto partial = fit(data, known(), Variables{{4, -.1, .1}, {0, .3, 1.}});
  s.require("selective nonlinear fitting preserves fixed slope order",
            partial.varied == std::vector<std::size_t>{4, 0} && partial.profile.model.sigma == known().sigma &&
                partial.profile.model.zero[0] == known().zero[0]);
  auto profile = sweep(synthetic(), known(), free_all(), 0, std::array{.35, .48, .55, 3.2});
  s.require("reoptimized physical profile",
            profile[0] && profile[1] && profile[2] && profile[0]->profile.sum_squares > profile[1]->profile.sum_squares &&
                profile[2]->profile.sum_squares > profile[1]->profile.sum_squares && !profile[3]);
  auto fixed = fit(data, known(), {});
  s.require("fixed shape still gives conditional noise", fixed.converged && fixed.rank == 0 && fixed.covariance &&
                                                             fixed.covariance->n == 0 &&
                                                             predict(fixed, 1, .25).standard_error.value() > 0);
  auto interrupted = fit(data, trial, free_all(), {.iterations = 1});
  s.require("iteration budget exhausted", !interrupted.converged && !interrupted.covariance);
}

// Joint finite-difference information is an independent reference for
// eliminating the four amplitude vectors from the covariance calculation.
void covariance(Suite& s) {
  auto data = synthetic(.1);
  auto f = fit(data, known(), free_all(), {.absolute_sd = true});
  s.require("noisy fit covariance available", f.covariance.has_value());
  if (!f.covariance) return;
  const auto& model = f.profile.model;
  auto n = f.profile.residual.size(), p = f.varied.size(), m = model.columns(), d = p + data.size() * m;
  Rectangular joint(n, d);
  std::vector<std::size_t> labels;
  std::size_t row = 0;
  for (std::size_t b = 0; b < data.size(); ++b) {
    const auto& band = f.profile.bands[b];
    auto x = band.coordinate;
    for (auto [t, y, sd] : data[b].points) {
      labels.push_back(std::size_t(std::lround(1000 * (t + 1))));
      for (std::size_t j = 0; j < p; ++j) {
        constexpr double h = 1e-6;
        double upper = evaluate(perturb(model, j, h), x, t, band.amplitudes);
        double lower = evaluate(perturb(model, j, -h), x, t, band.amplitudes);
        joint(row, j) = (upper - lower) / (2 * h * sd);
      }
      for (std::size_t i = 0; i < m; ++i) {
        std::vector<double> basis(m);
        basis[i] = 1;
        joint(row, p + b * m + i) = evaluate(model, x, t, basis) / sd;
      }
      ++row;
    }
  }
  auto full = calx::linalg::normal_inverse(calx::linalg::qr(joint, true));
  auto diff = [&](std::size_t i, std::size_t j, double x) {
    return std::abs(full(i, j) - x) / std::sqrt(full(i, i) * full(j, j));
  };
  double theta = 0, local = 0, cross = 0, mean = 0;
  for (std::size_t i = 0; i < p; ++i)
    for (std::size_t j = 0; j < p; ++j)
      theta = std::max(theta, diff(i, j, (*f.covariance)(i, j)));
  row = 0;
  for (std::size_t b = 0; b < data.size(); ++b) {
    for (std::size_t q = 0; q < data.size(); ++q) {
      auto cov = spectral_covariance(f, b, q).value();
      auto& error = b == q ? local : cross;
      for (std::size_t i = 0; i < m; ++i)
        for (std::size_t j = 0; j < m; ++j)
          error = std::max(error, diff(p + b * m + i, p + q * m + j, cov(i, j)));
    }
    for (auto [t, y, sd] : data[b].points) {
      double v = 0;
      for (std::size_t i = 0; i < d; ++i)
        for (std::size_t j = 0; j < d; ++j)
          v += joint(row, i) * full(i, j) * joint(row, j);
      auto prediction = predict(f, b, t);
      mean = std::max(mean, std::abs(prediction.standard_error.value() / (sd * std::sqrt(v)) - 1));
      ++row;
    }
  }
  s.check("full joint kinetic block", theta, 1e-7);
  s.check("full joint signed amplitude block", local, 1e-7);
  s.check("cross-band covariance", cross, 1e-7);
  s.check("mean standard errors from full joint gradients", mean, 1e-7);
  auto plain = clustered(f, labels, false).value();
  auto adjusted = clustered(f, labels).value();
  // Index 56 is absent in both missingness patterns.
  s.require("cluster rank and size", adjusted.rank == p && adjusted.groups == 83);
  auto g = adjusted.groups;
  s.check("small sample correction includes amplitude parameters",
          adjusted.covariance(0, 0) / plain.covariance(0, 0) - double(g) / (g - 1) * (n - 1) / (n - d), 1e-14);
  auto scaled = fit(data, known(), free_all());
  s.check("relative weights preserve sandwich estimate",
          clustered(scaled, labels)->covariance(1, 1) / adjusted.covariance(1, 1) - 1, 1e-12);
  labels.assign(n, 0);
  s.require("single cluster", rejected([&] { clustered(f, labels); }));
  s.require("truncated labels", rejected([&] { clustered(f, {}); }));
}

void deletions(Suite& s) {
  Model model{{2}, .14};
  Data sample{{0, {}}};
  std::vector<std::size_t> labels;
  for (int i = 0; i < 60; ++i) {
    double t = .15 * i - .6;
    sample[0].points.push_back({t, 1.2 * decay(t, 0, .14, 2).value + .3 + .03 * std::sin(i)});
    labels.push_back(3 + std::size_t(i) % 5);
  }
  Variables vary{{0, .1, 8}};
  auto jk = jackknife(sample, model, vary, labels);
  s.require("jackknife all clusters", jk.rank == 1 && jk.deletions.size() == 5 && jk.covariance);
  if (!jk.covariance) return;
  double differences = 0;
  for (auto& a : jk.deletions)
    for (auto& b : jk.deletions)
      differences += std::pow(a.shift->at(0) - b.shift->at(0), 2);
  s.check("jackknife covariance via pairwise differences", (*jk.covariance)(0, 0) - differences * 4 / 50, 1e-14);
  auto reduced = sample;
  auto& points = reduced[0].points;
  for (int i = 59; i >= 0; --i)
    if (labels[i] == 4) points.erase(points.begin() + i);
  auto ref = fit(reduced, model, vary);
  s.require("sorted deletion labels and point counts", jk.deletions[1].label == 4 && jk.deletions[1].removed == 12);
  s.check("jackknife reoptimizes on retained set",
          jk.deletions[1].shift->at(0) - std::log(ref.profile.model.lifetimes[0] / jk.full.profile.model.lifetimes[0]),
          1e-7);
  labels.assign(60, 0);
  labels.back() = 1;
  auto incomplete = jackknife(sample, model, vary, labels);
  s.require("insufficient observations in one deletion",
            !incomplete.deletions[0].shift && incomplete.deletions[1].shift && !incomplete.covariance);
  s.require("missing deletion labels", rejected([&] { jackknife(sample, model, vary, {}); }));
  s.require("fixed model with no shared uncertainty", rejected([&] { jackknife(sample, model, {}, labels); }));
}

void invariance(Suite& s) {
  auto data = synthetic(.1);
  auto original = known();
  auto seed = original;
  auto reordered = original;
  std::swap(reordered.lifetimes[0], reordered.lifetimes[1]);
  auto first = project(data, seed);
  auto second = project(data, reordered);
  s.check("exchangeable pole labels preserve fitted residuals", first.sum_squares - second.sum_squares, 1e-11);
  s.check("exchangeable poles permute spectral coefficients", first.bands[1].amplitudes[0] - second.bands[1].amplitudes[1],
          1e-12);

  auto fit1 = fit(data, seed, free_all());
  for (auto& trace : data)
    for (auto& pt : trace.points) {
      pt.time *= 1e-12;
      pt.signal *= 1e-3;
      pt.sd *= 1e-3;
    }
  for (auto& tau : seed.lifetimes)
    tau *= 1e-12;
  seed.sigma *= 1e-12;
  for (auto& v : seed.zero)
    v *= 1e-12;
  auto vars = free_all();
  for (auto& v : vars) {
    v.low *= 1e-12;
    v.high *= 1e-12;
  }
  auto fit2 = fit(data, seed, vars);
  s.require("mixed-unit profile remains identifiable", fit1.covariance && fit2.covariance && fit2.rank == fit1.rank);
  if (!fit1.covariance || !fit2.covariance) return;
  s.check("weighted residual sum in converted units", fit1.profile.sum_squares - fit2.profile.sum_squares, 1e-10);
  double worst = 0;
  for (std::size_t i = 0; i < vars.size(); ++i) {
    double ratio = i <= 2 ? 1. : 1e24;
    auto relative = ratio * (*fit2.covariance)(i, i) / (*fit1.covariance)(i, i);
    worst = std::max(worst, std::abs(relative - 1));
  }
  s.check("log and absolute covariance coordinates after unit conversion", worst, 1e-7);
  auto p1 = predict(fit1, 1, 2.5), p2 = predict(fit2, 1, 2.5e-12);
  s.check("prediction uncertainty carries signal units", 1e3 * p2.standard_error.value() / p1.standard_error.value() - 1,
          1e-7);
  Trace center = synthetic().front();
  center.coordinate = 0;
  auto unsupported = fit(Data{center}, original, Variables{{4, -.2, .2}});
  s.require("zero-width spectral interval cannot resolve time-zero slope",
            unsupported.rank == 0 && !unsupported.covariance);
}

void failures(Suite& s) {
  Model tail{{2}, .02, {0}, false, false, false};
  Trace late{0, {}};
  for (int i = 1; i <= 8; ++i)
    late.points.push_back({double(i), std::exp(-i * .5)});
  auto offset = fit(Data{late}, tail, Variables{{2, -.1, .1}});
  s.require("time shift is pure amplitude in the late tail", offset.rank == 0 && !offset.covariance);
  s.require("rank loss suppresses errors", !spectral_covariance(offset, 0, 0) && !predict(offset, 0, 7.).standard_error);
  auto compressed = tail;
  compressed.lifetimes[0] = .8;
  auto boundary = fit(Data{late}, compressed, Variables{{0, .3, 1}});
  s.require("fit at upper lifetime bound", boundary.at_limit == std::vector<std::size_t>{0} && !boundary.covariance);
  for (auto& v : late.points)
    v.signal = 0;
  auto flat = fit(Data{late}, tail, Variables{{0, .1, 4}});
  s.require("zero spectra carry no lifetime information", flat.rank == 0 && !flat.covariance);
  s.require("empty observations", rejected([&] { fit({}, tail, {}); }));
  s.require("empty lifetime vector", rejected([&] { project(Data{late}, Model{{}, 1}); }));
  s.require("insufficient points for linear solve", rejected([&] { project(Data{{0, {}}}, tail); }));
  s.require("no residual degrees of freedom", rejected([&] { fit(Data{{0, {{0, 1}}}}, tail, {}); }));
  s.require("nonpositive deviation", rejected([&] { project(Data{{0, {{0, 1, 0}}}}, tail); }));
  s.require("nonfinite signal", rejected([&] { project(Data{{0, {{0, bad}}}}, tail); }));
  s.require("nonfinite coordinate", rejected([&] { project(Data{{bad, {{0, 1}}}}, tail); }));
  s.require("nonfinite delay", rejected([&] { decay(bad, 0, .1, 1); }));
  s.require("invalid sigma", rejected([&] { decay(0, 0, 0, 1); }));
  s.require("invalid lifetime", rejected([&] { decay(0, 0, .1, -1); }));
  s.require("singular species conversion", rejected([&] { species({1, 2}, 1, 1); }));
  s.require("amplitude count", rejected([&] { evaluate(tail, 1, 1, {}); }));
  s.require("dependent modes", rejected<std::domain_error>([&] { project(Data{late}, Model{{2, 2}, .02}); }));
  s.require("seed on bound", rejected([&] { fit(Data{late}, tail, Variables{{0, 2, 8}}); }));
  s.require("nonpositive lower bound", rejected([&] { fit(Data{late}, tail, Variables{{0, -1, 3}}); }));
  s.require("duplicate variable", rejected([&] { fit(Data{late}, tail, Variables{{0, 1, 3}, {0, 1, 4}}); }));
  s.require("bad variable index", rejected([&] { fit(Data{late}, tail, Variables{{3, -1, 1}}); }));
  s.require("bad tolerance", rejected([&] { fit(Data{late}, tail, {}, {.rank_tolerance = bad}); }));
  s.require("empty sweep", rejected([&] { sweep(Data{late}, tail, {}, 0, {}); }));
}
} // namespace

int main() {
  Suite s;
  kernels(s);
  projection(s);
  covariance(s);
  deletions(s);
  invariance(s);
  failures(s);
  return s.done();
}
