// Daily land-temperature and precipitation extremes on the Gregorian calendar.
// The reference, year boundaries, masks and interpolation rules are in README.md.
#pragma once

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace climate::extremes {

inline constexpr double missing = std::numeric_limits<double>::quiet_NaN();

struct Day {
  std::chrono::year_month_day date;
  double tx = missing; // maximum temperature, deg C
  double tn = missing; // minimum temperature, deg C
  double pr = missing; // daily precipitation total, mm
};

struct Coverage {
  std::size_t missing_per_month = 3;
  std::size_t missing_per_year = 15;
};

// Gregorian calendar-day reference on a 365-day grid. At leap days interpolate
// the Feb 28 and Mar 1 thresholds, retaining the leap-day observation itself.
struct Reference {
  int first, last;
  std::array<double, 365> tx90, tn90, tn10;
  double wet95, wet99;
  std::size_t wet_days;
};

struct Year {
  int year;
  std::size_t tx_days = 0, tn_days = 0, pr_days = 0, paired_days = 0, tx_pr_days = 0;
  double txx = missing, tnn = missing, dtr = missing;
  double frost_days = missing, summer_days = missing, tropical_nights = missing;
  double rx1day = missing, rx5day = missing, prcptot = missing, sdii = missing;
  double cdd = missing, cwd = missing, r10mm = missing, r20mm = missing;
  double tx90p = missing, tn90p = missing, tn10p = missing, wsdi = missing, csdi = missing;
  double hot_dry_days = missing, r95p = missing, r99p = missing;
};

namespace detail {
using Date = std::chrono::year_month_day;
inline int year(Date d) { return int(d.year()); }
inline bool leap_day(Date d) { return d.month() == std::chrono::February && unsigned(d.day()) == 29; }
inline int index(Date d) {
  using namespace std::chrono;
  return int((sys_days{2001y / d.month() / d.day()} - sys_days{2001y / January / 1}).count());
}

inline void validate(std::span<const Day> days) {
  if (days.empty()) throw std::invalid_argument("extremes: no days");
  for (std::size_t i = 0; i < days.size(); ++i) {
    const auto& d = days[i];
    if (!d.date.ok() || year(d.date) < 1 || year(d.date) > 9999 || (i && d.date <= days[i - 1].date))
      throw std::invalid_argument("extremes: dates must be valid and strictly increasing");
    if (std::isinf(d.tx) || std::isinf(d.tn) || std::isinf(d.pr) || d.tx < d.tn || d.pr < 0)
      throw std::invalid_argument("extremes: invalid maximum, minimum or daily total");
  }
}

// Hyndman–Fan type 8, the median-unbiased plotting positions.
inline double quantile(std::vector<double>& x, double q) {
  if (x.empty()) return missing;
  std::sort(x.begin(), x.end());
  const double h = std::clamp((x.size() + 1. / 3) * q - 2. / 3, 0., double(x.size() - 1));
  const auto i = std::size_t(h);
  return std::lerp(x[i], x[std::min(i + 1, x.size() - 1)], h - i);
}

inline Reference calibrate(std::span<const Day> days, int first, int last, double fraction, int exclude = 0,
                           int duplicate = 0) {
  if (first < 1 || first > last || last > 9999 || !(fraction > 0 && fraction <= 1))
    throw std::invalid_argument("extremes: invalid reference years or coverage");
  std::array<std::vector<double>, 365> highs, lows;
  std::vector<double> wet;
  std::size_t precipitation = 0;
  for (const Day& d : days) {
    const int y = year(d.date);
    if (y < first || y > last) continue;
    // Wet-day precipitation percentiles pool all days, including leap days.
    if (std::isfinite(d.pr)) {
      ++precipitation;
      if (d.pr >= 1) wet.push_back(d.pr);
    }
    if (y == exclude || leap_day(d.date)) continue;
    const int centre = index(d.date);
    for (int offset = -2; offset <= 2; ++offset) {
      const int j = (centre + offset + 365) % 365;
      const int repeats = y == duplicate ? 2 : 1;
      if (std::isfinite(d.tx)) highs[j].insert(highs[j].end(), repeats, d.tx);
      if (std::isfinite(d.tn)) lows[j].insert(lows[j].end(), repeats, d.tn);
    }
  }
  Reference result{first, last, {}, {}, {}, missing, missing, wet.size()};
  for (std::size_t i = 0; i < 365; ++i) {
    const double needed = 5. * (last - first + 1) * fraction;
    result.tx90[i] = highs[i].size() >= needed ? quantile(highs[i], .9) : missing;
    result.tn90[i] = lows[i].size() >= needed ? quantile(lows[i], .9) : missing;
    result.tn10[i] = lows[i].size() >= needed ? quantile(lows[i], .1) : missing;
  }
  using namespace std::chrono;
  auto duration =
      (sys_days{std::chrono::year{last + 1} / January / 1} - sys_days{std::chrono::year{first} / January / 1}).count();
  if (precipitation >= fraction * duration) {
    result.wet95 = quantile(wet, .95);
    result.wet99 = quantile(wet, .99);
  }
  return result;
}

inline double threshold(const std::array<double, 365>& grid, Date d) {
  return leap_day(d) ? std::midpoint(grid[58], grid[59]) : grid[index(d)];
}

class Presence {
  std::array<std::size_t, 12> absent_{};
  std::size_t missing_ = 0, n_ = 0;

public:
  bool observe(unsigned month, bool available) {
    n_++;
    if (!available) {
      ++missing_;
      ++absent_[month - 1];
    }
    return available;
  }
  std::size_t count() const { return n_ - missing_; }
  bool valid(Coverage c) const {
    return count() > 0 && missing_ <= c.missing_per_year &&
           *std::max_element(absent_.begin(), absent_.end()) <= c.missing_per_month;
  }
};

struct Spell {
  int run = 0, longest = 0, days = 0;
  void add(bool yes) {
    run = yes ? run + 1 : 0;
    longest = std::max(longest, run);
    if (run >= 6) days += run == 6 ? 6 : 1;
  }
};

// Only complete five-day windows inside one year enter Rx5day. Missing days
// break spells. Each index family has its own coverage check.
inline Year summarize(int y, std::span<const Day> observed, Coverage c, const Reference* ref) {
  using namespace std::chrono;
  Presence tx, tn, pr, pair, hot, cold, warm, compound, tx_pr;
  Spell dry, wet, heatwave, coldspell;
  double highest = -std::numeric_limits<double>::infinity(), lowest = -highest, range = 0;
  double one = 0, five = missing, total = 0, very_wet = 0, extreme = 0;
  int wet_count = 0, r10 = 0, r20 = 0, frost = 0, summer = 0, tropical = 0, tx90 = 0, tn90 = 0, tn10 = 0, hotdry = 0;
  const auto start = sys_days{std::chrono::year{y} / January / 1}, end = sys_days{std::chrono::year{y + 1} / January / 1};
  std::array<double, 5> window{};
  int valid_run = 0;
  std::size_t i = 0;
  for (auto t = start; t < end; t += days{1}) {
    const Date date{t};
    const Day d = i < observed.size() && observed[i].date == date ? observed[i++] : Day{date};
    const auto m = unsigned(date.month());
    const bool x = tx.observe(m, std::isfinite(d.tx)), n = tn.observe(m, std::isfinite(d.tn)),
               p = pr.observe(m, std::isfinite(d.pr));
    if (x) {
      highest = std::max(highest, d.tx);
      summer += d.tx > 25;
    }
    if (n) {
      lowest = std::min(lowest, d.tn);
      frost += d.tn < 0;
      tropical += d.tn > 20;
    }
    if (pair.observe(m, x && n)) range += d.tx - d.tn;
    tx_pr.observe(m, x && p);
    dry.add(p && d.pr < 1);
    wet.add(p && d.pr >= 1);
    if (p) {
      one = std::max(one, d.pr);
      window[(t - start).count() % 5] = d.pr;
      if (++valid_run >= 5) five = std::fmax(five, std::accumulate(window.begin(), window.end(), 0.));
      if (d.pr >= 1) {
        ++wet_count;
        total += d.pr;
        r10 += d.pr >= 10;
        r20 += d.pr >= 20;
        if (ref && d.pr > ref->wet95) very_wet += d.pr;
        if (ref && d.pr > ref->wet99) extreme += d.pr;
      }
    } else
      valid_run = 0;
    if (!ref) continue;
    const double u = threshold(ref->tx90, date), v = threshold(ref->tn90, date), w = threshold(ref->tn10, date);
    const bool above = hot.observe(m, x && std::isfinite(u)) && d.tx > u;
    const bool below = cold.observe(m, n && std::isfinite(w)) && d.tn < w;
    tx90 += above;
    tn90 += warm.observe(m, n && std::isfinite(v)) && d.tn > v;
    tn10 += below;
    heatwave.add(above);
    coldspell.add(below);
    hotdry += compound.observe(m, x && p && std::isfinite(u)) && above && d.pr < 1;
  }
  Year out{y, tx.count(), tn.count(), pr.count(), pair.count(), tx_pr.count()};
  if (tx.valid(c)) {
    out.txx = highest;
    out.summer_days = summer;
  }
  if (tn.valid(c)) {
    out.tnn = lowest;
    out.frost_days = frost;
    out.tropical_nights = tropical;
  }
  if (pair.valid(c)) out.dtr = range / pair.count();
  if (pr.valid(c)) {
    out.rx1day = one;
    out.rx5day = five;
    out.prcptot = total;
    out.sdii = wet_count ? total / wet_count : missing;
    out.cdd = dry.longest;
    out.cwd = wet.longest;
    out.r10mm = r10;
    out.r20mm = r20;
    if (ref && std::isfinite(ref->wet95)) out.r95p = very_wet;
    if (ref && std::isfinite(ref->wet99)) out.r99p = extreme;
  }
  if (hot.valid(c)) {
    out.tx90p = 100. * tx90 / hot.count();
    out.wsdi = heatwave.days;
  }
  if (cold.valid(c)) {
    out.tn10p = 100. * tn10 / cold.count();
    out.csdi = coldspell.days;
  }
  if (warm.valid(c)) out.tn90p = 100. * tn90 / warm.count();
  if (compound.valid(c)) out.hot_dry_days = hotdry;
  return out;
}

inline std::vector<Year> report(std::span<const Day> days, Coverage c, const Reference* ref) {
  validate(days);
  std::vector<Year> out;
  std::size_t i = 0;
  for (int y = year(days.front().date); y <= year(days.back().date); ++y) {
    const std::size_t start = i;
    while (i < days.size() && year(days[i].date) == y)
      ++i;
    out.push_back(summarize(y, days.subspan(start, i - start), c, ref));
  }
  return out;
}
} // namespace detail

inline Reference reference(std::span<const Day> days, int first_year, int last_year, double minimum_fraction = .8) {
  detail::validate(days);
  return detail::calibrate(days, first_year, last_year, minimum_fraction);
}

inline std::vector<Year> annual(std::span<const Day> days, Coverage coverage = {}) {
  return detail::report(days, coverage, nullptr);
}

inline std::vector<Year> annual(std::span<const Day> days, const Reference& ref, Coverage coverage = {}) {
  return detail::report(days, coverage, &ref);
}

// For an in-base year use all replacement years, preserving the sample size.
// Average the six temperature-dependent metrics, not their thresholds.
// A missing metric in any replacement invalidates its mean.
inline std::vector<Year> bootstrap_annual(std::span<const Day> days, int first, int last, Coverage coverage = {},
                                          double minimum_fraction = .8) {
  if (first >= last) throw std::invalid_argument("extremes: bootstrap requires multiple years");
  const auto fixed = reference(days, first, last, minimum_fraction);
  auto years = annual(days, fixed, coverage);
  if (first < years.front().year || last > years.back().year)
    throw std::invalid_argument("extremes: bootstrap period extends outside series");
  const std::array fields{&Year::tx90p, &Year::tn90p, &Year::tn10p, &Year::wsdi, &Year::csdi, &Year::hot_dry_days};
  for (Year& out : years) {
    if (out.year < first || out.year > last) continue;
    auto row =
        std::lower_bound(days.begin(), days.end(), out.year, [](const Day& d, int y) { return detail::year(d.date) < y; });
    const auto target = days.subspan(row - days.begin());
    for (auto field : fields)
      out.*field = 0;
    for (int replacement = first; replacement <= last; ++replacement) {
      if (replacement == out.year) continue;
      const auto ref = detail::calibrate(days, first, last, minimum_fraction, out.year, replacement);
      const auto one = detail::summarize(out.year, target, coverage, &ref);
      for (auto field : fields)
        out.*field += one.*field;
    }
    for (auto field : fields)
      out.*field /= (last - first);
  }
  return years;
}

struct Trend {
  std::size_t samples;
  double slope, intercept;
  double score, variance, z, p_two_sided;
};

// Theil–Sen slope, joint intercept, and tie-corrected Mann–Kendall
// large-sample test with continuity correction. No serial adjustment.
inline Trend trend(std::span<const double> time, std::span<const double> values) {
  if (time.size() != values.size()) throw std::invalid_argument("trend: mismatched time and observations");
  std::vector<double> x, y, slopes;
  double score = 0;
  for (std::size_t i = 0; i < time.size(); ++i) {
    if (!std::isfinite(time[i]) || (i && time[i] <= time[i - 1]) || std::isinf(values[i]))
      throw std::invalid_argument("trend: invalid value or non-increasing time");
    if (std::isnan(values[i])) continue;
    for (std::size_t j = 0; j < x.size(); ++j) {
      score += (values[i] > y[j]) - (values[i] < y[j]);
      slopes.push_back((values[i] - y[j]) / (time[i] - x[j]));
    }
    x.push_back(time[i]);
    y.push_back(values[i]);
  }
  if (x.size() < 2) throw std::invalid_argument("trend: fewer than two finite observations");
  const double slope = detail::quantile(slopes, .5);
  for (std::size_t i = 0; i < x.size(); ++i)
    x[i] = y[i] - slope * x[i];
  const double intercept = detail::quantile(x, .5);
  const auto term = [](double n) { return n * (n - 1) * (2 * n + 5); };
  double variance = term(y.size());
  std::sort(y.begin(), y.end());
  for (std::size_t i = 0, j; i < y.size(); i = j) {
    for (j = i + 1; j < y.size() && y[j] == y[i]; ++j) {
    }
    variance -= term(j - i);
  }
  variance /= 18;
  const double z = score ? (score - std::copysign(1., score)) / std::sqrt(variance) : 0.;
  return {y.size(), slope, intercept, score, variance, z, std::erfc(std::abs(z) / std::sqrt(2.))};
}
} // namespace climate::extremes
