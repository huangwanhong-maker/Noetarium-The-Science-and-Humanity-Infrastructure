// Where the detectors of gravitational waves stand and what each hears of a wave (Anderson et al. 2001, PRD 63, 042003; Schutz 2011, CQG 28, 125023).
//
// A detector with arms along the unit vectors u and v answers h = D_ij h_ij, D = ½(u⊗u − v⊗v). A wave from the direction n, whose two polarisations are turned
// by ψ about it, is h₊(p⊗p − q⊗q) + h_×(p⊗q + q⊗p), so that h = F₊h₊ + F_×h_× with F₊ and F_× set by n and ψ alone; averaged over the sky, ⟨F₊² + F_×²⟩ =
// 2/5. It arrives at r later than at the Earth's centre by −n·r/c.
//
// Places and arms as LALSuite's frames give them (LIGO-T980044, Virgo), on WGS 84. Directions here are in the Earth's frame: n from the right ascension, the
// declination and the Earth's turn at the moment (Greenwich sidereal time).
//
// Pulsars. For two pulsars an angle ζ apart, timed against one another, a background of waves from everywhere leaves the correlation of Hellings and
// Downs (1983, ApJ 265, L39), ½ + (3/2)x ln x − x/4, x = (1 − cos ζ)/2; one half for a pulsar's neighbour.
//
// Checks: tests/check_gravitational_waves.cpp.

#pragma once

#include <array>
#include <cmath>
#include <numbers>
#include <string_view>

namespace astronomy::gravitational_waves {

using Direction = std::array<double, 3>;

struct Detector {
  std::string_view name;
  Direction place{};                                 // m, the Earth's frame
  std::array<std::array<double, 3>, 3> response{};   // D_ij
};

// From latitude, longitude and height over WGS 84 (rad, m), the arms' azimuths from north through east and their tilts (rad).
inline Detector detector(std::string_view name, double latitude, double longitude, double height, double azimuth_x, double azimuth_y, double tilt_x = 0, double tilt_y = 0) {
  const double a = 6378137, f = 1 / 298.257223563, e2 = f * (2 - f), sl = std::sin(latitude), cl = std::cos(latitude), so = std::sin(longitude), co = std::cos(longitude);
  const double N = a / std::sqrt(1 - e2 * sl * sl);
  Detector d;
  d.name = name;
  d.place = {(N + height) * cl * co, (N + height) * cl * so, (N * (1 - e2) + height) * sl};
  const auto arm = [&](double az, double tilt) {
    const double e = std::sin(az) * std::cos(tilt), n = std::cos(az) * std::cos(tilt), u = std::sin(tilt);
    return Direction{-so * e - sl * co * n + cl * co * u, co * e - sl * so * n + cl * so * u, cl * n + sl * u};
  };
  const auto x = arm(azimuth_x, tilt_x), y = arm(azimuth_y, tilt_y);
  for (std::size_t i = 0; i < 3; i++) for (std::size_t j = 0; j < 3; j++) d.response[i][j] = 0.5 * (x[i] * x[j] - y[i] * y[j]);
  return d;
}
inline const Detector& hanford() { static const Detector d = detector("H1", 0.81079526383, -2.08405676917, 142.554, 5.65487724844, 4.08408092164, -6.195e-4, 1.25e-5); return d; }
inline const Detector& livingston() { static const Detector d = detector("L1", 0.53342313506, -1.58430937078, -6.574, 4.40317772346, 2.83238139666, -3.121e-4, -6.107e-4); return d; }
inline const Detector& virgo() { static const Detector d = detector("V1", 0.76151183984, 0.18333805213, 51.884, 0.33916285222, 5.05155183261); return d; }

inline Direction towards(double right_ascension, double declination, double sidereal) { const double l = right_ascension - sidereal; return {std::cos(declination) * std::cos(l), std::cos(declination) * std::sin(l), std::sin(declination)}; }

struct Pattern { double plus = 0, cross = 0; };
// For a wave from n; ψ turns the polarisations from north through east as the sky is seen.
inline Pattern pattern(const Detector& d, const Direction& n, double polarisation) {
  const double r = std::hypot(n[0], n[1]);
  // east and north on the sky at n
  const Direction e = r > 0 ? Direction{-n[1] / r, n[0] / r, 0} : Direction{0, 1, 0};
  const Direction o{n[1] * e[2] - n[2] * e[1], n[2] * e[0] - n[0] * e[2], n[0] * e[1] - n[1] * e[0]};
  const double c = std::cos(polarisation), s = std::sin(polarisation);
  Direction p, q;
  for (std::size_t i = 0; i < 3; i++) { p[i] = c * o[i] + s * e[i]; q[i] = -s * o[i] + c * e[i]; }
  Pattern f;
  for (std::size_t i = 0; i < 3; i++) for (std::size_t j = 0; j < 3; j++) { f.plus += d.response[i][j] * (p[i] * p[j] - q[i] * q[j]); f.cross += d.response[i][j] * (p[i] * q[j] + q[i] * p[j]); }
  return f;
}
// How much later than at the Earth's centre, s.
inline double lateness(const Detector& d, const Direction& n) { return -(n[0] * d.place[0] + n[1] * d.place[1] + n[2] * d.place[2]) / 299792458.0; }
inline double light_between(const Detector& a, const Detector& b) { return std::hypot(a.place[0] - b.place[0], a.place[1] - b.place[1], a.place[2] - b.place[2]) / 299792458.0; }

inline double hellings_downs(double angle) { const double x = 0.5 * (1 - std::cos(angle)); return x <= 0 ? 0.5 : 0.5 + 1.5 * x * std::log(x) - 0.25 * x; }

}  // namespace astronomy::gravitational_waves
