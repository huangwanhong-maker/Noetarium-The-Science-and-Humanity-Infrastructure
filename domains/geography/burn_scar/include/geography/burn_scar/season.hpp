// Surface observations and a fixed, year-balanced seasonal reference.
#pragma once
#include <geography/remote_sensing/optical.hpp>

#include <chrono>
#include <map>
#include <numeric>
#include <vector>

namespace geography::burn_scar {
namespace detail {
inline void require(bool b, const char* what) {
  if (!b) throw std::invalid_argument(what);
}
inline bool unit(double x) { return x >= -1 && x <= 1; }
inline int days(int year) {
  require(year >= 1 && year <= 9999, "invalid year");
  return std::chrono::year(year).is_leap() ? 366 : 365;
}
inline double median(std::vector<double> x) {
  require(!x.empty(), "empty median");
  std::sort(x.begin(), x.end());
  return std::midpoint(x[(x.size() - 1) / 2], x[x.size() / 2]);
}
} // namespace detail

struct Signal {
  double nbr, ndvi;
};
struct Reading {
  int day; // day of acquisition, one-based day of year
  Signal value;
};
struct Frame {
  int year, first, last; // inclusive scheduled coverage, one calendar year
  std::optional<Reading> clear;
};

// Bridge for previously calibrated Landsat, Sentinel-2 and HLS pixels.
inline std::optional<Signal> optical(const remote_sensing::Pixel& pixel) {
  auto x = remote_sensing::indices(pixel);
  if (pixel.water_hint || !std::isfinite(x.nbr) || !std::isfinite(x.ndvi)) return {};
  return Signal{x.nbr, x.ndvi};
}

// MOD09A1 collection 6.1. Conservative screen for paired land indices.
// Keep scheduled but masked slots even in the absence of a source frame.
struct Terra {
  int day, red, nir, swir2;
  std::uint32_t qc;
  std::uint16_t state;
};
inline Frame mod09a1(int year, int start, std::optional<Terra> data) {
  const int length = detail::days(year);
  detail::require(start >= 1 && start <= length && (start - 1) % 8 == 0, "invalid 8-day composite start");
  Frame frame{year, start, std::min(start + 7, length), {}};
  if (!data) return frame;
  const auto [day, r, n, s, q, flags] = *data;
  if (day < frame.first || day > frame.last) return frame;
  // MODLAND, bands 1, 2 and 7 at highest quality. Atmospheric correction.
  if ((q & 0x3c0003ffu) != 0 || !(q & (1u << 30))) return frame;
  // Clear land. No shadow, cirrus, internal cloud/fire, snow or adjacency.
  if ((flags & 0xbf07u) || (flags & 0x38u) != 8 || ((flags >> 6) & 3) == 3) return frame;
  if (std::min({r, n, s}) < 0 || std::max({r, n, s}) > 10000 || n + s == 0 || n + r == 0) return frame;
  // The common 0.0001 scale factor cancels in both ratios.
  frame.clear = Reading{day, {double(n - s) / (n + s), double(n - r) / (n + r)}};
  return frame;
}

struct Severity {
  double difference;              // offset-corrected dNBR, unscaled index units
  std::optional<double> relative; // RdNBR undefined near zero reference
  double ratio;                   // RBR
};
inline Severity severity(double before, double after, double offset = 0, double floor = 1e-6) {
  detail::require(detail::unit(before) && detail::unit(after) && std::abs(offset) <= 2 && floor >= 0 && floor <= 1,
                  "invalid NBR contrast");
  double d = before - after - offset;
  Severity result{d, {}, d / (before + 1.001)};
  if (std::abs(before) > floor) result.relative = d / std::sqrt(std::abs(before));
  return result;
}

// A central order-statistic interval for the population median. Confidence
// requires independent annual draws from a common continuous distribution.
struct Reference {
  std::size_t years;
  double center, mad, low, high, coverage;
};
inline Reference reference(std::span<const double> annual, double level = .8) {
  const auto n = annual.size();
  detail::require(n > 0 && n <= 9999 && level > 0 && level < 1, "invalid seasonal reference design");
  std::vector<double> values(annual.begin(), annual.end());
  for (auto v : values)
    detail::require(detail::unit(v), "invalid seasonal index");
  std::sort(values.begin(), values.end());
  double center = std::midpoint(values[(n - 1) / 2], values[n / 2]);
  std::vector<double> deviations;
  for (auto v : values)
    deviations.push_back(std::abs(v - center));
  Reference ref{n, center, detail::median(deviations), -1, 1, 1};
  // Start from the middle of the binomial and add symmetric masses.
  // Compute P(Bin(n,1/2)=k) by recurrence around its mode to avoid
  // underflow in the tails when supplied a long annual history.
  auto middle = n / 2;
  std::vector<long double> weights(middle + 1, 1);
  for (auto k = middle; k > 0; --k)
    weights[k - 1] = weights[k] * k / (n - k + 1);
  auto total = 2 * std::accumulate(weights.begin(), weights.end(), 0.L) - (n % 2 == 0 ? 1 : 0);
  long double tail = 0;
  for (std::size_t k = 0; k < (n + 1) / 2; ++k) {
    tail += weights[k];
    auto confidence = static_cast<double>(std::max(0.L, 1 - 2 * tail / total));
    if (confidence < level) break;
    ref.low = values[k];
    ref.high = values[n - 1 - k];
    ref.coverage = confidence;
  }
  return ref;
}

struct Match {
  Reference nbr, ndvi;
};
namespace detail {
inline void check(const Frame& x) {
  require(x.first >= 1 && x.first <= x.last && x.last <= days(x.year), "invalid composite interval");
  if (x.clear)
    require(x.first <= x.clear->day && x.clear->day <= x.last && unit(x.clear->value.nbr) && unit(x.clear->value.ndvi),
            "invalid clear measurement");
}
inline double phase(int year, int day) {
  const bool leap = days(year) == 366;
  require(day >= 1 && day <= (leap ? 366 : 365), "invalid acquisition day");
  return !leap || day < 60 ? day : day == 60 ? 59.5 : day - 1;
}
} // namespace detail

class Baseline {
  struct Point {
    double phase;
    Signal value;
  };
  std::map<int, std::vector<Point>> years_;
  int last_;
  int radius_;
  std::size_t minimum_;
  double level_;

public:
  // Give each supported year one vote, even if one year has many more
  // acquisitions. The historical record must precede all monitored years.
  explicit Baseline(std::span<const Frame> history, int radius = 20, std::size_t minimum_years = 4, double level = .8)
      : last_(0), radius_(radius), minimum_(minimum_years), level_(level) {
    detail::require(!history.empty() && radius >= 0 && radius <= 182 && minimum_years > 0 && level > 0 && level < 1,
                    "invalid seasonal matching rules");
    int prior = 0;
    for (auto& x : history) {
      detail::check(x);
      detail::require(x.year > last_ || (x.year == last_ && x.first > prior), "overlapping or reversed reference frames");
      if (x.clear) years_[x.year].push_back({detail::phase(x.year, x.clear->day), x.clear->value});
      last_ = x.year;
      prior = x.last;
    }
  }
  std::optional<Match> at(int year, int day) const {
    detail::require(year > last_, "seasonal baseline overlaps monitored year");
    const double phase = detail::phase(year, day);
    std::vector<double> nbr, ndvi, an, bn;
    for (const auto& [y, points] : years_) {
      an.clear();
      bn.clear();
      for (auto x : points) {
        auto distance = std::abs(phase - x.phase);
        if (std::min(distance, 365 - distance) > radius_) continue;
        an.push_back(x.value.nbr);
        bn.push_back(x.value.ndvi);
      }
      if (!an.empty()) {
        nbr.push_back(detail::median(an));
        ndvi.push_back(detail::median(bn));
      }
    }
    if (nbr.size() < minimum_) return {};
    return Match{reference(nbr, level_), reference(ndvi, level_)};
  }
};

struct Contrast {
  Frame frame;
  std::optional<Match> matched;
  bool valid() const { return matched.has_value() && frame.clear.has_value(); }
  Signal deficit() const {
    detail::require(valid(), "unsupported spectral contrast");
    return {matched->nbr.center - frame.clear->value.nbr, matched->ndvi.center - frame.clear->value.ndvi};
  }
};

// The slots must cover a complete analysis season. Represent absent
// composites explicitly. No interpolation across clouds or missing files.
inline std::vector<Contrast> compare(const Baseline& baseline, std::span<const Frame> season) {
  detail::require(!season.empty(), "empty monitoring season");
  std::vector<Contrast> results;
  for (auto& x : season) {
    detail::check(x);
    if (!results.empty()) {
      const auto& prev = results.back().frame;
      detail::require((x.year == prev.year && x.first == prev.last + 1) ||
                          (x.year == prev.year + 1 && prev.last == detail::days(prev.year) && x.first == 1),
                      "noncontiguous seasons");
    }
    // Validate disjointness even for a wholly masked season.
    if (results.empty() && !x.clear) (void)baseline.at(x.year, x.first);
    results.push_back({x, x.clear ? baseline.at(x.year, x.clear->day) : std::nullopt});
  }
  return results;
}
} // namespace geography::burn_scar
