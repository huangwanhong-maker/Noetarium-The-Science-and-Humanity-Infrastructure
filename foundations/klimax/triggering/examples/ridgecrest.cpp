// Read selections from ridgecrest.py. All times are days after the
// reference UTC second. Nothing here is an operational seismic forecast.
#include <klimax/triggering/calibration.hpp>
#include <klimax/triggering/evidence.hpp>
#include <calx/random/stream.hpp>

#include <algorithm>
#include <array>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <stdexcept>
#include <vector>

namespace {
using namespace klimax::triggering;

std::vector<Kernel> menu() {
  return {Kernel(5. / 1440), Kernel(1. / 24), Kernel(0.25),
          Kernel(1),         Kernel(7),       Kernel({{1, 5. / 1440}, {1, 1. / 24}, {1, 0.25}, {1, 1}})};
}

Window schedule(int background, double a, double b) {
  if (background == 0) return Window(a, b);
  if (background == 1) return Window(a, {{b, 0, {0, 0.1, 1}}});
  if (a != 2 || b != 30) throw std::logic_error("stratification is training only");
  return Window(a, {{4, 0}, {8, 1}, {16, 2}, {30, 3}});
}

void run(int id, int mode, const Values& times, std::size_t repetitions) {
  const auto train = std::lower_bound(times.begin(), times.end(), 2.);
  const auto test = std::lower_bound(times.begin(), times.end(), 30.);
  if (train == test || test == times.end()) throw std::invalid_argument("need events on each side of the split");
  const auto kernels = menu();
  const Catalogue data(schedule(mode, 2, 30), Values(train, test), Values(times.begin(), train));
  const auto selection = select(data, kernels);
  const auto j = selection.index;
  const Likelihood trained(data, kernels[j]);
  const auto& opt = selection.best;
  const auto support = trained.support(3.84145882069);
  const auto trace = trained.evaluate(opt.model);
  const auto fraction = std::accumulate(trace.trigger_probability.begin(), trace.trigger_probability.end(), 0.) /
                        static_cast<double>(data.times().size());
  std::cout << "train " << id << ' ' << mode << ' ' << data.times().size() << ' ' << j << ' ' << opt.model.mass << ' '
            << opt.log_likelihood << ' ' << selection.statistic() << ' ' << support.lower << ' ' << support.upper.value()
            << ' ' << fraction << ' ' << *trace.exponential_distance() << ' ' << trained.exposure() << ' '
            << opt.information;
  for (auto r : opt.model.rates)
    std::cout << ' ' << r;
  std::cout << '\n';

  if (repetitions && (id == 0 || id == 2)) {
    calx::random::Stream random(18103, id, mode, 0);
    const auto result = calibrate(data, kernels, repetitions, random);
    std::cout << "null " << id << ' ' << mode << ' ' << result.exceedances << ' ' << result.null_statistics.size() << ' '
              << result.probability() << '\n';
  }

  // Disjoint time strata have no specified extrapolation law.
  if (mode == 2) return;
  const Catalogue later(schedule(mode, 30, 90), Values(test, times.end()), Values(times.begin(), test));
  const auto poisson = trained.profile(0).model;
  // Fix before testing. A small Poisson share makes every candidate
  // positive even when a fitted background rate is on the boundary.
  std::vector<Alternative> fixed;
  for (const auto& k : kernels) {
    const auto f = Likelihood(data, k).fit();
    auto model = f.model;
    model.mass *= 0.95;
    model.rates[0] = 0.95 * model.rates[0] + 0.05 * poisson.rates[0];
    fixed.push_back({k, model, 1});
  }
  const Likelihood held(later, kernels[j]);
  const auto scored = held.evaluate(fixed[j].model);
  const auto control = held.evaluate(poisson);
  const Evidence evidence(later, fixed);
  double max_log_e = evidence.terminal().log_e();
  for (const auto& p : evidence.path())
    max_log_e = std::max(max_log_e, p.log_e());
  std::cout << "test " << id << ' ' << mode << ' ' << later.times().size() << ' '
            << scored.log_likelihood - control.log_likelihood << ' ' << *scored.exponential_distance() << ' '
            << scored.terminal << ' ' << evidence.terminal().log_e() << ' ' << max_log_e << ' '
            << evidence.first_crossing(0.05).value_or(-1) << '\n';
  for (const auto& component : evidence.confidence(kernels, 0.05)) {
    std::cout << "band " << id << ' ' << mode << ' ' << component.kernel << ' ' << component.interval.lower << ' '
              << component.interval.upper.value() << '\n';
  }
}
} // namespace

int main() {
  try {
    std::cout << std::setprecision(16);
    std::size_t repetitions;
    if (!(std::cin >> repetitions) || repetitions > 50000) throw std::invalid_argument("invalid simulation count");
    for (int id = 0; id < 5; id++) {
      std::size_t n;
      if (!(std::cin >> n) || !n || n > 50000) throw std::invalid_argument("expected five catalogue selections");
      Values times(n);
      for (auto& t : times)
        if (!(std::cin >> t) || !(t >= 0 && t < 90)) throw std::invalid_argument("unexpected time");
      if (!std::is_sorted(times.begin(), times.end())) throw std::invalid_argument("need sorted event times");
      for (int mode = 0; mode < (id == 0 || id == 2 ? 3 : 2); mode++)
        run(id, mode, times, repetitions);
    }
  } catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}
