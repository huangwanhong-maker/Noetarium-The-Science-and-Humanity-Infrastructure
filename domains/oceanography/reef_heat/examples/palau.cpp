#include <oceanography/reef_heat/reconcile.hpp>
#include <oceanography/reef_heat/transfer.hpp>
#include <iomanip>
#include <iostream>

namespace {
using namespace oceanography::reef_heat;
constexpr int split = 1095; // 1 January 2020
constexpr int count = 1552;

template <class T> void emit(const std::vector<T>& data) {
  for (auto& v : data)
    std::cout << " " << v;
  std::cout << "\n";
}

void pixel(int j) {
  std::vector<int> raw(count);
  std::vector<Range> full;
  std::vector<Report> train;
  std::vector<int> published(count);
  for (int i = 0; i < count; ++i) {
    if (!(std::cin >> raw[i] >> published[i])) throw std::invalid_argument("pixel row");
    full.push_back({raw[i], raw[i]});
    if (i >= 83 && i < split) train.push_back({static_cast<std::size_t>(i + 1), {published[i], published[i]}});
  }
  auto b = identify(std::span(raw).first(split), train, {2800, 3100});
  if (!b || b->low != b->high) throw std::runtime_error("no unique training reference");
  std::vector<int> later;
  for (auto& v : stress(full, *b))
    if (v.end > split) later.push_back(v.published.low);
  std::cout << "pixel " << j << " " << b->low;
  emit(later);

  constexpr int start = split + 247;
  constexpr int first = start - 83, last = start + 7 + 83;
  std::vector<Range> obscured(full.begin() + first, full.begin() + last);
  for (int i = 83; i < 90; ++i)
    obscured[i] = {2700, 3300};
  for (int cadence : {1, 7}) {
    std::vector<Report> evidence;
    for (int i = start; i < last; ++i)
      if ((i - split + 1) % cadence == 0)
        evidence.push_back({static_cast<std::size_t>(i + 1 - first), {published[i], published[i]}});
    std::vector<int> ranges;
    for (int i = 83; i < 90; ++i) {
      auto possible = recover(obscured, b->low, evidence, i);
      if (!possible) throw std::runtime_error("missing temperature infeasible");
      ranges.push_back(possible->envelope.low);
      ranges.push_back(possible->envelope.high);
    }
    std::cout << "missing " << j << " " << cadence;
    emit(ranges);
  }
}

void series(int group) {
  int n;
  if (!(std::cin >> n) || n < 1 || n > count) throw std::invalid_argument("invalid regional calendar");
  std::vector<Pair> train, test;
  for (int j = 0; j < n; ++j) {
    Pair r;
    if (!(std::cin >> r.day >> r.surface >> r.logger)) throw std::invalid_argument("regional row");
    (r.day < split ? train : test).push_back(r);
  }
  for (unsigned lag : {0u, 7u, 28u}) {
    auto m = fit(train, lag);
    auto c = compare(test, m, lag);
    std::cout << "calibration " << group << " " << lag << " " << m.surface << " " << m.offset << " " << m.slope << " "
              << m.offset_variance << " " << m.covariance << " " << m.slope_variance << " " << c.raw_rmse << " "
              << c.shifted_rmse << " " << c.linear_rmse << " " << c.change << " " << c.se << "\n";
  }
  const auto m = fit(train, 28);
  constexpr double ref = 29.2309;
  std::vector<int> dates;
  for (auto r : test)
    dates.push_back(r.day);
  for (int scenario = 0; scenario < 5; ++scenario) {
    std::vector<double> temperatures;
    for (auto r : test)
      temperatures.push_back(scenario == 0 ? r.surface : scenario == 1 ? m.prediction(r.surface) : r.logger);
    double baseline = ref + (scenario ? m.offset : 0.);
    if (scenario >= 3) baseline += (scenario == 3 ? -1. : 1.) * 1.96 * std::sqrt(m.offset_variance);
    auto h = sensitivity(dates, temperatures, baseline);
    auto high = sensitivity(dates, temperatures, baseline, 8.);
    std::vector<double> path;
    for (auto r : h.doses)
      path.push_back(r.weeks);
    std::cout << "doses " << group << " " << scenario << " " << baseline << " " << h.shift << " " << high.shift;
    emit(path);
  }
}
} // namespace

int main() {
  std::cout << std::setprecision(17);
  for (int j = 0; j < 22; ++j)
    pixel(j);
  for (int i = 0; i < 4; ++i)
    series(i);
}
