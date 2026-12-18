// Improved-tangent NEB with one optional climbing image and bounded FIRE relaxation.
// All Cartesian images use the same ordering and a common unwrapped frame.
#pragma once
#include <molecular_science/geometry/stationary.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace molecular_science::pathways {

using geometry::Positions;
using geometry::Vec3;
using Path = std::vector<Positions>;

struct Options {
  double spring = 1000;           // kJ/(mol nm^2)
  double tolerance = 1e-4;        // maximum atom force norm, kJ/(mol nm)
  double initial_step = .001;     // fictitious time at unit mass
  double maximum_step = .01;
  double max_displacement = .01;  // nm per atom per update
  int climb_after = 50;           // ordinary NEB updates before climbing
  int limit = 5000;
  bool climb = true;
};

enum class Stop { converged, iteration_limit, stalled, no_interior_peak };

struct Band {
  Path images;
  std::vector<double> energies, distance, residuals;  // cumulative Cartesian distance, NEB force maxima
  std::size_t peak = 0;                               // includes endpoints
  std::optional<std::size_t> climbing;
  double max_force = 0;
  int iterations = 0;
  Stop stop = Stop::iteration_limit;

  bool converged() const { return stop == Stop::converged; }
  double forward_barrier() const { return energies.at(peak) - energies.front(); }
  double reverse_barrier() const { return energies.at(peak) - energies.back(); }
};

inline Path interpolate(std::span<const Vec3> start, std::span<const Vec3> end, std::size_t count) {
  if (start.empty() || start.size() != end.size() || count < 3)
    throw std::invalid_argument("NEB needs matching structures and at least three images");
  Path path(count, Positions(start.size()));
  bool distinct = false;
  for (std::size_t i = 0; i < start.size(); ++i) {
    if (!finite(start[i]) || !finite(end[i])) throw std::invalid_argument("invalid NEB endpoint");
    distinct = distinct || start[i] != end[i];
    path.front()[i] = start[i];
    path.back()[i] = end[i];
    for (std::size_t j = 1; j + 1 < count; ++j) {
      const double t = static_cast<double>(j) / static_cast<double>(count - 1);
      path[j][i] = (1 - t) * start[i] + t * end[i];
    }
  }
  if (!distinct) throw std::invalid_argument("coincident linear interpolation endpoints");
  return path;
}

namespace detail {
inline double separation(const Positions& a, const Positions& b) {
  double r2 = 0;
  for (std::size_t j = 0; j < a.size(); ++j) r2 += norm2(a[j] - b[j]);
  if (!(r2 > 0 && std::isfinite(r2))) throw std::domain_error("coincident or invalid adjacent NEB images");
  return std::sqrt(r2);
}

// Normalise after weighting the two raw segments in the full 3N space.
// At a tie take the centred tangent, including on a flat energy profile.
inline void tangent(const Band& b, std::size_t i, Positions& t) {
  const double l = b.energies[i-1], e = b.energies[i], r = b.energies[i+1];
  double left = 1, right = 1;
  if (l < e && e < r) left = 0;
  else if (l > e && e > r) right = 0;
  else if (l != r) {
    const auto a = std::abs(l - e), c = std::abs(r - e);
    const double ratio = std::min(a, c) / std::max(a, c);
    if (l < r) left = ratio;
    else right = ratio;
  }
  double length2 = 0;
  for (std::size_t j = 0; j < t.size(); ++j) {
    t[j] = left * (b.images[i][j] - b.images[i-1][j]) + right * (b.images[i+1][j] - b.images[i][j]);
    length2 += norm2(t[j]);
  }
  if (!(length2 > 0 && std::isfinite(length2))) throw std::domain_error("undefined NEB tangent at a folded path");
  for (auto& v : t) v /= std::sqrt(length2);
}

// Physical force perpendicular to the tangent, spring parallel to it.
// Climbing removes the spring and reverses the parallel physical force.
inline void project(Band& band, const Path& physical, Path& forces, double spring) {
  const auto n = band.images.front().size();
  Positions t(n);
  band.max_force = 0;
  for (std::size_t i = 1; i + 1 < band.images.size(); ++i) {
    tangent(band, i, t);
    double parallel = 0;
    for (std::size_t j = 0; j < n; ++j) parallel += dot(t[j], physical[i][j]);
    const double forward = band.distance[i+1] - band.distance[i];
    const double backward = band.distance[i] - band.distance[i-1];
    const double correction = band.climbing == i ? -2 * parallel : spring * (forward - backward) - parallel;
    band.residuals[i] = 0;
    for (std::size_t j = 0; j < n; ++j) {
      forces[i][j] = physical[i][j] + correction * t[j];
      const double f = norm(forces[i][j]);
      if (!std::isfinite(f)) throw std::domain_error("nonfinite NEB force");
      band.residuals[i] = std::max(band.residuals[i], f);
    }
    band.max_force = std::max(band.max_force, band.residuals[i]);
  }
}

class Fire {
  Path velocity_;
  double dt_, mixing_ = .1;
  int positive_ = 0;

 public:
  Fire(std::size_t images, std::size_t atoms, const Options& opt)
      : velocity_(images, Positions(atoms)), dt_(opt.initial_step) {}

  void reset(double step) {
    for (auto& v : velocity_) std::fill(v.begin(), v.end(), Vec3{});
    dt_ = step;
    mixing_ = .1;
    positive_ = 0;
  }

  bool advance(Path& x, const Path& force, const Options& opt) {
    double vv = 0, ff = 0, power = 0;
    const auto internal = [&](auto operation) {
      for (std::size_t i = 1; i + 1 < x.size(); ++i)
        for (std::size_t j = 0; j < x[i].size(); ++j)
          operation(x[i][j], velocity_[i][j], force[i][j]);
    };
    internal([&](Vec3, Vec3 v, Vec3 f) {
      vv += norm2(v);
      ff += norm2(f);
      power += dot(v, f);
    });
    if (power > 0) {
      const double align = mixing_ * std::sqrt(vv / ff);
      internal([&](Vec3, Vec3& v, Vec3 f) { v = (1 - mixing_) * v + align * f; });
      if (++positive_ > 5) {
        dt_ = std::min(opt.maximum_step, 1.1 * dt_);
        mixing_ *= .99;
      }
    } else if (vv > 0) reset(.5 * dt_);
    double max_step = 0;
    internal([&](Vec3, Vec3& v, Vec3 f) {
      v += dt_ * f;
      max_step = std::max(max_step, norm(v) * dt_);
    });
    if (!(max_step > 0 && std::isfinite(max_step))) return false;
    const double scale = std::min(1., opt.max_displacement / max_step);
    bool moved = false;
    internal([&](Vec3& r, Vec3& v, Vec3) {
      const auto old = r;
      v *= scale;
      r += dt_ * v;
      moved = moved || old != r;
    });
    return moved;
  }
};
}  // namespace detail

template<class Potential>
Band neb(Potential&& potential, Path images, Options opt = {}) {
  const auto positive = [](double x) { return x > 0 && std::isfinite(x); };
  if (images.size() < 3 || images.front().empty() || !positive(opt.spring) || !positive(opt.tolerance) ||
      !positive(opt.initial_step) || !positive(opt.maximum_step) || opt.initial_step > opt.maximum_step ||
      !positive(opt.max_displacement) || opt.limit < 1 || opt.climb_after < 0)
    throw std::invalid_argument("invalid NEB path or solver options");
  const std::size_t count = images.size(), n = images.front().size();
  for (const auto& img : images) {
    if (img.size() != n) throw std::invalid_argument("NEB image size mismatch");
    for (auto r : img) if (!finite(r)) throw std::invalid_argument("nonfinite NEB coordinates");
  }
  Band b;
  b.images = std::move(images);
  b.energies.resize(count);
  b.distance.resize(count);
  b.residuals.resize(count);
  Path physical(count), forces(count, Positions(n));
  detail::Fire fire(count, n, opt);
  bool climbing = false;
  for (;;) {
    for (std::size_t i = 0; i < count; ++i) {
      if (i) b.distance[i] = b.distance[i-1] + detail::separation(b.images[i-1], b.images[i]);
      if (b.iterations && (i == 0 || i + 1 == count)) continue;
      auto e = potential(std::as_const(b.images[i]));
      geometry::check(e, n);
      b.energies[i] = e.energy;
      physical[i] = std::move(e.forces);
    }
    b.peak = static_cast<std::size_t>(std::max_element(b.energies.begin(), b.energies.end()) - b.energies.begin());
    const bool interior = b.peak > 0 && b.peak + 1 < count && b.energies[b.peak] > b.energies.back();
    // If ordinary NEB relaxes early, enable climbing before testing convergence.
    if (opt.climb && b.iterations >= opt.climb_after) climbing = true;
    if (climbing && interior && b.climbing != b.peak) {
      b.climbing = b.peak;
      fire.reset(opt.initial_step);
    } else if (!interior && b.climbing) {
      b.climbing.reset();
      fire.reset(opt.initial_step);
    }
    detail::project(b, physical, forces, opt.spring);
    if (b.max_force <= opt.tolerance && opt.climb && interior && !b.climbing) {
      climbing = true;
      b.climbing = b.peak;
      fire.reset(opt.initial_step);
      detail::project(b, physical, forces, opt.spring);
    }
    if (b.max_force <= opt.tolerance) {
      b.stop = opt.climb && !b.climbing ? Stop::no_interior_peak : Stop::converged;
      return b;
    }
    if (b.iterations >= opt.limit) return b;
    if (!fire.advance(b.images, forces, opt)) {
      b.stop = Stop::stalled;
      return b;
    }
    ++b.iterations;
  }
}

struct SaddleOptions {
  double force_tolerance = 1e-4;
  double step = 1e-5;
  double zero_mode = .1;             // absolute wavenumber in cm^-1
  double frequency_tolerance = 1e-3; // relative change on halving step, floor 1 cm^-1
  double asymmetry_tolerance = .01;  // kJ/(mol nm^2)
  bool remove_rigid = true;
};
struct Saddle {
  geometry::Vibrations spectrum;
  std::size_t negative = 0, flat = 0;
  double frequency_change = 0;
  bool verified = false;
};

// Check physical forces and signed mass-weighted frequencies at two finite-difference scales.
// Remove rigid modes only for isolated, translation- and rotation-invariant potentials.
template<class Potential>
Saddle verify_saddle(Potential&& potential, const Positions& x, std::span<const double> masses,
                     SaddleOptions opt = {}) {
  geometry::validate(x, masses);
  if (!(opt.force_tolerance > 0 && opt.step > 0 && opt.zero_mode >= 0 && opt.frequency_tolerance > 0 &&
        opt.asymmetry_tolerance >= 0 && std::isfinite(opt.step + opt.force_tolerance + opt.zero_mode +
                                                      opt.frequency_tolerance + opt.asymmetry_tolerance)))
    throw std::invalid_argument("invalid saddle verification options");
  const auto coarse = geometry::vibrations(potential, x, masses, opt.step, opt.remove_rigid);
  Saddle result;
  result.spectrum = geometry::vibrations(potential, x, masses, opt.step / 2, opt.remove_rigid);
  const auto& fine = result.spectrum;
  bool stable = coarse.modes.size() == fine.modes.size();
  for (std::size_t i = 0; i < fine.modes.size(); ++i) {
    const double f = fine.modes[i].wavenumber;
    result.negative += f < -opt.zero_mode;
    result.flat += std::abs(f) <= opt.zero_mode;
    if (stable) {
      const double c = coarse.modes[i].wavenumber;
      stable = std::isfinite(f) && std::isfinite(c) && std::abs(c) > opt.zero_mode &&
               (c < -opt.zero_mode) == (f < -opt.zero_mode);
      result.frequency_change = std::max(result.frequency_change, std::abs(f - c) / std::max(1., std::abs(f)));
    }
  }
  result.verified = stable && result.negative == 1 && !result.flat && fine.max_force <= opt.force_tolerance &&
                    result.frequency_change <= opt.frequency_tolerance &&
                    std::max(coarse.hessian_asymmetry, fine.hessian_asymmetry) <= opt.asymmetry_tolerance;
  return result;
}

}  // namespace molecular_science::pathways
