#include "fixture.hpp"
#include <astronomy/radial_velocity/refine.hpp>

int main() {
  Suite s;
  Orbit primary{{7.7, .2, .32}, 17, -.4};
  Orbit additional{{5., .35, tau / 4}, 6, .9};
  std::vector<Datum> rows;
  for (Index k = 0; k < 81; ++k) {
    double t = .73 * k + .15 * std::sin(2.1 * k), width = .1 + .02 * (k % 6);
    double v = velocity(primary, t, width) + velocity(additional, t, width);
    rows.push_back({t, v + (k % 2 ? 17 : -4) + .12 * t, .35 + .1 * (k % 3), k % 2, width});
  }
  Model model{0, {{}, {}}, {}, true};
  Series series(rows, model);
  Grid grid{.05, .31, 52, {0, .35, .7}, 8, 15, 271};
  std::array known{primary.shape};
  auto result = scan(series, grid, known);
  s.require("expected conditional grid size", result.templates == 53 * 17 && result.skipped == 0);
  s.check("recover additional period", result.peaks.front().shape.period - 5., 1e-12);
  s.check("recover eccentricity", result.peaks.front().shape.eccentricity - .35, 1e-14);
  s.check("recover phase", result.peaks.front().shape.mean - tau / 4, 1e-13);
  s.check("exact nested fit", result.peaks.front().improvement - result.null_chi2, 1e-9);
  s.check("profiled null", result.null_chi2 - series.fit(known).chi2, 1e-9);
  s.require("fixed-grid Gaussian replicates", result.null_maxima.size() == 15 && result.exceedances == 0);
  s.check("finite-trial correction", result.false_alarm.value() - 1. / 16, 1e-14);
  auto repeat = scan(series, grid, known);
  s.require("deterministic null", result.null_maxima == repeat.null_maxima);
  auto changed = grid;
  changed.seed++;
  s.require("seed changes replicates", result.null_maxima != scan(series, changed, known).null_maxima);

  double worst = 0;
  for (auto& p : result.grid) {
    auto full = series.fit(std::array{primary.shape, p->shape});
    worst = std::max(worst, std::abs(result.null_chi2 - full.chi2 - p->improvement));
  }
  s.check("projected improvement equals refitting", worst, 1e-8);
  auto exact = series.fit(std::array{primary.shape, additional.shape});
  s.check("two companions amplitude A", exact.orbits[0].amplitude - 17, 1e-10);
  s.check("two companions amplitude B", exact.orbits[1].amplitude - 6, 1e-10);
  s.check("two companions argument of periastron", exact.orbits[1].omega - .9, 1e-11);
  s.check("shared drift", exact.coefficients[2] - .12, 1e-11);
  auto polished =
      refine(series, std::array{Start{{7.695, .21, .29}, .10, .15}, Start{{5.003, .34, 1.54}, .18, .23}}, 5000);
  s.require("simultaneous six-parameter convergence", polished.converged);
  s.check("simultaneous period one", polished.fit.orbits[0].shape.period - 7.7, 1e-6);
  s.check("simultaneous period two", polished.fit.orbits[1].shape.period - 5., 1e-6);
  s.check("simultaneous eccentricity", polished.fit.orbits[1].shape.eccentricity - .35, 1e-6);
  s.check("joint residual norm", polished.fit.chi2, 1e-8);
  auto limited = refine(series, std::array{Start{primary.shape, .10, .15}}, 8);
  s.require("local budget exhaustion reported", !limited.converged);

  Series colored(data(), joint());
  Grid small{.03, .7, 20, {0, .45}, 5};
  auto star = scan(colored, small);
  s.require("no trial p value without trials", !star.false_alarm);
  double discrepancy = 0;
  for (auto& p : star.grid) {
    auto fit = colored.fit(std::array{p->shape});
    discrepancy = std::max(discrepancy, std::abs(star.null_chi2 - fit.chi2 - p->improvement));
  }
  s.check("correlated noise projection", discrepancy, 1e-8);

  std::vector<Datum> even;
  for (int i = 0; i < 20; ++i)
    even.push_back({double(i), std::cos(tau * i / 4.), .1});
  Series cadence(even);
  auto aliased = scan(cadence, Grid{.25, 1., 3, {0}, 1});
  s.require("rank loss at Nyquist and daily frequencies", !aliased.grid[1] && !aliased.grid[3] && aliased.skipped == 2);
  s.require("frequency endpoints kept", aliased.grid.size() == 4 && aliased.grid[0]);
  s.check("alias has equal power", aliased.grid[0]->improvement - aliased.grid[2]->improvement, 1e-9);
  auto circle = refine(cadence, std::array{Start{{4.01, 0, 2.}, .2, .35, 0}});
  s.check("refined circular period", circle.fit.orbits[0].shape.period - 4, 1e-7);
  s.require("circular phase convention", circle.fit.orbits[0].shape.mean == 0);
  auto blank = scan(cadence, Grid{.5, 1., 1, {0}, 1, 4});
  s.require("entire singular grid", blank.peaks.empty() && !blank.false_alarm);
  rejects(s, "empty grid", [&] { scan(series, Grid{.1, .4, 0}); });
  rejects(s, "invalid eccentricity", [&] { scan(series, Grid{.1, .4, 2, {1}}); });
  rejects(s, "reversed frequency bounds", [&] { scan(series, Grid{.4, .1, 1}); });
  rejects(s, "outside frequency interval", [&] { refine(series, std::array{Start{primary.shape, .2, .6}}); });
  rejects(s, "eccentricity bound", [&] { refine(series, std::array{Start{primary.shape, .1, .6, .2}}); });
  rejects(s, "empty refinement", [&] { refine(series, {}); });
  rejects<std::domain_error>(s, "singular known signals", [&] { scan(series, grid, std::array{signal, signal}); });
  double endpoint = .1;
  for (int i = 1; i <= 999; ++i) {
    auto f = i / 1000.;
    if (1 / (1 / f) < f) {
      endpoint = f;
      break;
    }
  }
  auto bound = refine(cadence, std::array{Start{{1 / endpoint, 0, 0}, endpoint, .95, 0}});
  s.require("seed on a frequency boundary", std::isfinite(bound.fit.chi2));
  return s.done();
}
