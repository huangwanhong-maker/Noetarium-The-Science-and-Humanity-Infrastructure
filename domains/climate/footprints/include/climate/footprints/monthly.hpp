// Monthly heat above a local percentile and a deficit of antecedent
// precipitation. Each location has a separate threshold by target month.
#pragma once

#include <tyche/descriptive/summary.hpp>
#include <algorithm>
#include <cmath>
#include <limits>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace climate::footprints {

inline constexpr double missing = std::numeric_limits<double>::quiet_NaN();

struct Observation {
  double tx = missing; // monthly mean of daily maxima, degrees C
  double pr = missing; // total precipitation, mm
};

enum class State { no, yes, unknown };

struct Signal {
  double heat = missing;    // temperature minus its upper threshold
  double deficit = missing; // lower threshold minus precipitation
  State state() const {
    // One measured non-extreme is sufficient to rule out concurrence.
    if (heat <= 0 || deficit <= 0) return State::no;
    if (heat > 0 && deficit > 0) return State::yes;
    return State::unknown;
  }
};

namespace detail {
inline double finite(double x) {
  if (!std::isfinite(x)) throw std::range_error("footprints: numerical overflow");
  return x;
}
inline void validate(Observation x) {
  if (std::isinf(x.tx) || std::isinf(x.pr) || x.pr < 0)
    throw std::invalid_argument("footprints: nonfinite reading or negative precipitation");
}
inline void validate(Signal x) {
  if (std::isinf(x.heat) || std::isinf(x.deficit)) throw std::invalid_argument("footprints: infinite margin");
}
inline double margin(double x, double y) {
  if (std::isnan(x) || std::isnan(y)) return missing;
  const double d = finite(x - y);
  const auto roundoff = 32 * std::numeric_limits<double>::epsilon() * std::max({1., std::abs(x), std::abs(y)});
  return std::abs(d) <= roundoff ? 0. : d;
}
} // namespace detail

// January through December, complete calendar years, month-major with
// a fixed site order. Preserve missing months explicitly using NaNs.
template <class T> class Panel {
  int start_;
  std::size_t n_;
  std::vector<T> data_;

public:
  Panel(int year, std::size_t sites, std::vector<T> data) : start_(year), n_(sites), data_(std::move(data)) {
    if (year < 1 || year > 9999 || !n_ || data_.empty() || data_.size() % n_ || data_.size() / n_ % 12 ||
        data_.size() / n_ / 12 > std::size_t(10000 - year))
      throw std::invalid_argument("footprints: require complete years and nonzero site count");
    for (const auto& x : data_)
      detail::validate(x);
  }
  int first() const { return start_; }
  int last() const { return start_ + int(data_.size() / n_ / 12) - 1; }
  std::size_t sites() const { return n_; }
  std::span<const T> values() const { return data_; }
  std::span<const T> years(int first, int last) const {
    if (first < start_ || first > last || last > this->last()) throw std::out_of_range("footprints: unavailable years");
    return values().subspan(std::size_t(first - start_) * 12 * n_, std::size_t(last - first + 1) * 12 * n_);
  }
  std::span<const T> month(int year, unsigned month) const {
    if (!month || month > 12) throw std::out_of_range("footprints: calendar month must be 1 through 12");
    return years(year, year).subspan((month - 1) * n_, n_);
  }
};
using Weather = Panel<Observation>;
using Signals = Panel<Signal>;

struct Rule {
  double hot = .8, dry = .2;
  std::size_t window = 3;         // number of months in the precipitation sum
  std::size_t lag = 1;            // zero includes temperature month, one ends a month earlier
  std::size_t minimum_years = 25; // per site, month and variable
};

struct Threshold {
  double hot = missing, dry = missing;
  std::size_t temperature_years = 0, precipitation_years = 0;
};

class Reference {
  int start_, end_;
  Rule rule_;
  std::size_t sites_;
  std::vector<Threshold> thresholds_;

  // Sum in extended precision over the requested window only. No
  // infilling and no subtraction of nearly equal long-running totals.
  double rain(const Weather& x, std::size_t t, std::size_t i) const {
    if (t < rule_.lag || t - rule_.lag < rule_.window - 1) return missing;
    long double sum = 0;
    for (std::size_t k = 0; k < rule_.window; ++k) {
      const auto p = x.values()[(t - rule_.lag - k) * sites_ + i].pr;
      if (std::isnan(p)) return missing;
      sum += p;
    }
    return detail::finite(double(sum));
  }

public:
  Reference(const Weather& x, int first, int last, Rule rule = {})
      : start_(first), end_(last), rule_(rule), sites_(x.sites()), thresholds_(12 * x.sites()) {
    x.years(first, last);
    if (!(rule.hot > .5 && rule.hot < 1 && rule.dry > 0 && rule.dry < .5) || !rule.window || rule.minimum_years < 2 ||
        rule.minimum_years > std::size_t(last - first + 1))
      throw std::invalid_argument("footprints: invalid threshold specification or insufficient reference years");
    for (std::size_t m = 0; m < 12; ++m) {
      for (std::size_t i = 0; i < sites_; ++i) {
        std::vector<double> tx, totals;
        for (int y = first; y <= last; ++y) {
          const auto t = 12 * std::size_t(y - x.first()) + m;
          const double a = x.values()[t * sites_ + i].tx, p = rain(x, t, i);
          if (std::isfinite(a)) tx.push_back(a);
          if (std::isfinite(p)) totals.push_back(p);
        }
        auto& v = thresholds_[m * sites_ + i];
        v.temperature_years = tx.size();
        v.precipitation_years = totals.size();
        if (tx.size() >= rule.minimum_years) v.hot = tyche::descriptive::quantile(tx, rule.hot, 8);
        if (totals.size() >= rule.minimum_years) v.dry = tyche::descriptive::quantile(totals, rule.dry, 8);
      }
    }
  }
  int first() const { return start_; }
  int last() const { return end_; }
  const Rule& rule() const { return rule_; }
  const Threshold& at(unsigned month, std::size_t site) const {
    if (!month || month > 12 || site >= sites_) throw std::out_of_range("footprints: unavailable threshold index");
    return thresholds_[(month - 1) * sites_ + site];
  }
  // Only preceding precipitation is read. Allow the most recent wet/dry
  // state to be supplied without any target-month data in the panel.
  std::vector<double> antecedent(const Weather& x, int year, unsigned month) const {
    if (!rule_.lag || x.sites() != sites_ || year < x.first() || year > 9999 || month < 1 || month > 12)
      throw std::invalid_argument("footprints: antecedent requires positive lag, matching sites and valid date");
    const auto t = 12 * std::size_t(year - x.first()) + month - 1;
    if (t < rule_.lag || t - rule_.lag >= x.values().size() / sites_)
      throw std::out_of_range("footprints: last month of precipitation window is unavailable");
    std::vector<double> result(sites_);
    for (std::size_t i = 0; i < sites_; ++i)
      result[i] = detail::margin(at(month, i).dry, rain(x, t, i));
    return result;
  }
  Signals classify(const Weather& x) const {
    if (x.sites() != sites_) throw std::invalid_argument("footprints: different site counts");
    std::vector<Signal> result;
    result.reserve(x.values().size());
    for (std::size_t t = 0; t < x.values().size() / sites_; ++t)
      for (std::size_t i = 0; i < sites_; ++i) {
        const auto& v = thresholds_[(t % 12) * sites_ + i];
        result.push_back({detail::margin(x.values()[t * sites_ + i].tx, v.hot), detail::margin(v.dry, rain(x, t, i))});
      }
    return Signals(x.first(), sites_, std::move(result));
  }
};
} // namespace climate::footprints
