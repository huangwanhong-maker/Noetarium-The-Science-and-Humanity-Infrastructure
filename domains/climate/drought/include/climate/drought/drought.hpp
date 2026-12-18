// Season-specific standardized precipitation at a chosen accumulation scale.
#pragma once

#include <calx/special_functions/gamma.hpp>
#include <tyche/probability/distributions.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <limits>
#include <span>
#include <stdexcept>
#include <vector>

namespace climate::drought {

inline constexpr double missing = std::numeric_limits<double>::quiet_NaN();

struct Month {
  std::chrono::year_month date;
  double precipitation_mm = missing;
};

struct Flux {
  std::chrono::year_month_day date;
  double precipitation_mm = missing;
  double et0_mm = missing;
};

struct MonthlyBalance {
  Month rain;
  std::size_t rain_days = 0, et0_days = 0;
  double et0_mm = missing, balance_mm = missing;
};

// Sum complete Gregorian months independently for each variable. Omitted
// days, including at the endpoints, invalidate only the affected totals.
inline std::vector<MonthlyBalance> monthly_balance(std::span<const Flux> observations) {
  using namespace std::chrono;
  if (observations.empty()) return {};
  const auto period = [](year_month_day d) { return d.year() / d.month(); };
  for (std::size_t i = 0; i < observations.size(); ++i) {
    const auto& d = observations[i];
    if (!d.date.ok() || int(d.date.year()) < 1 || int(d.date.year()) > 9999 || (i && d.date <= observations[i - 1].date) ||
        d.precipitation_mm < 0 || std::isinf(d.precipitation_mm) || std::isinf(d.et0_mm))
      throw std::invalid_argument("monthly balance: invalid daily record");
  }
  std::vector<MonthlyBalance> result;
  std::size_t i = 0;
  for (auto m = period(observations.front().date); m <= period(observations.back().date); m += months{1}) {
    MonthlyBalance row{{m}};
    const unsigned length = unsigned((m / last).day());
    double rain = 0, et = 0;
    while (i < observations.size() && period(observations[i].date) == m) {
      const auto& d = observations[i++];
      if (std::isfinite(d.precipitation_mm)) {
        ++row.rain_days;
        rain += d.precipitation_mm;
      }
      if (std::isfinite(d.et0_mm)) {
        ++row.et0_days;
        et += d.et0_mm;
      }
    }
    if (row.rain_days == length) row.rain.precipitation_mm = rain;
    if (row.et0_days == length) row.et0_mm = et;
    if (row.rain_days == length && row.et0_days == length) row.balance_mm = rain - et;
    if (std::isinf(rain) || std::isinf(et) || std::isinf(row.balance_mm))
      throw std::overflow_error("monthly balance: flux overflow");
    result.push_back(row);
  }
  return result;
}

enum class FitStatus { insufficient, degenerate, fitted };
enum class ZeroRule { midpoint, upper };

struct GammaFit {
  std::size_t samples = 0, positive = 0;
  double zero_mass = missing, shape = missing, scale = missing;
  FitStatus status = FitStatus::insufficient;
};

// Fixed-location gamma MLE by a monotone, bracketed digamma solve. Flat or
// nearly deterministic samples are outside the validated shape range.
inline GammaFit fit(std::span<const double> totals, std::size_t minimum = 30) {
  if (minimum < 2) throw std::invalid_argument("SPI: at least two reference totals required");
  GammaFit g;
  long double mean = 0, log_mean = 0;
  for (double x : totals) {
    if (std::isnan(x)) continue;
    if (!(x >= 0 && std::isfinite(x))) throw std::invalid_argument("SPI: invalid precipitation");
    ++g.samples;
    if (x > 0) {
      ++g.positive;
      mean += (x - mean) / g.positive;
      log_mean += (std::log(x) - log_mean) / g.positive;
    }
  }
  if (g.samples) g.zero_mass = double(g.samples - g.positive) / g.samples;
  if (g.samples < minimum || g.positive < 2) return g;
  const double gap = double(std::log(mean) - log_mean);
  auto score = [](double a) { return std::log(a) - calx::special_functions::digamma(a); };
  double lo = 1.e-4, hi = 1.e4;
  if (!(gap > score(hi) && gap < score(lo))) {
    g.status = FitStatus::degenerate;
    return g;
  }
  for (int it = 0; it < 80; ++it) {
    const double m = (lo + hi) / 2;
    if (score(m) > gap)
      lo = m;
    else
      hi = m;
  }
  g.shape = (lo + hi) / 2;
  g.scale = double(mean / g.shape);
  if (!(g.scale > 0 && std::isfinite(g.scale))) throw std::overflow_error("SPI: invalid gamma scale");
  g.status = FitStatus::fitted;
  return g;
}

// The zero atom is placed at its midpoint by default. For extreme totals,
// compute the smaller tail directly and limit it to the declared floor.
inline double standardized(const GammaFit& g, double total, ZeroRule zeros = ZeroRule::midpoint,
                           double probability_floor = 1e-12) {
  using tyche::probability::Normal;
  if (!(probability_floor > 0 && probability_floor < .5) || (zeros != ZeroRule::midpoint && zeros != ZeroRule::upper))
    throw std::invalid_argument("SPI: invalid conversion settings");
  if (total < 0 || std::isinf(total)) throw std::invalid_argument("SPI: invalid total");
  if (std::isnan(total) || g.status != FitStatus::fitted) return missing;
  if (!(g.zero_mass >= 0 && g.zero_mass < 1 && g.shape > 0 && g.scale > 0 && std::isfinite(g.shape) &&
        std::isfinite(g.scale)))
    throw std::invalid_argument("SPI: invalid calibration");
  if (total == 0)
    return Normal::standard_quantile(std::max(probability_floor, g.zero_mass * (zeros == ZeroRule::midpoint ? .5 : 1.)));
  const double x = total / g.scale;
  const double upper = (1 - g.zero_mass) * calx::special_functions::gamma_q(g.shape, x);
  if (upper < .5) return -Normal::standard_quantile(std::max(upper, probability_floor));
  const double lower = g.zero_mass + (1 - g.zero_mass) * calx::special_functions::gamma_p(g.shape, x);
  return Normal::standard_quantile(std::max(lower, probability_floor));
}

struct Point {
  std::chrono::year_month date;
  double total = missing;
  double spi = missing;
};

struct Record {
  std::size_t scale_months;
  std::array<GammaFit, 12> fits;
  std::vector<Point> series;
};

// Missing months are inserted explicitly. A calibration total must begin
// and end inside the selected reference years.
inline Record spi(std::span<const Month> monthly, std::size_t scale, int first, int last, std::size_t minimum = 30,
                  ZeroRule zeros = ZeroRule::midpoint) {
  using namespace std::chrono;
  if (monthly.empty() || !scale || first < 1 || last > 9999 || last < first ||
      (zeros != ZeroRule::midpoint && zeros != ZeroRule::upper))
    throw std::invalid_argument("SPI: invalid series, scale or reference period");
  for (std::size_t i = 0; i < monthly.size(); ++i) {
    const auto& m = monthly[i];
    if (!m.date.ok() || int(m.date.year()) < 1 || int(m.date.year()) > 9999 || (i && m.date <= monthly[i - 1].date) ||
        m.precipitation_mm < 0 || std::isinf(m.precipitation_mm))
      throw std::invalid_argument("SPI: invalid month or observation");
  }
  const auto begin = monthly.front().date;
  const std::size_t n = (monthly.back().date - begin).count() + 1;
  if (scale > n) throw std::invalid_argument("SPI: accumulation exceeds data span");
  Record out{scale, {}, {}};
  out.series.reserve(n);
  std::vector<double> amounts(n, missing);
  for (const auto& m : monthly)
    amounts[(m.date - begin).count()] = m.precipitation_mm;
  std::array<std::vector<double>, 12> sample;
  std::size_t valid = 0;
  // Prefix sums permit a long scale while tracking completeness separately.
  std::vector<long double> cumulative(n + 1, 0);
  for (std::size_t i = 0; i < n; ++i) {
    const auto date = begin + months(int(i));
    out.series.push_back({date});
    const bool available = std::isfinite(amounts[i]);
    valid = available ? valid + 1 : 0;
    cumulative[i + 1] = cumulative[i] + (available ? amounts[i] : 0.);
    if (valid < scale) continue;
    const double total = double(cumulative[i + 1] - cumulative[i + 1 - scale]);
    if (!std::isfinite(total)) throw std::overflow_error("SPI: total overflow");
    out.series.back().total = total;
    if (int(out.series[i + 1 - scale].date.year()) >= first && int(date.year()) <= last)
      sample[unsigned(date.month()) - 1].push_back(total);
  }
  for (std::size_t j = 0; j < 12; ++j)
    out.fits[j] = fit(sample[j], minimum);
  for (auto& p : out.series)
    p.spi = standardized(out.fits[unsigned(p.date.month()) - 1], p.total, zeros);
  return out;
}

struct Event {
  std::chrono::year_month first, last, peak;
  std::size_t duration;
  double severity, minimum;
  bool left_censored, right_censored;
};

// A run of negative SPI qualifies if its minimum reaches the trigger.
// Severity is the sum of deficits. Record edges and gaps censor spells.
inline std::vector<Event> events(std::span<const Point> series, double trigger = -1.) {
  if (!std::isfinite(trigger) || trigger >= 0) throw std::invalid_argument("SPI: expected a negative trigger");
  for (std::size_t i = 0; i < series.size(); ++i) {
    if (!series[i].date.ok() || std::isinf(series[i].spi) ||
        (i && series[i].date - series[i - 1].date != std::chrono::months{1}))
      throw std::invalid_argument("SPI: expected complete monthly grid and finite or missing values");
  }
  std::vector<Event> out;
  for (std::size_t i = 0; i < series.size();) {
    if (!(series[i].spi < 0)) {
      ++i;
      continue;
    }
    const auto start = i;
    auto peak = i;
    double severity = 0;
    while (i < series.size() && series[i].spi < 0) {
      severity -= series[i].spi;
      if (series[i].spi < series[peak].spi) peak = i;
      ++i;
    }
    if (series[peak].spi <= trigger)
      out.push_back({series[start].date, series[i - 1].date, series[peak].date, i - start, severity, series[peak].spi,
                     start == 0 || std::isnan(series[start - 1].spi), i == series.size() || std::isnan(series[i].spi)});
  }
  return out;
}

} // namespace climate::drought
