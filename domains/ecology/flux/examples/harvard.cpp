// Read hourly local-standard-time data prepared by check_harvard.py.
#include <ecology/flux/gaps.hpp>
#include <ecology/flux/bounds.hpp>
#include <iostream>
#include <iomanip>
#include <array>
using namespace ecology::flux;
using namespace std::chrono;
namespace {
std::vector<Record> load() {
  std::vector<Record> series;
  const Time begin = sys_days{year{1992} / 1 / 1}, end = sys_days{year{2024} / 1 / 1};
  for (auto t = begin; t < end; t += hours(1)) {
    double net, temp, par, u;
    bool direct;
    if (!(std::cin >> net >> temp >> par >> u >> direct)) throw std::runtime_error("incomplete tower series");
    Record p{t, {}, temp, par, {}, direct};
    if (net != -9999) p.exchange = net;
    if (u != -9999) p.friction = u / 100;
    series.push_back(p);
  }
  return series;
}
void show(const char* name, const Curve& curve, const Profile& sample) {
  std::cout << name << " " << sample.observations << " " << curve.shape << " " << sample.sse;
  for (auto v : curve.amplitudes)
    std::cout << " " << v;
  for (auto v : sample.knot_mass)
    std::cout << " " << v;
  for (auto v : sample.objective)
    std::cout << " " << v;
  std::cout << "\n";
}
void evaluate(const std::vector<Record>& records, double threshold) {
  auto index = [](int y) {
    return static_cast<std::size_t>((sys_days{year{y} / 1 / 1} - sys_days{year{1992} / 1 / 1}).count() * 24);
  };
  const auto fit0 = fit(std::span(records).first(index(2012)), threshold);
  std::cout << "threshold " << threshold << "\n";
  show("resp", fit0.model.respiration, fit0.dark);
  show("uptake", fit0.model.photosynthesis, fit0.lit);

  for (bool long_gap : {false, true}) {
    std::cout << "long " << long_gap << "\n";
    std::array<std::vector<Block>, 3> calibration, test;
    for (int y = 2012; y <= 2023; ++y) {
      auto input = std::span(records).subspan(index(y), index(y + 1) - index(y));
      if (!long_gap) {
        const auto full = reconstruct(input, 60, fit0.model, threshold);
        const auto summary = budget(full);
        std::cout << "year " << y << " " << summary.observed << " " << summary.matched << " " << summary.modeled << " "
                  << summary.longest_gap << " " << summary.observed_carbon << " " << summary.filled_carbon << " "
                  << summary.net.value() << " " << summary.direct.value() << " " << summary.respiration.value() << " "
                  << summary.uptake.value() << " " << summary.correction.value() << " " << summary.shift_per_unit << "\n";

        if (y == 2023) {
          // Sensitivity only. Re-admit the stored obs.NEE when flag 2
          // is set, without substituting the archive's model output.
          std::vector<Record> permissive(input.begin(), input.end());
          for (auto& record : permissive)
            record.accepted = true;
          const auto relaxed = budget(reconstruct(permissive, 60, fit0.model, threshold));
          std::cout << "relax " << relaxed.observed << " " << relaxed.longest_gap << " " << relaxed.net.value() << "\n";
          const auto pair = paired_days(input, 60, fit0.model, threshold);
          for (auto group : {pair.dark, pair.lit})
            std::cout << "pairs " << group.pairs << " " << group.mean_change.value() << " " << group.sigma.value() << " "
                      << group.residual_sigma.value() << "\n";
          std::vector<Constraints> allowed;
          for (const auto& slot : full.slots) {
            const auto p = slot.model.value();
            allowed.push_back({p.net(), p.respiration, {.75 * p.respiration, p.respiration}, {0., p.uptake}});
          }
          const auto paths = bounds(allowed, 60, .25).value();
          std::cout << "bounds " << paths.respiration_carbon.lower << " " << paths.respiration_carbon.upper << " "
                    << paths.uptake_carbon.lower << " " << paths.uptake_carbon.upper << " " << paths.net_carbon << "\n";
        }
      }
      // Simultaneous monthly gaps, or one 120-day outage through spring green-up.
      std::vector<Record> masked(input.begin(), input.end());
      std::array<std::vector<std::size_t>, 12> blocks;
      for (std::size_t i = 0; i < input.size(); ++i) {
        auto date = year_month_day{floor<days>(input[i].start)};
        if (long_gap) {
          if (input[i].start < sys_days{year{y} / 4 / 15} || input[i].start >= sys_days{year{y} / 8 / 13}) continue;
        } else if (unsigned(date.day()) < 11 || unsigned(date.day()) > 17)
          continue;
        masked[i].accepted = false;
        if (screen(input[i], threshold) == Screen::kept) blocks[long_gap ? 0 : unsigned(date.month()) - 1].push_back(i);
      }
      const auto forecast = reconstruct(masked, 60, fit0.model, threshold);
      for (unsigned month = 0; month < 12; ++month) {
        const auto& ids = blocks[month];
        if (ids.size() < (long_gap ? 240 : 24)) continue;
        Vector truth;
        std::array<Vector, 3> predicted;
        std::size_t matches = 0;
        double se = 0;
        for (auto i : ids) {
          const auto& slot = forecast.slots[i];
          truth.push_back(input[i].exchange.value());
          predicted[0].push_back(slot.model.value().net());
          predicted[1].push_back(slot.direct.value());
          predicted[2].push_back(slot.net.value());
          matches += slot.source == Source::matched;
          se += slot.cluster_se.value_or(0.);
        }
        std::cout << "block " << y << " " << month + 1 << " " << ids.size() << " " << matches << " " << se;
        for (unsigned j = 0; j < 3; ++j) {
          const auto scored = score(truth, predicted[j]);
          (y < 2018 ? calibration : test)[j].push_back(scored);
          std::cout << " " << scored.observed << " " << scored.predicted << " " << scored.sum_squares;
        }
        std::cout << "\n";
      }
    }
    for (unsigned j = 0; j < 3; ++j) {
      const auto c = calibrate(calibration[j], .90);
      std::size_t covered = 0;
      long double error = 0, sse = 0, n = 0;
      for (const auto& b : test[j]) {
        n += b.count;
        error += b.predicted - b.observed;
        sse += b.sum_squares;
        covered += c.radius && std::abs(b.error()) <= *c.radius;
      }
      std::cout << "test " << j << " " << c.blocks << " " << c.rank << " " << c.radius.value_or(-1) << " "
                << test[j].size() << " " << (c.radius ? int(covered) : -1) << " " << n << " " << error / n << " "
                << std::sqrt(sse / n) << "\n";
    }
  }
}
} // namespace
int main() {
  std::cout << std::setprecision(17);
  const auto input = load();
  for (auto u : {.2, .35, .5})
    evaluate(input, u);
}
