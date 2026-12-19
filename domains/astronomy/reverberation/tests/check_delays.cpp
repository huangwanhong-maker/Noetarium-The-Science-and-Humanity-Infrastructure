#include "common.hpp"

int main() {
  Suite s;
  const auto data = example();
  std::array grid{Candidate{echo(2), 2.}, Candidate{echo(6), 1.}};
  auto train = std::span(data).first(6), test = std::span(data).subspan(6);
  auto f = assess(grid, train, test);
  auto all = infer(grid, data);
  s.check("chain", f.updated.log_density - all.log_density, 1e-11);
  s.check("joint model weight", f.updated.probability.front() - all.probability.front(), 1e-11);
  std::vector<Epoch> x;
  Vector y;
  for (auto r : test) {
    x.push_back(r.epoch);
    y.push_back(r.value);
  }
  auto first = Conditional(grid[0].model, train);
  auto second = Conditional(grid[1].model, train);
  auto a = first.predict(x), b = second.predict(x);
  double p = 1. / (1 + .5 * std::exp(second.log_density() - first.log_density()));
  s.check("prior odds", f.training.probability[0] - p, 1e-13);
  s.check("score", f.log_score - std::log(p * std::exp(log_score(a, y)) + (1 - p) * std::exp(log_score(b, y))), 1e-11);
  for (std::size_t i = 0; i < x.size(); ++i) {
    s.check("predictive mean", f.moments.mean[i] - p * a.mean[i] - (1 - p) * b.mean[i], 1e-13);
    for (std::size_t j = 0; j < x.size(); ++j) {
      s.check("total covariance",
              f.moments.covariance(i, j) - p * a.covariance(i, j) - (1 - p) * b.covariance(i, j) -
                  p * (1 - p) * (a.mean[i] - b.mean[i]) * (a.mean[j] - b.mean[j]),
              1e-13);
    }
  }
  for (auto& c : grid)
    c.prior *= 1.e273;
  s.check("relative prior", infer(grid, train).log_density - f.training.log_density, 1e-12);
  auto bad = grid;
  bad[0].prior = 0;
  s.require("empty", rejects([&] { infer({}, train); }));
  s.require("zero mass", rejects([&] { infer(bad, train); }));
  bad = grid;
  bad[0].model.bands.pop_back();
  s.require("different contrasts", rejects([&] { infer(bad, train); }));
  std::vector<Candidate> delays;
  for (int j = 0; j < 10; ++j)
    delays.push_back({{2., 1., {{Box{}}, {Box{double(j)}}}}});
  std::vector<Reading> observed;
  for (int j = 0; j < 40; ++j) {
    double value = std::sin(j * j * .4) + .5 * std::cos(j * 1.3);
    observed.push_back({{double(j), 0, .2}, value + 3});
    observed.push_back({{j + 7., 1, .2}, value - 4});
  }
  s.check("lag recovery", infer(delays, observed).probability[7] - 1., 1e-12);
  const std::array repeated{Candidate{echo(), 2}, Candidate{echo(), 1}};
  std::array extreme{Reading{{0, 0, .3}, 1.e10}, Reading{{1, 0, .3}, -1.e10}, Reading{{0, 1, .1}, -5}};
  const auto far = assess(repeated, extreme, std::array{Reading{{2000, 1, .3}, 1}});
  s.check("odds at large residual", far.training.probability[0] - 2. / 3, 1.e-13);
  s.check("small log score with large training loss", far.log_score - log_score(far.moments, Vector{1}), 1e-12);
  return s.done();
}
