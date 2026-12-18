// Historical Pacific temperature reconstruction with synthetic instruments.
// Read the compact extract on stdin, produced by pacific.py.
#include <climate/reconstruction/network.hpp>
#include <climate/reconstruction/skill.hpp>
#include <array>
#include <iomanip>
#include <iostream>
#include <string>

namespace {
using namespace climate::reconstruction;
using namespace tyche::assimilation;
constexpr size_t candidates = 12, points = 16, months = 531;
using Sites = std::vector<size_t>;
struct Deployment {
  std::string name;
  Sites sites;
  bool local = false;
};
constexpr size_t tests = 156, first = 372;
double distance(size_t point, size_t sensor) {
  const double angle = std::numbers::pi / 180;
  double dl = (156. + 8 * point) - (160. + 20 * (sensor % 6));
  return 6371 * std::acos(std::cos(6 * angle) * std::cos(dl * angle));
}
void summarize(const std::string& name, const Verification& check, int lag) {
  const auto v = check.result();
  const auto& a = v.forecast;
  std::cout << "score " << name << ' ' << lag << ' ' << a.count << ' ' << a.bias << ' ' << a.rmse << ' ' << a.spread << ' '
            << a.coverage << ' ' << a.crps << ' ' << v.baseline.rmse << ' ' << v.baseline.crps << ' '
            << v.mse_skill.value() << ' ' << v.crps_skill.value() << '\n';
}

int run(bool detail) {
  Rectangular archive(months, candidates + points), noisy(tests, candidates);
  for (auto* x : {&archive, &noisy})
    for (auto& v : x->a)
      if (!(std::cin >> v) || !std::isfinite(v)) throw std::invalid_argument("missing or nonfinite extract");
  std::cin >> std::ws;
  if (!std::cin.eof()) throw std::invalid_argument("trailing data");
  Matrix error(candidates);
  std::vector<Signal> obs, targets;
  for (size_t i = 0; i < candidates; ++i) {
    obs.push_back({{i}});
    for (size_t j = 0; j < candidates; ++j)
      error(i, j) = .09 * (.65 * (i == j) + .15 * (i / 6 == j / 6) + .2 * (i % 6 == j % 6));
  }
  std::vector<Sites> groups;
  for (size_t i = 0; i < points; ++i) {
    groups.push_back({2 * i, 2 * i + 1});
    for (int lag : {0, 3})
      targets.push_back({{candidates + i, lag}});
  }

  // Choose sites using only complete trajectories ending before 2011.
  std::vector<Trajectories> training;
  std::vector<NetworkCase> nominal, outage;
  const Vector w(targets.size(), 1. / targets.size());
  for (size_t m = 0; m < 12; ++m) {
    const auto& t = training.emplace_back(seasonal(archive, 0, 360, m, targets, obs));
    nominal.emplace_back(t, error, w);
    for (size_t i = 0; i < candidates; ++i) {
      std::vector<bool> up(candidates, true);
      up[i] = false;
      outage.emplace_back(t, error, w, up);
    }
  }
  const std::vector<uint64_t> costs(candidates, 1);
  Design average(nominal, costs);
  const auto factor = Rectangular::from_square(calx::linalg::cholesky(error).l);
  Design robust(std::move(outage), costs, Objective::worst);
  const auto a = average.solve(4), b = robust.solve(4);
  if (!a.exhaustive || !b.exhaustive || a.evaluated != 794 || b.evaluated != 794)
    throw std::runtime_error("unexpected subset enumeration");
  const std::vector<Deployment> designs{{"regular", {1, 4, 7, 10}},
                                        {"greedy", a.greedy.sensors},
                                        {"mean", a.best.sensors},
                                        {"protected", b.best.sensors},
                                        {"local", a.best.sensors, true}};
  std::cout << std::setprecision(15);
  for (const auto& d : designs) {
    if (!d.local) {
      std::cout << "design " << d.name << ' ' << average.evaluate(d.sites).loss << ' ' << robust.evaluate(d.sites).loss;
      for (auto i : d.sites)
        std::cout << ' ' << i;
      std::cout << '\n';
    }
    // Each outage evaluation loops over all four omissions, giving
    // the same conditional weight to each. It is not the design loss.
    for (const bool omit : {false, true}) {
      if (omit && d.local) continue;
      std::array<Verification, 2> metrics;
      std::array<double, 48> expected{};
      double noiseless = 0, measurement = 0;
      const std::string label = d.name + (omit ? "_out" : "");
      for (size_t h = 0; h < tests; ++h) {
        const size_t t = first + h;
        const auto& tr = training[t % 12];
        const auto base = moments(tr.targets);
        std::vector<std::optional<double>> measured;
        for (size_t j = 0; j < candidates; ++j)
          measured.push_back(noisy(h, j));
        const auto actual = sample(archive, t, targets, first, months);
        for (size_t skip = 0; skip < (omit ? d.sites.size() : 1); ++skip) {
          Sites use = d.sites;
          if (omit) use.erase(use.begin() + skip);
          if (!d.local) {
            Vector prior, truth, innovation;
            for (const auto& v : base)
              prior.push_back(v.mean);
            for (const auto& v : actual)
              truth.push_back(v.value());
            auto forecast = moments(tr.predictions);
            for (size_t j = 0; j < candidates; ++j)
              innovation.push_back(archive(t, j) - forecast[j].mean);
            for (const auto& row : replay_error(nominal[t % 12].gain(use), prior, innovation, truth, factor)) {
              noiseless += row.noiseless;
              measurement += row.measurement;
              expected[4 * (t % 12) + skip] += row.expected() / (13 * targets.size());
            }
          }
          const auto input = reports(tr, error, measured, use);
          const std::span<const Reports> block{&input, 1};
          const auto members =
              d.local ? analyze_local(tr.targets, block, groups,
                                      [](size_t g, size_t, size_t i) { return gaspari_cohn(distance(g, i), 2000.); })
                            .members
                      : EnsembleTransform(tr.targets.cols, block).apply(tr.targets);
          const auto prediction = moments(members);
          for (size_t i = 0; i < targets.size(); ++i) {
            const auto& f = prediction[i];
            metrics[i % 2].add(f, base[i], actual[i]);
            if (detail)
              std::cout << "row " << label << ' ' << h << ' ' << skip << ' ' << i << ' ' << f.mean << ' ' << f.variance
                        << '\n';
          }
        }
      }
      if (!d.local) {
        const double n = tests * (omit ? d.sites.size() : 1) * targets.size();
        std::cout << "risk " << label << ' ' << noiseless / n << ' ' << measurement / n << ' '
                  << *std::max_element(expected.begin(), expected.end()) << '\n';
      }
      for (size_t k = 0; k < 2; ++k)
        summarize(label, metrics[k], int(3 * k));
    }
  }
  return 0;
}
} // namespace
int main(int argc, char** argv) {
  try {
    if (argc > 2 || (argc == 2 && std::string(argv[1]) != "--detail"))
      throw std::invalid_argument("usage: example_climate_pacific [--detail]");
    return run(argc == 2);
  } catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}
