#pragma once

// Kinematic powder lines from a full unit-cell motif. Lengths are in
// angstrom, squared displacements in angstrom squared, angles in degrees.
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <numbers>
#include <span>
#include <stdexcept>
#include <vector>

namespace chemistry::powder {
using Vector = std::vector<double>;
using Index = std::array<int, 3>;
inline constexpr double degree = std::numbers::pi / 180.;

struct Cell {
  double a, b, c, alpha = 90, beta = 90, gamma = 90;
};

class Lattice {
  // Columns of the upper triangular matrix are direct lattice vectors.
  double ax_, bx_, by_, cx_, cy_, cz_;

public:
  explicit Lattice(Cell t) {
    for (double a : {t.a, t.b, t.c})
      if (!(a > 1e-6 && a <= 1e6)) throw std::invalid_argument("cell lengths in angstrom");
    for (double a : {t.alpha, t.beta, t.gamma})
      if (!(a > 0 && a < 180)) throw std::invalid_argument("cell angles in degrees");
    const double u = std::cos(t.alpha * degree), v = std::cos(t.beta * degree);
    const double w = std::cos(t.gamma * degree), s = std::sin(t.gamma * degree);
    const double det = 1 + 2 * u * v * w - u * u - v * v - w * w;
    if (!(det > 1e-12)) throw std::invalid_argument("degenerate cell metric");
    ax_ = t.a;
    bx_ = t.b * w;
    by_ = t.b * s;
    cx_ = t.c * v;
    cy_ = t.c * (u - v * w) / s;
    cz_ = t.c * std::sqrt(det) / s;
  }

  double volume() const { return ax_ * by_ * cz_; }
  double spacing(Index hkl) const {
    if (hkl == Index{}) throw std::invalid_argument("zero reflection");
    const double x = hkl[0] / ax_;
    const double y = (hkl[1] - bx_ * x) / by_;
    const double z = (hkl[2] - cx_ * x - cy_ * y) / cz_;
    return 1 / std::hypot(x, y, z);
  }
};

struct Gaussian {
  double amplitude, decay;
};
struct Site {
  std::array<double, 3> fractional;
  double constant; // f(s) = constant + sum amplitude * exp(-decay * s^2)
  std::vector<Gaussian> terms{};
  double occupancy = 1, b_iso = 0;
};
struct Radiation {
  double wavelength, weight = 1;
};
struct Line {
  double two_theta, area;
  Index hkl{};
};

// Each signed hkl appears once per wavelength, including Friedel mates.
// No additional multiplicity factor. Supply every atom in the cell.
inline std::vector<Line> lines(Cell cell, std::span<const Site> sites, std::span<const Radiation> source,
                               double minimum, double maximum) {
  const Lattice lattice(cell);
  if (!(minimum > 0 && minimum < maximum && maximum < 180) || sites.empty() || source.empty())
    throw std::invalid_argument("invalid diffraction range or empty motif/source");
  for (const auto& p : sites) {
    for (double x : p.fractional)
      if (!(x >= 0 && x < 1)) throw std::invalid_argument("fractional position outside cell");
    if (!(p.occupancy >= 0 && p.occupancy <= 1 && p.b_iso >= 0 && std::isfinite(p.b_iso) &&
          std::isfinite(p.constant)))
      throw std::invalid_argument("invalid atomic site");
    for (auto term : p.terms)
      if (!(std::isfinite(term.amplitude) && std::isfinite(term.decay) && term.decay >= 0))
        throw std::invalid_argument("invalid scattering term");
  }
  std::vector<Line> result;
  for (const auto [wave, weight] : source) {
    if (!(wave > 0 && std::isfinite(wave) && weight > 0 && std::isfinite(weight)))
      throw std::invalid_argument("positive wavelength and incident intensity required");
    // |h_i| <= |a_i| / d from the direct-reciprocal dot products.
    auto limit = [&](double length) {
      double extent = std::ceil(2 * length * std::sin(maximum * degree / 2) / wave);
      if (extent > 96) throw std::length_error("reflection search exceeds index limit");
      return static_cast<int>(extent);
    };
    const int u = limit(cell.a), v = limit(cell.b), w = limit(cell.c);
    for (int h = -u; h <= u; ++h)
      for (int k = -v; k <= v; ++k)
        for (int l = -w; l <= w; ++l) {
          if (h == 0 && k == 0 && l == 0) continue;
          const Index index{h, k, l};
          const double s = .5 / lattice.spacing(index), sine = wave * s;
          if (!(sine > 0 && sine < 1)) continue;
          const double angle = 2 * std::asin(sine) / degree;
          if (angle < minimum || angle > maximum) continue;
          std::complex<double> f{};
          for (const auto& site : sites) {
            const auto [x, y, z] = site.fractional;
            double scattering = site.constant;
            for (auto term : site.terms) scattering += term.amplitude * std::exp(-term.decay * s * s);
            const double phase = 2 * std::numbers::pi * (h * x + k * y + l * z);
            f += (site.occupancy * scattering * std::exp(-site.b_iso * s * s)) * std::polar(1., phase);
          }
          const double c = 1 - 2 * sine * sine;
          const double lp = (1 + c * c) / (2 * sine * sine * std::sqrt(1 - sine * sine));
          const double area = weight * std::norm(f) * lp;
          if (!std::isfinite(area)) throw std::overflow_error("unrepresentable line intensity");
          result.push_back({angle, area, index});
        }
  }
  std::ranges::sort(result, {}, &Line::two_theta);
  return result;
}

struct Profile {
  double u, v, w; // FWHM^2 = u tan^2(theta) + v tan(theta) + w
  double lorentzian;
  double zero = 0; // additive 2-theta displacement, degrees
};

// Integrated, equal-FWHM pseudo-Voigt profiles. Retain only the part
// inside the supplied angular bins, without rescaling clipped peaks.
inline Vector integrate(std::span<const double> edges, std::span<const Line> peaks, Profile shape) {
  if (edges.size() < 2 || !(shape.lorentzian >= 0 && shape.lorentzian <= 1) || !std::isfinite(shape.u) ||
      !std::isfinite(shape.v) || !std::isfinite(shape.w) || !std::isfinite(shape.zero))
    throw std::invalid_argument("invalid profile");
  for (std::size_t i = 0; i < edges.size(); ++i)
    if (!(edges[i] >= 0 && edges[i] <= 180) || (i && edges[i - 1] >= edges[i]))
      throw std::invalid_argument("increasing angular bin edges required");
  Vector out(edges.size() - 1);
  for (auto line : peaks) {
    if (!(line.two_theta > 0 && line.two_theta < 180 && line.area >= 0 && std::isfinite(line.area)))
      throw std::invalid_argument("invalid reflection");
    const double t = std::tan(line.two_theta * degree * .5);
    const double h = std::sqrt((shape.u * t + shape.v) * t + shape.w);
    if (!(h > 0 && std::isfinite(h))) throw std::domain_error("invalid reflection width");
    const double center = line.two_theta + shape.zero;
    // Difference of same-side tails avoids subtracting two CDFs near 1.
    auto tail = [&](double x) {
      const double d = std::abs(x - center) / h;
      return (1 - shape.lorentzian) * .5 * std::erfc(2 * std::sqrt(std::numbers::ln2) * d) +
             shape.lorentzian * std::atan2(1., 2 * d) / std::numbers::pi;
    };
    double prev = tail(edges.front());
    for (std::size_t i = 0; i < out.size(); ++i) {
      const double next = tail(edges[i + 1]);
      const double fraction = edges[i] < center && center < edges[i + 1] ? 1 - prev - next : std::abs(next - prev);
      out[i] += line.area * std::max(0., fraction);
      if (!std::isfinite(out[i])) throw std::overflow_error("unrepresentable bin intensity");
      prev = next;
    }
  }
  return out;
}
} // namespace chemistry::powder
