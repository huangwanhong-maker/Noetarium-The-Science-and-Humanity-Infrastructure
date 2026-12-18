// Read the selected earnings distributions from job_corps.py. The input
// has counts and selected outcomes split by assignment and baseline group.
#include <economics/principal/breakdown.hpp>
#include <economics/principal/earnings.hpp>

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <string_view>

namespace {
using namespace economics::principal;
using Samples = std::vector<Sample>;

Arm arm() {
  std::size_t count, n;
  if (!(std::cin >> count >> n) || n > count || !n || count > 9240) throw std::invalid_argument("invalid arm counts");
  Arm a{count, std::vector<double>(n)};
  for (double& v : a.selected)
    if (!(std::cin >> v) || !(v >= 0 && std::isfinite(v))) throw std::invalid_argument("invalid earnings");
  return a;
}
double rate(const Arm& a) { return static_cast<double>(a.selected.size()) / a.assigned; }

void run(std::size_t id, Samples data, double cap, double lost, bool coarse, bool band = false, double floor = 0) {
  for (auto& g : data) {
    g.caps.lost = lost;
    for (auto* arm : {&g.control, &g.offer}) {
      for (auto& v : arm->selected) {
        v = std::min(v, cap);
        if (coarse) v = 25 * std::floor(v / 25);
      }
    }
  }
  const auto study = band ? Study::confidence(data, {0, cap}, .05, {floor, 1}) : Study::plugin(data, {floor, 1});
  const auto range = study.common();
  std::cout << "common " << id << ' ' << range.lower << ' ' << range.upper << '\n';
  const auto report = [&](std::string_view label, const Bounds& result) {
    std::cout << label << ' ' << id << ' ' << result.lower.value << ' ' << result.upper.value << ' '
              << result.lower.fraction << ' ' << result.upper.fraction << '\n';
  };
  report("mean", mean(study));
  report("positive", benefit(study));
  report("nonnegative", benefit(study, 0, true));
  report("fifty", benefit(study, 50, true));
  if (!band) {
    const auto levels = earnings(study);
    std::cout << "levels " << id << ' ' << levels.control << ' ' << levels.offer << ' ' << levels.always.lower.value << ' '
              << levels.always.upper.value << ' ' << levels.switching.lower.value << ' ' << levels.switching.upper.value
              << '\n';
  }
  if (coarse) {
    report("tenth", quantile(study, .1));
    report("median", quantile(study, .5));
    report("ninetieth", quantile(study, .9));
  }
  if (!band && !coarse && !lost) {
    for (auto& g : data)
      g.caps.lost = 1;
    const auto unconstrained = Study::plugin(data);
    const auto b = mean_at_most(unconstrained, 0);
    const auto g = benefit_at_most(unconstrained, .05);
    if (!b || !g) throw std::domain_error("expected benchmarks to be feasible");
    std::cout << "break " << id << ' ' << b->lost << ' ' << b->added << ' ' << g->lost << ' ' << g->added << '\n';
  }
}
} // namespace

int main() {
  try {
    std::cout << std::setprecision(16);
    Samples data(2);
    Sample pooled{};
    for (std::size_t k = 0; k < data.size(); ++k) {
      auto& g = data[k];
      g.control = arm();
      g.offer = arm();
      const auto append = [](Arm& out, const Arm& in) {
        out.assigned += in.assigned;
        out.selected.insert(out.selected.end(), in.selected.begin(), in.selected.end());
      };
      append(pooled.control, g.control);
      append(pooled.offer, g.offer);
      std::cout << "rates " << k << ' ' << rate(g.control) << ' ' << rate(g.offer) << '\n';
    }
    run(0, {pooled}, 500, 0, false);
    run(1, data, 500, 0, false);
    run(2, data, 500, .01, false);
    run(3, data, 500, 1, false);
    run(4, data, 500, 0, false, true);
    run(5, data, 1000, 0, false);
    run(6, data, 250, 0, false);
    run(7, data, 500, 0, true);
    run(8, data, 500, 1, true, false, .80);
  } catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}
