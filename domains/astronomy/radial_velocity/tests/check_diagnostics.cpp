#include "fixture.hpp"
#include <astronomy/radial_velocity/diagnostics.hpp>

int main() {
  Suite s;
  std::array<double, 5> error{};
  for (auto e : {.05, .42, .83})
    for (auto t : {-.23, 0., 2.1, 17.3})
      for (auto width : {0., .27, 4.7, 6., 15.8}) {
        Orbit base{{6., e, .23}, 9., -.4};
        auto d = partials(base, t, width);
        std::array analytic{d.amplitude, d.omega, d.period, d.eccentricity, d.mean};
        auto change = [&](Index i, double amount) {
          auto p = base;
          std::array fields{&p.amplitude, &p.omega, &p.shape.period, &p.shape.eccentricity, &p.shape.mean};
          *fields[i] += amount;
          return velocity(p, t, width);
        };
        for (Index i = 0; i < error.size(); ++i) {
          double h = 1.e-5;
          auto estimate = (change(i, -2 * h) - 8 * change(i, -h) + 8 * change(i, h) - change(i, 2 * h)) / (12 * h);
          error[i] = std::max(error[i], std::abs(analytic[i] - estimate) / (1 + std::abs(estimate)));
        }
      }
  s.check("instantaneous and integrated dK", error[0], 2e-8);
  s.check("instantaneous and integrated domega", error[1], 2e-8);
  s.check("instantaneous and integrated dP", error[2], 2e-8);
  s.check("instantaneous and integrated de", error[3], 2e-8);
  s.check("instantaneous and integrated dM", error[4], 2e-8);

  auto model = joint();
  auto train = data();
  Series series(train, model);
  auto f = series.fit(shapes);
  auto covariance = local_covariance(series, f.orbits).value();
  s.require("local covariance order", covariance.n == 9);
  s.require("positive definite local covariance", la::cholesky(covariance).positive_definite);
  s.require("allowing orbit motion increases offset uncertainty", covariance(0, 0) > f.covariance(0, 0));
  s.require("zero amplitude singularity", !local_covariance(series, std::array{Orbit{signal, 0, 1.}}));
  s.require("duplicate periods singular", !local_covariance(series, std::array{f.orbits[0], f.orbits[0]}));
  Orbit circ{{3.7, 0, .3}, 7, 1.4};
  auto c = local_covariance(series, std::array{circ});
  s.require("circle uses longitude", c && c->n == 7);
  auto c2 = local_covariance(series, std::array{Orbit{{3.7, 0, 0}, 7, 1.7}}).value();
  s.check("longitude convention independence", c2(6, 6) - (*c)(6, 6), 1e-12);

  auto deleted = leave_one_out(series, shapes);
  double mean = 0, var = 0, score = 0, z = 0;
  for (Index i = 0; i < train.size(); ++i) {
    auto retained = train;
    retained.erase(retained.begin() + i);
    auto independent = Series(retained, model).predict(shapes, std::array{train[i]});
    auto d = deleted[i].value();
    mean = std::max(mean, std::abs(independent.mean[0] - d.mean));
    var = std::max(var, std::abs(independent.covariance(0, 0) - d.sd * d.sd));
    score = std::max(score, std::abs(independent.log_score - d.log_score));
    z = std::max(z, std::abs(independent.chi2 - d.standardized * d.standardized));
  }
  s.check("conditional LOO means match 11 refits", mean, 2e-10);
  s.check("conditional LOO variances match 11 refits", var, 2e-10);
  s.check("conditional LOO scores match 11 refits", score, 2e-10);
  s.check("conditional LOO residuals match 11 refits", z, 2e-10);

  Series rare({{0, 0, .1, 0}, {1, 4, .1, 0}, {2, 3, .1, 1}, {3, 8, .1, 0}}, Model{0, {{}, {}}});
  auto unknown = leave_one_out(rare);
  s.require("only observation in channel", !unknown[2] && unknown[0] && unknown[1] && unknown[3]);
  s.check("white LOO mean", unknown[1]->mean - 4, 1e-12);
  s.check("white LOO variance", unknown[1]->sd * unknown[1]->sd - .015, 1e-12);
  auto changed = train;
  changed[0].value -= 10;
  auto held = leave_one_out(Series(changed, model), shapes);
  s.check("held-out label cannot change conditional prediction", held[0]->mean - deleted[0]->mean, 1e-10);
  rejects<std::domain_error>(s, "invalid deletion design", [&] { leave_one_out(series, std::array{signal, signal}); });
  rejects(s, "invalid partial", [&] { partials({signal, nan_value, 0}, 1); });
  return s.done();
}
