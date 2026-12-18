// Superlevel sets of density relative to r^2 dr dOmega. Coordinate
// volume in luminosity distance, without cosmological corrections.
#pragma once
#include <astronomy/localization/posterior.hpp>

namespace astronomy::localization {
struct Sector {
  Cell cell;
  double inner, outer, mass;
};
struct Volume {
  double represented; // original sky probability with a radial model
  double mass;        // enclosed probability on the original, unconditioned sky
  double volume;
  double log_threshold; // density before conditioning
  std::vector<Sector> sectors;
};

inline Volume credible_volume(const Posterior& sky, double fraction) {
  if (!(fraction > 0 && fraction < 1)) throw std::invalid_argument("conditional mass in (0,1)");
  struct Mode {
    const Tile* tile;
    double peak;
  };
  std::vector<Mode> modes;
  long double represented = 0;
  for (auto& t : sky.tiles())
    if (t.distance && t.density > 0) {
      modes.push_back({&t, std::log(t.density) + t.distance->log_volume_peak()});
      represented += t.mass();
    }
  if (modes.empty() || represented <= 0) throw std::invalid_argument("no radial probability");
  std::sort(modes.begin(), modes.end(), [](auto a, auto b) { return a.peak > b.peak; });
  auto enclosed = [&](double threshold, Volume* out = nullptr) {
    long double sum = 0, volume = 0;
    for (auto& mode : modes) {
      if (mode.peak <= threshold) break;
      auto& t = *mode.tile;
      auto [a, b] = t.distance->interval(mode.peak - threshold);
      const auto p = t.mass() * t.distance->probability(a, b);
      sum += p;
      if (out) {
        out->sectors.push_back({t.cell, a, b, p});
        volume += static_cast<long double>(t.cell.area()) * (b - a) * (a * a + a * b + b * b) / 3;
      }
    }
    if (out) {
      out->mass = static_cast<double>(sum);
      out->volume = static_cast<double>(volume);
      if (!std::isfinite(out->volume)) throw std::overflow_error("unrepresentable credible volume");
    }
    return sum;
  };
  const double upper = modes.front().peak;
  double hi = upper, lo = upper - 1;
  const auto target = represented * fraction;
  while (enclosed(lo) < target) {
    if (upper - lo > 4096) throw std::runtime_error("unresolved credible mass");
    lo -= upper - lo;
  }
  for (int k = 0; k < 60; ++k) {
    double mid = std::midpoint(lo, hi);
    if (lo == mid || hi == mid) break;
    if (enclosed(mid) >= target)
      lo = mid;
    else
      hi = mid;
  }
  Volume result{static_cast<double>(represented), 0, 0, lo, {}};
  enclosed(lo, &result);
  if (std::abs(result.mass - target) > 1.e-8L * represented) throw std::runtime_error("credible volume accuracy");
  return result;
}
} // namespace astronomy::localization
