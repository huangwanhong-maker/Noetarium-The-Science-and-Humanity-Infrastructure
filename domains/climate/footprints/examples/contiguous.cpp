// The companion check_noaa.py assembles the area graph and typed
// readings from the public files and checks every output section.
#include <climate/footprints/outlook.hpp>
#include <array>
#include <iomanip>
#include <iostream>

using namespace climate::footprints;

namespace {
void estimate(Estimate x) { std::cout << ' ' << x.value << ' ' << x.lower << ' ' << x.upper; }
void catalogue(const Catalogue& cat) {
  std::cout << "counts " << cat.patches.size() << ' ' << cat.links.size() << ' ' << cat.events.size() << '\n';
  for (const auto& v : cat.extents)
    std::cout << "month " << v.active << ' ' << v.largest << ' ' << v.kept << ' ' << v.uncertain << '\n';
  for (const auto& e : cat.events) {
    std::cout << "event " << e.first << ' ' << e.last << ' ' << e.peak_time << ' ' << e.peak << ' ' << e.volume << ' '
              << e.union_weight << ' ' << e.heat << ' ' << e.deficit << ' ' << e.splits << ' ' << e.mergers << ' '
              << e.patches.size() << ' ' << e.sites.size() << '\n';
  }
  std::cout << "labels";
  for (auto id : cat.labels)
    std::cout << ' ' << (id == none ? 0 : cat.patches[id].event + 1);
  std::cout << '\n';
}
void predict(const Network& g, const Reference& ref, const Weather& obs, const Signals& data) {
  const Archive history(g, ref, obs, 1971, 2000);
  for (int y = 2001; y <= 2024; ++y)
    for (unsigned m : {6u, 7u, 8u}) {
      const auto target = observed(g, data.month(y, m));
      const auto uniform = history.predict(obs, y, m, {0, 10});
      const auto weighted = history.predict(obs, y, m, {10, 10});
      std::cout << "outlook " << weighted.dry_share << ' ' << weighted.concentration << ' ' << weighted.effective;
      for (const auto& law : {uniform.law, weighted.law}) {
        const auto s = score(law, target, .15);
        std::cout << ' ' << law.mean() << ' ' << s.probability.value << ' ' << s.crps.value << ' ' << s.brier.value;
      }
      for (const auto& a : weighted.members)
        std::cout << ' ' << a.similarity << ' ' << a.share << ' ' << a.probability;
      std::cout << '\n';
    }
}
void verify(const Network& graph, const Signals& data, std::size_t bins) {
  const auto fit = validate(graph, data, std::array{6u, 7u, 8u}, 1971, 2000, 2001, 2024, .15, bins);
  for (const auto& m : fit.fitted)
    std::cout << "climate " << m.paired.mean() << ' ' << m.paired.variance() << ' ' << m.crossed.mean() << ' '
              << m.crossed.variance() << ' ' << m.separate.mean << ' ' << m.separate.variance << ' '
              << m.separate.law.error() << '\n';
  for (const auto& row : fit.cases) {
    std::cout << "case " << row.year << ' ' << row.month << ' ' << row.observed;
    for (const auto& value : {row.paired, row.crossed, row.separate}) {
      estimate(value.probability);
      estimate(value.crps);
      estimate(value.brier);
    }
    std::cout << '\n';
  }
  for (auto which : {Alternative::crossed, Alternative::separate}) {
    for (auto type : {Loss::crps, Loss::brier}) {
      const auto values = differences(fit, which, type);
      calx::random::Stream stream(82003, 1, 0, 0);
      const auto x = circular_interval(values, 3, 20000, stream);
      std::cout << "resample " << x.mean << ' ' << x.lower << ' ' << x.upper << '\n';
    }
  }
}
} // namespace

int main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  std::size_t n = 0, m = 0;
  if (!(std::cin >> n >> m) || n != 344 || m > n * (n - 1) / 2) return 2;
  std::vector<double> weights(n);
  for (auto& w : weights)
    if (!(std::cin >> w)) return 2;
  std::vector<Edge> edges(m);
  for (auto& [i, j] : edges)
    if (!(std::cin >> i >> j)) return 2;
  std::vector<Observation> fields(n * 12 * 85);
  for (auto& field : fields)
    if (!(std::cin >> field.tx >> field.pr)) return 2;
  const Network network(std::move(weights), std::move(edges));
  const Weather observations(1940, n, std::move(fields));
  std::cout << std::setprecision(17);
  for (std::size_t lag : {1, 0}) {
    const Reference reference(observations, 1941, 1970, {.8, .2, 3, lag, 30});
    const auto data = reference.classify(observations);
    std::cout << "cuts";
    for (unsigned j = 1; j <= 12; ++j)
      for (std::size_t i = 0; i < n; ++i) {
        auto x = reference.at(j, i);
        std::cout << ' ' << x.hot << ' ' << x.dry;
      }
    std::cout << '\n';
    catalogue(track(network, data, 2001, 2024, {10000, 0, .2}));
    if (lag == 1) catalogue(track(network, data, 2001, 2024));
    verify(network, data, 50000);
    if (lag == 1) predict(network, reference, observations, data);
  }
  return 0;
}
