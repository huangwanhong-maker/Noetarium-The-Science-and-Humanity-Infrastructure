// Pixel-integrated emission profiles in vacuum wavelength. The Gaussian
// variable is a log-wavelength displacement q = c log(1+z), in m/s.
#pragma once

#include <physis/units/constants.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

namespace astronomy::emission_lines {

using Vector = std::vector<double>;
inline constexpr double c_mps = physis::units::si::speed_of_light;

inline double shift_mps(double z) {
  if (!(std::isfinite(z) && z > -1)) throw std::invalid_argument("emission_lines: finite redshift above -1");
  return c_mps * std::log1p(z);
}

struct Transition {
  double rest_nm;
  double weight = 1; // relative integrated flux within the family
};

using Family = std::vector<Transition>;
using Catalogue = std::vector<Family>;

// H beta, [O III], H alpha, [N II], then the two [S II] lines.
// Approximate low-density branching ratios following the SDSS convention.
inline Catalogue optical_nebular() {
  return {{{486.2683}}, {{496.0295, 1}, {500.8240, 3}}, {{656.4614}}, {{654.9859, 1}, {658.5268, 3}}, {{671.8294}},
          {{673.2678}}};
}

// Two nonnegative basis spectra span every allowed ratio second/first.
// Each coefficient is an integrated flux at a boundary of the ratio cone.
inline Catalogue bounded_doublet(double first_nm, double second_nm, double lower, double upper) {
  if (!(first_nm > 0 && second_nm > 0 && first_nm != second_nm && std::isfinite(first_nm) && std::isfinite(second_nm) &&
        lower > 0 && lower < upper && std::isfinite(upper)))
    throw std::invalid_argument("emission_lines: invalid doublet bounds");
  return {{{first_nm}, {second_nm, lower}}, {{first_nm}, {second_nm, upper}}};
}

struct Bin {
  double lower_nm, upper_nm;
  double density, error; // observed mean per nm and its standard deviation
  double instrument_mps; // pre-pixel Gaussian sigma at geometric bin centre
  bool masked = false;
};

struct Lobe {
  double weight = 1, offset_mps = 0, sigma_scale = 1;
};

struct Arm {
  std::vector<Bin> bins;
  unsigned degree = 1;             // local Legendre continuum, 0..3
  std::vector<Lobe> kernel{{}};    // Gaussian mixture line spread function
  std::vector<Vector> templates{}; // extra signed continuum columns in bin order
  // correlations[d-1][i] = corr(i, i+d), one vector of length n-d per lag d.
  std::vector<Vector> correlations{};
};

struct Response {
  Vector density, d_shift, d_variance; // derivatives per m/s, per (m/s)^2
  double captured = 0;                 // only unmasked bins
};

namespace detail {
inline bool positive(double x) { return x > 0 && std::isfinite(x); }
inline double coordinate(double nm) { return c_mps * std::log(nm); }

inline void check_width(double dispersion_mps) {
  if (!(dispersion_mps >= 0 && std::isfinite(dispersion_mps * dispersion_mps)))
    throw std::invalid_argument("emission_lines: finite nonnegative dispersion");
}

inline void prepare(Family& lines) {
  double total = 0;
  for (auto line : lines) {
    if (!(positive(line.rest_nm) && positive(line.weight)))
      throw std::invalid_argument("emission_lines: positive rest wavelengths and weights");
    total += line.weight;
  }
  if (!positive(total)) throw std::invalid_argument("emission_lines: empty or invalid family");
  for (auto& line : lines)
    line.weight /= total;
}

struct Instrument {
  Vector lower, centre, upper;
  std::vector<Lobe> kernel;

  explicit Instrument(const Arm& arm) : kernel(arm.kernel) {
    if (arm.bins.empty()) throw std::invalid_argument("emission_lines: empty arm");
    double last = 0;
    for (const auto& b : arm.bins) {
      if (!(positive(b.lower_nm) && positive(b.upper_nm) && b.lower_nm >= last && b.upper_nm > b.lower_nm &&
            positive(b.instrument_mps)))
        throw std::invalid_argument("emission_lines: ordered non-overlapping bins and positive resolution widths");
      last = b.upper_nm;
      lower.push_back(coordinate(b.lower_nm));
      upper.push_back(coordinate(b.upper_nm));
      const double mid = std::midpoint(lower.back(), upper.back());
      if (!(mid > lower.back() && mid < upper.back())) throw std::invalid_argument("emission_lines: collapsed log bin");
      centre.push_back(mid);
    }
    double total = 0;
    for (const auto& l : kernel) {
      if (!(positive(l.weight) && positive(l.sigma_scale) && std::isfinite(l.offset_mps)))
        throw std::invalid_argument("emission_lines: invalid Gaussian lobe");
      total += l.weight;
    }
    if (!positive(total)) throw std::invalid_argument("emission_lines: empty or invalid kernel");
    for (auto& l : kernel)
      l.weight /= total;
  }

  // Resolution is local to the transition, not the receiving pixel.
  // Constant extrapolation, linear between knots in log wavelength.
  std::pair<double, double> width_and_slope(const Arm& arm, double q) const {
    if (q < centre.front()) return {arm.bins.front().instrument_mps, 0};
    if (q >= centre.back()) return {arm.bins.back().instrument_mps, 0};
    const auto j = static_cast<std::size_t>(std::upper_bound(centre.begin(), centre.end(), q) - centre.begin());
    const auto a = arm.bins[j - 1].instrument_mps, b = arm.bins[j].instrument_mps;
    const double slope = (b - a) / (centre[j] - centre[j - 1]);
    return {a + slope * (q - centre[j - 1]), slope};
  }
};

inline double normal_mass(double a, double b) {
  constexpr double root2 = std::numbers::sqrt2;
  if (b <= 0) return 0.5 * (std::erfc(-b / root2) - std::erfc(-a / root2));
  if (a >= 0) return 0.5 * (std::erfc(a / root2) - std::erfc(b / root2));
  return 0.5 * (std::erf(b / root2) - std::erf(a / root2));
}

// Emit one contribution for every transition, lobe and intersecting pixel.
// Skip bins entirely outside 12 sigma (omitted mass below 4e-33).
template <bool derivatives, class Emit>
inline void integrate(const Arm& arm, const Instrument& instrument, const Family& lines, double shift, double dispersion,
                      Emit emit) {
  const auto& lower = instrument.lower;
  const auto& upper = instrument.upper;
  for (const auto line : lines) {
    const double q = coordinate(line.rest_nm) + shift;
    const auto [sigma, slope] = instrument.width_and_slope(arm, q);
    for (const auto l : instrument.kernel) {
      const double weight = l.weight * line.weight;
      const double centre = q + l.offset_mps;
      const double inst = sigma * l.sigma_scale;
      const double width = std::hypot(inst, dispersion);
      if (!positive(width * width) || !std::isfinite(centre))
        throw std::overflow_error("emission_lines: unrepresentable width or position");
      if (upper.back() <= centre - 12 * width || lower.front() >= centre + 12 * width) continue;
      auto start = std::upper_bound(upper.begin(), upper.end(), centre - 12 * width);
      for (std::size_t i = start - upper.begin(); i < lower.size() && lower[i] < centre + 12 * width; ++i) {
        const double a = (lower[i] - centre) / width;
        const double b = (upper[i] - centre) / width;
        const double scale = weight / (arm.bins[i].upper_nm - arm.bins[i].lower_nm);
        const double mass = normal_mass(a, b);
        double dq = 0, dv = 0;
        if constexpr (derivatives) {
          constexpr double norm = std::numbers::inv_sqrtpi / std::numbers::sqrt2;
          // At the far edge of a very wide bin, x*phi(x) also tends to zero.
          const double u = std::max(a, -40.0), v = std::min(b, 40.0);
          const double left = norm * std::exp(-0.5 * u * u), right = norm * std::exp(-0.5 * v * v);
          dv = 0.5 * (u * left - v * right) / (width * width);
          dq = (left - right) / width + dv * 2 * inst * l.sigma_scale * slope;
        }
        emit(i, mass * weight, scale * mass, scale * dq, scale * dv);
      }
    }
  }
}
} // namespace detail

// Includes predictions for masked bins. The response integrates to unity on
// a complete wavelength interval, without renormalising cropped profiles.
inline Response line_response(const Arm& arm, Family lines, double z, double dispersion_mps) {
  detail::prepare(lines);
  detail::check_width(dispersion_mps);
  const detail::Instrument instrument(arm);
  const auto n = arm.bins.size();
  Response out{Vector(n), Vector(n), Vector(n)};
  detail::integrate<true>(arm, instrument, lines, shift_mps(z), dispersion_mps,
                          [&](std::size_t i, double mass, double value, double dq, double dv) {
                            out.density[i] += value;
                            out.d_shift[i] += dq;
                            out.d_variance[i] += dv;
                            if (!arm.bins[i].masked) out.captured += mass;
                          });
  return out;
}

} // namespace astronomy::emission_lines
