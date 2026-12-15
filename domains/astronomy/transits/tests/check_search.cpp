// Checks of the blind search and of what a signal must pass, on artificial stars whose truth is known.
//
// - S*: one accident among many events is worth no more than noise, however deep; equal events lose nothing; a
//   planet with an accident on one of its transits keeps the strength of the others.
// - strongest_dip against the largest strength of all the boxes, taken one by one.
// - A star with two planets: both found, their periods, epochs and depths, and nothing else; the same answer on any
//   number of threads.
// - A star with none: nothing found; the null's level against the largest strength of fresh noise.
// - A star struck by accidents: nothing found, where the largest S alone would have been taken for a planet's.
// - What is not a planet is refused, each for its own reason: a pair of stars with two unequal eclipses; a pair read at
//   half its period; a pulsator; an eclipse too deep. A hot planet's small occultation is allowed. Where a test that
//   tells a dip from a swing cannot be asked, the signal is undecided. A swing that the search took apart is refused piece by
//   piece, and a planet before the same star is not.
// - Kepler-10, where its light curve is in the cache: its two transiting planets, about their periods.

#include "star.hpp"

#include <calx/verification/check.hpp>

#include <filesystem>
#include <cstdio>
#include <string>

namespace ts = tyche::time_series;
namespace at = astronomy::transits;

static double failed(const at::Vetted& v, const char* name) { return v.test(name) && v.test(name)->outcome == at::Outcome::fail; }

int main() {
  calx::verification::Suite s;
  const at::Star sun;

  // ---- strength ----
  {
    std::vector<double> t, y;
    calx::random::Stream z(5, 0, 0, 0);
    for (int i = 0; i < 20000; i++) {
      t.push_back(0.02 * (i + 0.3 * z.uniform()));
      y.push_back(1e-6 * z.normal());
    }
    auto one = y, all = y;
    for (std::size_t i = 0; i < t.size(); i++) {
      if (std::fabs(t[i] - 101.0) < 0.1) one[i] -= 30;
      if (std::fabs(ts::BoxSeries::offset(t[i], 10, 1)) < 0.1) all[i] -= 3;
    }
    const ts::BoxSeries accident(t, one, 1.0), train(t, all, 1.0);
    const auto a = ts::box_at(accident, 10, 1, 0.2), b = ts::box_at(train, 10, 1, 0.2);
    s.check("one accident among forty events is worth no more than noise", at::strength(accident, a), 2.5);
    s.require("though its S would pass for a planet's", a.snr > 10, std::to_string(a.snr));
    s.check("events that agree keep all of S", at::strength(train, b) / b.snr - 1, 1e-6);
    std::vector<double> both = all;
    for (std::size_t i = 0; i < t.size(); i++) if (std::fabs(t[i] - 101.0) < 0.1) both[i] -= 30;
    const ts::BoxSeries mixed(t, both, 1.0);
    s.check("a planet with an accident on one transit keeps the strength of the others", at::strength(mixed, ts::box_at(mixed, 10, 1, 0.2)) / b.snr - 1, 0.03);
  }

  // ---- a star with two planets ----
  const at::Transit inner{3.7, 132.9, 0.016, 0.3, at::axis_ratio(sun, 3.7)}, outer{21.3, 140.2, 0.028, 0.5, at::axis_ratio(sun, 21.3)};
  const auto planets = [&](double t) { return at::flux(inner, t, at::SUNLIKE, 0.0204336) * at::flux(outer, t, at::SUNLIKE, 0.0204336); };
  at::SearchOptions o;
  o.last = 60;
  o.threads = 4;
  o.nulls = 4;
  const auto curve = check::star({}, planets);
  const auto found = at::search(curve, sun, o);
  const auto vetted = at::vet(found);
  s.require("two planets are found, and nothing else", found.signals.size() == 2, std::to_string(found.signals.size()));
  if (found.signals.size() == 2) {
    const bool swapped = found.signals[0].box.period > 10;
    const auto& a = vetted[swapped ? 1 : 0];
    const auto& b = vetted[swapped ? 0 : 1];
    const double span = curve.time.back() - curve.time.front();
    s.require("both are the ones put in", at::matches(a.signal.box, inner, span) && at::matches(b.signal.box, outer, span));
    s.check("the inner one's period, days", a.signal.box.period - 3.7, 1e-3);
    s.check("the outer one's period, days", b.signal.box.period - 21.3, 5e-3);
    s.check("the inner one's radius is right to a tenth", a.radius / (0.016 * at::SUN_RADIUS / at::EARTH_RADIUS) - 1, 0.1);
    s.check("the outer one's radius is right to a tenth", b.radius / (0.028 * at::SUN_RADIUS / at::EARTH_RADIUS) - 1, 0.1);
    s.require("both pass every test", a.disposition == at::Disposition::candidate && b.disposition == at::Disposition::candidate, a.reason + b.reason);
  }
  o.threads = 1;
  const auto alone = at::search(curve, sun, o);
  o.threads = 4;
  bool same = alone.signals.size() == found.signals.size() && alone.threshold == found.threshold && alone.next.strength == found.next.strength;
  for (std::size_t i = 0; same && i < alone.signals.size(); i++) same = alone.signals[i].box.period == found.signals[i].box.period && alone.signals[i].box.depth == found.signals[i].box.depth;
  s.require("one thread and four give the same answer to the last bit", same);

  // ---- strongest_dip ----
  {
    const auto series = found.light.without(found.masks());
    const auto grid = at::trials(sun, curve.time.back() - curve.time.front(), curve.exposure, found.options);
    const auto boxes = ts::box_search(series, std::span(grid).subspan(20000, 3000), {}, 4);
    double top = 0;
    for (const auto& b : boxes) top = std::max(top, at::strength(series, b));
    s.check("strongest_dip: the largest strength of every box", at::strongest_dip(series, boxes, 4).strength - top, 1e-12);
  }

  // ---- a star with none, and accidents ----
  check::Making m;
  m.seed = 7;
  o.nulls = 6;
  const auto empty = at::search(check::star(m), sun, o);
  s.require("an empty star gives nothing", empty.signals.empty(), std::to_string(empty.next.strength));
  double far = 0, mean = 0;
  at::SearchOptions fresh = o;
  fresh.nulls = 0;
  for (std::uint32_t i = 0; i < 6; i++) {
    m.seed = 20 + i;
    const double x = at::search(check::star(m), sun, fresh).next.strength;
    far = std::max(far, x);
    mean += x / 6;
  }
  const double expected = empty.null->location + std::numbers::egamma * empty.null->scale;
  s.check("shuffled, its largest strength is that of other empty stars, on average", mean - expected, 0.6);
  s.require("none of which reaches its 1% level", far < empty.null->level(0.01) + 0.3, std::to_string(far) + " and " + std::to_string(empty.null->level(0.01)));

  m.seed = 8;
  auto struck = check::star(m);
  calx::random::Stream z(9, 0, 0, 0);
  for (int k = 0; k < 8; k++) {
    const double when = struck.time.front() + (struck.time.back() - struck.time.front()) * z.uniform();
    for (std::size_t i = 0; i < struck.size(); i++) if (std::fabs(struck.time[i] - when) < 0.1) struck.flux[i] *= 1 - 6e-4;
  }
  const auto accidents = at::search(struck, sun, o);
  const auto series = accidents.light.series();
  const auto grid = at::trials(sun, series.span(), struck.exposure, accidents.options);
  const double naive = ts::strongest(ts::box_search(series, grid, {}, 4)).snr;
  bool none = true;
  for (const auto& v : at::vet(accidents)) none = none && v.disposition != at::Disposition::candidate;
  s.require("eight accidents give no candidate, though the largest S would pass", none && naive > 7.1, std::to_string(accidents.next.strength) + ", S " + std::to_string(naive));

  // ---- what is not a planet ----
  const auto first = [&](const std::function<double(double)>& light, std::uint32_t seed, double white = 60e-6) {
    check::Making q;
    q.seed = seed;
    q.white = white;
    at::SearchOptions p = o;
    p.nulls = 0;
    p.last = 20;
    const auto r = at::search(check::star(q, light), sun, p);
    auto v = at::vet(r);
    if (v.empty()) v.emplace_back();
    return v;
  };
  const auto eclipse = [&](double t, double period, double epoch, double depth, double ratio = 0.08) {
    const at::Transit p{period, epoch, ratio, 0.2, at::axis_ratio(sun, period)};
    return 1 - depth * (1 - at::flux(p, t, at::SUNLIKE, 0.0204336)) / (ratio * ratio);
  };
  const auto pair = first([&](double t) { return eclipse(t, 5.2, 133, 4e-3) * eclipse(t, 5.2, 133 + 2.1, 1.5e-3); }, 31);
  s.require("a pair of stars with a second eclipse is refused for it", pair[0].disposition == at::Disposition::false_positive && failed(pair[0], "secondary"), pair[0].reason);
  bool echoes = true;
  for (std::size_t i = 1; i < pair.size(); i++) echoes = echoes && pair[i].disposition == at::Disposition::false_positive;
  s.require("and nothing that follows from it is a candidate", echoes, std::to_string(pair.size() - 1) + " more");
  const auto half = first([&](double t) { return eclipse(t, 9.6, 133, 2.1e-3) * eclipse(t, 9.6, 133 + 4.8, 1.9e-3); }, 32);
  s.require("a pair read at half its period is refused by its odd and even events", std::fabs(half[0].signal.box.period - 4.8) < 0.01 && failed(half[0], "odd, even"), half[0].reason);
  const auto pulsator = first([](double t) { return 1 + 0.01 * std::sin(2 * std::numbers::pi * t / 0.9); }, 33);
  s.require("a pulsator is refused for swinging", pulsator[0].disposition == at::Disposition::false_positive && failed(pulsator[0], "noise"), pulsator[0].reason);
  // A star that swings, its spots drifting and changing, with a planet before it and without: the swing comes apart in pieces.
  for (const bool planet : {false, true}) {
    check::Making q;
    q.seed = 40;
    const at::Transit p{7.3, 133.4, 0.03, 0.2, at::axis_ratio(sun, 7.3)};
    at::SearchOptions h = o;
    h.last = 20;
    h.nulls = 3;
    const auto r = at::search(check::star(q, [&](double t) {
      const double turn = 2 * std::numbers::pi * t / 3.1 + 1.2 * std::sin(2 * std::numbers::pi * t / 170 + 40), size = 4e-3 * (1 + 0.5 * std::sin(2 * std::numbers::pi * t / 120));
      return (1 + size * std::sin(turn)) * (planet ? at::flux(p, t, at::SUNLIKE, 0.0204336) : 1.0);
    }), sun, h);
    int passed = 0, theirs = 0, alone = 0;
    std::vector<at::Vetted> before;
    for (std::size_t i = 0; i < r.signals.size(); i++) {
      const auto v = at::vet(r, i);
      if (v.disposition == at::Disposition::candidate) (planet && std::fabs(v.signal.box.period - 7.3) < 0.01 ? theirs : passed)++;
      before.push_back(at::detail::vet(r, i, before));
      before.back().swing = false;
      if (before.back().disposition == at::Disposition::candidate) alone++;
    }
    const std::string counts = std::to_string(r.signals.size()) + " pieces; " + std::to_string(alone) + " would pass if each were judged without the others";
    if (!planet) s.require("a swinging star's pieces are all refused, though some would pass alone", passed == 0 && alone > 0, counts);
    else s.require("and a planet before it passes, and nothing else", passed == 0 && theirs == 1, counts);
  }
  // A dip that fills a quarter of its period, its mask the rest of it up to a half: nothing is left to tell it from a swing.
  {
    auto wide = found;
    wide.signals = {{{0.72, 0.18, 132.1}, 20, 0.18}};
    const double period = 0.72, epoch = 132.1;
    for (std::size_t i = 0; i < wide.light.time.size(); i++) wide.light.value[i] = (std::fabs(ts::BoxSeries::offset(wide.light.time[i], period, epoch)) < 0.09 ? -2e-4 : 0.0) + 1e-5 * std::sin(1.7 * static_cast<double>(i));
    wide.signals[0].box = ts::box_at(wide.light.series(), period, epoch, 0.18);
    const auto v = at::vet(wide, 0);
    s.require("a dip with no phase left to compare it with is undecided, not a candidate", v.disposition == at::Disposition::undecided && v.test("noise")->outcome == at::Outcome::undecided, v.reason);
    auto spent = found;
    spent.exhausted = true;
    const auto w = at::vet(spent, 0);
    s.require("so is a planet on a star whose own noise was never measured", w.disposition == at::Disposition::undecided && w.test("threshold")->outcome == at::Outcome::undecided, w.reason);
  }
  const auto deep = first([&](double t) { return eclipse(t, 7.7, 133, 0.12, 0.3); }, 34);
  s.require("an eclipse of 12% is refused for its size", failed(deep[0], "size"), deep[0].reason);
  const at::Transit hot{1.4, 132.2, 0.1, 0.2, at::axis_ratio(sun, 1.4)};
  const double reflected = 0.3 * hot.ratio * hot.ratio / (hot.axis * hot.axis);
  const auto jupiter = first([&](double t) { return at::flux(hot, t, at::SUNLIKE, 0.0204336) * eclipse(t, 1.4, 132.2 + 0.7, reflected); }, 35, 20e-6);
  s.require("a hot planet that passes behind its star is not", jupiter[0].disposition == at::Disposition::candidate, "occultation of " + std::to_string(1e6 * reflected) + " ppm, seen at S " + std::to_string(jupiter[0].secondary.snr) + jupiter[0].reason);
  s.check("resonance: 3/2 is seen", at::resonance({{3.0, 0.1}, 1, 0.1}, {{4.5, 0.1}, 1, 0.1}, 300).first - 3.0, 0);
  s.require("and 1.49 is none", at::resonance({{3.0, 0.1}, 1, 0.1}, {{4.47, 0.1}, 1, 0.1}, 300).first == 0);

  // ---- a real star ----
  const std::string path = std::string(SCIENCE_DATA) + "/products/light-curves/kic-011904151.lc";
  if (!std::filesystem::exists(path)) {
    s.skip("Kepler-10: run data/products/light_curves.py 11904151");
  } else {
    const auto real = at::load_light_curve(path);
    at::SearchOptions near;
    near.threads = 4;
    near.nulls = 0;
    near.first = 0.8;
    near.last = 0.9;
    const auto b = at::search(real, real.star(), near);
    near.first = 40;
    near.last = 50;
    const auto c = at::search(real, real.star(), near);
    const bool both = !b.signals.empty() && !c.signals.empty();
    s.require("Kepler-10 has a planet between 0.8 and 0.9 days and one between 40 and 50", both);
    if (both) {
      // Esteves, De Mooij and Jayawardhana 2015 for b, Dumusque et al. 2014 for c, as the NASA Exoplanet Archive gives them.
      s.check("Kepler-10 b: 0.837491 d", b.signals[0].box.period - 0.8374907, 1e-5);
      s.check("Kepler-10 c: 45.2943 d", c.signals[0].box.period - 45.294301, 1e-3);
      s.require("both candidates", at::vet(b, 0).disposition == at::Disposition::candidate && at::vet(c, 0).disposition == at::Disposition::candidate);
    }
  }
  return s.done();
}
