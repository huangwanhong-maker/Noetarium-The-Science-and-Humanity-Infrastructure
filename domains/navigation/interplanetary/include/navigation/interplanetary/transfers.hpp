// Transfers between the planets, on the planets' own ephemeris (decision 0254 of the infrastructure).
//
// Patched conics: between two planets a spacecraft moves on an orbit about the Sun alone, found from its ends and its time by Lambert's problem (physis); at a planet, seen from far, its velocity jumps. The planets'
// places and velocities relative to the Sun are DE440's, in the ICRF, the instants seconds of TDB past J2000.0. What is left out is the planet's pull while the Sun's still acts: some hours in the dates, and
// some tens of metres a second in what is asked of a launch; a flown trajectory is integrated (cislunar/ephemeris.hpp). A transfer of nearly 180° leaves no plane to fly in but one far from both planets',
// which is the ridge that splits a porkchop.
//
// C₃ = v∞² is twice the energy for each kilogram that a launcher gives beyond escape; the right ascension and the declination of v∞ are those of the departing asymptote, and the declination's size is the least
// inclination of a parking orbit from which it is reached in its plane.
//
// Tisserand's reading of flybys (Strange and Longuski 2002, J. Spacecraft Rockets 39, 9): a planet met at v∞ leaves the spacecraft anywhere on the sphere of radius v∞ about the planet's velocity; the angle α
// between v∞ and the planet's velocity sets the orbit's energy, V² = V_p² + v∞² + 2 V_p v∞ cos α, and one flyby changes α by at most the turn of its least periapsis.
//
// Checks: tests/check_interplanetary.cpp.

#pragma once

#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <vector>

#include <astronomy/ephemerides/bodies.hpp>
#include <astronomy/ephemerides/spk.hpp>
#include <physis/mechanics/encounters.hpp>
#include <physis/mechanics/lambert.hpp>
#include <physis/mechanics/two_body.hpp>

namespace navigation::interplanetary {

namespace mechanics = physis::mechanics;
using mechanics::Vec3;
using physis::geometry::operator+, physis::geometry::operator-, physis::geometry::operator*;
using astronomy::ephemerides::Body;
inline constexpr double DAY = 86400;

struct Motion { Vec3 position{}, velocity{}; };

// What goes round and what it goes round: the planets about the Sun by DE440 (the outer ones their systems' barycentres, as it gives them), or any law of motion about any centre, a planet's moons among them.
class Planets {
 public:
  using Law = std::function<Motion(const Body&, double)>;
  explicit Planets(std::shared_ptr<const astronomy::ephemerides::Spk> spk) : gm_(astronomy::ephemerides::BODIES[0].gm) {
    if (!spk) throw std::invalid_argument("navigation::interplanetary::Planets: an ephemeris is needed");
    law_ = [spk = std::move(spk)](const Body& b, double et) {
      const auto s = spk->state(b.ephemeris, 10, et);
      return Motion{s.position, s.velocity};
    };
  }
  Planets(Law law, double gm) : law_(std::move(law)), gm_(gm) {}
  Motion operator()(const Body& b, double et) const { return law_(b, et); }
  double sun() const { return gm_; }  // the centre's

 private:
  Law law_;
  double gm_;
};

struct Asymptote { double v_infinity = 0, c3 = 0, right_ascension = 0, declination = 0; };  // ICRF
inline Asymptote asymptote(const Vec3& v) {
  const double s = mechanics::norm(v);
  return {s, s * s, mechanics::wrap_2pi(std::atan2(v[1], v[0])), std::asin(v[2] / s)};
}

struct Leg {
  double depart = 0, arrive = 0;
  Vec3 v1{}, v2{};    // about the Sun, at its ends
  Vec3 leaving{}, reaching{};  // v∞ at each planet
  int revolutions = 0;
};
// Every transfer with up to so many whole turns about the Sun, going round as the planets do.
inline std::vector<Leg> transfers(const Planets& planets, const Body& from, const Body& to, double depart, double arrive, int revolutions = 0) {
  const auto a = planets(from, depart), b = planets(to, arrive);
  std::vector<Leg> all;
  for (const auto& l : mechanics::lambert_all(a.position, b.position, arrive - depart, planets.sun(), revolutions))
    all.push_back({depart, arrive, l.v1, l.v2, l.v1 - a.velocity, l.v2 - b.velocity, l.revolutions});
  return all;
}
inline Leg transfer(const Planets& planets, const Body& from, const Body& to, double depart, double arrive) { return transfers(planets, from, to, depart, arrive, 0).at(0); }

// The impulse from a round parking orbit, along the velocity.
inline double departure_dv(double v_infinity, double parking_radius, double gm) { return std::sqrt(v_infinity * v_infinity + 2 * gm / parking_radius) - std::sqrt(gm / parking_radius); }

struct Porkchop {
  std::vector<double> departures, arrivals;
  std::vector<double> c3, arrival_v_infinity, declination;  // row by row of departures; not a number where no transfer is
  std::size_t at(std::size_t i, std::size_t j) const { return i * arrivals.size() + j; }
};
// For each pair of dates the transfer of least C₃ + v∞²'s weight at arrival, among those with up to `revolutions` turns.
inline Porkchop porkchop(const Planets& planets, const Body& from, const Body& to, const std::vector<double>& departures, const std::vector<double>& arrivals, int revolutions = 0, double arrival_weight = 1) {
  Porkchop p{departures, arrivals, {}, {}, {}};
  const std::size_t n = departures.size() * arrivals.size();
  const double none = std::numeric_limits<double>::quiet_NaN();
  p.c3.assign(n, none), p.arrival_v_infinity.assign(n, none), p.declination.assign(n, none);
  std::vector<Motion> a, b;
  for (double t : departures) a.push_back(planets(from, t));
  for (double t : arrivals) b.push_back(planets(to, t));
  for (std::size_t i = 0; i < a.size(); i++)
    for (std::size_t j = 0; j < b.size(); j++) {
      if (!(arrivals[j] > departures[i])) continue;
      double best = std::numeric_limits<double>::infinity();
      for (const auto& l : mechanics::lambert_all(a[i].position, b[j].position, arrivals[j] - departures[i], planets.sun(), revolutions)) {
        const Vec3 u = l.v1 - a[i].velocity, w = l.v2 - b[j].velocity;
        const double cost = mechanics::dot(u, u) + arrival_weight * mechanics::dot(w, w);
        if (!(cost < best)) continue;
        best = cost;
        const auto k = p.at(i, j);
        p.c3[k] = mechanics::dot(u, u), p.arrival_v_infinity[k] = mechanics::norm(w), p.declination[k] = asymptote(u).declination;
      }
    }
  return p;
}

// ---- flybys of one planet, after Tisserand ------------------------------------------------------------------------------------------

struct PlaneOrbit { double a = 0, e = 0; };  // in the planet's plane, its orbit taken round
// The orbit on which a spacecraft leaves a planet at distance R, at v∞, the angle α from the planet's velocity.
inline PlaneOrbit pumped_orbit(double planet_distance, double v_infinity, double alpha, double gm) {
  const double Vp = std::sqrt(gm / planet_distance), vt = Vp + v_infinity * std::cos(alpha), vr = v_infinity * std::sin(alpha), v2 = vt * vt + vr * vr;
  const double a = 1 / (2 / planet_distance - v2 / gm), h = planet_distance * vt;
  return {a, std::sqrt(std::max(0.0, 1 - h * h / (gm * a)))};
}
// The angle α at which the orbit's period is a given number of the planet's; none if v∞ does not reach it.
inline std::optional<double> pump_angle(double planet_distance, double v_infinity, double periods, double gm) {
  const double Vp = std::sqrt(gm / planet_distance), a = planet_distance * std::cbrt(periods * periods);
  const double c = (gm * (2 / planet_distance - 1 / a) - Vp * Vp - v_infinity * v_infinity) / (2 * Vp * v_infinity);
  if (std::fabs(c) > 1) return std::nullopt;
  return std::acos(c);
}

}  // namespace navigation::interplanetary
