#include <chemistry/phases/regression.hpp>
#include <calx/verification/check.hpp>
#include <iomanip>
#include <string>

using namespace chemistry::phases::liquid;

// Read one set of paired measurements followed by query temperatures.
// Report the fitted model and the independently computed stable pairs.
static int compare() {
  std::size_t n;
  double alpha;
  if (!(std::cin >> n >> alpha) || n > 10000) return 2;
  std::vector<Observation> data(n);
  for (auto& r : data)
    if (!(std::cin >> r.T >> r.lean >> r.rich)) return 2;
  auto c = calibrate(data, alpha);
  auto& t = c.model.tau;
  std::cout << std::setprecision(16) << t[0][1].a << " " << t[0][1].b << " " << t[1][0].a << " " << t[1][0].b << " "
            << c.weighted_rms << "\n";
  double T;
  while (std::cin >> T) {
    Diagram d(c.model, T, 1024);
    if (d.ties().size() != 1) return 3;
    const auto& p = d.ties().front();
    std::cout << T << " " << p.lean.x << " " << p.rich.x << " " << p.mismatch << " " << d.separate(.5).value().delta_gibbs
              << "\n";
  }
  return std::cin.eof() ? 0 : 2;
}

// A fourth-order excess potential with a possible metastable central well.
struct TwoGaps {
  static constexpr std::size_t count = 2;
  double a;
  template <class S> S operator()(const S&, const std::array<S, 2>& n) const {
    const auto total = n[0] + n[1], x = n[0] / total;
    return total * x * (1 - x) * (a + 8 * (2 * x - 1) * (2 * x - 1));
  }
};

template <class Model> void support(calx::verification::Suite& s, const Diagram<Model>& d) {
  for (auto& t : d.ties()) {
    double below = 0;
    for (int j = 0; j <= 1000; ++j) {
      auto p = d.point(.001 * j);
      below = std::min(below, p.mixing - t.lean.mixing - t.slope * (p.x - t.lean.x));
    }
    s.check("sampled global support", below, 2e-12);
    s.check("equal chemical potentials", t.mismatch, 1e-9);
    s.require("local stability", t.lean.curvature > 0 && t.rich.curvature > 0);
    s.require("pure branch endpoints", !d.separate(t.lean.x) && !d.separate(t.rich.x));
    auto mid = std::lerp(t.lean.x, t.rich.x, .4);
    const auto separated = d.separate(mid);
    s.require("interior phase pair", separated.has_value());
    s.check("lever rule", separated->rich_fraction - .4, 1e-13);
    s.require("gain in free energy", separated->delta_gibbs < 0);
  }
}

int main(int argc, char** argv) {
  if (argc == 2 && std::string(argv[1]) == "--observations") return compare();
  calx::verification::Suite s;
  const double T = 300;
  for (double chi : {1.2, 2., 2.0001, 2.5, 3.6, 9.}) {
    Margules m{{chi}, {chi}};
    Diagram d(m, T);
    s.check("ideal endpoints", d.point(0).mixing + d.point(1).mixing, 1e-14);
    s.check("curvature", d.point(.5).curvature - (4 - 2 * chi), 1e-14);
    if (chi <= 2) {
      s.require("convex, including critical tangency", d.ties().empty() && d.spinodals().empty());
      s.require("one liquid", !d.separate(.5));
    } else {
      s.require("one gap", d.ties().size() == 1 && d.spinodals().size() == 2);
      const auto delta = .5 * std::sqrt(1 - 2 / chi);
      s.check("left spinodal", d.spinodals().front() - (.5 - delta), 2e-13);
      s.check("right spinodal", d.spinodals().back() - (.5 + delta), 2e-13);
      auto& pair = d.ties().front();
      s.check("symmetric binodal", pair.lean.x + pair.rich.x - 1, 1e-11);
      const double x = pair.lean.x;
      s.check("analytic binodal", std::log(x / (1 - x)) + chi * (1 - 2 * x), 2e-12);
      s.check("horizontal tangent", pair.slope, 1e-13);
      s.require("phase ordering", x < d.spinodals().front() && d.spinodals().back() < pair.rich.x);
      support(s, d);
    }
  }
  const Diagram separated(TwoGaps{1}, T), metastable(TwoGaps{4}, T);
  s.require("two stable gaps", separated.ties().size() == 2 && separated.spinodals().size() == 4);
  s.require("stable central well", separated.point(.5).curvature > 0 && !separated.separate(.5));
  s.require("one supporting tie removes two concave intervals",
            metastable.ties().size() == 1 && metastable.spinodals().size() == 4);
  s.require("locally stable central well loses globally",
            metastable.point(.5).curvature > 0 && metastable.separate(.5).has_value());
  support(s, separated);
  support(s, metastable);

  const double h = .002;
  const Margules variable{{1.15, 390}, {1.3, 400}};
  Diagram base(variable, T), hot(variable, T + h), cold(variable, T - h);
  s.require("no branch derivative for pure liquid", !base.temperature_response(0));
  for (auto z : {.25, .35, .55, .75}) {
    auto d = base.temperature_response(z).value();
    auto plus = hot.separate(z).value(), minus = cold.separate(z).value();
    auto diff = [&](double upper, double lower) { return (upper - lower) / (2 * h); };
    s.check("lean composition response", d.lean_per_K - diff(plus.tie.lean.x, minus.tie.lean.x), 1e-10);
    s.check("rich composition response", d.rich_per_K - diff(plus.tie.rich.x, minus.tie.rich.x), 1e-10);
    s.check("lever response", d.rich_fraction_per_K - diff(plus.rich_fraction, minus.rich_fraction), 1e-10);
    s.check("Gibbs slope", d.delta_gibbs_per_K - diff(plus.delta_gibbs, minus.delta_gibbs), 1e-8);
    s.check("heat capacity along equilibrium",
            d.delta_heat_capacity -
                diff(hot.temperature_response(z)->delta_enthalpy, cold.temperature_response(z)->delta_enthalpy),
            1e-7);
  }
  auto v = Diagram(Margules{{1}, {1}}, T).azeotropes({20000, 10000});
  s.require("stable azeotrope", v.size() == 1 && v[0].single_liquid_stable);
  const double azeo = .5 * (1 + std::log(2.));
  s.check("azeotrope composition", v.front().x - azeo, 1e-13);
  s.check("azeotrope pressure", v.front().pressure - 10000 * std::exp(azeo * azeo), 1e-9);
  auto hidden = Diagram(Margules{{3}, {3}}, T).azeotropes({10000, 10000});
  s.require("inaccessible root inside gap", hidden.size() == 1 && !hidden.front().single_liquid_stable);
  s.require("nonisolated roots omitted", Diagram(Margules{}, T).azeotropes({1, 1}).empty());
  s.require("no azeotrope", Diagram(Margules{}, T).azeotropes({1, 2}).empty());
  s.require("end member excluded", Diagram(Margules{{1}, {1}}, T).azeotropes({1, std::exp(1.)}).empty());

  // Generate noiseless tie lines at several temperatures, then refit
  // both interactions together with deliberately unequal residual weights.
  Nrtl<2> example{};
  example.tau[0][1] = {.4, 180};
  example.tau[1][0] = {3., 90};
  example.alpha[0][1] = example.alpha[1][0] = {.25};
  std::vector<Observation> observations;
  for (double temp : {280., 300., 320., 340., 360.}) {
    const auto d = Diagram(example, temp);
    const auto tie = d.ties().at(0);
    observations.push_back({temp, tie.lean.x, tie.rich.x, {1, 2}});
  }
  auto c = calibrate(observations, .25);
  s.check("exact fit", c.weighted_rms, 1e-12);
  s.check("tau 01 intercept", c.model.tau[0][1].a - .4, 2e-10);
  s.check("tau 01 temperature", c.model.tau[0][1].b - 180, 1e-7);
  s.check("tau 10 intercept", c.model.tau[1][0].a - 3, 2e-10);
  s.check("tau 10 temperature", c.model.tau[1][0].b - 90, 1e-7);
  for (std::size_t j = 0; j < observations.size(); ++j) {
    auto& check = c.comparisons[j];
    s.require("fitted branches", check.predicted.size() == 1 && check.curvature[0] > 0 && check.curvature[1] > 0);
    s.check("lean fitted endpoint", check.predicted[0].lean.x - observations[j].lean, 2e-12);
    s.check("rich fitted endpoint", check.predicted[0].rich.x - observations[j].rich, 2e-12);
  }
  observations[1].lean += .001;
  observations[2].rich -= .002;
  auto noisy = calibrate(observations, .25);
  s.require("nonzero residuals", noisy.weighted_rms > 0 && noisy.weighted_rms < .01);
  double sum = 0;
  for (const auto& d : noisy.comparisons)
    sum += d.residual[0] * d.residual[0] + 2 * d.residual[1] * d.residual[1];
  s.check("weighted residual scale", noisy.weighted_rms - std::sqrt(sum / 15), 1e-14);
  auto rejects = [&](std::string name, auto f) {
    try {
      f();
      s.require(name, false);
    } catch (const std::invalid_argument&) {
      s.require(name, true);
    }
  };
  rejects("invalid fraction", [&] { separated.separate(1.1); });
  rejects("insufficient resolution", [&] { Diagram(example, T, 2); });
  rejects("invalid pressure", [&] { separated.azeotropes({INFINITY, 1}); });
  rejects("missing observations", [] { calibrate({}, .3); });
  rejects("repeated temperature", [&] { calibrate(std::array{observations[0], observations[0]}, .3); });
  rejects("invalid nonrandomness", [&] { calibrate(observations, 0); });
  observations[2].weight[0] = 0;
  rejects("invalid weight", [&] { calibrate(observations, .3); });
  observations[2].weight[0] = 1;
  observations[2].rich = observations[2].lean;
  rejects("trivial tie", [&] { calibrate(observations, .3); });
  return s.done();
}
