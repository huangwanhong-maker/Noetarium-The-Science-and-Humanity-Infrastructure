#pragma once
#include <molecular_science/dynamics/integrate.hpp>
#include <numbers>

namespace molecular_science::dynamics {
// Multiple time origins at one integer lag, equal sampling intervals and NO wrapping.
struct Lag {
  double time, msd, velocity_correlation;
};
inline Lag correlation(std::span<const State> frames, std::size_t lag) {
  if (frames.size() < 2 || lag >= frames.size()) throw std::invalid_argument("insufficient trajectory");
  auto dt = frames[1].time - frames[0].time;
  if (!(dt > 0)) throw std::invalid_argument("unordered frames");
  Lag r{dt * lag, 0, 0};
  const auto n = frames.front().masses.size();
  for (std::size_t i = 0; i < frames.size(); ++i) {
    const auto& a = frames[i];
    a.validate();
    if (a.masses != frames[0].masses || std::abs((a.time - frames[0].time) / dt - i) > 1e-7 * std::max(1., double(i)))
      throw std::invalid_argument("inconsistent frame grid or particle masses");
    if (i < lag) continue;
    const auto& b = frames[i - lag];
    for (std::size_t j = 0; j < n; ++j) {
      r.msd += norm2(a.x[j] - b.x[j]);
      r.velocity_correlation += dot(a.v[j], b.v[j]);
    }
  }
  r.msd /= double(n) * (frames.size() - lag);
  r.velocity_correlation /= double(n) * (frames.size() - lag);
  return r;
}
struct Diffusion {
  double einstein;   // linear slope of MSD/6 within a chosen diffusive window
  double green_kubo; // integral of VACF/3 from zero to the end of that window
};
inline Diffusion diffusion(std::span<const State> frames, std::size_t begin, std::size_t end) {
  if (begin >= end || end >= frames.size()) throw std::invalid_argument("bad fit interval");
  const auto dt = frames[1].time - frames[0].time;
  const double mid = .5 * (begin + end) * dt;
  double xx = 0, xy = 0, integral = 0;
  for (std::size_t k = 0; k <= end; ++k) {
    const auto r = correlation(frames, k);
    integral += ((k == 0 || k == end) ? .5 : 1.) * dt * r.velocity_correlation;
    if (k >= begin) {
      xx += (r.time - mid) * (r.time - mid);
      xy += (r.time - mid) * r.msd;
    }
  }
  return {xy / (6 * xx), integral / 3};
}

// All pairs, normalised against the exact ideal-gas count N(N-1)/2 at that volume.
class RadialDistribution {
  double rmax;
  std::vector<double> counts;
  double density = 0;

public:
  RadialDistribution(double radius, std::size_t bins) : rmax(radius), counts(bins) {
    if (!bins || !(radius > 0 && std::isfinite(radius))) throw std::invalid_argument("invalid radial histogram");
  }
  void add(std::span<const Vec3> x, Box cell) {
    auto L = cell.lengths;
    double v = cell.volume();
    if (x.size() < 2 || 2 * rmax > std::min({L.x, L.y, L.z}))
      throw std::invalid_argument("radial shell crosses half the cell");
    for (auto p : x)
      if (!finite(p)) throw std::invalid_argument("nonfinite position");
    for (std::size_t i = 1; i < x.size(); ++i)
      for (std::size_t j = 0; j < i; ++j) {
        double d = norm(cell.minimum_image(x[i] - x[j]));
        if (d < rmax) ++counts[std::min(counts.size() - 1, std::size_t(d / rmax * counts.size()))];
      }
    density += .5 * x.size() * (x.size() - 1) / v;
  }
  std::vector<double> values() const {
    if (!density) throw std::logic_error("no frames in histogram");
    auto y = counts;
    const double shell = 4 * std::numbers::pi / 3 * std::pow(rmax / y.size(), 3);
    for (std::size_t i = 0; i < y.size(); ++i)
      y[i] /= density * shell * (3. * i * (i + 1) + 1);
    return y;
  }
};
} // namespace molecular_science::dynamics
