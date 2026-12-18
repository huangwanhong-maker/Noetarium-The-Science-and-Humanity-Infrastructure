// Number and dry-volume moments of particles above the activation diameter.
#pragma once

#include <chemistry/aerosol/kohler.hpp>

#include <cstddef>
#include <limits>
#include <map>
#include <numeric>
#include <utility>
#include <vector>

namespace chemistry::aerosol {

struct Mode {
  double number_cm3;
  double median_nm; // number median, dry diameter
  double geometric_sd;
  double kappa;
};
struct Population {
  double number_cm3 = 0;
  double volume_fraction = 0; // dry material
};

// Exact incomplete moments, including the limiting monodisperse case.
inline Population lognormal_above(Mode mode, double cutoff_nm) {
  detail::nonnegative(cutoff_nm, "negative size threshold");
  detail::nonnegative(mode.number_cm3, "negative mode concentration");
  detail::positive(mode.median_nm, "median diameter must be positive");
  detail::check_kappa(mode.kappa);
  if (!(std::isfinite(mode.geometric_sd) && mode.geometric_sd >= 1))
    throw std::invalid_argument("geometric standard deviation must be at least one");
  double sig = std::log(mode.geometric_sd), mu = std::log(mode.median_nm);
  auto tail = [&](int moment) {
    if (cutoff_nm == 0) return 1.;
    if (sig == 0) return static_cast<double>(mode.median_nm >= cutoff_nm);
    return .5 * std::erfc((std::log(cutoff_nm) - mu - moment * sig * sig) / (std::numbers::sqrt2 * sig));
  };
  double volume = mode.number_cm3 * std::exp(3 * mu + 4.5 * sig * sig) * (std::numbers::pi / 6) * 1e-21;
  return {mode.number_cm3 * tail(0), detail::checked(volume * tail(3))};
}

inline Population activated(std::span<const Mode> modes, double supersaturation, Water w = {}) {
  detail::positive(supersaturation, "supersaturation must be positive");
  const double kelvin = kelvin_length_nm(w);
  Population total;
  for (Mode mode : modes) {
    // For a point mass use the forward threshold. Rounding in a second
    // inversion could otherwise move every particle across the boundary.
    bool point = mode.geometric_sd == 1;
    auto part =
        lognormal_above(mode, point ? 0 : detail::nonzero(kelvin * critical_dry_ratio(supersaturation, mode.kappa)));
    if (point && supersaturation < critical_point(mode.median_nm, mode.kappa, w).supersaturation) continue;
    total.number_cm3 = detail::checked(total.number_cm3 + part.number_cm3);
    total.volume_fraction = detail::checked(total.volume_fraction + part.volume_fraction);
  }
  return total;
}

// A differential histogram with constant dN/dlog D within each bin and
// no extrapolation. The constructor takes integrated counts per cm^3.
class Spectrum {
  std::vector<double> edges_, tail_;
  static void validate(std::span<const double> edges, std::span<const double> counts) {
    if (counts.empty() || edges.size() != counts.size() + 1)
      throw std::invalid_argument("need at least one bin with both edges");
    double last = 0;
    for (double x : edges) {
      if (!(x > last && std::isfinite(x))) throw std::invalid_argument("diameters must be positive and increasing");
      last = x;
    }
    for (double x : counts)
      detail::nonnegative(x, "negative size-bin concentration");
  }

public:
  Spectrum(std::vector<double> edges_nm, std::span<const double> counts_cm3)
      : edges_(std::move(edges_nm)), tail_(edges_.size()) {
    validate(edges_, counts_cm3);
    for (std::size_t i = counts_cm3.size(); i > 0; --i)
      tail_[i - 1] = detail::checked(tail_[i] + counts_cm3[i - 1]);
  }

  static Spectrum from_dndlog10(std::vector<double> edges_nm, std::span<const double> dndlog10) {
    validate(edges_nm, dndlog10);
    std::vector<double> counts(dndlog10.size());
    for (std::size_t i = 0; i < counts.size(); ++i)
      counts[i] = dndlog10[i] * std::log1p((edges_nm[i + 1] - edges_nm[i]) / edges_nm[i]) / std::numbers::ln10;
    return Spectrum(std::move(edges_nm), counts);
  }

  double total_cm3() const { return tail_.front(); }
  double above_cm3(double cutoff_nm) const {
    detail::nonnegative(cutoff_nm, "invalid cutoff");
    if (cutoff_nm <= edges_.front()) return total_cm3();
    if (cutoff_nm >= edges_.back()) return 0;
    std::size_t j = std::upper_bound(edges_.begin(), edges_.end(), cutoff_nm) - edges_.begin();
    double share =
        std::log1p((edges_[j] - cutoff_nm) / cutoff_nm) / std::log1p((edges_[j] - edges_[j - 1]) / edges_[j - 1]);
    return std::lerp(tail_[j], tail_[j - 1], share);
  }
  double activated_cm3(double supersaturation, double kappa, Water w = {}) const {
    return above_cm3(critical_dry_nm(supersaturation, kappa, w));
  }
};

struct KappaInterval {
  double lower;
  double upper;
};

// Invert inclusive count bounds. A flat response over an empty bin can
// leave an interval of admissible kappa even for an exact count.
inline std::optional<KappaInterval> compatible_kappa(const Spectrum& spectrum, double supersaturation, double lower_cm3,
                                                     double upper_cm3, Water w = {}) {
  detail::nonnegative(lower_cm3, "negative CCN bound");
  detail::nonnegative(upper_cm3, "negative CCN bound");
  if (upper_cm3 < lower_cm3) throw std::invalid_argument("reversed CCN bounds");
  auto response = [&](double k) { return spectrum.activated_cm3(supersaturation, k, w); };
  double first = response(0), last = response(max_kappa);
  if (last < lower_cm3 || first > upper_cm3) return std::nullopt;
  auto crossing = [&](auto left) {
    double a = 0, b = max_kappa;
    for (int i = 0; i < 70; ++i) {
      double m = std::midpoint(a, b);
      if (left(response(m)))
        a = m;
      else
        b = m;
    }
    return std::midpoint(a, b);
  };
  double lo = first >= lower_cm3 ? 0 : crossing([&](double y) { return y < lower_cm3; });
  double hi = last <= upper_cm3 ? max_kappa : crossing([&](double y) { return y <= upper_cm3; });
  return KappaInterval{std::min(lo, hi), std::max(lo, hi)};
}

struct Observation {
  Spectrum dry;
  double supersaturation;
  double observed_cm3;
  Water water = {};
  double weight = 1;
};

struct ExternalMix {
  double lower_kappa;
  double upper_kappa;
  double upper_share; // within each size bin
  double predict_cm3(const Spectrum& dry, double supersaturation, Water w = {}) const {
    if (!(upper_share >= 0 && upper_share <= 1 && lower_kappa <= upper_kappa))
      throw std::invalid_argument("invalid external mixture");
    return std::lerp(dry.activated_cm3(supersaturation, lower_kappa, w),
                     dry.activated_cm3(supersaturation, upper_kappa, w), upper_share);
  }
};
struct ClosureFit {
  double single_kappa;
  double single_rmse_cm3;
  ExternalMix external;
  double external_rmse_cm3;
};

// Global grid search in endmember kappa, continuous constrained least
// squares in the mixing fraction. Tied single fits win over pairs.
inline ClosureFit fit_mixing(std::span<const Observation> train, std::span<const double> grid) {
  if (train.empty() || grid.empty()) throw std::invalid_argument("empty training observations or kappa grid");
  double prev = -1;
  for (double k : grid) {
    detail::check_kappa(k);
    if (k <= prev) throw std::invalid_argument("kappa grid must increase strictly");
    prev = k;
  }
  std::vector<std::vector<double>> predictions(grid.size());
  std::map<double, std::vector<double>> ratios;
  long double wsum = 0;
  for (const auto& o : train) {
    detail::nonnegative(o.observed_cm3, "negative CCN count");
    wsum += detail::positive(o.weight, "weights must be positive");
    detail::positive(o.supersaturation, "supersaturation must be positive");
    double a = kelvin_length_nm(o.water);
    auto& r = ratios[o.supersaturation];
    if (r.empty())
      for (double k : grid)
        r.push_back(critical_dry_ratio(o.supersaturation, k));
    for (std::size_t j = 0; j < grid.size(); ++j)
      predictions[j].push_back(o.dry.above_cm3(detail::nonzero(a * r[j])));
  }
  auto loss = [&](std::size_t i, std::size_t j, double q) {
    long double sum = 0;
    for (std::size_t l = 0; l < train.size(); ++l) {
      long double r = std::lerp(predictions[i][l], predictions[j][l], q) - train[l].observed_cm3;
      sum += train[l].weight * r * r;
    }
    return sum;
  };
  ClosureFit fit{};
  long double best = std::numeric_limits<long double>::infinity();
  for (std::size_t i = 0; i < grid.size(); ++i) {
    auto s = loss(i, i, 0);
    if (s < best) {
      best = s;
      fit.single_kappa = grid[i];
    }
  }
  auto rmse = [&] { return detail::checked(static_cast<double>(std::sqrt(best / wsum))); };
  fit.single_rmse_cm3 = rmse();
  fit.external = {fit.single_kappa, fit.single_kappa, 0};
  for (std::size_t i = 0; i < grid.size(); ++i) {
    for (std::size_t j = i + 1; j < grid.size(); ++j) {
      long double xy = 0, xx = 0;
      for (std::size_t l = 0; l < train.size(); ++l) {
        long double d = predictions[j][l] - predictions[i][l];
        long double r = train[l].observed_cm3 - predictions[i][l];
        xy += train[l].weight * d * r;
        xx += train[l].weight * d * d;
      }
      if (!(xy > 0 && xy < xx)) continue; // endpoint or identical response
      double q = static_cast<double>(xy / xx);
      auto s = loss(i, j, q);
      if (s < best) {
        best = s;
        fit.external = {grid[i], grid[j], q};
      }
    }
  }
  fit.external_rmse_cm3 = rmse();
  return fit;
}

} // namespace chemistry::aerosol
