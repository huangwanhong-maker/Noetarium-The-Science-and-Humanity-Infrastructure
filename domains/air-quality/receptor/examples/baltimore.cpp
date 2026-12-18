// Fit chemical factors to early samples and reconstruct mass in later
// samples using contemporaneous chemistry. Later mass is never supplied.
#include <air_quality/receptor/factorization.hpp>
#include <air_quality/receptor/composition.hpp>
#include <air_quality/receptor/mixing.hpp>

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <string_view>

namespace {
using namespace air_quality::receptor;
constexpr std::size_t columns = 10, sulfate = 7;

void read(Rectangular& a) {
  for (auto& x : a.a)
    if (!(std::cin >> x)) throw std::invalid_argument("missing panel data");
}
void emit(std::string_view label, View v) {
  std::cout << label;
  for (double x : v)
    std::cout << ' ' << x;
  std::cout << '\n';
}

void predict(std::size_t experiment, const Panel& train, const Panel& test, const Panel& observed_mass, std::size_t rank,
             double huber) {
  const Options options{550, 5e-3, true, huber};
  const auto runs = starts(train, rank, 3, 38124, options);
  const Fit* best = nullptr;
  for (std::size_t k = 0; k < runs.size(); ++k) {
    const auto& r = runs[k];
    const auto& d = r.diagnostics;
    std::cout << "run " << experiment << ' ' << k << ' ' << r.losses.size() - 1 << ' ' << d.objective << ' ' << d.q << ' '
              << d.stationarity << ' ' << d.inactive << ' ' << d.downweighted << '\n';
    if (!d.inactive && r.converged && (!best || d.objective < best->diagnostics.objective)) best = &r;
  }
  if (!best) throw std::runtime_error("no active stationary fit");
  const auto& m = best->model;
  const auto mass = Mixture(m.contributions.transpose(), observed_mass, 0).fit();
  std::cout << "fit " << experiment << ' ' << rank << ' ' << best->diagnostics.objective << ' ' << best->diagnostics.q
            << ' ' << best->diagnostics.stationarity << ' ' << mass.q << '\n';
  emit("profiles", m.profiles.a);
  emit("contributions", m.contributions.a);
  emit("calibration", mass.contributions);
  if (experiment == 0) {
    for (double width : {0., .2}) {
      auto lo = m.profiles, hi = m.profiles;
      for (auto& x : lo.a)
        x *= 1 - width;
      for (auto& x : hi.a)
        x = std::min(1., x * (1 + width));
      const Composition composition(lo, hi, std::vector<Interval>(rank, {1, 1}));
      Values delta;
      for (std::size_t i = 0; i < test.samples(); ++i)
        delta.push_back(composition.minimum_slack(test, i).value);
      emit("slack", delta);
    }
  }

  for (int scenario = 0; scenario < 3; ++scenario) {
    auto u = test.uncertainty();
    std::vector<bool> available(u.a.size(), true);
    for (std::size_t i = 0; i < test.samples(); ++i) {
      if (scenario == 1) u(i, sulfate) *= 3;
      if (scenario == 2) available[i * columns + sulfate] = false;
    }
    const Panel observed(test.concentration(), u, available);
    for (std::size_t i = 0; i < test.samples(); ++i) {
      const Mixture model(m.profiles, observed, i);
      const auto estimate = model.fit();
      const auto range = model.support(mass.contributions, 4);
      const auto y =
          std::inner_product(estimate.contributions.begin(), estimate.contributions.end(), mass.contributions.begin(), 0.);
      std::cout << "predict " << experiment << ' ' << scenario << ' ' << i << ' ' << estimate.q << ' ' << estimate.rank
                << ' ' << y << ' ' << range.lower.value << ' ' << range.upper.value().value << '\n';
    }
  }
}

void application() {
  std::size_t n, m;
  if (!(std::cin >> n >> m) || n != 438 || m != 144) throw std::invalid_argument("unexpected Baltimore dimensions");
  Rectangular x(n, columns), u(n, columns), test(m, columns), error(m, columns), mass(1, n), unit(1, n);
  read(x);
  read(u);
  read(test);
  read(error);
  read(mass);
  std::fill(unit.a.begin(), unit.a.end(), 1);
  Panel early(x, u), later(test, error), observed_mass(mass, unit);
  predict(0, early, later, observed_mass, 3, std::numeric_limits<double>::infinity());
  predict(1, early, later, observed_mass, 3, 2.5);
  predict(2, early, later, observed_mass, 4, std::numeric_limits<double>::infinity());
}
} // namespace

int main() {
  try {
    std::cout << std::setprecision(17);
    application();
  } catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}
