// Scalar visibility measurements. Baseline coordinates in wavelengths,
// angular widths in radians, Stokes I in Jy and phases in radians.
#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <fstream>
#include <map>
#include <numbers>
#include <span>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace astronomy::interferometry {
using Complex = std::complex<double>;
inline constexpr double pi = std::numbers::pi;
struct UVW {
  double u, v, w = 0;
  UVW reversed() const { return {-u, -v, -w}; }
};
struct Direction {
  double l, m; // direction cosines east and north of the phase centre
};
inline Complex fringe(UVW b, Direction d) {
  const double r2 = d.l * d.l + d.m * d.m;
  if (!(r2 < 1)) throw std::invalid_argument("direction outside forward hemisphere");
  // sqrt(1-r^2)-1 evaluated without losing the w phase at small angles.
  const double n_minus_one = -r2 / (1 + std::sqrt(1 - r2));
  const double phase = -2 * pi * (b.u * d.l + b.v * d.m + b.w * n_minus_one);
  if (!std::isfinite(phase)) throw std::invalid_argument("invalid projected baseline");
  return std::polar(1., phase);
}

struct Component {
  Direction centre;
  double jy;
  double major = 0, minor = 0; // Gaussian FWHM, zero for a point
  double angle = 0;            // east of north
  double ring_radius = 0;      // thin circular ring before Gaussian convolution
  Complex visibility(UVW b) const {
    if (!(major >= minor && minor >= 0 && ring_radius >= 0 && std::isfinite(major + ring_radius) && std::isfinite(jy) &&
          std::isfinite(angle)))
      throw std::invalid_argument("invalid source");
    const auto phasor = fringe(b, centre);
    if (major == 0 && ring_radius == 0) return jy * phasor;
    if (b.w != 0) throw std::invalid_argument("extended transforms require the flat-sky approximation");
    const double a = major * (b.u * std::sin(angle) + b.v * std::cos(angle)),
                 c = minor * (b.u * std::cos(angle) - b.v * std::sin(angle));
    const double blur = std::exp(-pi * pi * (a * a + c * c) / (4 * std::numbers::ln2));
    const double ring = ring_radius == 0 ? 1 : std::cyl_bessel_j(0., 2 * pi * ring_radius * std::hypot(b.u, b.v));
    return (jy * blur * ring) * phasor;
  }
};
inline Complex predict(UVW b, std::span<const Component> sky) {
  Complex z = 0;
  for (const auto& component : sky)
    z += component.visibility(b);
  return z;
}

struct Datum {
  UVW baseline;
  Complex visibility;
  double sigma; // noise per real or imaginary component
  void validate() const {
    if (!(sigma > 0 && std::isfinite(sigma) && std::isfinite(std::abs(visibility)) && std::isfinite(baseline.u) &&
          std::isfinite(baseline.v) && std::isfinite(baseline.w)))
      throw std::invalid_argument("invalid visibility or thermal noise");
  }
  Datum reverse() const { return {baseline.reversed(), std::conj(visibility), sigma}; }
  Datum corrupt(Complex a, Complex b) const {
    const Complex g = a * std::conj(b);
    Datum result{baseline, visibility * g, sigma * std::abs(g)};
    result.validate();
    return result;
  }
};
struct Closure {
  double value, sigma;
};

// One simultaneous channel. Reject a missing/repeated baseline instead of
// taking the first match in a data set with different epochs or frequencies.
class Snapshot {
  using Pair = std::pair<std::string, std::string>;
  std::map<Pair, Datum> data_;
  static double relative(const Datum& d) {
    const double a = std::abs(d.visibility);
    if (a == 0) throw std::domain_error("closure undefined at a visibility null");
    return d.sigma / a;
  }

public:
  void add(std::string i, std::string j, Datum x) {
    x.validate();
    if (i.empty() || j.empty() || i == j) throw std::invalid_argument("need distinct stations");
    if (j < i) {
      std::swap(i, j);
      x = x.reverse();
    }
    if (!data_.emplace(Pair{i, j}, x).second) throw std::invalid_argument("duplicate baseline in snapshot");
  }
  bool has(const std::string& i, const std::string& j) const { return data_.contains({std::min(i, j), std::max(i, j)}); }
  Datum get(const std::string& i, const std::string& j) const {
    if (j < i) return data_.at({j, i}).reverse();
    return data_.at({i, j});
  }
  std::size_t size() const { return data_.size(); }
  const auto& baselines() const { return data_; }

  // Independent thermal noise, linearized at high signal-to-noise.
  Closure triangle(const std::string& a, const std::string& b, const std::string& c) const {
    auto x = get(a, b), y = get(b, c), z = get(c, a);
    const double phase = std::arg(x.visibility) + std::arg(y.visibility) + std::arg(z.visibility);
    return {std::remainder(phase, 2 * pi), std::hypot(relative(x), relative(y), relative(z))};
  }
  Closure log_amplitude(const std::string& a, const std::string& b, const std::string& c, const std::string& d) const {
    if (a == d || b == c) throw std::invalid_argument("need four distinct stations");
    const auto x = get(a, b), y = get(c, d), z = get(a, c), w = get(b, d);
    auto log = [](const Datum& r) { return std::log(std::abs(r.visibility)); };
    const double error = std::hypot(std::hypot(relative(x), relative(y)), std::hypot(relative(z), relative(w)));
    return {log(x) + log(y) - log(z) - log(w), error};
  }
};

// EHT 2017 high or low band CSV. Read one file (one day and band) at a time.
inline std::map<double, Snapshot> read_eht(std::istream& input) {
  std::map<double, Snapshot> result;
  std::string row;
  while (std::getline(input, row)) {
    if (row.empty() || row[0] == '#' || row == "\r") continue;
    if (std::count(row.begin(), row.end(), ',') != 7) throw std::invalid_argument("expected eight EHT columns");
    std::replace(row.begin(), row.end(), ',', ' ');
    std::istringstream stream(row);
    std::string a, b;
    double time, u, v, amp, deg, sigma;
    if (!(stream >> time >> a >> b >> u >> v >> amp >> deg >> sigma) || !(stream >> std::ws).eof() ||
        !(time >= 0 && time < 24 && amp >= 0 && std::isfinite(deg)))
      throw std::invalid_argument("invalid EHT CSV row");
    result[time].add(a, b, {{u, v}, std::polar(amp, deg * pi / 180), sigma});
  }
  if (result.empty() || input.bad()) throw std::invalid_argument("empty or unreadable EHT file");
  return result;
}
} // namespace astronomy::interferometry
