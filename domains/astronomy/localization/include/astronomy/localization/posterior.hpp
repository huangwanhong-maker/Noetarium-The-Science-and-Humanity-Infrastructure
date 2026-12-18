#pragma once

#include <astronomy/large_scale_structure/selection.hpp>
#include <astronomy/localization/coverage.hpp>
#include <astronomy/localization/distance.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <vector>

namespace astronomy::localization {
struct Tile {
  Cell cell;
  double density; // per steradian
  std::optional<Distance> distance{};
  double mass() const { return density * cell.area(); }
};

struct Contour {
  double density;
  double above, through; // strictly above threshold density and including ties
  double area_above, area_through;
  // Fractional solid angle at the requested mass within a constant-density plateau.
  double area(double probability) const {
    if (!(probability >= above && probability <= through) || density == 0)
      throw std::invalid_argument("probability outside contour");
    return std::clamp(area_above + (probability - above) / density, area_above, area_through);
  }
};
struct Radial {
  double represented; // sky mass with a distance model within the footprint
  double unknown;
  double mean, sd; // conditional on represented support, zero for empty support
};
struct Bounds {
  double lower, upper;
};

class Posterior {
  std::vector<Tile> sky_;
  unsigned order_ = 0;
  double initial_mass_ = 0;
  std::vector<std::size_t> descending_;

public:
  explicit Posterior(std::vector<Tile> sky, double tolerance = 1e-6) : sky_(std::move(sky)) {
    if (!(tolerance >= 0 && tolerance < 1)) throw std::invalid_argument("invalid normalization tolerance");
    std::sort(sky_.begin(), sky_.end(),
              [](const auto& a, const auto& b) { return a.cell.range().lo < b.cell.range().lo; });
    Index first = 0;
    long double mass = 0;
    for (const auto& tile : sky_) {
      auto r = tile.cell.range();
      if (first != r.lo || !(std::isfinite(tile.density) && tile.density >= 0))
        throw std::invalid_argument("incomplete, overlapping or invalid sky");
      first = r.hi;
      order_ = std::max(order_, tile.cell.order());
      mass += static_cast<long double>(tile.density) * r.area();
    }
    initial_mass_ = static_cast<double>(mass);
    if (first != sky_size || std::abs(initial_mass_ - 1) > tolerance)
      throw std::invalid_argument("sky support or integrated probability");
    for (auto& t : sky_)
      t.density /= initial_mass_;
    descending_.resize(sky_.size());
    std::iota(descending_.begin(), descending_.end(), 0);
    std::stable_sort(descending_.begin(), descending_.end(),
                     [&](auto i, auto j) { return sky_[i].density > sky_[j].density; });
  }
  const std::vector<Tile>& tiles() const { return sky_; }
  double initial_mass() const { return initial_mass_; }
  unsigned order() const { return order_; }
  const Tile& locate(Cell q) const {
    auto r = q.range();
    auto it = std::lower_bound(sky_.begin(), sky_.end(), r.lo, [](auto& t, auto id) { return t.cell.range().hi <= id; });
    if (it == sky_.end() || r.hi > it->cell.range().hi) throw std::invalid_argument("query crosses sky map cells");
    return *it;
  }
  const Tile& locate(large_scale_structure::SkyPosition sky) const {
    if (order_ > 24) throw std::invalid_argument("angular lookup supports orders through 24, use a NESTED cell");
    const large_scale_structure::SurveyMask grid(1u << order_, {{0}});
    return locate(Cell::nested(order_, grid.pixel(sky)));
  }
  Contour rank(double density) const {
    if (!(density >= 0 && std::isfinite(density))) throw std::invalid_argument("invalid rank density");
    long double mass = 0, tie = 0;
    Index pixels = 0, plateau = 0;
    for (auto i : descending_) {
      const auto& t = sky_[i];
      if (t.density < density) break;
      auto r = t.cell.range();
      if (t.density > density) {
        mass += t.mass();
        pixels += r.hi - r.lo;
      } else {
        tie += t.mass();
        plateau += r.hi - r.lo;
      }
    }
    return {density, static_cast<double>(mass), std::min(1., static_cast<double>(mass + tie)),
            static_cast<double>(pixels) * pixel_area, static_cast<double>(pixels + plateau) * pixel_area};
  }
  Contour credible(double probability) const {
    if (!(probability > 0 && probability <= 1)) throw std::invalid_argument("invalid credible probability");
    long double mass = 0;
    double threshold = 0;
    for (auto i : descending_) {
      const auto& t = sky_[i];
      if (t.density == 0) break;
      mass += t.mass();
      threshold = t.density;
      if (probability < 1 && mass >= probability) break;
    }
    auto c = rank(threshold);
    // The mass above and the plateau may be summed in a different order.
    c.through = std::max(probability, c.through);
    return c;
  }
  Coverage region(double density, bool ties = true) const {
    if (!(density >= 0 && std::isfinite(density))) throw std::invalid_argument("invalid threshold");
    std::vector<Cell> cells;
    for (const auto& t : sky_)
      if (t.density > density || (ties && t.density == density)) cells.push_back(t.cell);
    return Coverage(cells);
  }
  template <class F> void integrate(const Coverage& mask, F&& f) const {
    auto j = sky_.begin();
    for (auto r : mask.ranges()) {
      while (j != sky_.end() && j->cell.range().hi <= r.lo)
        ++j;
      while (j != sky_.end() && j->cell.range().lo < r.hi) {
        auto z = j->cell.range();
        auto pixels = std::min(z.hi, r.hi) - std::max(z.lo, r.lo);
        if (j->density > 0) f(*j, static_cast<double>(pixels) * pixel_area * j->density);
        if (z.hi > r.hi) break;
        ++j;
      }
    }
  }
  double mass(const Coverage& mask) const {
    long double m = 0;
    integrate(mask, [&](const auto&, double p) { m += p; });
    return static_cast<double>(m);
  }
  Radial radial(const Coverage& mask) const {
    long double m = 0, missing = 0, mean = 0, m2 = 0;
    integrate(mask, [&](const auto& t, double p) {
      if (!t.distance) {
        missing += p;
        return;
      }
      if (p == 0) return;
      long double d = t.distance->mean() - mean, s = t.distance->standard_deviation();
      m2 += p * (s * s + m / (m + p) * d * d);
      mean += d * (p / (m + p));
      m += p;
    });
    return {double(m), double(missing), double(mean), m > 0 ? double(std::sqrt(m2 / m)) : 0.};
  }
  Bounds shell(const Coverage& mask, double lo, double hi) const {
    if (!(lo >= 0 && lo <= hi)) throw std::invalid_argument("invalid radial shell");
    long double m = 0, remaining = 0;
    integrate(mask, [&](const auto& t, double p) {
      if (t.distance)
        m += p * t.distance->probability(lo, hi);
      else if (lo == 0 && std::isinf(hi))
        m += p;
      else if (hi > lo)
        remaining += p;
    });
    return {double(m), double(m + remaining)};
  }
};

struct Similarity {
  double overlap;  // one minus total variation
  double affinity; // Bhattacharyya coefficient
  double js;       // Jensen-Shannon divergence in nats
};
inline Similarity compare(const Posterior& x, const Posterior& y) {
  long double overlap = 0, affinity = 0, js = 0;
  auto i = x.tiles().begin(), j = y.tiles().begin();
  while (i != x.tiles().end() && j != y.tiles().end()) {
    const auto a = i->cell.range(), b = j->cell.range();
    const double area = Interval{std::max(a.lo, b.lo), std::min(a.hi, b.hi)}.area();
    const double p = i->density, q = j->density;
    overlap += std::min(p, q) * area;
    affinity += std::sqrt(p) * std::sqrt(q) * area;
    if (p > 0) js += .5 * area * p * (std::log(2 * p) - std::log(p + q));
    if (q > 0) js += .5 * area * q * (std::log(2 * q) - std::log(p + q));
    if (a.hi <= b.hi) ++i;
    if (b.hi <= a.hi) ++j;
  }
  return {double(overlap), double(affinity), std::max(0., double(js))};
}
} // namespace astronomy::localization
