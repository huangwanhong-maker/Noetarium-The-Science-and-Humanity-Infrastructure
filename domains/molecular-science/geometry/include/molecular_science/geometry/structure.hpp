#pragma once
#include <molecular_science/geometry/geometry.hpp>
#include <molecular_science/graphs/molecule.hpp>
#include <calx/linalg/eigen.hpp>
#include <array>
#include <iomanip>
#include <istream>
#include <sstream>
#include <string>

namespace molecular_science::geometry {
// CIAAW abridged values for the first 36 elements, representative natural composition.
// Supply explicit masses for isotopes, enriched samples and other elements.
inline double atomic_mass(int z) {
  static constexpr std::array<double, 37> masses{
      0,      1.008,  4.0026, 6.94,   9.0122, 10.81,  12.011, 14.007, 15.999, 18.998, 20.180, 22.990, 24.305,
      26.982, 28.085, 30.974, 32.06,  35.45,  39.95,  39.098, 40.078, 44.956, 47.867, 50.942, 51.996, 54.938,
      55.845, 58.933, 58.693, 63.546, 65.38,  69.723, 72.630, 74.922, 78.971, 79.904, 83.798};
  if (z < 1 || z >= int(masses.size())) throw std::invalid_argument("mass unavailable for element");
  return masses[z];
}
struct Structure {
  std::vector<int> elements;
  Positions positions;
  std::vector<double> masses() const {
    std::vector<double> m;
    for (int z : elements)
      m.push_back(atomic_mass(z));
    return m;
  }
  void check_order(const graphs::Molecule& g) const {
    if (g.atoms.size() != elements.size() || positions.size() != elements.size())
      throw std::invalid_argument("graph and structure need the same explicit atoms");
    for (std::size_t i = 0; i < elements.size(); ++i)
      if (g.atoms[i].element != elements[i] || g.atoms[i].hydrogens != 0)
        throw std::invalid_argument("atom order mismatch or implicit hydrogens");
  }
};
inline Structure read_xyz(std::istream& stream) {
  std::string line, extra;
  int n = 0;
  if (!std::getline(stream, line)) throw std::invalid_argument("missing XYZ count");
  std::istringstream count(line);
  if (!(count >> n) || n < 1 || (count >> extra) || !std::getline(stream, line))
    throw std::invalid_argument("invalid XYZ header");
  Structure s;
  for (int i = 0; i < n; ++i) {
    if (!std::getline(stream, line)) throw std::invalid_argument("truncated XYZ");
    std::istringstream row(line);
    std::string symbol;
    Vec3 p;
    if (!(row >> symbol >> p.x >> p.y >> p.z) || (row >> extra) || !finite(p) || !graphs::atomic_number(symbol))
      throw std::invalid_argument("expected element and three finite XYZ coordinates");
    s.elements.push_back(graphs::atomic_number(symbol));
    s.positions.push_back(p * 0.1); // ångström to nm
  }
  return s;
}
inline std::string xyz(const Structure& s) {
  if (s.elements.empty() || s.elements.size() != s.positions.size()) throw std::invalid_argument("XYZ shape");
  std::ostringstream out;
  out << s.elements.size() << "\ncoordinates in angstrom\n" << std::setprecision(17);
  for (std::size_t i = 0; i < s.elements.size(); ++i) {
    const auto p = 10 * s.positions[i];
    const int z = s.elements[i];
    if (z <= 0 || z >= int(graphs::symbols.size()) || !finite(p)) throw std::invalid_argument("invalid XYZ atom");
    out << graphs::symbols[z] << " " << p.x << " " << p.y << " " << p.z << "\n";
  }
  return out.str();
}
inline Vec3 centre(std::span<const Vec3> x, std::span<const double> m) {
  validate(x, m);
  Vec3 c;
  double total = 0;
  for (std::size_t i = 0; i < x.size(); ++i) {
    c += m[i] * x[i];
    total += m[i];
  }
  return c / total;
}
// Principal moments, ascending in dalton nm².
inline std::array<double, 3> inertia(std::span<const Vec3> x, std::span<const double> m) {
  const auto c = centre(x, m);
  calx::linalg::Matrix a(3);
  for (std::size_t i = 0; i < x.size(); ++i) {
    Vec3 u = x[i] - c;
    for (int j = 0; j < 3; ++j)
      for (int k = 0; k < 3; ++k)
        a(j, k) += m[i] * ((j == k ? norm2(u) : 0) - u[j] * u[k]);
  }
  auto w = calx::linalg::symmetric_eigen(a).values;
  return {std::max(0., w[0]), w[1], w[2]};
}
struct Alignment {
  Positions fitted;
  double rmsd;
};
// Horn's proper quaternion rotation. Correspondence is fixed by the input order.
inline Alignment align(std::span<const Vec3> mobile, std::span<const Vec3> reference, std::span<const double> weights) {
  auto a = centre(mobile, weights), b = centre(reference, weights);
  double mass = 0;
  calx::linalg::Matrix q(4);
  for (std::size_t i = 0; i < mobile.size(); ++i) {
    auto u = mobile[i] - a, v = reference[i] - b, w = cross(u, v);
    double s = dot(u, v), m = weights[i];
    q(0, 0) += m * s;
    for (int j = 0; j < 3; ++j) {
      q(j + 1, 0) += m * w[j];
      for (int k = 0; k < 3; ++k)
        q(j + 1, k + 1) += m * (u[j] * v[k] + u[k] * v[j] - (j == k ? s : 0));
    }
    mass += m;
  }
  auto e = calx::linalg::symmetric_eigen(q);
  const Vec3 axis{e.vectors(1, 3), e.vectors(2, 3), e.vectors(3, 3)};
  Alignment fit{{}, 0};
  for (std::size_t i = 0; i < mobile.size(); ++i) {
    const auto u = mobile[i] - a;
    auto p = b + u + 2 * cross(axis, cross(axis, u) + e.vectors(0, 3) * u);
    fit.fitted.push_back(p);
    fit.rmsd += weights[i] * norm2(p - reference[i]);
  }
  fit.rmsd = std::sqrt(fit.rmsd / mass);
  return fit;
}
} // namespace molecular_science::geometry
