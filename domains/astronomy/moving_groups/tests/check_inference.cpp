#include <astronomy/moving_groups/fit.hpp>
#include <calx/verification/check.hpp>

#include <string_view>

namespace {
using namespace astronomy::moving_groups;
using calx::verification::Suite;
using Rows = std::vector<Star>;
constexpr double pi = std::numbers::pi;
constexpr double q = 20, scale = q / au_per_year_kms;
constexpr Parameters true_motion{10, -4, 8};

template <class E = std::invalid_argument, class F> void rejects(Suite& s, std::string_view name, F f) {
  bool caught = false;
  try {
    f();
  } catch (const E&) {
    caught = true;
  }
  s.require(name, caught);
}

Rows axes(bool radial) {
  Rows out;
  for (auto d : {Direction{0, 0}, Direction{pi / 2, 0}, Direction{0, pi / 2}}) {
    const auto a = project(d, q, {}, true_motion);
    Star row{d, q, a.pmra, a.pmdec, {.1, scale, scale}};
    if (radial) row.radial = Radial{a.true_radial, 1};
    out.push_back(row);
  }
  return out;
}

void exact(Suite& s) {
  for (bool rv : {false, true}) {
    const Model model{{{q, 1}}, .35};
    FitOptions options;
    options.initial = Parameters{};
    const auto result = fit(Likelihood(axes(rv), model), options);
    s.require("linear Gaussian fit takes one step", result.converged() && result.iterations == 1);
    const auto& covariance = result.covariance.value();
    const double v = (1 + .35 * .35) / (rv ? 3. : 2.);
    for (std::size_t k = 0; k < 3; ++k) {
      s.check("three orthogonal lines of sight", result.value[k] - true_motion[k], 1e-14);
      s.check("velocity uncertainty from independent tangent projections", covariance[k][k] - v, 1e-14);
      s.check("orthogonal covariance", covariance[k][(k + 1) % 3], 1e-14);
    }
    const auto& first = result.evaluation.stars[0];
    s.check("conditional radial mean", first.radial - 10, 2e-14);
    s.check("conditional radial spread", first.radial_sd - .35 / (rv ? std::sqrt(1 + .35 * .35) : 1), 2e-14);
    s.check("propagated group spread",
            parameter_sd(result, first.radial_gradient) - std::sqrt(v) / (rv ? 1 + .35 * .35 : 1), 2e-14);
  }
}

void shared_calibration(Suite& s) {
  // Independent stars along one line of sight. Radial information supplies the third direction.
  // Identical pointing and depth make a frame-spin component exactly confounded with each tangential velocity.
  for (std::size_t n : {1, 25, 400}) {
    Rows rows(n, axes(true).front());
    for (auto& row : rows)
      row.parallax += .05;
    Model model{{{q, 1}}, 0};
    model.spin_sd = .5;
    model.parallax_offset_sd = .08;
    model.radial_offset_sd = .4;
    const auto result = fit(Likelihood(rows, model));
    s.require("cluster and shared systematics", result.converged());
    const auto& cov = result.covariance.value();
    s.check("common radial systematic survives replication", cov[vx][vx] - (1. / n + .16), 3e-12);
    s.check("shared east spin floor", cov[vy][vy] - (1. / n + .25 / (scale * scale)), 2e-13);
    s.check("shared north spin floor", cov[vz][vz] - (1. / n + .25 / (scale * scale)), 2e-13);
    s.check("velocity and spin anticorrelation", cov[vy][spin_z] + .25 / scale, 2e-13);
    s.check("calibration prior is applied only once",
            result.value[parallax_offset] - .05 * (.08 * .08) / (.08 * .08 + .1 * .1 / n), 1e-13);
    s.check("uncertainty of residual offset",
            cov[parallax_offset][parallax_offset] - 1 / (1 / (.08 * .08) + n / (.1 * .1)), 1e-14);
  }
}

Model hierarchy() {
  Model model{gaussian_grid(17.8, 22.2, 20, .72, 40)};
  model.dispersion = .48;
  model.broad_probability = .12;
  model.broad_dispersion = 1.7;
  model.centre_pc = {10, 15, 20};
  model.fit_expansion = true;
  model.parallax_offset_sd = .07;
  model.spin_sd = .04;
  model.radial_offset_sd = .28;
  model.radial_outlier_probability = .13;
  model.radial_outlier_sd = 2.;
  return model;
}
Rows mixed() {
  Rows rows;
  auto m = hierarchy();
  for (int i = 0; i < 11; ++i) {
    const Direction d{.48 * i, -.53 + .103 * i};
    const auto a = project(d, q + .45 * std::cos(i), m.centre_pc, true_motion);
    Star row{
        d, q + .6 * std::cos(i), a.pmra + .5 * std::cos(i), a.pmdec - .3 * std::sin(i), {.37, .31, .46, .56, -.41, -.35}};
    if (i % 3 != 0) row.radial = Radial{a.true_radial + .3 * std::sin(2 * i), .49};
    rows.push_back(row);
  }
  return rows;
}

void information(Suite& s) {
  // Test all nine score and curvature directions including missing radial data, varying
  // projection matrices, correlations and independent radial and velocity mixture labels.
  const Likelihood likelihood(mixed(), hierarchy());
  Parameters p{10.1, -4.2, 8.3, .003, -.03, .012, .018, -.027, .31};
  const auto e = likelihood.evaluate(p);
  s.check("objective-only path", likelihood.objective(p) - e.objective, 0);
  double score_error = 0, hessian_error = 0, rv_error = 0, depth_error = 0;
  for (auto i : likelihood.active()) {
    const double step = i == expansion ? 1.e-6 : 3.e-5;
    auto plus = p, minus = p;
    plus[i] += step;
    minus[i] -= step;
    const auto a = likelihood.evaluate(plus), b = likelihood.evaluate(minus);
    const double derivative = (a.objective - b.objective) / (2 * step);
    score_error = std::max(score_error, std::abs(derivative - e.score[i]) / (1 + std::abs(e.score[i])));
    for (auto j : likelihood.active()) {
      const double derivative = (a.score[j] - b.score[j]) / (2 * step);
      hessian_error =
          std::max(hessian_error, std::abs(derivative + e.information[i][j]) / (1 + std::abs(e.information[i][j])));
    }
    for (std::size_t k = 0; k < likelihood.size(); ++k) {
      const double derivative = (a.stars[k].radial - b.stars[k].radial) / (2 * step);
      const double expected = e.stars[k].radial_gradient[i];
      const double dq = (a.stars[k].parallax - b.stars[k].parallax) / (2 * step);
      const double dd = (a.stars[k].distance - b.stars[k].distance) / (2 * step);
      depth_error = std::max({depth_error, std::abs(dq - e.stars[k].parallax_gradient[i]) / (1 + std::abs(dq)),
                              std::abs(dd - e.stars[k].distance_gradient[i]) / (1 + std::abs(dd))});
      rv_error = std::max(rv_error, std::abs(derivative - expected) / (1 + std::abs(expected)));
    }
  }
  s.check("score against likelihood derivative", score_error, 3e-8);
  s.check("observed information against differentiated scores", hessian_error, 2e-7);
  s.check("posterior radial sensitivity includes changing depth weights", rv_error, 1e-7);
  s.require("uncertain distance reduces velocity information", e.information[vx][vx] < e.complete[vx][vx]);
  s.check("latent parallax and distance gradients", depth_error, 2e-7);
  const auto result = fit(likelihood);
  const auto aa = member_covariance(result, 1, 1), ab = member_covariance(result, 1, 2),
             ba = member_covariance(result, 2, 1);
  const auto& a = result.evaluation.stars[1];
  s.check("exact conditional q times distance", a.parallax_distance + a.parallax * a.distance - 1000, 3e-12);
  s.require("within-source inverse relation", aa[0][1] < 0 && aa[0][0] > a.parallax_sd * a.parallax_sd);
  s.check("total radial uncertainty",
          aa[2][2] - a.radial_sd * a.radial_sd - std::pow(parameter_sd(result, a.radial_gradient), 2), 1e-14);
  s.require("common calibration and motion couple distinct stars", std::abs(ab[2][2]) > 1e-6);
  double asymmetric = 0;
  for (std::size_t i = 0; i < 3; ++i)
    for (std::size_t j = 0; j < 3; ++j)
      asymmetric = std::max(asymmetric, std::abs(ab[i][j] - ba[j][i]));
  s.check("cross-star blocks transpose", asymmetric, 1e-14);
  s.require("profiled cluster likelihood converged", result.converged() && result.decrement <= 1e-5);
  s.require("fit improves likelihood", result.evaluation.objective >= e.objective);
  auto options = FitOptions{};
  options.max_iterations = 1;
  options.initial = p;
  const auto stop = fit(likelihood, options);
  s.require("budget exhaustion suppresses covariance",
            stop.stop == Stop::iteration_limit && !stop.converged() && !stop.covariance);
  rejects<std::domain_error>(s, "no uncertainty from incomplete fit", [&] { parameter_sd(stop, p); });
  auto rows = mixed();
  std::reverse(rows.begin(), rows.end());
  const auto reversed = fit(Likelihood(rows, hierarchy()));
  double diff = 0;
  for (auto i : likelihood.active())
    diff = std::max(diff, std::abs(reversed.value[i] - result.value[i]));
  s.check("catalogue ordering", diff, 3e-11);
  s.require("missing radial has no broad observation label", result.evaluation.stars[0].radial_outlier_probability == 0);
}

void robust(Suite& s) {
  auto rows = Rows(10, axes(true)[0]);
  rows.back().radial->velocity += 20;
  Model model{{{q, 1}}, .1};
  const auto gaussian = fit(Likelihood(rows, model));
  s.check("ordinary fit feels extreme spectroscopy", gaussian.value[vx] - 12, 1e-12);
  model.radial_outlier_probability = .1;
  model.radial_outlier_sd = 18;
  const auto robust = fit(Likelihood(rows, model));
  s.require("radial mixture suppresses outlier", robust.converged() && std::abs(robust.value[vx] - 10) < .015);
  const auto& post = robust.evaluation.stars.back();
  s.require("strongly discrepant radial measurement identified", post.radial_outlier_probability > .999);
  s.require("outlier jitter leaves true radial near the group", std::abs(post.radial - 10) < .03);
  model.radial_outlier_probability = 0;
  model.broad_dispersion = 15;
  model.broad_probability = .05;
  rows.back().radial.reset();
  rows.back().pmra += 30 * scale;
  const auto wide = fit(Likelihood(rows, model));
  s.require("broad motion component handles a transverse outlier", wide.converged() && std::abs(wide.value[vy] + 4) < .04);
  s.require("uncertain individual radial can coexist with precise group", wide.evaluation.stars.back().radial_sd > 14);
  model.radial_outlier_probability = .3;
  const auto without = axes(false);
  const auto a = Likelihood(without, model).evaluate(true_motion);
  model.radial_outlier_probability = 0;
  const auto b = Likelihood(without, model).evaluate(true_motion);
  s.check("missing radial likelihood integrates jitter labels", a.log_likelihood - b.log_likelihood, 0);
  // In between two mixture modes, observed information can be indefinite.
  model.dispersion = .1;
  model.broad_dispersion = 7;
  model.broad_probability = .2;
  const auto angular = axes(true);
  const Likelihood L(angular, model);
  auto near = true_motion;
  near[vx] += 3.8;
  const auto info = L.evaluate(near);
  s.require("indefinite observed curvature", info.information[vx][vx] < 0);
  const auto corrected = fit(L, FitOptions{near});
  s.require("EM fallback ascends to a positive-curvature fit", corrected.converged() && corrected.em_steps >= 1);
  s.check("recovered bulk from EM fallback", corrected.value[vx] - true_motion[vx], 1e-8);
}

void expansion_recovery(Suite& s) {
  Model model{{{q, 1}}, .35};
  model.centre_pc = {46, -4, 5};
  model.fit_expansion = true;
  Parameters truth{31, 5, -8, .017};
  Rows rows;
  for (int j = 0; j < 14; ++j) {
    const Direction direction{.05 * j, -.14 + .02 * j};
    const auto y = project(direction, q, model.centre_pc, truth);
    Star a{direction, q, y.pmra, y.pmdec, {.08, .1, .1}};
    if (j == 4 || j == 12) a.radial = Radial{y.true_radial, .5};
    rows.push_back(a);
  }
  const auto answer = fit(Likelihood(rows, model));
  s.require("partial radial coverage breaks growth degeneracy", answer.converged());
  for (std::size_t k = 0; k < 4; ++k)
    s.check("recovered kinematic coefficients", answer.value[k] - truth[k], 2e-12);
  const auto expected = project(rows[0].direction, q, model.centre_pc, truth);
  s.check("radial prediction for held-out member", answer.evaluation.stars.front().radial - expected.true_radial, 1e-12);
  auto shifted = model;
  shifted.centre_pc = {0, 0, 0};
  const auto transformed = fit(Likelihood(rows, shifted));
  for (std::size_t i = 0; i < 3; ++i)
    s.check("reference shift changes velocity by H delta x",
            transformed.value[i] - truth[i] + truth[3] * model.centre_pc[i], 2e-12);
  s.check("reference shift leaves expansion unchanged", transformed.value[3] - truth[3], 2e-13);
}

void misuse(Suite& s) {
  const Likelihood l(mixed(), hierarchy());
  rejects(s, "zero fit iterations", [&] { fit(l, FitOptions{{}, 0}); });
  rejects(s, "zero stopping tolerance", [&] { fit(l, FitOptions{{}, 1, 0}); });
  rejects(s, "nonfinite model vector", [&] { l.evaluate(Parameters{INFINITY}); });
  rejects<std::out_of_range>(s, "bad star index", [&] { l.star(1000); });
}
} // namespace

int main() {
  Suite s;
  exact(s);
  shared_calibration(s);
  information(s);
  robust(s);
  expansion_recovery(s);
  misuse(s);
  return s.done();
}
