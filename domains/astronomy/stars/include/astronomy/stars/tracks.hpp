// Evolutionary tracks at actual ages. The solver supplies individual stars.
// The grid also accepts external tracks with the same units and age convention.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <map>
#include <numbers>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include <astronomy/stars/evolution.hpp>

namespace astronomy::stars {

struct TrackPoint {
  double age, radius, luminosity, central_hydrogen;  // years, solar units, solar units, mass fraction

  double temperature() const {
    const double r = radius * solar_radius;
    return std::pow(luminosity * solar_luminosity / (4 * std::numbers::pi * r * r * physis::radiation::stefan_boltzmann), 0.25);
  }
};

namespace detail {
inline TrackPoint blend_tracks(const TrackPoint& a, const TrackPoint& b, double weight, double age) {
  auto geometric = [=](double x, double y) { return std::exp(std::lerp(std::log(x), std::log(y), weight)); };
  return {age, geometric(a.radius, b.radius), geometric(a.luminosity, b.luminosity),
          std::lerp(a.central_hydrogen, b.central_hydrogen, weight)};
}
}  // namespace detail

class EvolutionTrack {
 public:
  EvolutionTrack(double initial_mass, double metals, std::vector<TrackPoint> points)
      : mass_(initial_mass), metals_(metals), points_(std::move(points)) {
    if (!(mass_ > 0 && std::isfinite(mass_) && metals_ >= 0 && metals_ < 1 && points_.size() >= 2))
      throw std::invalid_argument("EvolutionTrack: invalid mass, metallicity or sample count");
    double last = -1;
    for (const auto& p : points_) {
      if (!(std::isfinite(p.age) && p.age >= 0 && p.age > last && p.radius > 0 && std::isfinite(p.radius) &&
            p.luminosity > 0 && std::isfinite(p.luminosity) && p.central_hydrogen >= 0 && p.central_hydrogen <= 1))
        throw std::invalid_argument("EvolutionTrack: nonphysical point or ages out of order");
      last = p.age;
    }
  }
  double initial_mass() const { return mass_; }
  double metals() const { return metals_; }
  const std::vector<TrackPoint>& points() const { return points_; }

  TrackPoint at(double age) const {
    if (!(age >= points_.front().age && age <= points_.back().age))
      throw std::out_of_range("EvolutionTrack: outside tabulated ages");
    const auto it = std::lower_bound(points_.begin(), points_.end(), age,
                                     [](const auto& p, double t) { return p.age < t; });
    if (it->age == age) return *it;
    const auto& a = *(it - 1);
    return detail::blend_tracks(a, *it, (age - a.age) / (it->age - a.age), age);
  }

 private:
  double mass_, metals_;
  std::vector<TrackPoint> points_;
};

// Preserve every accepted step. A failed or incomplete integration never presents
// a truncated track as a successful evolution to the requested age.
inline EvolutionTrack evolve_track(Star& star, double until, std::size_t maximum_steps = 5000) {
  if (!(until > star.age() && std::isfinite(until))) throw std::invalid_argument("evolve_track: invalid final age");
  std::vector<TrackPoint> points;
  const auto record = [&]() {
    points.push_back({star.age(), star.radius(), star.luminosity(), star.central("p")});
  };
  record();
  while (star.age() < until) {
    if (points.size() > maximum_steps) throw std::runtime_error("evolve_track: step budget exhausted");
    star.advance(until);
    if (!(star.age() > points.back().age)) throw std::runtime_error("evolve_track: time did not advance");
    record();
  }
  return {star.initial_options().mass, star.initial_options().metals, std::move(points)};
}

// A calibration for this particular mesh, age and GS98 opacity product only.
// See tracks.md for the fit, the held-out observables and the mesh sensitivity.
inline StarOptions solar_track_options() {
  StarOptions options;
  options.hydrogen = 0.6989;
  options.metals = 0.017;
  options.mixing = 1.936;
  return options;
}

// Interpolate in log mass within a metallicity then in linear Z. The two mass
// grids may differ. At the chosen age each required corner must exist.
class TrackGrid {
 public:
  void insert(EvolutionTrack track) {
    const double z = track.metals(), mass = track.initial_mass();
    if (!tracks_[z].emplace(mass, std::move(track)).second)
      throw std::invalid_argument("TrackGrid: duplicate mass and metallicity");
  }

  TrackPoint at(double mass, double z, double age) const {
    if (!(std::isfinite(mass) && std::isfinite(z))) throw std::invalid_argument("TrackGrid: nonfinite coordinates");
    const auto row = [&](const auto& series) {
      auto hi = series.lower_bound(mass);
      if (hi != series.end() && hi->first == mass) return hi->second.at(age);
      if (hi == series.begin() || hi == series.end()) throw std::out_of_range("TrackGrid: mass outside grid");
      const auto lo = std::prev(hi);
      const double f = std::log(mass / lo->first) / std::log(hi->first / lo->first);
      return detail::blend_tracks(lo->second.at(age), hi->second.at(age), f, age);
    };
    const auto hi = tracks_.lower_bound(z);
    if (hi != tracks_.end() && hi->first == z) return row(hi->second);
    if (hi == tracks_.begin() || hi == tracks_.end()) throw std::out_of_range("TrackGrid: metallicity outside grid");
    const auto lo = std::prev(hi);
    return detail::blend_tracks(row(lo->second), row(hi->second), (z - lo->first) / (hi->first - lo->first), age);
  }

  std::vector<TrackPoint> isochrone(std::span<const double> masses, double z, double age) const {
    std::vector<TrackPoint> result;
    result.reserve(masses.size());
    for (double mass : masses) result.push_back(at(mass, z, age));
    return result;
  }

 private:
  std::map<double, std::map<double, EvolutionTrack>> tracks_;
};

}  // namespace astronomy::stars
