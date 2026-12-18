// See evaluation.md. The Python driver verifies the source and assignment,
// then supplies only the variables used by each example on stdin.
#include <economics/cutoffs/inference.hpp>
#include <iomanip>
#include <iostream>
#include <string>

using namespace economics::cutoffs;

namespace {
void report(const std::string& title, const Estimate& e, Curvature bound = {}) {
  const auto a = confidence(e, bound);
  std::cout << title << ' ' << a.estimate << ' ' << a.se << ' ' << a.bias_bound << ' ' << a.interval.lower << ' '
            << a.interval.upper << ' ' << e.active_clusters << '\n';
}
void municipalities() {
  Series x, y, logpop;
  std::vector<Cluster> province;
  double v, w, l;
  Cluster g;
  while (std::cin >> v) {
    if (!(std::cin >> w >> l >> g)) throw std::runtime_error("incomplete municipality");
    x.push_back(v);
    y.push_back(w);
    logpop.push_back(l);
    province.push_back(g);
  }
  if (!std::cin.eof() || x.size() != 2629) throw std::runtime_error("expected 2,629 complete rows");
  const Sample data{x, y};
  // Fixed full-precision widths from the companion script's rdrobust 2.1.2 fit.
  constexpr Window book{17.23994587632789, 28.57617234833709};
  Design d{book, book};
  d.variance = Variance::nearest;
  auto r = fit(data, d);
  std::cout << "support " << r.left.main.count << ' ' << r.right.main.count << ' ' << r.left.pilot.count << ' '
            << r.right.pilot.count << '\n';
  report("ordinary", r.ordinary);
  report("robust", r.corrected);
  report("log_population", fit({x, logpop}, d).corrected);
  constexpr Curvature scenario{.02, .02};
  report("curvature", r.ordinary, scenario);
  Design trim = d;
  trim.donut = 1;
  report("donut", fit(data, trim).ordinary, scenario);
  report("change", donut_change(data, d, trim.donut), scenario);
  d.variance = Variance::hc0;
  report("province", fit({x, y, {}, province}, d).corrected);
  Design second{{16, 22}, {13, 18}};
  second.degree = 2;
  second.variance = Variance::hc3;
  second.kernel = Kernel::epanechnikov;
  report("asymmetric", fit(data, second).corrected);
  std::vector<Design> grid;
  for (double h : {10., 15., 20., 25.})
    grid.push_back({{h, 1.5 * h}, {h, 1.5 * h}});
  auto b = bandwidths(data, grid, {.95, 100000, 1743});
  std::cout << "critical " << b.critical << '\n';
  for (std::size_t j = 0; j < grid.size(); ++j) {
    auto interval = b.simultaneous[j];
    std::cout << "width_" << int(grid[j].left.h) << ' ' << b.estimates[j] << ' ' << b.se[j] << ' ' << interval.lower << ' '
              << interval.upper;
    for (std::size_t k = 0; k < grid.size(); ++k)
      std::cout << ' ' << b.covariance(j, k);
    std::cout << '\n';
  }
}

void aid() {
  Series x, y, d;
  double a, b, c;
  while (std::cin >> a) {
    if (!(std::cin >> b >> c)) throw std::runtime_error("incomplete enrollment record");
    x.push_back(a);
    y.push_back(b);
    d.push_back(c);
  }
  if (!std::cin.eof() || x.size() != 23132) throw std::runtime_error("expected 23,132 complete rows");
  auto fit_aid = fit({x, y, d}, {{8, 12}, {8, 12}});
  auto& e = fit_aid.corrected;
  auto cs = fieller(e);
  if (!cs.first_stage_separated || cs.regions.size() != 1)
    throw std::runtime_error("unexpected weak first stage in replication data");
  std::cout << "aid_support " << fit_aid.left.main.count << ' ' << fit_aid.right.main.count << ' '
            << fit_aid.left.main.distinct << ' ' << fit_aid.right.main.distinct << '\n';
  std::cout << "joint " << e.jump.outcome << ' ' << e.jump.uptake << ' ' << e.se() << ' ' << std::sqrt(e.var_d) << ' '
            << e.cov_yd << '\n';
  std::cout << "ratio " << cs.point.value() << ' ' << cs.delta_se.value() << ' ' << cs.regions[0].lower << ' '
            << cs.regions[0].upper << '\n';
  Limits binary{1., {.002, .002}};
  auto finite = bounded_confidence(fit_aid.ordinary, binary);
  auto region = bounded_ratio(fit_aid.ordinary, binary, binary);
  if (region.size() != 1) throw std::runtime_error("unexpected bounded ratio shape");
  std::cout << "bounded " << finite.interval.lower << ' ' << finite.interval.upper << ' ' << region[0].lower << ' '
            << region[0].upper << '\n';
  for (double m : {0., .002, .01}) {
    auto t = test_effect(fit_aid.ordinary, .35, {m, m}, {m, m});
    std::cout << "null_" << int(1000 * m) << ' ' << t.estimate << ' ' << t.se << ' ' << t.bias_bound << ' '
              << t.interval.lower << ' ' << t.interval.upper << '\n';
  }
}
} // namespace

int main(int argc, char** argv) try {
  std::cout << std::setprecision(17);
  if (argc == 2 && std::string(argv[1]) == "municipalities")
    municipalities();
  else if (argc == 2 && std::string(argv[1]) == "aid")
    aid();
  else
    throw std::runtime_error("choose municipalities or aid");
} catch (const std::exception& e) {
  std::cerr << e.what() << '\n';
  return 1;
}
