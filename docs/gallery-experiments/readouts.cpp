// Science gallery examples. External records are optional and supplied on stdin.
#include <klimax/criticality/activity.hpp>
#include <physis/geometry/riemann_theta.hpp>
#include <economics/synthetic/envelope.hpp>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string_view>

static void activity() {
  using namespace klimax::criticality::activity;
  std::ofstream time("survival.csv"), count("occupation.csv");
  time << std::setprecision(15) << "time,survival,density\n";
  count << std::setprecision(15) << "count,end,interior\n";
  constexpr int n = 12;
  constexpr double lambda = 2.;
  const Ring ring(n);
  const auto solution = conditioned(ring, lambda);
  const auto middle = observe(ring, interior(ring, lambda, solution).probabilities);
  const auto& end = solution.observables;
  auto state = ring.start((1u << n) - 1);
  double log_survival = 0;
  for (int i = 0; i <= 200; ++i) {
    if (i) {
      auto next = advance(ring, lambda, state, .1);
      log_survival += next.log_survival;
      state = std::move(next.conditional);
    }
    time << i * .1 << ',' << std::exp(log_survival) << ',' << observe(ring, state).density << '\n';
  }
  for (int i = 1; i <= n; ++i)
    count << i << ',' << end.counts[i] << ',' << middle.counts[i] << '\n';
}

// A real slice through two complex tori with the same diagonal periods.
// At zero coupling the characteristic picks odd functions on both factors.
static void theta() {
  using namespace physis::geometry;
  std::ofstream out("theta.csv");
  out << std::setprecision(15) << "x,y,product,coupled\n";
  const PeriodMatrix independent({{{0., .72}, {0., 0.}}, {{0., 0.}, {0., .72}}});
  const PeriodMatrix coupled({{{0., .72}, {.21, .39}}, {{.21, .39}, {0., .72}}});
  for (int i = -56; i <= 56; ++i)
    for (int j = -56; j <= 56; ++j) {
      const double x = j / 112., y = i / 112.;
      PeriodMatrix::Point point{{x, 0}, {y, 0}};
      out << x << ',' << y;
      for (const auto* p : {&independent, &coupled}) {
        auto jet = riemann_theta(*p, point, {{1, 1}, {1, 1}});
        if (jet.log_scale != 0 || jet.tail_bound[0] > 1.e-10) throw std::runtime_error("uncertain theta slice");
        out << ',' << std::abs(jet.scaled_value);
      }
      out << '\n';
    }
}

static void california() {
  using namespace economics::synthetic;
  Panel panel{Rows(38, Series(31)), Rows(1, Series(31)), 19};
  for (auto rows : {&panel.controls, &panel.treated})
    for (auto& row : *rows)
      for (auto& v : row)
        if (!(std::cin >> v)) throw std::invalid_argument("expected complete panel");
  const auto fit0 = fit(panel);
  std::ofstream paths("packs.csv"), bands("donors.csv");
  paths << std::setprecision(15) << "year,observed,synthetic\n";
  for (int i = 0; i < 31; ++i)
    paths << 1970 + i << ',' << fit0.effect.treated[i] << ',' << fit0.effect.synthetic[i] + fit0.effect.baseline << '\n';
  bands << std::setprecision(15) << "tolerance,lower,upper,estimate\n";
  for (int i = 0; i <= 60; ++i) {
    const double tolerance = i * .025;
    const auto band = donor_envelope(panel, fit0.unit.weights, tolerance, fit0.time.weights);
    bands << tolerance << ',' << band.lower << ',' << band.upper << ',' << fit0.effect.estimate << '\n';
  }
}
int main(int argc, char** argv) {
  if (argc == 2 && std::string_view(argv[1]) == "--california")
    california();
  else if (argc == 1) {
    activity();
    theta();
  } else
    return 2;
}
