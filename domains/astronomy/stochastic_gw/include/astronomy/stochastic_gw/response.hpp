// Isotropic stochastic backgrounds in the detector long-wave
// limit. Frequencies in Hz. One-sided strain PSDs in inverse Hz.
#pragma once
#include <astronomy/gravitational_waves/detectors.hpp>
#include <calx/special_functions/bessel.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <numbers>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace astronomy::stochastic_gw {
using gravitational_waves::Detector;
using gravitational_waves::Direction;
using Values = std::vector<double>;
using View = std::span<const double>;

namespace detail {
inline void require(bool ok, const char* message) {
  if (!ok) throw std::invalid_argument(message);
}
inline bool positive(double x) { return x > 0 && std::isfinite(x); }
inline double number(long double x) {
  if (!std::isfinite(x) || std::abs(x) > std::numeric_limits<double>::max())
    throw std::overflow_error("stochastic GW: numerical range exceeded");
  return static_cast<double>(x);
}
inline double positive_number(long double x) {
  const auto v = number(x);
  if (v <= 0) throw std::underflow_error("stochastic GW: nonpositive or unresolved scale");
  return v;
}
inline Direction cross(Direction a, Direction b) {
  return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
}
inline Direction unit(Direction n) {
  const auto r = std::hypot(n[0], n[1], n[2]);
  require(positive(r), "stochastic GW: undefined direction");
  for (auto& x : n)
    x /= r;
  return n;
}
} // namespace detail

// Normalize to the tensor response of coincident aligned right-angle
// Michelsons. Breathing alone gives one third of that response.
enum class Polarization { tensor, vector, breathing };

// The azimuthal mean of the polarization sum is an even quartic
// in the direction cosine relative to the baseline. Eight equally
// spaced azimuths exactly integrate all harmonics through order four.
class Overlap {
  double delay_;
  std::array<double, 3> coefficients_;

public:
  Overlap(const Detector& a, const Detector& b, Polarization mode = Polarization::tensor) {
    detail::require(mode == Polarization::tensor || mode == Polarization::vector || mode == Polarization::breathing,
                    "stochastic GW: invalid polarization");
    for (auto* d : {&a, &b}) {
      for (double x : d->place)
        detail::require(std::isfinite(x), "stochastic GW: invalid vertex");
      for (const auto& r : d->response)
        for (double x : r)
          detail::require(std::isfinite(x), "stochastic GW: invalid response");
    }
    delay_ = gravitational_waves::light_between(a, b);
    detail::require(std::isfinite(delay_), "stochastic GW: invalid baseline");
    Direction z{0, 0, 1};
    if (delay_ > 0) {
      for (std::size_t i = 0; i < 3; ++i)
        z[i] = a.place[i] - b.place[i];
      z = detail::unit(z);
    }
    const auto u = detail::unit(detail::cross(z, std::abs(z[0]) < .8 ? Direction{1, 0, 0} : Direction{0, 1, 0}));
    const auto v = detail::cross(z, u);
    const auto average = [&](double mu) {
      long double sum = 0;
      const double r = std::sqrt(1 - mu * mu);
      for (int i = 0; i < 8; ++i) {
        const double phi = i * std::numbers::pi / 4;
        Direction n;
        for (std::size_t j = 0; j < 3; ++j)
          n[j] = mu * z[j] + r * (u[j] * std::cos(phi) + v[j] * std::sin(phi));
        if (mode == Polarization::tensor) {
          const auto p = gravitational_waves::pattern(a, n, 0), q = gravitational_waves::pattern(b, n, 0);
          sum += static_cast<long double>(p.plus) * q.plus + static_cast<long double>(p.cross) * q.cross;
        } else {
          // Vector response in the transverse plane is 2 P D n, where
          // P=I-nn^T. The breathing tensor is P itself. Only the
          // symmetric part of each detector couples to a metric strain.
          const auto response = [&](const Detector& d) {
            Direction dn{};
            double trace = 0, radial = 0;
            for (std::size_t j = 0; j < 3; ++j) {
              trace += d.response[j][j];
              for (std::size_t k = 0; k < 3; ++k)
                dn[j] += .5 * (d.response[j][k] + d.response[k][j]) * n[k];
              radial += dn[j] * n[j];
            }
            for (std::size_t j = 0; j < 3; ++j)
              dn[j] = 2 * (dn[j] - n[j] * radial);
            return std::pair{dn, trace - radial};
          };
          const auto [p, b1] = response(a);
          const auto [q, b2] = response(b);
          if (mode == Polarization::vector) {
            for (std::size_t j = 0; j < 3; ++j)
              sum += static_cast<long double>(p[j]) * q[j];
          } else
            sum += 2.L * b1 * b2;
        }
      }
      return detail::number(2.5L * sum / 8.);
    };
    const double c0 = average(0.), half = average(std::sqrt(.5)), end = average(1.);
    const double c4 = 2 * (end + c0 - 2 * half), c2 = end - c0 - c4;
    // Convert powers to Legendre polynomials and include the factors
    // i^ell from the angular integral of the plane wave.
    coefficients_ = {c0 + c2 / 3 + c4 / 5, -(2 * c2 / 3 + 4 * c4 / 7), 8 * c4 / 35};
    for (double x : coefficients_)
      detail::number(x);
  }
  double travel_seconds() const { return delay_; }
  double operator()(double hz) const {
    detail::require(std::isfinite(hz) && hz >= 0, "stochastic GW: invalid frequency");
    const double y = detail::number(2.L * std::numbers::pi_v<long double> * hz * delay_);
    detail::require(y < static_cast<double>(std::numeric_limits<std::size_t>::max()), "stochastic GW: excessive phase");
    std::array<double, 5> j{};
    calx::special_functions::spherical_bessel(4, y, j.data());
    return detail::number(coefficients_[0] * j[0] + coefficients_[1] * j[2] + coefficients_[2] * j[4]);
  }
};

// Detector strain PSD per unit dimensionless energy density Omega_GW.
// The 1/5 response factor of a right-angle Michelson is included.
inline double strain_scale(double hz, double hubble_km_s_mpc) {
  detail::require(detail::positive(hz) && detail::positive(hubble_km_s_mpc),
                  "stochastic GW: positive frequency and Hubble constant required");
  constexpr long double mpc = 3.0856775814913673e22L, pi = std::numbers::pi_v<long double>;
  const long double h = 1000.L * hubble_km_s_mpc / mpc;
  return detail::positive_number(3.L * h * h / (10 * pi * pi) / hz / hz / hz);
}

// Expected value is response * Omega_GW(hz). For a released normalized
// Omega spectrum use response=1. Omit excluded bins before constructing.
struct Bin {
  double hz, value, sigma, response = 1.;
  void validate() const {
    detail::require(detail::positive(hz) && detail::positive(sigma) && std::isfinite(value) && std::isfinite(response),
                    "stochastic GW: invalid spectral bin");
  }
};
using Spectrum = std::vector<Bin>;
using Data = std::span<const Bin>;

inline Bin cross_psd(double hz, double real_cross, double sd, double gamma, double hubble_km_s_mpc) {
  const double response = detail::number(static_cast<long double>(gamma) * strain_scale(hz, hubble_km_s_mpc));
  Bin bin{hz, real_cross, sd, response};
  bin.validate();
  return bin;
}

// Ideal forecast for independent, stationary Gaussian detectors.
// Duration in seconds, width in Hz, one-sided auto noise PSDs.
inline double cross_sd(double first, double second, double duration, double width) {
  detail::require(detail::positive(first) && detail::positive(second) && detail::positive(duration) &&
                      detail::positive(width),
                  "stochastic GW: invalid noise or exposure");
  return detail::positive_number(std::sqrt(static_cast<long double>(first)) * std::sqrt(static_cast<long double>(second)) /
                                 std::sqrt(2.L * duration * width));
}
} // namespace astronomy::stochastic_gw
