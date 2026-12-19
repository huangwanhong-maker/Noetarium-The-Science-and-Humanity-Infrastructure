#include <klimax/passages/conditioned.hpp>
#include <klimax/passages/excursions.hpp>
#include <array>
#include <iomanip>
#include <iostream>

namespace {
using namespace klimax::passages;
using enum Region;

constexpr std::size_t train = 52 * 12, length = 26 * 12, n = 6;
using Record = std::array<std::size_t, train + length>;
const Partition bins = {source, interior, interior, interior, interior, target};

struct Model {
  Vector january;
  std::vector<Table> transition;
};

void normalize(Vector& x) {
  const double z = std::accumulate(x.begin(), x.end(), 0.);
  for (auto& a : x)
    a /= z;
}

Model fit(const Record& series, int kind) {
  Table pooled(n, Vector(n, .05));
  Model m{Vector(n, .5), std::vector<Table>(12, Table(n, Vector(n)))};
  for (std::size_t t = 0; t < train; ++t) {
    const auto i = series[t];
    if (t % 12 == 0) m.january[i] += 1;
    if (t + 1 == train) break;
    const auto j = series[t + 1];
    pooled[i][j] += 1;
    m.transition[t % 12][i][j] += 1;
  }
  normalize(m.january);
  for (auto& row : pooled)
    normalize(row);
  for (auto& month : m.transition) {
    for (std::size_t i = 0; i < n; ++i) {
      if (kind == 0)
        month[i] = pooled[i];
      else {
        for (std::size_t j = 0; j < n; ++j)
          month[i][j] += 8 * pooled[i][j];
        normalize(month[i]);
      }
    }
  }
  return m;
}

void print(const char* key, int kind, int index, const Vector& x) {
  std::cout << key << ' ' << kind << ' ' << index;
  for (double v : x)
    std::cout << ' ' << v;
  std::cout << '\n';
}

void monitor(const Model& model, const Record& series, int kind, int stride, int phase) {
  Chain chain{model.january, {}};
  Table report(length, Vector(n, 1));
  int observed = 0;
  bool ready = false;
  for (std::size_t t = 0; t < length; ++t) {
    if (t + 1 < length) chain.step.push_back(model.transition[t % 12]);
    if (t % stride != std::size_t(phase) && t != 0 && t + 1 != length) continue;
    auto i = series[train + t];
    report[t].assign(n, 0);
    report[t][i] = 1;
    if (bins[i] == source) ready = true;
    if (ready && bins[i] == target) {
      ++observed;
      ready = false;
    }
  }
  const auto law = condition(chain, report);
  const auto tally = excursions(law.posterior, bins);
  const auto flow = paths(law.posterior, bins);
  const int id = stride * 100 + phase;
  print("passages", kind, id, {double(observed), law.log_evidence, tally.mean, tally.variance, flow.expected_steps});
  print("law", kind, id, tally.count);
  print("duration", kind, id, tally.duration);
  print("entries", kind, id, flow.entries);
}

// Competing first hits in the next six months, starting from measured
// intermediate states only. A later cold hit cannot undo an earlier warm hit.
void forecast(const Model& m, const Record& series, int kind) {
  for (std::size_t t = 0; t + 6 < length; ++t) {
    auto i = series[train + t];
    if (bins[i] != interior) continue;
    Chain chain{Vector(n), {}};
    chain.initial[i] = 1;
    int outcome = 2;
    for (std::size_t k = 0; k < 6; ++k) {
      chain.step.push_back(m.transition[(t + k) % 12]);
      auto next = bins[series[train + t + k + 1]];
      if (outcome == 2 && next != interior) outcome = next == source ? 0 : 1;
    }
    const auto f = first_visit(chain, bins);
    print("forecast", kind, int(t),
          {std::accumulate(f.source.begin(), f.source.end(), 0.), std::accumulate(f.target.begin(), f.target.end(), 0.),
           f.unresolved, double(outcome)});
  }
}
} // namespace
int main() try {
  std::cout << std::setprecision(17);
  Record series{};
  for (auto& i : series) {
    int anomaly;
    if (!(std::cin >> anomaly) || anomaly < -500 || anomaly > 500)
      throw std::invalid_argument("expected 936 anomalies in hundredths");
    i = anomaly <= -80 ? 0 : anomaly < -40 ? 1 : anomaly < 0 ? 2 : anomaly < 40 ? 3 : anomaly < 80 ? 4 : 5;
  }
  for (int kind : {0, 1}) {
    auto model = fit(series, kind);
    forecast(model, series, kind);
    for (int stride : {1, 3, 6, 12})
      for (int phase = 0; phase < stride; ++phase)
        monitor(model, series, kind, stride, phase);
  }
  std::cin >> std::ws;
  return std::cin.eof() ? 0 : 1;
} catch (const std::exception& e) {
  std::cerr << e.what() << '\n';
  return 1;
}
