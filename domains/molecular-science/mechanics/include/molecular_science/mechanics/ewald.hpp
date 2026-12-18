// Direct reciprocal-space sum for a neutral orthorhombic cell. No FFT or interpolation.
#pragma once
#include <molecular_science/geometry/geometry.hpp>

#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <span>
#include <stdexcept>
#include <vector>

namespace molecular_science::mechanics {

inline constexpr double coulomb_constant = 138.93545764438198;  // kJ nm / (mol e²)

struct Ewald {
  double alpha;                         // inverse nm
  std::array<int, 3> modes{8, 8, 8};     // inclusive bounds on |n_x|, |n_y|, |n_z|
};

namespace detail {
class ReciprocalSum {
  struct Wave {
    geometry::Vec3 k;
    double weight, virial_factor;
  };
  geometry::Box box_;
  std::vector<Wave> waves_;

 public:
  ReciprocalSum(geometry::Box box, Ewald settings) : box_(box) {
    using std::numbers::pi;
    const double volume = box.volume();
    const double denominator = 4 * settings.alpha * settings.alpha;
    if (!(settings.alpha > 0 && denominator > 0 && std::isfinite(denominator)))
      throw std::invalid_argument("Ewald requires a positive finite splitting parameter");
    for (int m : settings.modes)
      if (m <= 0 || m == std::numeric_limits<int>::max())
        throw std::invalid_argument("Ewald requires positive index bounds");
    const auto [nx, ny, nz] = settings.modes;
    const auto [lx, ly, lz] = box.lengths;
    // k and -k have equal energy and force. Keep one member of each pair.
    for (int i = 0; i <= nx; ++i)
      for (int j = i ? -ny : 0; j <= ny; ++j)
        for (int k = i || j ? -nz : 1; k <= nz; ++k) {
          const geometry::Vec3 wave{2*pi*i/lx, 2*pi*j/ly, 2*pi*k/lz};
          const double k2 = norm2(wave), exponent = k2 / denominator;
          const double weight = 4 * pi * coulomb_constant / volume * std::exp(-exponent) / k2;
          if (weight != 0) waves_.push_back({wave, weight, 1 - 2 * exponent});
        }
  }

  double add(std::span<const geometry::Vec3> x, const std::vector<double>& q, geometry::Evaluation& out) const {
    geometry::Positions wrapped;
    wrapped.reserve(x.size());
    for (auto r : x) wrapped.push_back(box_.wrap(r));
    std::vector<double> re(x.size()), im(x.size());
    double total = 0;
    for (const auto& w : waves_) {
      double a = 0, b = 0;
      for (std::size_t i = 0; i < x.size(); ++i) {
        const double phase = dot(w.k, wrapped[i]);
        re[i] = q[i] * std::cos(phase);
        im[i] = q[i] * std::sin(phase);
        a += re[i];
        b += im[i];
      }
      const double energy = w.weight * (a*a + b*b);
      total += energy;
      // Isotropic cell dilation preserves the phases. Differentiate V, k² and exp(-k²/4α²).
      out.virial += w.virial_factor * energy;
      for (std::size_t i = 0; i < x.size(); ++i)
        out.forces[i] += w.k * (2 * w.weight * (a * im[i] - b * re[i]));
    }
    return total;
  }
};
}  // namespace detail
}  // namespace molecular_science::mechanics
