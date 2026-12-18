#include <geography/burn_scar/agreement.hpp>
#include <calx/verification/check.hpp>
#include <array>
#include <set>

namespace {
using namespace geography::burn_scar;
using calx::verification::Suite;
using Series = std::vector<Frame>;
using Cells = std::vector<Footprint>;
constexpr double nan_index = std::numeric_limits<double>::quiet_NaN();
template <class F> bool rejects(F f) {
  try {
    f();
  } catch (const std::invalid_argument&) {
    return true;
  }
  return false;
}

Frame frame(int year, int day, double nbr, double ndvi = .5) { return {year, day, day, Reading{day, {nbr, ndvi}}}; }

void observations(Suite& s) {
  const Terra clear{12, 1000, 4000, 2000, 1u << 30, 8};
  auto first = mod09a1(2021, 9, clear);
  s.require("native composite support", first.clear && first.first == 9 && first.last == 16 && first.clear->day == 12);
  s.check("normalized burn ratio", first.clear->value.nbr - 1. / 3, 1e-14);
  s.check("greenness ratio", first.clear->value.ndvi - .6, 1e-14);
  s.require("short final composite leap year", mod09a1(2020, 361, {}).last == 366);
  s.require("short final composite ordinary year", mod09a1(2021, 361, {}).last == 365);
  s.require("missing image remains in series", !mod09a1(2021, 9, {}).clear);
  s.require("out-of-period selected day", !mod09a1(2021, 17, clear).clear);
  bool qa = true, state = true;
  for (int bit = 0; bit < 32; ++bit) {
    auto t = clear;
    t.qc ^= 1u << bit;
    const bool ignore = (bit >= 10 && bit < 26) || bit == 31;
    qa &= mod09a1(2021, 9, t).clear.has_value() == ignore;
  }
  for (int bit = 0; bit < 16; ++bit) {
    auto t = clear;
    t.state ^= 1u << bit;
    const bool ignore = bit == 6 || bit == 7 || bit == 14;
    state &= mod09a1(2021, 9, t).clear.has_value() == ignore;
  }
  s.require("all MOD09A1 QC bits", qa);
  s.require("all MOD09A1 state bits", state);
  auto invalid = clear;
  invalid.state |= 192;
  s.require("high aerosol explicitly rejected", !mod09a1(2021, 9, invalid).clear);
  invalid = clear;
  invalid.red = -20;
  s.require("negative reflectance", !mod09a1(2021, 9, invalid).clear);
  invalid = clear;
  invalid.swir2 = 10001;
  s.require("conservative upper screen", !mod09a1(2021, 9, invalid).clear);
  invalid.nir = invalid.swir2 = 0;
  s.require("undefined denominator", !mod09a1(2021, 9, invalid).clear);
  geography::remote_sensing::Pixel p{{.2, .3, .1, .4, .3, .2}};
  s.check("optical bridge", optical(p)->nbr - first.clear->value.nbr, 1e-14);
  p.water_hint = true;
  s.require("water excluded", !optical(p));
  p.water_hint = false;
  p.flag(geography::remote_sensing::Mask::cloud);
  s.require("cloud excluded", !optical(p));
  auto burn = severity(.64, -.2, .04);
  s.check("offset-corrected loss", burn.difference - .8, 1e-14);
  s.check("relative loss", *burn.relative - 1, 1e-14);
  s.check("relativized ratio", burn.ratio - .8 / 1.641, 1e-14);
  s.require("near-zero reference avoids unstable metric", !severity(1e-9, .2).relative);
  s.check("negative reference magnitude", *severity(-.25, -.5).relative - .5, 0);
}

void seasons(Suite& s) {
  auto known = reference(std::array{0., -.3, .3, -.2, .2, -.1, .1});
  s.check("sample median", known.center, 0);
  s.check("absolute deviation median", known.mad - .2, 1e-14);
  s.check("seven-year confidence", known.coverage - .875, 0);
  s.require("order interval", known.low == -.2 && known.high == .2);
  auto limited = reference(std::array{.1, .2, .3});
  s.require("full physical range on short record", limited.low == -1 && limited.high == 1);
  bool intervals = true;
  double error = 0;
  for (int n = 1; n <= 48; ++n) {
    std::vector<double> annual(n), row{1};
    for (int i = 0; i < n; ++i) {
      annual[i] = (i + 1) / 100.;
      row.push_back(0);
      for (int j = i + 1; j > 0; --j)
        row[j] = (row[j] + row[j - 1]) * .5;
      row[0] *= .5;
    }
    for (double level : {.25, .55, .8, .9, .95, .99}) {
      auto got = reference(annual, level);
      double achieved = 1, lo = -1, hi = 1;
      for (int a = 1; a <= n / 2; ++a) {
        auto mass = std::accumulate(row.begin() + a, row.end() - a, 0.);
        if (mass >= level) {
          achieved = mass;
          lo = annual[a - 1];
          hi = annual[n - a];
        }
      }
      intervals &= got.low == lo && got.high == hi;
      error = std::max(error, std::abs(got.coverage - achieved));
    }
  }
  s.require("288 designs versus Pascal triangle", intervals);
  s.check("exact binomial content", error, 1e-13);
  Series hist{frame(2017, 59, .1), frame(2018, 59, .3), frame(2019, 58, .9), frame(2019, 59, .8), frame(2019, 60, .7)};
  auto balanced = Baseline(hist, 1, 3);
  s.check("year balance prevents densely observed year dominating", balanced.at(2020, 59)->nbr.center - .3, 1e-14);
  s.require("unsupported phase", !balanced.at(2020, 160));
  auto leap = Baseline(Series{frame(2019, 60, .7), frame(2020, 60, .3), frame(2020, 61, .1)}, 0, 1);
  s.check("calendar-aligned March 1", leap.at(2021, 60)->nbr.center - .4, 1e-14);
  s.check("February 29 between phases", leap.at(2024, 60)->nbr.center - .3, 1e-14);
  auto winter = Baseline(Series{frame(2019, 365, .05), frame(2020, 366, .45)}, 1, 2);
  s.check("winter wrapping", winter.at(2021, 1)->nbr.center - .25, 1e-14);
  auto masked = compare(balanced, Series{{2020, 58, 58, {}}, frame(2020, 59, .1)});
  s.require("screened slot retained", masked.size() == 2 && !masked[0].valid() && masked[1].valid());
  s.check("positive anomaly denotes deficit", masked[1].deficit().nbr - .2, 1e-14);
  s.check("zero-scale floor", score(masked[1], .5).low - .4, 1e-14);
  s.check("scale based on annual MAD", score(masked[1], .05).low - 1 / 1.4826, 1e-14);
  s.require("interval sensitivity widens both sides",
            score(masked[1], .5, true).low < 0 && score(masked[1], .5, true).high > 1);
}

// Every length-seven ternary series (forced off, forced on, unresolved).
// Compare each rule with all binary completions and their first crossings.
void exhaustive(Suite& s) {
  bool ends = true, sure = true, peaks = true;
  std::size_t cases = 0;
  for (int v = 0; v < 2187; ++v) {
    int code = v;
    std::array<Range, 7> values{};
    int fixed = 0, unknown = 0;
    for (int i = 0; i < 7; ++i, code /= 3) {
      if (code % 3 == 1) fixed |= 1 << i;
      if (code % 3 == 2) unknown |= 1 << i;
      values[i] = {double(code % 3 == 1), double(code % 3 != 0)};
    }
    for (std::size_t width = 1; width <= 7; ++width)
      for (std::size_t hits = 1; hits <= width; ++hits) {
        ++cases;
        auto p = scan(values, {width, hits, 1});
        bool miss = false;
        std::set<std::size_t> observed;
        for (int assignment = unknown;; assignment = (assignment - 1) & unknown) {
          int series = assignment | fixed;
          std::size_t index = width - 1;
          for (; index < 7; ++index) {
            std::size_t count = 0;
            for (std::size_t j = 0; j < width; ++j)
              count += (series >> (index - j)) & 1;
            if (count >= hits) break;
          }
          if (index < 7)
            observed.insert(index);
          else
            miss = true;
          if (!assignment) break;
        }
        ends &= std::vector<std::size_t>(observed.begin(), observed.end()) == p.first_ends;
        sure &= miss ? !p.certain_by : p.certain_by == *observed.rbegin();
        peaks &= p.peak.low == !miss && p.peak.high == !observed.empty();
      }
  }
  s.require("61,236 schedules all first alarms", ends && cases == 61236);
  s.require("guaranteed deadline or censoring", sure);
  s.require("peak lower and upper scores", peaks);
  auto disjoint = scan(std::array{Range{0, 1}, Range{0, 0}, Range{1, 1}}, {1, 1, .5});
  s.require("first confirmation support may be disconnected", disjoint.first_ends == std::vector<std::size_t>{0, 2});
  auto mixed = scan(std::array{Range{1, 1}, Range{-1, 5}, Range{3, 3}, Range{2, 2}}, {3, 2, 2});
  s.require("max over windows of order statistics", mixed.peak.low == 2 && mixed.peak.high == 3);
}

void trajectories(Suite& s) {
  auto base = Baseline(Series{frame(2015, 3, .5), frame(2016, 3, .5), frame(2017, 3, .5), frame(2018, 3, .5)});
  auto season = compare(
      base, Series{frame(2019, 1, .5), frame(2019, 2, .4), {2019, 3, 3, {}}, frame(2019, 4, .1), frame(2019, 5, .2)});
  auto evidence = monitor(season, {3, 2, 2}, .1);
  s.require("masked slot can move first confirmation",
            evidence.timing.first_ends == std::vector<std::size_t>{3, 4} && evidence.timing.certain_by == 4);
  s.require("threshold bracket preserves cloud gap",
            evidence.predecessor == 1 && evidence.crossing == 3 && evidence.usable == 4);
  auto a = summarize(season);
  s.require("season support accounting", a.usable == 4 && a.slots == 5 && a.year == 2019);
  s.check("available median", *a.nbr.available - .2, 1e-12);
  s.check("lower complete median", a.nbr.full.low - .1, 1e-12);
  s.check("upper complete median", a.nbr.full.high - .3, 1e-12);
  auto no_data = summarize(compare(base, Series{{2020, 1, 5, {}}}));
  s.require("fully masked season", !no_data.nbr.available && no_data.ndvi.full.low == -2 && no_data.ndvi.full.high == 2);
  auto empty = season;
  for (auto& x : empty) {
    x.frame.year = 2020;
    x.frame.clear.reset();
    x.matched.reset();
  }
  auto complete = Series{};
  for (int day = 1; day <= 5; ++day)
    complete.push_back(frame(2021, day, .48, .7));
  auto b = summarize(empty), c = summarize(compare(base, complete));
  for (auto& x : complete)
    ++x.year;
  auto d = summarize(compare(base, complete));
  auto years = std::array{a, b, c, d};
  auto moisture = recovery(years, Channel::nbr, 2, .06);
  auto green = recovery(years, Channel::ndvi, 2, .06);
  s.require("sustained return spans missing year",
            moisture.first_ends == std::vector<std::size_t>{2, 3} && moisture.certain_by == 3);
  s.require("different channels have distinct evidence", green.first_ends.front() == 1 && green.certain_by == 3);
  auto censored = recovery(std::span(years).first(3), Channel::nbr, 2, .06);
  s.require("right censoring", !censored.certain_by && censored.first_ends.size() == 1);
  s.require("overshoot allowed", *c.ndvi.available < 0);
  s.require("skip year rejected", rejects([&] { recovery(std::array{a, c}, Channel::nbr, 1, .06); }));
  s.require("different windows rejected", rejects([&] { recovery(std::array{a, no_data}, Channel::nbr, 1, .06); }));
}

void validation(Suite& s) {
  Cells cells{{{0, 1}, true, 3}, {{1, 4}, true, 1}, {{1, 1}, false, 2}, {{-1, 3}, false, 1}, {{2, 2}, false, 2}};
  auto a = agreement(cells, 1);
  s.require("weighted supports", a.positive_area == 4 && a.negative_area == 5);
  s.require("inclusive cut", a.sensitivity.low == .25 && a.sensitivity.high == 1);
  s.require("complement on negatives", a.specificity.low == 0 && a.specificity.high == .2);
  Range area{1, 0};
  for (unsigned mask = 0; mask < 32; ++mask) {
    auto x = [&](int k) { return mask & (1u << k) ? cells[k].score.high : cells[k].score.low; };
    double total = 0;
    for (int i : {0, 1})
      for (int j : {2, 3, 4})
        total += cells[i].area * cells[j].area * (x(i) > x(j) ? 1 : x(i) == x(j) ? .5 : 0);
    area.low = std::min(area.low, total / 20);
    area.high = std::max(area.high, total / 20);
  }
  s.check("AUC lower bound versus pairwise enumeration", a.auc.low - area.low, 1e-14);
  s.check("AUC upper bound versus pairwise enumeration", a.auc.high - area.high, 1e-14);
  auto fixed = Cells{{{1, 1}, true}, {{0, 0}, false}};
  auto best = geography::burn_scar::select(fixed, std::array{.3, .9, .8, 1.5});
  s.require("threshold tie favors larger cut", best.balanced_accuracy == 1 && best.threshold == .9);
  auto tied = agreement(Cells{{{1, 1}, true}, {{1, 1}, false}}, 1);
  s.check("equal scores receive half credit", tied.auc.high - .5, 0);
}
void invalid(Suite& s) {
  s.require("bad composite phase", rejects([] { mod09a1(2021, 2, {}); }));
  s.require("impossible calendar", rejects([] { mod09a1(0, 1, {}); }));
  s.require("nonphysical contrast", rejects([] { severity(-1.1, 0); }));
  s.require("invalid offset", rejects([] { severity(.5, .3, nan_index); }));
  s.require("missing annual index", rejects([] { reference(std::array{0., nan_index}); }));
  s.require("empty reference", rejects([] { reference({}); }));
  s.require("bad level", rejects([] { reference(std::array{0.}, 1); }));
  s.require("invalid window", rejects([] { Baseline(Series{frame(2019, 1, 0)}, 183); }));
  s.require("annual records unsorted", rejects([] { Baseline(Series{frame(2020, 1, 0), frame(2019, 1, 0)}); }));
  s.require("overlapping composites", rejects([] { Baseline(Series{{2019, 1, 8, {}}, frame(2019, 8, .4)}); }));
  s.require("unregistered observation", rejects([] { Baseline(Series{{2019, 1, 8, Reading{9, {.2, .3}}}}); }));
  s.require("ordinary day 366", rejects([] { Baseline(Series{frame(2019, 366, 0)}); }));
  auto base = Baseline(Series{frame(2020, 10, .2)});
  s.require("prevent leakage", rejects([&] { base.at(2020, 11); }));
  s.require("even masked periods cannot leak", rejects([&] { compare(base, Series{{2019, 1, 2, {}}}); }));
  s.require("implicit missing frame", rejects([&] { compare(base, Series{frame(2021, 1, 0), frame(2021, 3, .2)}); }));
  s.require("invalid noise floor", rejects([] { score({}, 0); }));
  s.require("reversed interval", rejects([] { scan(std::array{Range{3, 2}}, {1, 1, 0}); }));
  s.require("empty scan", rejects([] { scan({}, {1, 1, 0}); }));
  s.require("impossible hits", rejects([] { scan(std::array{Range{1, 2}}, {1, 2, 0}); }));
  s.require("undefined cut", rejects([] { scan(std::array{Range{1, 2}}, {1, 1, nan_index}); }));
  s.require("no followup season", rejects([] { summarize({}); }));
  s.require("no recovery period", rejects([] { recovery({}, Channel::nbr, 1, .05); }));
  s.require("absent negative class", rejects([] { agreement(Cells{{{1, 2}, true}}, 0); }));
  s.require("zero support", rejects([] { agreement(Cells{{{1, 2}, true}, {{1, 2}, false, 0}}, 0); }));
  s.require("empty cut grid", rejects([] { geography::burn_scar::select({}, {}); }));
}
} // namespace

int main() {
  Suite s;
  observations(s);
  seasons(s);
  exhaustive(s);
  trajectories(s);
  validation(s);
  invalid(s);
  return s.done();
}
