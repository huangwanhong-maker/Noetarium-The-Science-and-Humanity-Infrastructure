// Calibrated SAR power and two-date inference. See sar.md for the speckle model.
#pragma once

#include <calx/special_functions/gamma.hpp>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <numeric>
#include <optional>
#include <span>
#include <stdexcept>
#include <vector>

namespace geography::remote_sensing::sar {

inline constexpr double missing = std::numeric_limits<double>::quiet_NaN();

namespace detail {
inline double positive(double x) {
  if (!(x > 0 && std::isfinite(x))) throw std::invalid_argument("SAR: expected positive finite power");
  return x;
}
inline double looks(double n) {
  if (!(n >= 1 && n <= 10000)) throw std::invalid_argument("SAR: equivalent looks outside [1,10000]");
  return n;
}
inline double probability(double p) {
  if (!(p >= -1e-9 && p <= 1 + 1e-9)) throw std::runtime_error("SAR: unresolved probability");
  return std::clamp(p, 0., 1.);
}
} // namespace detail

inline double decibels(double power) { return 10 * std::log10(detail::positive(power)); }
inline double linear_power(double db) { return detail::positive(std::pow(10., db / 10)); }

// Digital Earth Africa s1_rtc. Linear gamma nought for one polarization.
// Mask 0 is no data, 1 is valid and 2 means in or near radar shadow.
inline double africa_rtc(double power, unsigned mask) {
  if (mask > 2) throw std::invalid_argument("SAR: unknown RTC mask");
  return mask == 1 && power > 0 && std::isfinite(power) ? power : missing;
}

struct PowerStatistics {
  std::size_t total = 0, valid = 0;
  double mean = missing, variance = missing, equivalent_looks = missing;
};

namespace detail {
struct Moments {
  std::size_t total = 0, n = 0;
  long double mean = 0, sum2 = 0;
  void add(double x) {
    ++total;
    if (std::isnan(x)) return;
    const long double residual = positive(x) - mean;
    mean += residual / ++n;
    sum2 += residual * (x - mean);
  }
  PowerStatistics stats() const {
    PowerStatistics result{total, n};
    if (n) result.mean = double(mean);
    if (n >= 2) {
      const long double variance = sum2 / (n - 1);
      result.variance = double(variance);
      if (!(result.variance >= 0 && std::isfinite(result.variance)) || (variance > 0 && !result.variance))
        throw std::overflow_error("SAR: unrepresentable power variance");
      if (variance > 0) result.equivalent_looks = double(mean * mean / variance);
    }
    return result;
  }
};
} // namespace detail

// Sample variance and method-of-moments ENL. Estimate ENL only on homogeneous support.
inline PowerStatistics statistics(std::span<const double> power) {
  detail::Moments moments;
  for (auto x : power)
    moments.add(x);
  return moments.stats();
}

struct Filtered {
  PowerStatistics neighborhood;
  double value = missing, gain = missing;
};

// Kuan linear MMSE filter for independent multiplicative noise. A clipped
// square includes its center. Preserve missing centers even with valid neighbors.
inline std::vector<Filtered> kuan(std::span<const double> power, std::size_t columns, std::size_t radius, double looks,
                                  std::size_t min_valid = 2) {
  detail::looks(looks);
  if (!columns || power.empty() || power.size() % columns || !radius || min_valid < 2)
    throw std::invalid_argument("SAR: invalid filter grid or support");
  const auto rows = power.size() / columns;
  std::vector<Filtered> out(power.size());
  for (std::size_t i = 0; i < power.size(); ++i) {
    const auto y = i / columns, x = i % columns;
    detail::Moments m;
    for (auto r = y - std::min(y, radius); r <= y + std::min(rows - y - 1, radius); ++r)
      for (auto c = x - std::min(x, radius); c <= x + std::min(columns - x - 1, radius); ++c)
        m.add(power[r * columns + c]);
    auto& p = out[i];
    p.neighborhood = m.stats();
    if (m.n < min_valid || std::isnan(power[i])) continue;
    // Var(Y)=(1+1/L) Var(X) + mean(X)^2/L. Gain = Var(X)/Var(Y).
    const auto enl = p.neighborhood.equivalent_looks;
    p.gain = std::isnan(enl) ? 0. : std::max(0., (looks - enl) / (looks + 1));
    p.value = std::lerp(p.neighborhood.mean, power[i], p.gain);
  }
  return out;
}

struct Change {
  double delta_db, lower_db, upper_db; // Equal-tail interval for true change.
  double p_decrease, p_increase, p_two_sided;
};

struct Darkening {
  double p_bright_before, p_dark_after, p_drop;
  double p_joint; // Intersection-union test. Large values weaken the joint evidence.
};

struct DarkeningThresholds {
  const double before_min, after_max, min_drop_db;
  DarkeningThresholds(double before_min_db, double after_max_db, double drop_db)
      : before_min(linear_power(before_min_db)), after_max(linear_power(after_max_db)), min_drop_db(drop_db) {
    if (!(before_min > after_max && min_drop_db > 0 && std::isfinite(min_drop_db)))
      throw std::invalid_argument("SAR: invalid darkening thresholds");
  }
};

// Each input is a mean on matched support. Calibrate the two independent
// gamma shapes externally. Cache F quantiles once for a family of comparisons.
class IntensityTest {
  double before_, after_, low_, high_;

  // CDF of F(2a,2b) evaluated at exp(log_ratio). Compute small upper tails
  // separately by reversing the dates. log odds avoid power-ratio overflow.
  static double lower(double log_ratio, double a, double b) {
    const double u = log_ratio + std::log(a / b);
    const double t = std::exp(-std::abs(u));
    const double x = u < 0 ? t / (1 + t) : 1 / (1 + t);
    return detail::probability(calx::special_functions::beta_i(a, b, x));
  }
  static double quantile_db(double probability, double a, double b) {
    // For a,b >= 1, the central intervals supported here lie well inside
    // these natural-log ratio bounds.
    double left = -100, right = 100;
    for (int i = 0; i < 80; ++i) {
      const auto mid = std::midpoint(left, right);
      if (lower(mid, a, b) < probability)
        left = mid;
      else
        right = mid;
    }
    return std::midpoint(left, right) * (10 / std::numbers::ln10);
  }

public:
  IntensityTest(double before_looks, double after_looks, double confidence = .95)
      : before_(detail::looks(before_looks)), after_(detail::looks(after_looks)) {
    if (!(confidence > 0 && confidence < 1)) throw std::invalid_argument("SAR: invalid confidence");
    const double p = (1 - confidence) / 2;
    low_ = quantile_db(p, after_, before_);
    high_ = -quantile_db(p, before_, after_);
  }

  Change compare(double before, double after) const {
    const double d = std::log(detail::positive(after)) - std::log(detail::positive(before));
    const double db = d * (10 / std::numbers::ln10);
    const double left = lower(d, after_, before_), right = lower(-d, before_, after_);
    return {db, db - high_, db - low_, left, right, std::min(1., 2 * std::min(left, right))};
  }

  // Require a bright baseline, dark second date and a minimum power loss.
  // All input powers are linear. Only thresholds and loss are in decibels.
  Darkening darkening(double before, double after, DarkeningThresholds thresholds) const {
    using namespace calx::special_functions;
    const double a = detail::positive(before) / thresholds.before_min;
    const double b = detail::positive(after) / thresholds.after_max;
    const double p = detail::probability(gamma_q(before_, before_ * a));
    const double q = detail::probability(gamma_p(after_, after_ * b));
    const double d = std::log(after) - std::log(before) + thresholds.min_drop_db * (std::numbers::ln10 / 10);
    const double r = lower(d, after_, before_);
    return {p, q, r, std::max({p, q, r})};
  }
};

enum class Correction { holm, benjamini_hochberg, benjamini_yekutieli };

// Each NaN occupies its planned place in the family as a test that cannot
// reject. It remains missing in the output. Never prefilter by observed change.
inline std::vector<double> adjust(std::span<const double> p, Correction method = Correction::holm) {
  if (method != Correction::holm && method != Correction::benjamini_hochberg && method != Correction::benjamini_yekutieli)
    throw std::invalid_argument("SAR: unknown multiple-test correction");
  std::vector<std::size_t> order;
  double factor = double(p.size());
  double harmonic = 0;
  for (std::size_t i = 0; i < p.size(); ++i) {
    if (method == Correction::benjamini_yekutieli) harmonic += 1. / (i + 1);
    if (std::isnan(p[i])) continue;
    if (!(p[i] >= 0 && p[i] <= 1)) throw std::invalid_argument("SAR: invalid probability");
    order.push_back(i);
  }
  std::sort(order.begin(), order.end(), [&](auto i, auto j) { return p[i] < p[j]; });
  std::vector<double> result(p.size(), missing);
  if (method == Correction::holm) {
    double last = 0;
    for (std::size_t i = 0; i < order.size(); ++i) {
      const auto index = order[i];
      last = std::clamp((p.size() - i) * p[index], last, 1.);
      result[index] = last;
    }
  } else {
    if (method == Correction::benjamini_yekutieli) factor *= harmonic;
    double last = 1;
    for (auto i = order.size(); i-- > 0;) {
      const auto index = order[i];
      last = std::min(last, factor * p[index] / (i + 1));
      result[index] = last;
    }
  }
  return result;
}

struct DarkeningBlock {
  PowerStatistics before, after;
  std::size_t paired = 0;
  std::optional<Change> change;
  std::optional<Darkening> evidence;
  double adjusted = missing;
};

// Disjoint square blocks, row-major. Only complete paired blocks support
// inference. Supply the effective looks for a full block to the test.
inline std::vector<DarkeningBlock> screen_darkening(std::span<const double> before, std::span<const double> after,
                                                    std::size_t columns, std::size_t side, const IntensityTest& test,
                                                    DarkeningThresholds thresholds, Correction method = Correction::holm) {
  if (!columns || !side || before.empty() || before.size() != after.size() || before.size() % columns || columns % side ||
      (before.size() / columns) % side)
    throw std::invalid_argument("SAR: grids must divide into complete blocks");
  const auto rows = before.size() / columns;
  std::vector<DarkeningBlock> blocks;
  std::vector<double> p;
  blocks.reserve(before.size() / side / side);
  p.reserve(before.size() / side / side);
  for (std::size_t y = 0; y < rows; y += side)
    for (std::size_t x = 0; x < columns; x += side) {
      auto& block = blocks.emplace_back();
      detail::Moments a, b;
      for (std::size_t i = 0; i < side; ++i)
        for (std::size_t j = 0; j < side; ++j) {
          const auto k = (y + i) * columns + x + j;
          a.add(before[k]);
          b.add(after[k]);
          if (!std::isnan(before[k]) && !std::isnan(after[k])) ++block.paired;
        }
      block.before = a.stats();
      block.after = b.stats();
      if (block.paired == block.before.total) {
        block.change = test.compare(block.before.mean, block.after.mean);
        block.evidence = test.darkening(block.before.mean, block.after.mean, thresholds);
      }
      p.push_back(block.evidence ? block.evidence->p_joint : missing);
    }
  const auto adjusted = adjust(p, method);
  for (std::size_t i = 0; i < blocks.size(); ++i)
    blocks[i].adjusted = adjusted[i];
  return blocks;
}
} // namespace geography::remote_sensing::sar
