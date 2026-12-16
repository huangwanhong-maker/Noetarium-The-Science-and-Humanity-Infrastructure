// Checks of navigation/interplanetary against trajectories flown: what their dates alone say of their launches, their flybys and their arrivals, by patched conics on DE440; ESA's Cassini benchmark, at its
// published best and searched for; a porkchop against its own search; Tisserand's reading of a flyby against the flyby; a tour with manoeuvres in its legs that a ballistic one satisfies.

#include <cstdlib>
#include <filesystem>
#include <numeric>

#include <calx/solvers/roots.hpp>
#include <calx/verification/check.hpp>
#include <metrology/time/scales.hpp>
#include <navigation/interplanetary/tours.hpp>

using namespace navigation::interplanetary;
namespace mt = metrology::time;
using astronomy::ephemerides::BODIES;
using calx::verification::relative;
constexpr double deg = std::numbers::pi / 180;

// Mean elements about the equinox of date (Simon et al. 1994, as in Meeus 1998, Table 31.A): a (au), e, i, L, ϖ, Ω (degrees), then their rates a century.
static Motion of_date(const Body& b, double et) {
  static constexpr double E[4][12] = {{0.723329820, 0.00677188, 3.394662, 181.979801, 131.563707, 76.679920, 0, -0.000047766, 0.0010037, 58519.2130302, 1.4022188, 0.9011190},
                                      {1.000001018, 0.01670862, 0, 100.466449, 102.937348, 0, 0, -0.000042037, 0, 36000.7698231, 1.7195269, 0},
                                      {5.202603191, 0.04849485, 1.303270, 34.351484, 14.331309, 100.464441, 1.913e-7, 0.000163244, -0.0054966, 3036.3027889, 1.6126668, 1.0209550},
                                      {9.554909596, 0.05550862, 2.488878, 50.077471, 93.056787, 113.665524, -2.1389e-6, -0.000346818, -0.0037363, 1223.5110141, 1.9637694, 0.8770979}};
  const auto& q = E[b.key == "venus" ? 0 : b.key == "earth" ? 1 : b.key == "jupiter" ? 2 : 3];
  double x[6];
  for (int k = 0; k < 6; k++) x[k] = q[k] + et / (36525 * DAY) * q[k + 6];
  const double e = x[1], M = std::remainder((x[3] - x[4]) * deg, 2 * std::numbers::pi);
  double A = M;
  for (int k = 0; k < 20; k++) A -= (A - e * std::sin(A) - M) / (1 - e * std::cos(A));
  mechanics::Elements o;
  o.p = x[0] * 149597870700.0 * (1 - e * e), o.e = e, o.i = x[2] * deg, o.raan = x[5] * deg, o.argp = (x[4] - x[5]) * deg;
  o.nu = 2 * std::atan2(std::sqrt(1 + e) * std::sin(A / 2), std::sqrt(1 - e) * std::cos(A / 2));
  o.kind = mechanics::OrbitKind::elliptical_inclined;
  const auto s = mechanics::state(o, BODIES[0].gm);
  return {s[0], s[1]};
}

int main() {
  calx::verification::Suite s;
  {
    const double gm = BODIES[0].gm, R = 1.496e11, Vp = std::sqrt(gm / R);
    // A flyby in the planet's plane, its velocity rotated, against the orbit α gives.
    const double v = 7000, alpha = 1.1;
    const Vec3 r{R, 0, 0}, w{v * std::sin(alpha), Vp + v * std::cos(alpha), 0};
    const auto o = mechanics::elements(r, w, gm);
    const auto q = pumped_orbit(R, v, alpha, gm);
    s.check("an orbit left at the angle α from the planet's velocity", std::hypot(relative(q.a, o.a()), q.e - o.e), 1e-12);
    const auto a = pump_angle(R, v, 1.5, gm);
    s.check("  the angle whose orbit returns after 3 turns in 2 of the planet's", relative(std::sqrt(std::pow(pumped_orbit(R, v, *a, gm).a / R, 3)), 1.5), 1e-12);
    s.require("  and none where v∞ does not reach", !pump_angle(R, 500, 1.5, gm));
  }
  const char* env = std::getenv("SCIENCE_CACHE");
  const std::string path = (env ? std::string(env) : std::string(NAVIGATION_ROOT "/../../data/cache")) + "/jpl-de440s/de440s.bsp";
  if (!std::filesystem::exists(path)) {
    s.skip("the JPL ephemeris DE440s is not in the data library's cache (python data/acquisition/fetch.py jpl-de440s)");
    return s.done();
  }
  const Planets planets(std::make_shared<const astronomy::ephemerides::Spk>(astronomy::ephemerides::Spk::read(path)));
  const mt::TimeScales ts(mt::LeapSeconds::built_in(), nullptr, mt::Ut1Policy::approximate);
  auto et = [&](int y, int m, int d, double h) { auto j = mt::calendar_to_jd(y, m, d); j.d2 += h / 24; return ts.instant(j, mt::Scale::UTC).ephemeris_seconds(); };
  const auto &earth = BODIES[3], &venus = BODIES[2], &mars = BODIES[5], &jupiter = BODIES[6], &saturn = BODIES[7], &uranus = BODIES[8], &neptune = BODIES[9], &pluto = BODIES[10];

  // ---- launches flown -------------------------------------------------------------------------------------------------------------------
  {
    const auto l = transfer(planets, earth, mars, et(2020, 7, 30, 11.8), et(2021, 2, 18, 20.9));
    const auto a = asymptote(l.leaving);
    s.check("Mars 2020, from its dates alone: C₃ 14.5 km²/s²", a.c3 / 1e6 - 14.5, 0.3, "km²/s²");
    s.require("  its arrival", mechanics::norm(l.reaching) > 2500 && mechanics::norm(l.reaching) < 2900, std::to_string(mechanics::norm(l.reaching) / 1e3) + " km/s, declination at departure " + std::to_string(a.declination / deg) + "°");
    const auto n = tour(planets, {{earth, 0}, {jupiter, 0}, {pluto, 0}}, {et(2006, 1, 19, 19), et(2007, 2, 28, 5.73), et(2015, 7, 14, 11.83)});
    s.check("New Horizons: C₃ 157.75 km²/s² at its launch", asymptote(n.legs[0].leaving).c3 / 1e6 - 157.75, 1.5, "km²/s²");
    s.check("  Jupiter passed at 2.305 million km", relative(n.flybys[0].periapsis, 2.3045e9), 0.03);
    s.check("  with next to no impulse, the conics' error", n.manoeuvres, 60, "m/s");
    s.check("  Pluto met at 13.78 km/s", mechanics::norm(n.legs[1].reaching) / 1e3 - 13.78, 0.05, "km/s");
  }
  {
    // Voyager 2: the dates of its four encounters give their distances.
    const auto v = tour(planets, {{earth, 0}, {jupiter, 0}, {saturn, 0}, {uranus, 0}, {neptune, 0}},
                        {et(1977, 8, 20, 14.5), et(1979, 7, 9, 22.48), et(1981, 8, 26, 3.4), et(1986, 1, 24, 17.99), et(1989, 8, 25, 3.93)});
    const double flown[3] = {721670e3, 161000e3, 107000e3};
    const char* name[3] = {"Voyager 2 at Jupiter, 721,670 km from its centre", "  at Saturn, 161,000 km", "  at Uranus, 107,000 km"};
    for (int k = 0; k < 3; k++) s.check(name[k], relative(v.flybys[std::size_t(k)].periapsis, flown[k]), 0.05);
    s.check("  its three flybys together ask for next to nothing", v.manoeuvres, 150, "m/s");
    std::string each;
    for (const auto& f : v.flybys) each += std::to_string(f.periapsis / 1e6) + " Mm, " + std::to_string(f.dv) + " m/s; ";
    s.require("  (each)", true, each);
  }

  // ---- a porkchop -------------------------------------------------------------------------------------------------------------------------
  {
    std::vector<double> d, a;
    for (int k = 0; k <= 60; k++) d.push_back(et(2020, 6, 20, 0) + k * 1.5 * DAY);
    for (int k = 0; k <= 100; k++) a.push_back(et(2020, 12, 20, 0) + k * 3.5 * DAY);
    const auto p = porkchop(planets, earth, mars, d, a, 0, 0);
    std::size_t best = 0;
    for (std::size_t k = 0; k < p.c3.size(); k++) if (p.c3[k] < p.c3[best]) best = k;
    const auto i = best / a.size(), j = best % a.size();
    s.require("Earth to Mars in 2020: the least C₃ is near 13.2 km²/s²", p.c3[best] > 12.9e6 && p.c3[best] < 13.5e6, std::to_string(p.c3[best] / 1e6) + " after " + std::to_string((a[j] - d[i]) / DAY) + " days");
    Ends ends;
    ends.count_arrival = false;
    const auto f = search_tours(planets, {{earth, 0}, {mars, 0}}, {d.front(), d.back(), {{120, 450}}}, ends, {4, 3000, 0, 0, 3});
    s.require("  the search finds it, and no grid point beats it", f.tour.total() <= std::sqrt(p.c3[best]) && f.tour.total() > 0.99 * std::sqrt(p.c3[best]), std::to_string(f.tour.total() * f.tour.total() / 1e6));
    s.check("  every restart the same", *std::max_element(f.bests.begin(), f.bests.end()) - f.tour.total(), 1e-3, "m/s");
  }

  // ---- ESA's Cassini ------------------------------------------------------------------------------------------------------------------------
  {
    // The benchmark of ESA's GTOP, 4.9307 km/s at its published best, after 449.386 days from Venus to Venus: two of its years, 449.402 days. On such a leg the two places all but coincide, and the orbit's direction at them is that of
    // the small step between them, which is the ephemeris's drift in two revolutions. GTOP's planets move by mean elements of date, whose equinox moves by 1.4° a century, and its best is had on them; on DE440,
    // whose axes stand still, it is not there, and the best is the 5.304 km/s that on GTOP's planets is the well-known second.
    const std::vector<Stop> stops{{earth, 0}, {venus, 6351.8e3}, {venus, 6351.8e3}, {earth, 6778.1e3}, {jupiter, 600000e3}, {saturn, 0}};
    Ends ends;
    ends.capture_periapsis = 108950e3, ends.capture_apoapsis = 108950e3 * 1.98 / 0.02;
    TourSearch how;
    how.restarts = 3, how.evaluations = 60000, how.population = 100, how.seed = 5;
    const auto dated = search_tours(Planets(of_date, BODIES[0].gm), stops, {-900 * DAY, -700 * DAY, {{100, 250}, {448, 451}, {30, 120}, {600, 1400}, {3000, 6000}}}, ends, how);
    s.check("ESA's Cassini benchmark on elements of date, as its own are: 4.9307 km/s", dated.tour.total() / 1e3 - 4.9307, 1e-4, "km/s");
    s.check("  from Venus to Venus in 449.386 days", (dated.dates[2] - dated.dates[1]) / DAY - 449.385874, 1e-3, "days");
    {
      // The proposition of the theory note, §3: on a leg back to Venus after two of its years the spacecraft leaves along the gap between the two places, the other way.
      double worst = 0;
      for (const double days : {449.36, 449.386, 449.397, 449.399}) {
        const double t = dated.dates[1];
        const auto a = planets(venus, t), b = planets(venus, t + days * DAY);
        const Vec3 gap = b.position - a.position, v = transfer(planets, venus, venus, t, t + days * DAY).v1;
        worst = std::max(worst, mechanics::norm(mechanics::cross(gap, v)) / (mechanics::norm(gap) * mechanics::norm(v)));
      }
      s.check("  a resonant leg leaves along the gap between its ends", worst, 1e-3, "rad");
    }
    how.restarts = 6, how.evaluations = 60000, how.population = 60;
    const auto f = search_tours(planets, stops, {-1000 * DAY, 0, {{30, 400}, {100, 470}, {30, 400}, {400, 2000}, {1000, 6000}}}, ends, how);
    std::string each;
    for (double b : f.bests) each += std::to_string(b / 1e3) + " ";
    s.check("  on DE440, searched for over its whole box: 5.304 km/s", f.tour.total() / 1e3 - 5.3039, 1e-3, "km/s");
    s.require("  its flybys clear the planets", f.tour.shortfall < 1e-3, each);
  }

  // ---- a manoeuvre in each leg ----------------------------------------------------------------------------------------------------------------
  {
    // The arrival at Saturn for which Jupiter's flyby costs nothing; then the same tour stated with manoeuvres has none.
    const double t0 = et(1977, 9, 5, 12), t1 = et(1979, 3, 5, 12);
    const auto first = transfer(planets, earth, jupiter, t0, t1);
    auto excess = [&](double days) { return mechanics::norm(transfer(planets, jupiter, saturn, t1, t1 + days * DAY).leaving) - mechanics::norm(first.reaching); };
    const double T = calx::solvers::brent(excess, 400, 1200, 1e-9).x;
    const auto second = transfer(planets, jupiter, saturn, t1, t1 + T * DAY);
    const auto f = mechanics::powered_flyby(first.reaching, second.leaving, jupiter.gm, 71492e3);
    const auto d = deep_tour(planets, {earth, jupiter, saturn}, t0, first.leaving, {{(t1 - t0) / DAY, 0.4}, {T, 0.3}}, {{f.periapsis, plane_of_turn(first.reaching, second.leaving)}});
    s.check("a ballistic tour has no manoeuvre in its legs", d.manoeuvres[0] + d.manoeuvres[1], 1e-2, "m/s");
    s.check("  and arrives as it does", mechanics::norm(d.reaching - second.reaching), 1e-2, "m/s");
    s.require("  Voyager 1's way, " + std::to_string(T) + " days to Saturn (it took 618)", std::fabs(T - 618) < 12);
    auto off = deep_tour(planets, {earth, jupiter, saturn}, t0, first.leaving, {{(t1 - t0) / DAY, 0.4}, {T, 0.3}}, {{1.2 * f.periapsis, plane_of_turn(first.reaching, second.leaving)}});
    s.require("  flown past farther out, it must be mended on the way", off.manoeuvres[1] > 100, std::to_string(off.manoeuvres[1]) + " m/s");
  }
  return s.done();
}
