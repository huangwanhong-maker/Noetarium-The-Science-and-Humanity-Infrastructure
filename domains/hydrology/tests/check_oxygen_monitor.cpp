#include "metabolism_case.hpp"
#include <hydrology/oxygen_monitor.hpp>

namespace {
void episodes(Suite& s) {
  // Deficits are -2, 2, 1, -1. Positive area consists of two
  // triangles and a trapezoid on unequal intervals.
  const std::array data{Reading{2, 8}, Reading{4, 4}, Reading{5, 5}, Reading{9, 7}};
  const auto x = exposure(data, 6, 4);
  s.check("window length", x.assessed_days - 7, 0);
  s.check("no gaps", x.unknown_days, 0);
  s.check("positive duration", x.below_days - 4, 0);
  s.check("positive area", x.deficit_mg_day_l - 3.5, 0);
  s.require("single episode", x.episodes.size() == 1);
  const auto e = x.episodes.front();
  s.check("start", e.begin_days - 3, 0);
  s.check("end", e.end_days - 7, 0);
  s.check("observed minimum", e.minimum_mg_l - 4, 0);
  s.require("known boundaries", !e.onset_censored && !e.recovery_censored);
  const auto z = exposure(data, 6, 2);
  s.check("gap unassessed", z.unknown_days - 4, 0);
  s.check("no gap interpolation", z.below_days - 2, 0);
  s.require("lost recovery", z.episodes.back().recovery_censored);

  const std::array records{Reading{0, 5}, Reading{.25, 4}, Reading{.5, {}}, Reading{.75, 4},
                           Reading{1, 6}, Reading{2, 5},   Reading{3, 5}};
  auto r = exposure(records, 6, 1);
  s.check("missing both sides", r.unknown_days - .5, 0);
  s.check("known segments", r.assessed_days - 2.5, 0);
  s.require("threshold touch separates", r.episodes.size() == 3);
  s.require("left and right censored", r.episodes[0].onset_censored && r.episodes[0].recovery_censored);
  s.require("left only", r.episodes[1].onset_censored && !r.episodes[1].recovery_censored);
  s.require("right only", !r.episodes[2].onset_censored && r.episodes[2].recovery_censored);
  s.check("complete low duration", r.below_days - 2.5, 0);
  s.check("sum of episode areas", r.deficit_mg_day_l - 2.125, 0);
  s.require("zero covered intervals", exposure(std::array{Reading{2, {}}, Reading{4, 3}}, 6, 2).episodes.empty());
  s.require("duplicate times", rejects([] { exposure(std::array{Reading{1, 4}, Reading{1, 5}}, 6, 1); }));
  s.require("bad sample", rejects([] { exposure(std::array{Reading{0, 5}, Reading{1, INFINITY}}, 6, 1); }));
  s.require("need time interval", rejects([] { exposure(std::array{Reading{1, 5}}, 6, 1); }));
}

void band_checks(Suite& s) {
  // A constant 8 mg/L forecast with unit predictive standard deviation.
  // All but one endpoint match perfectly. The maximum must keep that miss.
  std::vector<Window> records;
  for (double z : {.4, .1, .5, .2, .9, .7, .8, .6, .3})
    records.push_back({8, {{.25, 1, 0, 20, 8}, {.25, 1, 1, 20, 8 + z}, {.5, 1, 0, 20, 8}}});
  constexpr Metabolism flat{0, 0, 0};
  constexpr Noise n{1, 0, 0};
  const auto c = calibrate(records, flat, n, .8);
  s.require("one rank per day", c.rank == 8 && c.scores.size() == 9);
  s.check("score maximized over time", c.scores[4] - .9, 1e-14);
  s.check("finite sample rank", c.multiplier.value() - .8, 1e-14);
  auto w = records.front();
  for (auto& d : w.intervals)
    d.observed_mg_l.reset();
  const auto b = band(c, w).value();
  s.check("lower endpoint", b.lower[0].mg_l.value() - 7.2, 1e-14);
  s.check("upper endpoint", b.upper[1].mg_l.value() - 8.8, 1e-14);
  s.check("end of day", b.center[2].time_days - 1, 1e-14);
  s.check("maximum duration", exposure(b.lower, 8, 1).below_days - .75, 1e-14);
  s.check("minimum duration", exposure(b.upper, 8, 1).below_days, 0);
  s.require("inadequate resolution", !band(calibrate(records, flat, n, .95), w));

  records.push_back({8, {{.25, 1, 0, 20, 8}, {.25, 1, 1, 20, 9}, {.5, 1, 0, 20, 8}}});
  int covered = 0;
  for (std::size_t i = 0; i < records.size(); ++i) {
    auto cal = records;
    cal.erase(cal.begin() + i);
    const auto env = band(calibrate(cal, flat, n, .8), records[i]).value();
    if (records[i].intervals[1].observed_mg_l.value() <= env.upper[1].mg_l.value()) ++covered;
  }
  s.require("exact leave-one-out count under exchangeability", covered == 8);
  s.require("invalid level", rejects([&] { calibrate(records, flat, n, 1); }));
  s.require("empty calibration", rejects([&] { calibrate({}, flat, n, .5); }));
  s.require("incomplete calibration", rejects([&] { calibrate(std::array{w}, flat, n, .5); }));
  w.intervals[0].days = .5;
  s.require("new sampling times", rejects([&] { band(c, w); }));
  records.back().intervals.pop_back();
  s.require("different horizons", rejects([&] { calibrate(records, flat, n, .9); }));
}
} // namespace
int main() {
  Suite s;
  episodes(s);
  band_checks(s);
  return s.done();
}
