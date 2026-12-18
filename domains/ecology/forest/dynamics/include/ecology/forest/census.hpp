// Constant competing risks and a drift model for repeatedly measured diameters.
// Each risk interval starts alive. Each growth series follows one survivor.
#pragma once
#include "dynamics_checks.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <numeric>
#include <span>
#include <stdexcept>
#include <vector>

namespace ecology::forest::dynamics {

enum class Fate { survived, died, removed, unknown };
struct RiskInterval {
  double years;
  Fate fate;
};
struct Probabilities {
  double survived, died, removed;
};
struct Hazards {
  double death = 0, removal = 0; // per year
  Probabilities probabilities(double years) const {
    detail::nonnegative(years);
    detail::nonnegative(death);
    detail::nonnegative(removal);
    const double total = detail::finite(death + removal);
    if (total == 0) return {1, 0, 0};
    const double loss = -std::expm1(-total * years);
    return {std::exp(-total * years), (death / total) * loss, (removal / total) * loss};
  }
};
struct RiskFit {
  Hazards rates;
  std::size_t survived = 0, died = 0, removed = 0, excluded = 0;
  double log_likelihood = 0;
  double total_se = NAN, death_se = NAN, removal_se = NAN; // interior observed information, independent intervals
};

// Censored event time, observed cause. At a common interval this reduces to
// -log(survival fraction)/years, split by the two observed causes.
inline RiskFit fit_risks(std::span<const RiskInterval> sample) {
  RiskFit f;
  std::vector<double> losses;
  long double exposure = 0;
  for (const auto& r : sample) {
    detail::positive(r.years);
    switch (r.fate) {
    case Fate::survived:
      ++f.survived;
      exposure += r.years;
      break;
    case Fate::died:
      ++f.died;
      losses.push_back(r.years);
      break;
    case Fate::removed:
      ++f.removed;
      losses.push_back(r.years);
      break;
    case Fate::unknown:
      ++f.excluded;
      break;
    default:
      throw std::invalid_argument("unknown fate code");
    }
  }
  if (!f.survived) throw std::invalid_argument("no survivor exposure implies no finite identifiable loss hazard");
  if (losses.empty()) return f;

  // h * score = sum hT/expm1(hT) - h * survivor exposure.
  // Each event contributes at most one, so this brackets the unique zero.
  auto weight = [](long double x) {
    if (x == 0) return 1.L;
    if (!std::isfinite(x)) return 0.L;
    return x * std::exp(-x) / -std::expm1(-x);
  };
  long double lo = 0, hi = losses.size() / exposure;
  while (hi - lo > 1e-16L * hi) {
    const long double h = std::midpoint(lo, hi);
    if (lo == h || h == hi) break;
    long double score = -h * exposure;
    for (double t : losses)
      score += weight(h * t);
    if (score > 0)
      lo = h;
    else
      hi = h;
  }
  const long double h = std::midpoint(lo, hi);
  const long double p = static_cast<long double>(f.died) / losses.size();
  const long double q = static_cast<long double>(f.removed) / losses.size();
  f.rates = {detail::finite(h * p), detail::finite(h * q)};
  if ((f.died && !f.rates.death) || (f.removed && !f.rates.removal)) throw std::overflow_error("loss rate underflow");
  long double scaled_information = 0, ll = -h * exposure;
  for (double t : losses) {
    const long double x = h * t;
    const long double w = weight(x);
    if (w > 0) scaled_information += w * (w + x);
    ll += std::log(-std::expm1(-x));
  }
  if (p) ll += f.died * std::log(p);
  if (q) ll += f.removed * std::log(q);
  f.log_likelihood = detail::finite(ll);
  f.total_se = detail::finite(h / std::sqrt(scaled_information));
  if (p && q) {
    const long double vp = p * q / losses.size();
    f.death_se = detail::finite(h * std::sqrt(p * p / scaled_information + vp));
    f.removal_se = detail::finite(h * std::sqrt(q * q / scaled_information + vp));
  }
  return f;
}

struct Measurement {
  double year, diameter_cm, error_sd_cm;
};
using History = std::vector<Measurement>;
struct GrowthFit {
  double drift_cm_year, se_cm_year, log_likelihood, residual_chisq;
  std::size_t increments, negative;
};

// GLS on first differences removes one unknown initial diameter per tree.
// Measurement noise at a shared visit enters adjacent increments with opposite
// signs. A tridiagonal LDLᵀ sweep whitens both the response and the elapsed time.
inline GrowthFit fit_growth(std::span<const History> survivors, double process_variance_cm2_year) {
  detail::nonnegative(process_variance_cm2_year);
  std::size_t n = 0, negative = 0;
  long double information = 0, drift = 0, logdet = 0, rss = 0;
  for (const auto& series : survivors) {
    if (series.size() < 2) throw std::invalid_argument("two or more visits per growth history required");
    long double d = 0, x = 0, y = 0, v = 0, prior = 0;
    for (std::size_t j = 0; j < series.size(); ++j) {
      const auto& m = series[j];
      if (!std::isfinite(m.year)) throw std::invalid_argument("nonfinite visit time");
      detail::positive(m.diameter_cm);
      detail::nonnegative(m.error_sd_cm);
      const long double next = static_cast<long double>(m.error_sd_cm) * m.error_sd_cm;
      if (j > 0) {
        const long double dt = static_cast<long double>(m.year) - series[j - 1].year;
        if (!(dt > 0)) throw std::invalid_argument("growth visits must have increasing times");
        const long double dy = static_cast<long double>(m.diameter_cm) - series[j - 1].diameter_cm;
        ++n;
        if (dy < 0) ++negative;
        const long double l = j == 1 ? 0 : -v / d;
        // The Schur complement v - v²/d equals v*prior/d. Keep prior
        // separate to preserve a precise endpoint next to a noisy visit.
        prior = process_variance_cm2_year * dt + (j == 1 ? v : -l * prior);
        d = prior + next;
        if (!(d > 0)) throw std::invalid_argument("singular increment error covariance");
        x = dt - l * x;
        y = dy - l * y;
        // Online weighted residual sum of squares avoids subtracting two
        // nearly equal large terms for trajectories close to a straight line.
        const long double precision = x * x / d, delta = y / x - drift;
        const long double total = information + precision;
        rss += precision * (information / total) * delta * delta;
        drift += (precision / total) * delta;
        information = total;
        logdet += std::log(d);
      }
      v = next;
    }
  }
  if (!n) throw std::invalid_argument("no observed growth increments");
  const long double ll = -.5L * (n * std::log(2 * std::numbers::pi_v<long double>) + logdet + rss);
  return {detail::finite(drift),
          detail::finite(1 / std::sqrt(information)),
          detail::finite(ll),
          detail::finite(rss),
          n,
          negative};
}
struct PanelPlot {
  std::vector<RiskInterval> risks;
  std::vector<History> survivors;
};
struct PanelFit {
  RiskFit risks;
  GrowthFit growth;
  // Natural loss, removal, diameter drift. Rows and columns in this order.
  std::array<std::array<double, 3>, 3> covariance{};
  std::vector<std::array<double, 3>> leave_one_out;
};

// Delete one whole plot, including its survivors' growth histories. This
// estimates sampling variation across independent exchangeable clusters.
// Keep plots with risks but no usable growth observations in the analysis.
inline PanelFit fit_panel(std::span<const PanelPlot> plots, double process_variance_cm2_year) {
  if (plots.size() < 2) throw std::invalid_argument("at least two independent plots required");
  for (const auto& p : plots) {
    bool has_risk = false;
    for (auto r : p.risks)
      has_risk |= r.fate != Fate::unknown;
    if (!has_risk) throw std::invalid_argument("each included plot needs at least one known outcome");
  }
  auto fit = [&](std::size_t omit) {
    std::vector<RiskInterval> risks;
    std::vector<History> histories;
    for (std::size_t i = 0; i < plots.size(); ++i)
      if (i != omit) {
        const auto& p = plots[i];
        risks.insert(risks.end(), p.risks.begin(), p.risks.end());
        histories.insert(histories.end(), p.survivors.begin(), p.survivors.end());
      }
    return PanelFit{fit_risks(risks), fit_growth(histories, process_variance_cm2_year), {}, {}};
  };
  const std::size_t n = plots.size();
  auto out = fit(n);
  std::array<long double, 3> center{};
  for (std::size_t i = 0; i < n; ++i) {
    const auto r = fit(i);
    std::array<double, 3> values{r.risks.rates.death, r.risks.rates.removal, r.growth.drift_cm_year};
    out.leave_one_out.push_back(values);
    for (std::size_t j = 0; j < 3; ++j)
      center[j] += static_cast<long double>(values[j]) / n;
  }
  for (std::size_t j = 0; j < 3; ++j)
    for (std::size_t k = 0; k <= j; ++k) {
      long double ss = 0;
      for (const auto& a : out.leave_one_out)
        ss += (a[j] - center[j]) * (a[k] - center[k]);
      out.covariance[j][k] = out.covariance[k][j] = detail::finite(ss * (n - 1) / n);
    }
  return out;
}

} // namespace ecology::forest::dynamics
