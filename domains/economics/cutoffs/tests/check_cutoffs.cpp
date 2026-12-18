#include <economics/cutoffs/inference.hpp>
#include <calx/verification/check.hpp>
#include <string>

namespace {
using namespace economics::cutoffs;
using calx::verification::Suite;

template <class Error = std::invalid_argument, class F> bool rejects(F f) {
  try {
    f();
  } catch (const Error&) {
    return true;
  }
  return false;
}
struct Study {
  Series x, y, d;
  std::vector<Cluster> g;
  Sample sample(bool clustered = false) const {
    return {x, y, d, clustered ? std::span<const Cluster>{g} : std::span<const Cluster>{}};
  }
};
Study fixture() {
  Study s;
  for (int i = -25; i <= 25; ++i) {
    s.x.push_back(i);
    s.y.push_back(.2 * i + std::sin(1.7 * i) + (i >= 0 ? 1.3 : .004 * i * i));
    s.d.push_back(i < 0 ? (i % 7 == 0) : (i % 4 != 0));
    s.g.push_back(std::abs(i) % 13 - 6);
  }
  return s;
}
const Design equal{{16, 16}, {16, 16}}, asymmetric{{17, 13}, {14, 20}};

void polynomial(Suite& tests) {
  auto s = fixture();
  auto plain = fit(s.sample(), equal);
  auto baseline = peira::quasi::sharp_discontinuity(s.x, s.y, 0, 16);
  auto fuzzy = peira::quasi::fuzzy_discontinuity(s.x, s.y, s.d, 0, 16);
  tests.check("unadjusted intercept jump against Peira", std::abs(plain.ordinary.jump.outcome - baseline.estimate), 2e-12);
  tests.check("unadjusted ratio against Peira", std::abs(fieller(plain.ordinary).point.value() - fuzzy.estimate), 2e-12);
  tests.require("boundary conventions",
                plain.right.at_cutoff == 1 && plain.left.main.count == 15 && plain.right.main.count == 16);
  tests.require("diagnostics", plain.left.main.distinct == 15 && plain.left.main.nearest == 1 &&
                                   plain.left.main.furthest == 15 && plain.left.ordinary.negative_mass > 0 &&
                                   plain.left.ordinary.effective_n < 15 && plain.left.pilot.max_leverage > 0);
  auto d = equal;
  d.degree = 2;
  auto next = fit(s.sample(), d);
  tests.check("matching h and b reduces correction to a higher order fit",
              std::abs(plain.corrected.jump.outcome - next.ordinary.jump.outcome) +
                  std::abs(plain.corrected.se() - next.ordinary.se()),
              1e-12);
  double largest = 0;
  for (auto kernel : {Kernel::triangular, Kernel::uniform, Kernel::epanechnikov})
    for (int p = 1; p <= 3; ++p) {
      auto w = asymmetric;
      w.degree = p;
      w.kernel = kernel;
      auto r = fit(s.sample(), w);
      for (bool corrected : {false, true}) {
        const auto& weights = (corrected ? r.corrected : r.ordinary).weights;
        for (bool right : {false, true})
          for (int k = 0; k <= p + corrected; ++k) {
            double v = 0;
            for (std::size_t i = 0; i < s.x.size(); ++i)
              if ((s.x[i] >= 0) == right) v += weights[i] * std::pow(s.x[i] / 20, k);
            largest = std::max(largest, std::abs(v - (k ? 0. : (right ? 1. : -1.))));
          }
      }
    }
  tests.check("one-sided polynomial reproduction across degrees, kernels and b/h ratios", largest, 1e-12);
  auto raw = fit(s.sample(true), asymmetric).corrected;
  for (auto& x : s.x)
    x = 8 * x + 5;
  for (auto& y : s.y)
    y = 100 - 2 * y;
  auto updated = fit(s.sample(true), {{136, 104}, {112, 160}, 5}).corrected;
  tests.check("response, score and cutoff re-expression",
              std::abs(updated.jump.outcome + 2 * raw.jump.outcome) + std::abs(updated.se() - 2 * raw.se()) +
                  std::abs(updated.left_load / 64 - raw.left_load),
              1e-11);
  std::reverse(s.x.begin(), s.x.end());
  std::reverse(s.y.begin(), s.y.end());
  std::reverse(s.d.begin(), s.d.end());
  std::reverse(s.g.begin(), s.g.end());
  auto reversed = fit(s.sample(true), {{136, 104}, {112, 160}, 5}).corrected;
  tests.check("permutation and negative cluster IDs", std::abs(updated.cov_yd - reversed.cov_yd), 1e-12);
}

void duplicated(Suite& tests) {
  // Quadratic interpolation on three duplicated support points on each side.
  // At zero the left coefficients are (3,-3,1), the right (1,0,0).
  // Each pair is its predicted value +/- 1, leverage 1/2 per observation.
  Study s;
  for (bool right : {false, true})
    for (int j = 0; j < 3; ++j)
      for (int sign : {-1, 1}) {
        double x = right ? j : -j - 1;
        s.x.push_back(x);
        s.y.push_back((right ? 7 : 3) + 2 * x + 4 * x * x + sign);
        s.d.push_back(right);
        s.g.push_back(2 * j + (sign > 0));
      }
  Design w{{4, 4}, {4, 4}};
  w.kernel = Kernel::uniform;
  auto r = fit(s.sample(), w);
  tests.check("known quadratic jump recovered", std::abs(r.corrected.jump.outcome - 4), 1e-12);
  tests.check("HC0 residual sandwich", std::abs(r.corrected.var_y - 10), 1e-12);
  tests.check("HC0 cross-side paired cluster cancellation", std::abs(fit(s.sample(true), w).corrected.var_y - 7), 1e-12);
  tests.check("exact first stage reduces inversion to sharp limits",
              std::abs(fieller(r.corrected).regions.at(0).lower - confidence(r.corrected).interval.lower), 1e-12);
  tests.require("exact repeated support", r.left.main.distinct == 3 && r.right.at_cutoff == 2 && r.left.main.count == 6);
  tests.check("quadratic curvature attains ordinary bias bound",
              std::abs(r.ordinary.jump.outcome - 4 - 8 * (r.ordinary.left_load - r.ordinary.right_load)), 1e-12);
  tests.check("left linear extrapolation under quadratic curvature", std::abs(r.ordinary.left_load - 5. / 3), 1e-12);
  tests.check("right linear extrapolation under quadratic curvature", std::abs(r.ordinary.right_load - 1. / 6), 1e-12);
  w.variance = Variance::hc2;
  tests.check("HC2 leverage adjustment", std::abs(fit(s.sample(), w).corrected.var_y - 20), 1e-12);
  w.variance = Variance::hc3;
  tests.check("HC3 leverage adjustment", std::abs(fit(s.sample(), w).corrected.var_y - 40), 1e-12);
  w.variance = Variance::nearest;
  w.neighbors = 1;
  tests.check("nearest match excludes self at duplicate scores", std::abs(fit(s.sample(), w).corrected.var_y - 20), 1e-12);
  // Include all equally close observations, spanning multiple distinct values.
  w.neighbors = 2;
  auto matched = fit(s.sample(), w).corrected;
  double err = 0;
  for (std::size_t i = 0; i < s.x.size(); ++i) {
    double sum = 0, n = 0;
    for (std::size_t j = 0; j < s.x.size(); ++j)
      if (i != j && (s.x[i] >= 0) == (s.x[j] >= 0) && std::abs(s.x[i] - s.x[j]) <= 1) {
        sum += s.y[j];
        ++n;
      }
    double v = matched.weights[i] * std::sqrt(n / (n + 1)) * (s.y[i] - sum / n);
    err += std::abs(v - matched.scores[i].outcome);
  }
  tests.check("ties included on both boundaries", err, 1e-12);
}

void inversion(Suite& tests) {
  auto s = fixture();
  auto e = fit(s.sample(true), asymmetric).corrected;
  double max_error = 0;
  auto set = fieller(e);
  for (int j = -70; j <= 70; ++j) {
    double t = .1 * j;
    auto m = test_effect(e, t);
    auto y = s.y;
    for (std::size_t i = 0; i < y.size(); ++i)
      y[i] -= t * s.d[i];
    auto direct = fit({s.x, y, {}, s.g}, asymmetric).corrected;
    max_error = std::max(max_error, std::abs(m.se - direct.se()) + std::abs(m.estimate - direct.jump.outcome));
    if (set.contains(t) != m.interval.contains(0)) max_error = 1;
  }
  tests.check("Fieller inversion vs direct reduced-form regressions on a grid", max_error, 1e-11);
  auto bounded = test_effect(e, -2, {.1, .12}, {.02, .01});
  tests.check("negative effect combines separate curvature bounds",
              std::abs(bounded.bias_bound - .14 * (e.left_load + e.right_load)), 1e-12);
  Estimate a;
  a.fuzzy = true;
  a.jump = {3, 1};
  a.var_y = .2;
  a.var_d = .04;
  auto strong = fieller(a);
  tests.require("bounded region", strong.first_stage_separated && strong.regions.size() == 1 && strong.contains(3));
  a.jump.uptake = 0;
  auto weak = fieller(a);
  tests.require("zero first stage gives two rays", weak.regions.size() == 2 && !weak.contains(0) && weak.contains(-100) &&
                                                       weak.contains(100) && !weak.point && !weak.delta_se);
  a.jump.outcome = 0;
  auto all = fieller(a);
  tests.require("whole line",
                all.regions.size() == 1 && std::isinf(all.regions[0].lower) && std::isinf(all.regions[0].upper));
  a.jump.outcome = 3;
  a.var_d = 0;
  tests.require("empty inversion for fixed zero uptake jump", fieller(a).regions.empty());
  a.var_d = 1;
  a.jump.uptake = tyche::probability::Normal{}.upper_quantile((1 - .95) / 2);
  auto ray = fieller(a);
  tests.require("first-stage limit at zero gives one ray",
                ray.regions.size() == 1 && !ray.contains(-100) && ray.contains(100));
  a.jump = {2, 4};
  a.var_y = a.var_d = 0;
  auto point = fieller(a);
  tests.require("tangent inversion gives singleton",
                point.regions.size() == 1 && point.regions[0].lower == .5 && point.regions[0].upper == .5);
  a.jump = {2e-80, 4e-80};
  a.var_y = a.var_d = 1e-160;
  auto tiny = fieller(a);
  tests.require("scale-invariant small-valued inversion",
                tiny.regions.size() == 1 && tiny.contains(.5) && !tiny.contains(2));
}

void sensitivity(Suite& tests) {
  auto s = fixture();
  auto e = fit(s.sample(), equal).ordinary;
  auto trimmed = equal;
  trimmed.donut = 2;
  auto other = fit(s.sample(), trimmed).ordinary;
  auto change = donut_change(s.sample(), equal, 2);
  tests.check("paired donut shift", std::abs(change.jump.outcome - other.jump.outcome + e.jump.outcome), 1e-12);
  tests.require("paired discontinuities share observations", change.var_y < e.var_y + other.var_y);
  tests.require("joint curvature bound exploits cancellation", change.left_load < other.left_load + e.left_load);
  auto ci = confidence(change, {.03, .01}, .9);
  tyche::probability::Normal normal;
  double coverage = normal.cdf((ci.radius - ci.bias_bound) / ci.se) - normal.cdf((-ci.radius - ci.bias_bound) / ci.se);
  tests.check("least favorable folded Gaussian coverage", std::abs(coverage - .9), 2e-15);
  tests.check("zero-bias critical value", std::abs(confidence(e).radius / e.se() - 1.959963984540054), 1e-13);
  tests.check("large bias one-sided limit",
              std::abs((confidence(e, {1., 1.}).radius - confidence(e, {1., 1.}).bias_bound) / e.se() -
                       normal.upper_quantile(.05)),
              1e-12);
  std::vector<Design> grid{asymmetric, equal};
  auto bonf = bandwidths(s.sample(true), grid);
  tests.check("Bonferroni accounts for two widths", std::abs(bonf.critical - normal.upper_quantile(.0125)), 1e-13);
  auto a = fit(s.sample(true), asymmetric).corrected, b = fit(s.sample(true), equal).corrected;
  auto cov = 0.;
  for (std::size_t i = 0; i < a.scores.size(); ++i)
    cov += a.scores[i].outcome * b.scores[i].outcome;
  tests.check("cross-bandwidth cluster covariance", std::abs(cov - bonf.covariance(0, 1)), 1e-13);
  FamilyOptions options{.95, 40000, 123};
  auto sim = bandwidths(s.sample(true), grid, options);
  tests.require("reproducible joint Gaussian bands",
                sim.critical >= 1.959 && sim.critical < bonf.critical &&
                    sim.critical == bandwidths(s.sample(true), grid, options).critical);
  // More windows than clusters, with an exactly singular covariance.
  grid.assign(15, equal);
  auto repeated = bandwidths(s.sample(true), grid, options);
  tests.check("duplicate specifications act like one comparison", std::abs(repeated.critical - 1.95996398454), .035);
}

void bounded(Suite& tests) {
  auto s = fixture();
  auto unit = fit(s.sample(), equal).ordinary;
  auto cluster = fit(s.sample(true), equal).ordinary;
  auto raw = bounded_confidence(unit, {10, {.1, .2}});
  double sum = 0;
  std::map<Cluster, double> mass;
  for (std::size_t i = 0; i < s.x.size(); ++i) {
    sum += unit.weights[i] * unit.weights[i];
    mass[s.g[i]] += std::abs(unit.weights[i]);
  }
  tests.check("Hoeffding sampling radius for independent rows",
              std::abs(raw.sampling_bound - 10 * std::sqrt(.5 * std::log(40.) * sum)), 1e-12);
  sum = 0;
  for (auto [_, v] : mass)
    sum += v * v;
  tests.check("within-cluster dependence adds absolute weights", std::abs(cluster.range_scale - std::sqrt(sum)), 1e-12);
  tests.require("coarser independent units widen the bound",
                bounded_confidence(cluster, {10, {.1, .2}}).sampling_bound > raw.sampling_bound);
  Limits binary{1, {.03, .02}};
  double ry = raw.sampling_bound + raw.bias_bound;
  auto other = bounded_confidence(unit, binary);
  double rd = other.bias_bound + other.sampling_bound;
  bool ok = true;
  for (double d : {0., .12, 2., -3.})
    for (double y : {0., 5., 9., -12.}) {
      unit.jump = {y, d};
      auto regions = bounded_ratio(unit, {10, {.1, .2}}, binary);
      for (int i = -110; i <= 110; ++i) {
        double t = i * .1;
        bool inside = std::any_of(regions.begin(), regions.end(), [&](Interval a) { return a.contains(t); });
        ok &= inside == (std::abs(y - t * d) <= ry + std::abs(t) * rd);
      }
    }
  tests.require("bounded effect inversion agrees with pointwise tests across signs", ok);
  tests.require("unknown support width rejected", rejects([&] { bounded_confidence(unit, {NAN, {0, 0}}); }));
  tests.require("bounded intervals remain available with zero residual variance",
                bounded_confidence(fit({s.x, Series(s.x.size(), 0)}, equal).ordinary, binary).interval.contains(0));
}

void failures(Suite& tests) {
  auto s = fixture();
  tests.require("uptake required for fuzzy ratios", rejects([&] { fieller(fit({s.x, s.y}, equal).corrected); }));
  tests.require("cluster lengths", rejects([&] { fit({s.x, s.y, s.d, std::span(s.g).first(1)}, equal); }));
  tests.require("missing outcomes outside the bandwidth", rejects([&] {
                  auto bad = s;
                  bad.y[0] = NAN;
                  fit(bad.sample(), equal);
                }));
  auto w = equal;
  w.left.b = 0;
  tests.require("invalid pilot", rejects([&] { fit(s.sample(), w); }));
  w.left.b = 3;
  tests.require("pilot rank", rejects<std::domain_error>([&] { fit(s.sample(), w); }));
  w = equal;
  w.degree = 0;
  tests.require("unsupported polynomial", rejects([&] { fit(s.sample(), w); }));
  w = equal;
  w.kernel = static_cast<Kernel>(909);
  tests.require("unknown kernel", rejects([&] { fit(s.sample(), w); }));
  w = equal;
  w.cutoff = 27;
  tests.require("missing side", rejects<std::domain_error>([&] { fit(s.sample(), w); }));
  w = equal;
  w.variance = Variance::nearest;
  tests.require("independence required by nearest matches", rejects([&] { fit(s.sample(true), w); }));
  w.neighbors = 15;
  tests.require("requested neighbors unavailable", rejects<std::domain_error>([&] { fit(s.sample(), w); }));
  tests.require("one cluster", rejects<std::domain_error>([&] {
                  auto bad = s;
                  std::fill(bad.g.begin(), bad.g.end(), 0);
                  fit(bad.sample(true), equal);
                }));
  auto e = fit(s.sample(), equal).corrected;
  tests.require("negative smoothness", rejects([&] { confidence(e, {-1, 1}); }));
  tests.require("unknown confidence level", rejects([&] { fieller(e, 1); }));
  tests.require("joint covariance checked", rejects([&] {
                  auto bad = e;
                  bad.cov_yd = 100;
                  fieller(bad);
                }));
  tests.require("zero variance cannot be studentized", rejects<std::domain_error>([&] { confidence(Estimate{}); }));
  tests.require("trimming must leave some support", rejects([&] { donut_change(s.sample(), equal, 16); }));
  tests.require("finite grid required", rejects([&] { bandwidths(s.sample(), {}); }));
  std::array<Design, 2> grid{equal, asymmetric};
  tests.require("too few Gaussian draws", rejects([&] { bandwidths(s.sample(), grid, {.95, 3}); }));
  grid[0].cutoff = 1;
  tests.require("no mixing cutoffs", rejects([&] { bandwidths(s.sample(), grid); }));
  Study fragile;
  fragile.x = {-1, -1, -2, -2, -3, 0, 1, 2, 3};
  fragile.y.resize(fragile.x.size(), 1);
  w = equal;
  w.variance = Variance::hc2;
  tests.require("unit-leverage HC2 rejected", rejects<std::domain_error>([&] { fit(fragile.sample(), w); }));
}
} // namespace

int main() {
  Suite checks;
  polynomial(checks);
  duplicated(checks);
  inversion(checks);
  sensitivity(checks);
  bounded(checks);
  failures(checks);
  return checks.done();
}
