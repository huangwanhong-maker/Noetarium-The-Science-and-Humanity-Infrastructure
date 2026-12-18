// Cartesian coordinates in nm, time in ps, mass in daltons and energy in kJ/mol.
// The molecular units make forces divided by masses equal accelerations in nm/ps².
#pragma once
#include <cmath>
#include <cstddef>
#include <span>
#include <stdexcept>
#include <vector>

namespace molecular_science::geometry {
inline constexpr double gas_constant = 0.00831446261815324; // kJ/(mol K)
inline constexpr double bohr_nm = 0.0529177210544;
inline constexpr double hartree_kj_mol = 2625.49963948;
inline constexpr double pressure_bar = 16.6053906717; // 1 kJ/mol/nm³ in bar

struct Vec3 {
  double x = 0, y = 0, z = 0;
  constexpr double& operator[](std::size_t i) {
    if (i > 2) throw std::out_of_range("Vec3 index");
    return i == 0 ? x : i == 1 ? y : z;
  }
  constexpr double operator[](std::size_t i) const {
    if (i > 2) throw std::out_of_range("Vec3 index");
    return i == 0 ? x : i == 1 ? y : z;
  }
  constexpr Vec3& operator+=(Vec3 b) {
    x += b.x;
    y += b.y;
    z += b.z;
    return *this;
  }
  constexpr Vec3& operator-=(Vec3 b) {
    x -= b.x;
    y -= b.y;
    z -= b.z;
    return *this;
  }
  constexpr Vec3& operator*=(double a) {
    x *= a;
    y *= a;
    z *= a;
    return *this;
  }
  constexpr Vec3& operator/=(double a) {
    x /= a;
    y /= a;
    z /= a;
    return *this;
  }
  friend constexpr bool operator==(Vec3, Vec3) = default;
};
using Positions = std::vector<Vec3>;
constexpr Vec3 operator+(Vec3 a, Vec3 b) { return a += b; }
constexpr Vec3 operator-(Vec3 a, Vec3 b) { return a -= b; }
constexpr Vec3 operator-(Vec3 a) { return {-a.x, -a.y, -a.z}; }
constexpr Vec3 operator*(Vec3 a, double b) { return a *= b; }
constexpr Vec3 operator*(double a, Vec3 b) { return b *= a; }
constexpr Vec3 operator/(Vec3 a, double b) { return a /= b; }
constexpr double dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
constexpr Vec3 cross(Vec3 a, Vec3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
constexpr double norm2(Vec3 a) { return dot(a, a); }
inline double norm(Vec3 a) { return std::sqrt(norm2(a)); }
inline bool finite(Vec3 a) { return std::isfinite(a.x) && std::isfinite(a.y) && std::isfinite(a.z); }
inline Vec3 unit(Vec3 a) {
  const auto n = norm(a);
  if (!(n > 0 && std::isfinite(n))) throw std::domain_error("zero or invalid direction");
  return a / n;
}

struct Box {
  Vec3 lengths;
  double volume() const {
    const double v = lengths.x * lengths.y * lengths.z;
    if (!(lengths.x > 0 && lengths.y > 0 && lengths.z > 0 && v > 0 && std::isfinite(v)))
      throw std::invalid_argument("expected a finite orthorhombic cell");
    return v;
  }
  Vec3 minimum_image(Vec3 d) const {
    volume();
    for (int j = 0; j < 3; ++j)
      d[j] -= lengths[j] * std::round(d[j] / lengths[j]);
    return d;
  }
  Vec3 wrap(Vec3 r) const {
    volume();
    for (int j = 0; j < 3; ++j)
      r[j] -= lengths[j] * std::floor(r[j] / lengths[j]);
    return r;
  }
};
struct Evaluation {
  double energy = 0;
  Positions forces;
  double virial = 0; // -dU/d ln L under uniform scaling of positions and box
};
inline void check(const Evaluation& e, std::size_t n) {
  if (e.forces.size() != n || !std::isfinite(e.energy) || !std::isfinite(e.virial))
    throw std::domain_error("invalid potential evaluation");
  for (auto f : e.forces)
    if (!finite(f)) throw std::domain_error("nonfinite force");
}
inline void validate(std::span<const Vec3> x, std::span<const double> masses) {
  if (x.empty() || masses.size() != x.size()) throw std::invalid_argument("inconsistent particle count");
  for (std::size_t i = 0; i < x.size(); ++i)
    if (!(finite(x[i]) && masses[i] > 0 && std::isfinite(masses[i])))
      throw std::invalid_argument("expected finite coordinates and positive masses");
}
inline double angle(Vec3 a, Vec3 b, Vec3 c) {
  const auto u = unit(a - b), v = unit(c - b);
  return std::atan2(norm(cross(u, v)), dot(u, v));
}
inline double dihedral(Vec3 a, Vec3 b, Vec3 c, Vec3 d) {
  const auto axis = unit(c - b), p = unit(cross(b - a, axis)), q = unit(cross(axis, d - c));
  return std::atan2(dot(axis, cross(p, q)), dot(p, q));
}
} // namespace molecular_science::geometry
