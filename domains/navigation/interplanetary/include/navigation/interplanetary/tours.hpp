// Tours: planets met one after another, each turning the spacecraft toward the next, and their search (decision 0254 of the infrastructure).
//
// Two ways of stating one (Vinkó and Izzo 2008, ESA ACT-TNT-MAD-GTOP01; Izzo 2010, in Spacecraft Trajectory Optimization, ch. 7).
//
// Powered flybys (MGA): the dates alone are free. Between neighbours each leg is Lambert's; at a planet the least impulse at the common periapsis joins what comes in to what goes out, the turn setting the
// periapsis, which must clear the planet. One impulse a planet, and n + 1 numbers for n legs.
//
// Flybys that cost nothing, and one manoeuvre in each leg's depth (MGA-1DSM): the departure's v∞ is free in size and direction, each flyby in its periapsis and the plane it turns in; the spacecraft coasts for the
// part η of the leg, and the impulse is what Lambert's problem from there to the next planet asks. A ballistic tour is a point of both, which is checked.
//
// Caveat. From a planet back to itself in a whole number of its years the two places all but coincide, and Lambert's problem takes the orbit's direction from the small step between them, which is the ephemeris's
// own drift: the dates then hardly say which of the resonant orbits is flown, and a search over them finds what that drift allows (ESA's Cassini benchmark owes its published best to it; see the checks). Such a leg
// is better stated by its flyby, whose periapsis and plane name the orbit: the second way.
//
// The search is heuresis's SHADE, a differential evolution that adapts itself, restarted with keyed draws: the sum of impulses over dates has many funnels, one for each coincidence of the planets, and no run proves its best the least.
//
// Checks: tests/check_interplanetary.cpp.

#pragma once

#include <functional>

#include <heuresis/search/search.hpp>
#include <heuresis/strategies/strategies.hpp>
#include <navigation/interplanetary/transfers.hpp>

namespace navigation::interplanetary {

// What a tour's ends cost. With no radius given, the size of v∞ itself is counted.
struct Ends {
  double parking_radius = 0;        // m: departure by an impulse from a round orbit
  double capture_periapsis = 0, capture_apoapsis = 0;  // m: arrival by an impulse into this ellipse
  bool count_departure = true, count_arrival = true;
};
inline double departure_cost(const Ends& e, double v_infinity, const Body& b) { return !e.count_departure ? 0 : e.parking_radius > 0 ? departure_dv(v_infinity, e.parking_radius, b.gm) : v_infinity; }
inline double arrival_cost(const Ends& e, double v_infinity, const Body& b) {
  return !e.count_arrival ? 0 : e.capture_periapsis > 0 ? mechanics::capture_dv(v_infinity, e.capture_periapsis, e.capture_apoapsis, b.gm) : v_infinity;
}

struct Stop {
  Body body;
  double least_periapsis = 0;  // m, from the centre
};

struct Tour {
  std::vector<Leg> legs;
  std::vector<mechanics::PoweredFlyby> flybys;  // one fewer than the legs
  double departure = 0, arrival = 0, manoeuvres = 0;  // m/s
  double shortfall = 0;  // the periapses' depth below the least allowed, in parts of it, summed
  double total() const { return departure + manoeuvres + arrival; }
};

// The tour that meets the stops at these dates, by powered flybys.
inline Tour tour(const Planets& planets, const std::vector<Stop>& stops, const std::vector<double>& dates, const Ends& ends = {}) {
  if (stops.size() < 2 || dates.size() != stops.size()) throw std::invalid_argument("navigation::interplanetary::tour: two stops or more, and a date for each");
  Tour t;
  for (std::size_t k = 0; k + 1 < stops.size(); k++) t.legs.push_back(transfer(planets, stops[k].body, stops[k + 1].body, dates[k], dates[k + 1]));
  for (std::size_t k = 1; k + 1 < stops.size(); k++) {
    const auto f = mechanics::powered_flyby(t.legs[k - 1].reaching, t.legs[k].leaving, stops[k].body.gm, stops[k].least_periapsis);
    t.manoeuvres += f.dv;
    if (!f.above_surface) t.shortfall += 1 - f.periapsis / stops[k].least_periapsis;
    t.flybys.push_back(f);
  }
  t.departure = departure_cost(ends, mechanics::norm(t.legs.front().leaving), stops.front().body);
  t.arrival = arrival_cost(ends, mechanics::norm(t.legs.back().reaching), stops.back().body);
  return t;
}

// ---- with a manoeuvre in each leg -----------------------------------------------------------------------------------------------------

struct CoastingLeg { double days = 0, part = 0.5; };               // its length, and the part coasted before the manoeuvre
struct FreeFlyby { double periapsis = 0, plane = 0; };             // m; the angle of B in the B-plane
// The plane in which v∞ turns from one direction to another, as the flyby states it.
inline double plane_of_turn(const Vec3& in, const Vec3& out) {
  const Vec3 S = physis::geometry::unit(in), T = physis::geometry::unit(mechanics::cross(S, {0, 0, 1})), R = mechanics::cross(S, T);
  return std::atan2(-mechanics::dot(out, R), -mechanics::dot(out, T));
}
struct DeepTour {
  std::vector<double> manoeuvres;  // m/s, one a leg
  Vec3 reaching{};                 // v∞ at the last planet
  double departure = 0, arrival = 0;
  std::vector<Vec3> incoming;      // v∞ at each stop after the first
  double total() const { double s = departure + arrival; for (double m : manoeuvres) s += m; return s; }
};
inline DeepTour deep_tour(const Planets& planets, const std::vector<Body>& stops, double depart, const Vec3& leaving, const std::vector<CoastingLeg>& legs, const std::vector<FreeFlyby>& flybys, const Ends& ends = {}) {
  if (legs.size() + 1 != stops.size() || flybys.size() + 1 != legs.size()) throw std::invalid_argument("navigation::interplanetary::deep_tour: a leg between each two stops and a flyby between each two legs");
  DeepTour t;
  double et = depart;
  Vec3 out = leaving;
  for (std::size_t k = 0; k < legs.size(); k++) {
    const auto at = planets(stops[k], et);
    const double T = legs[k].days * DAY, coast = legs[k].part * T;
    const auto there = mechanics::propagate(at.position, at.velocity + out, coast, planets.sun());
    const auto next = planets(stops[k + 1], et + T);
    const auto l = mechanics::lambert(there[0], next.position, T - coast, planets.sun());
    t.manoeuvres.push_back(mechanics::norm(l.v1 - there[1]));
    t.reaching = l.v2 - next.velocity;
    t.incoming.push_back(t.reaching);
    if (k < flybys.size()) out = mechanics::flyby(t.reaching, flybys[k].periapsis, flybys[k].plane, stops[k + 1].gm);
    et += T;
  }
  t.departure = departure_cost(ends, mechanics::norm(leaving), stops.front());
  t.arrival = arrival_cost(ends, mechanics::norm(t.reaching), stops.back());
  return t;
}

// ---- the search -------------------------------------------------------------------------------------------------------------------------

struct TourBounds {
  double earliest = 0, latest = 0;                  // the departure, s of TDB past J2000.0
  std::vector<std::pair<double, double>> days;      // each leg's least and greatest length
};
struct TourSearch {
  std::size_t restarts = 8, evaluations = 40000;    // for each restart
  std::size_t population = 0;                       // 0: ten for each number
  double shortfall_penalty = 20e3;                  // m/s for a periapsis at the centre
  std::uint64_t seed = 1;
};
struct FoundTour {
  Tour tour;
  std::vector<double> dates;
  std::vector<double> bests;  // what each restart ended at, m/s: how often the best was found again says how far to trust it
};
inline FoundTour search_tours(const Planets& planets, const std::vector<Stop>& stops, const TourBounds& bounds, const Ends& ends = {}, const TourSearch& s = {}) {
  const std::size_t n = stops.size();
  if (bounds.days.size() + 1 != n) throw std::invalid_argument("navigation::interplanetary::search_tours: bounds for each leg");
  heuresis::variation::Box box;
  box.lower.push_back(bounds.earliest / DAY), box.upper.push_back(bounds.latest / DAY);
  for (const auto& [a, b] : bounds.days) box.lower.push_back(a), box.upper.push_back(b);
  auto dates = [&](const std::vector<double>& x) {
    std::vector<double> d{x[0] * DAY};
    for (std::size_t k = 1; k < x.size(); k++) d.push_back(d.back() + x[k] * DAY);
    return d;
  };
  auto cost = [&](const std::vector<double>& x) -> double {
    try {
      const auto t = tour(planets, stops, dates(x), ends);
      return t.total() + s.shortfall_penalty * t.shortfall;
    } catch (const std::invalid_argument&) {  // a transfer of exactly half a turn, whose plane is undefined
      return std::numeric_limits<double>::infinity();
    }
  };
  FoundTour found;
  std::vector<double> best;
  double least = std::numeric_limits<double>::infinity();
  for (std::size_t r = 0; r < s.restarts; r++) {
    heuresis::strategies::ShadeOptions o;
    o.population = s.population ? s.population : 10 * n;
    heuresis::strategies::Shade de(box, o, heuresis::search::Draws(s.seed, std::uint32_t(r)));
    const auto out = heuresis::search::run(de, cost, heuresis::search::Budget{double(s.evaluations), INFINITY, -INFINITY});
    const double v = cost(out.best->genotype);
    found.bests.push_back(v);
    if (v < least) least = v, best = out.best->genotype;
  }
  found.dates = dates(best);
  found.tour = tour(planets, stops, found.dates, ends);
  return found;
}

}  // namespace navigation::interplanetary
