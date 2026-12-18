// Align two structures and their mass-normalized normal modes in a common
// molecular frame. Input coordinates in nm, masses in Da, frequencies in cm^-1.
#pragma once

#include <molecular_science/geometry/stationary.hpp>
#include <calx/linalg/eigen.hpp>
#include <physis/units/constants.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <span>
#include <stdexcept>
#include <vector>

namespace molecular_science::spectra {

struct Duschinsky {
  std::vector<double> initial_cm, final_cm;
  calx::linalg::Matrix rotation;   // Q_final = rotation * Q_initial + shift
  std::vector<double> shift;       // sqrt(Da) nm in the final mode basis

  std::size_t size() const { return initial_cm.size(); }

  void validate() const {
    const auto n = size();
    if (!n || n > 96 || final_cm.size() != n || shift.size() != n ||
        rotation.n != n || rotation.a.size() != n * n)
      throw std::invalid_argument("Duschinsky transform requires 1 to 96 matched mode coordinates");
    for (std::size_t i = 0; i < n; ++i) {
      if (!(initial_cm[i] > 0. && final_cm[i] > 0. && std::isfinite(initial_cm[i]) &&
            std::isfinite(final_cm[i]) && std::isfinite(shift[i])))
        throw std::invalid_argument("positive finite frequencies and finite shifts required");
      for (std::size_t j = 0; j <= i; ++j) {
        long double v = 0.;
        for (std::size_t k = 0; k < n; ++k) v += rotation(i, k) * rotation(j, k);
        if (!(std::abs(v - double(i == j)) < 1.e-10))
          throw std::invalid_argument("Duschinsky rotation is not orthogonal");
      }
    }
  }
};

// Dimensionless oscillator coordinate x = scale(nu) * Q, with Q in sqrt(Da) nm.
inline double oscillator_scale(double wavenumber_cm) {
  namespace si = physis::units::si;
  constexpr double da_kg = 1.66053906892e-27;
  constexpr double coefficient = 4 * std::numbers::pi * std::numbers::pi *
                                 (100 * si::speed_of_light) * da_kg * 1.e-18 / si::planck;
  if (!(wavenumber_cm > 0 && std::isfinite(wavenumber_cm))) throw std::invalid_argument("invalid frequency");
  return std::sqrt(coefficient) * std::sqrt(wavenumber_cm);
}

struct DuschinskyFit {
  Duschinsky transform;
  double rmsd_nm;               // mass-weighted structural RMSD after alignment
  double smallest_cosine;       // minimum singular value before polar projection
  double residual_displacement; // norm outside the selected final modes, sqrt(Da) nm
};

namespace vibronic_detail {
using geometry::Positions;
using geometry::Vec3;

inline double product(std::span<const Vec3> a, std::span<const Vec3> b, std::span<const double> mass) {
  long double v = 0.;
  for (std::size_t i = 0; i < mass.size(); ++i) v += mass[i] * dot(a[i], b[i]);
  return double(v);
}

inline void check_modes(const Positions& centered, const geometry::Vibrations& frequencies,
                        std::span<const double> masses) {
  const auto radius = std::sqrt(product(centered, centered, masses));
  double total = 0.;
  for (double m : masses) total += m;
  if (!(radius > 0. && std::isfinite(radius) && std::isfinite(total)))
    throw std::invalid_argument("invalid molecular size");
  for (std::size_t j = 0; j < frequencies.modes.size(); ++j) {
    const auto& mode = frequencies.modes[j];
    if (!(mode.wavenumber > 0 && std::isfinite(mode.wavenumber) && mode.displacement.size() == masses.size()))
      throw std::invalid_argument("invalid vibrational frequency or displacement count");
    Vec3 drift{}, angular{};
    for (std::size_t i = 0; i < masses.size(); ++i) {
      const auto u = mode.displacement[i];
      drift += masses[i] * u;
      angular += masses[i] * cross(centered[i], u);
    }
    if (!(norm(drift) <= 1e-8 * std::sqrt(total) && norm(angular) <= 1e-8 * radius))
      throw std::invalid_argument("rigid displacement in vibrational mode");
    for (std::size_t k = 0; k <= j; ++k) {
      const auto p = product(mode.displacement, frequencies.modes[k].displacement, masses);
      if (!(std::abs(p - double(k == j)) < 1e-8))
        throw std::invalid_argument("normal modes must be mass orthonormal");
    }
  }
}

// geometry::align returns the fitted positions. Two independent radii
// recover its proper rotation for the displacement vectors. For a diatomic,
// all physically allowed displacements are along the unique bond axis.
struct FrameMap {
  Vec3 a, b, c, x, y, z;
  Vec3 operator()(Vec3 v) const { return dot(v, a) * x + dot(v, b) * y + dot(v, c) * z; }
};

inline FrameMap frame_map(const Positions& from, const Positions& to) {
  std::size_t i = 0, j = 0;
  for (std::size_t k = 1; k < from.size(); ++k)
    if (norm2(from[k]) > norm2(from[i])) i = k;
  const auto a = unit(from[i]), x = unit(to[i]);
  if (from.size() == 2) return {a, {}, {}, x, {}, {}};
  for (std::size_t k = 1; k < from.size(); ++k)
    if (norm2(cross(a, from[k])) > norm2(cross(a, from[j]))) j = k;
  if (!(norm(cross(a, from[j])) > 1.e-8 * norm(from[i])))
    throw std::domain_error("linear polyatomic modes need an explicit bending frame");
  const auto c = unit(cross(a, from[j])), z = unit(cross(x, to[j]));
  return {a, cross(c, a), c, x, cross(z, x), z};
}
} // namespace vibronic_detail

// The same atom order and masses apply on both surfaces. The polar factor
// is the nearest orthogonal matrix to the raw overlap in Frobenius norm.
inline DuschinskyFit duschinsky(std::span<const geometry::Vec3> initial,
                                 const geometry::Vibrations& first,
                                 std::span<const geometry::Vec3> final,
                                 const geometry::Vibrations& second,
                                 std::span<const double> masses, double minimum_cosine = .99) {
  using namespace vibronic_detail;
  using calx::linalg::Matrix;
  const auto n = first.modes.size();
  if (n == 0 || n > 96 || second.modes.size() != n || masses.size() < 2 ||
      !(minimum_cosine > 0. && minimum_cosine <= 1.))
    throw std::invalid_argument("inconsistent Duschinsky mode spaces or overlap limit");
  const auto c0 = geometry::centre(initial, masses), c1 = geometry::centre(final, masses);
  Positions a(initial.begin(), initial.end()), b(final.begin(), final.end());
  for (auto& p : a) p -= c0;
  for (auto& p : b) p -= c1;
  check_modes(a, first, masses);
  check_modes(b, second, masses);
  if (a.size() > 2) frame_map(a, a);  // also reject an undefined initial bending frame
  auto fit = geometry::align(b, a, masses);
  const auto center = geometry::centre(fit.fitted, masses);
  for (auto& p : fit.fitted) p -= center;
  const auto rotate = frame_map(b, fit.fitted);
  DuschinskyFit result;
  auto& model = result.transform;
  result.rmsd_nm = fit.rmsd;
  Positions residual(a.size());
  for (std::size_t i = 0; i < a.size(); ++i) residual[i] = a[i] - fit.fitted[i];
  const auto displacement = residual;
  Matrix raw(n), gram(n);
  for (std::size_t j = 0; j < n; ++j) {
    model.initial_cm.push_back(first.modes[j].wavenumber);
    model.final_cm.push_back(second.modes[j].wavenumber);
    auto axis = second.modes[j].displacement;
    for (auto& p : axis) p = rotate(p);
    for (std::size_t k = 0; k < n; ++k) raw(j, k) = product(axis, first.modes[k].displacement, masses);
    const double shift = product(axis, displacement, masses);
    model.shift.push_back(shift);
    for (std::size_t i = 0; i < a.size(); ++i) residual[i] -= shift * axis[i];
  }
  result.residual_displacement = std::sqrt(product(residual, residual, masses));
  for (std::size_t j = 0; j < n; ++j)
    for (std::size_t k = 0; k <= j; ++k)
      for (std::size_t l = 0; l < n; ++l) gram(j, k) += raw(l, j) * raw(l, k);
  const auto e = calx::linalg::symmetric_eigen(gram);
  result.smallest_cosine = std::min(1., std::sqrt(std::max(0., e.values.front())));
  if (!(result.smallest_cosine > 0. && result.smallest_cosine + 1e-12 >= minimum_cosine))
    throw std::domain_error("vibrational subspaces differ beyond the selected tolerance");
  Matrix inverse_sqrt(n);
  for (std::size_t j = 0; j < n; ++j)
    for (std::size_t k = 0; k < n; ++k)
      for (std::size_t l = 0; l < n; ++l)
        inverse_sqrt(j, k) += e.vectors(j, l) * e.vectors(k, l) / std::sqrt(e.values[l]);
  model.rotation = raw * inverse_sqrt;
  model.validate();
  return result;
}

} // namespace molecular_science::spectra
