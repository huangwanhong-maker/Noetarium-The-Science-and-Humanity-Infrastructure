#include <astronomy/high_energy/inference.hpp>
#include <iomanip>
#include <iostream>

namespace {
using namespace astronomy::high_energy;
constexpr double unit = 1e-11;
void solve(const std::vector<Observation>& data, int holdout, int mode) {
  std::vector<Observation> train;
  for (auto& d : data)
    if (static_cast<int>(d.instrument) != holdout) train.push_back(d);
  Options opt;
  opt.curved = mode != 0;
  if (mode == 2) opt.log_scale_sd = {.05, .1, .1, .1, .1};
  auto result = fit(train, {std::log(4 * unit), 2.5, .2, 1.}, opt);
  auto s = result.model;
  std::cout << "fit " << holdout << " " << mode << " " << result.deviance << " " << result.penalty << " "
            << s.log_normalization << " " << s.index << " " << s.curvature;
  for (auto x : result.shifts)
    std::cout << " " << x;
  for (auto x : result.covariance.a)
    std::cout << " " << x;
  for (bool energy : {false, true}) {
    auto v = flux(result, .1, 10., energy);
    std::cout << " " << v.flux / unit << " " << v.se / unit;
  }
  std::cout << "\n";
  std::vector<Counts> counts;
  Vector mu;
  double score = 0, pred = 0;
  for (std::size_t i = 0; i < data.size(); ++i) {
    const auto& run = data[i];
    double shift = mode == 2 ? result.shifts[run.instrument] : 0;
    auto expected = fold(run, s, shift);
    for (std::size_t j = 0; j < expected.size(); ++j) {
      auto signal = expected[j].value;
      auto info = profile(run.counts[j], signal);
      if (holdout < 0) {
        std::cout << "bin " << mode << " " << i << " " << j << " " << signal << " " << info.background << " "
                  << info.deviance << "\n";
      } else if (static_cast<int>(run.instrument) == holdout) {
        counts.push_back(run.counts[j]);
        mu.push_back(signal);
        score += info.deviance;
        pred += predictive(run.counts[j], signal, .5, .01);
      }
    }
  }
  if (holdout >= 0) {
    auto a = amplitude(counts, mu, 1.);
    std::cout << "test " << holdout << " " << mode << " " << score << " " << pred << " " << a.estimate << " " << a.lower
              << " " << a.upper << " " << a.deviance << " " << a.null_deviance << "\n";
  }
}
} // namespace

int main() {
  std::vector<Observation> data;
  for (int i = 0; i < 10; ++i) {
    Observation run;
    unsigned int n, m;
    if (!(std::cin >> run.instrument >> n >> m) || n > 200 || m > 200 || run.instrument >= 5) return 1;
    run.counts.resize(n);
    for (auto& v : run.counts)
      if (!(std::cin >> v.on >> v.off >> v.alpha)) return 1;
    run.bins.resize(m);
    for (auto& b : run.bins) {
      if (!(std::cin >> b.low >> b.high >> b.exposure)) return 1;
      b.probability.resize(n);
      for (auto& x : b.probability)
        if (!(std::cin >> x)) return 1;
    }
    run.validate();
    data.push_back(std::move(run));
  }
  std::cout << std::setprecision(17);
  for (int holdout = -1; holdout < 5; ++holdout)
    for (int mode = 0; mode < 3; ++mode)
      solve(data, holdout, mode);
}
