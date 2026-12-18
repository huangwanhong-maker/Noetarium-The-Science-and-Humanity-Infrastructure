#pragma once
#include <astronomy/transit_inference/transit_inference.hpp>
#include <iomanip>
#include <iostream>

namespace kepler {
using namespace astronomy::transit_inference;

inline Noise calibrate(const std::vector<Sample>& rows) {
  std::vector<Sample> quiet;
  for (const auto& s : rows)
    if (std::abs(s.time - (125.2336 + 2.47061 * (double(s.segment) - 1))) > .05) quiet.push_back(s);
  std::vector<Noise> grid;
  for (double jitter : {0., 20., 50., 100.}) {
    grid.push_back({jitter * 1e-6});
    for (double sd : {25., 50., 100., 200.})
      for (double days : {.005, .02, .08})
        grid.push_back({jitter * 1e-6, {{sd * 1e-6, days}}});
  }
  const auto scores = compare_noise(quiet, grid);
  std::cout << "grid " << quiet.size() << ' ' << scores.best;
  for (double x : scores.restricted)
    std::cout << ' ' << x;
  std::cout << '\n';
  return grid[scores.best];
}

inline int run() {
  std::cout << std::setprecision(17);
  std::size_t n;
  if (!(std::cin >> n) || n > 20000) return 2;
  std::array<std::vector<Sample>, 2> data;
  for (std::size_t i = 0; i < n; ++i) {
    Sample row;
    std::size_t split;
    if (!(std::cin >> split >> row.segment >> row.time >> row.width >> row.flux >> row.error) || split > 1) return 2;
    data[split].push_back(row);
  }
  const Likelihood sc(data[0], calibrate(data[0]));
  const Likelihood lc(data[1], calibrate(data[1]));
  const std::array box{Bound{&Planet::epoch, 125.2236, 125.2436}, Bound{&Planet::period, 2.469, 2.472},
                       Bound{&Planet::ratio, .10, .16}, Bound{&Planet::impact, .70, .96}, Bound{&Planet::axis, 6., 10.}};
  for (const auto& scenario : {std::array{.4, .26, 0.}, std::array{.52, .06, 0.}, std::array{.52, .06, 1 - 1 / 1.04246}}) {
    const auto [u1, u2, dilution] = scenario;
    const double total = u1 + u2;
    Planet p{2.47061, 125.2336, .128, .84, 8., 0, 0, total * total, u1 / (2 * total), dilution};
    auto model = fit(sc, p, box, {4});
    const auto& q = model.planet;
    std::cout << "fit " << model.converged << ' ' << model.iterations << ' ' << model.rank << ' ' << q.epoch << ' '
              << q.period << ' ' << q.ratio << ' ' << q.impact << ' ' << q.axis << ' ' << model.evaluation.chi2 << ' '
              << model.evaluation.log_likelihood << '\n';
    if (!model.covariance) return 3;
    std::cout << "cov";
    for (double x : model.covariance->a)
      std::cout << ' ' << x;
    std::cout << '\n';
    LimbSurface surface(sc, q, 4);
    auto best = surface.optimum();
    auto avg = surface.average(20);
    std::cout << "limb " << best.chi2 << ' ' << best.q1 << ' ' << best.q2 << ' ' << avg.log_fraction << ' ' << avg.mean.u1
              << ' ' << avg.mean.u2 << ' ' << avg.covariance(0, 0) << ' ' << avg.covariance(0, 1) << ' '
              << avg.covariance(1, 1) << '\n';
    std::cout << "test";
    for (auto order : {4, 12, 32})
      std::cout << ' ' << lc.assess(lc.signal(q, order)).chi2;
    Vector snapshot;
    Passage passage(q);
    for (const auto& s : data[1])
      snapshot.push_back(passage.flux(s.time));
    std::cout << ' ' << lc.assess(snapshot).chi2 << ' ' << model.timing_variance(16) << '\n';
    auto pred = predictive(lc, model, 16);
    std::cout << "predict " << pred.dimensions << ' ' << pred.chi2 << ' ' << pred.log_det_ratio;
    Planet revised = q;
    for (std::size_t i = 0; i < box.size(); ++i) {
      std::cout << ' ' << pred.shift[i];
      revised.*(box[i].field) += pred.shift[i];
    }
    std::cout << ' ' << lc.assess(lc.signal(revised, 16)).chi2 << '\n';
  }
  return 0;
}
} // namespace kepler
