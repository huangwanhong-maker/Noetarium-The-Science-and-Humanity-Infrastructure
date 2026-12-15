// What a search misses, measured: planets put into the star's own light, and looked for.
//
// A search that finds nothing has said something only if it would have found what is asked about. Whether it
// would depends on the star's flicker, the gaps, the flags, the flattening and the threshold together, so it is
// not computed but tried, as the mission tried it (Christiansen et al. 2016, ApJ 828, 99): the measured flux is
// multiplied by the light of a star with a planet of known size, period and orbit before it, and the curve goes
// through everything a real one does, from the flags and the running median on.
//
// A planet counts as found when a dip reaches the threshold, its period right so nearly that over the whole
// record it drifts by less than half a duration, and its epoch by less than half a duration; and as kept when,
// besides, the tests of vetting.hpp pass it as a candidate.
//
// To try thousands, the search is made only near the planet's period, at ±20 steps of the grid the blind search
// walks. The blind search keeps the strongest dip of all and works down, setting each aside, while one reaches the
// threshold; so a planet whose dip reaches it near its own period is reached in its turn, unless a stronger
// signal's mask hides it or the list is full. The checks and the experiment hold the two together on a sample
// searched blind.
//
// Impact parameters are uniform in [0, 1): orbits of any orientation, given that the planet's middle crosses the
// disc. So the answer is about planets that transit; how many do is the geometry's (transit_probability).

#pragma once

#include <astronomy/transits/light.hpp>
#include <astronomy/transits/vetting.hpp>

#include <tyche/probability/proportions.hpp>

#include <calx/scheduler/parallel_for.hpp>

#include <cstdint>
#include <vector>

namespace astronomy::transits {

// The curve with a planet before its star.
template <class Limb>
LightCurve inject(LightCurve c, const Transit& p, const Limb& limb) {
  require(p);
  const double reach = 0.5 * duration(p) + c.exposure;
  for (std::size_t i = 0; i < c.size(); i++)
    if (std::fabs(BoxSeries::offset(c.time[i], p.period, p.epoch)) < reach) c.flux[i] *= flux(p, c.time[i], limb, c.exposure);
  return c;
}

struct Injected {
  Transit planet;
  double radius = 0;        // Earth radii
  bool found = false, kept = false;
  double strength = 0;      // S* of the strongest dip near its period
  std::size_t events = 0;
  std::string reason;       // why not kept
};

// Whether a dip is the planet's.
inline bool matches(const Box& b, const Transit& p, double span) {
  const double half = 0.5 * std::max(duration(p), b.duration);
  return std::fabs(b.period - p.period) / p.period * span < half && std::fabs(BoxSeries::offset(b.epoch, p.period, p.epoch)) < half + std::fabs(b.period - p.period);
}

// One planet, looked for near its own period in a curve searched before: the signals found there are kept out.
template <class Limb>
Injected look_for(const LightCurve& c, const Search& before, const Transit& p, const Limb& limb) {
  namespace ts = tyche::time_series;
  const SearchOptions& o = before.options;
  Injected r;
  r.planet = p;
  r.radius = p.ratio * before.star.radius / EARTH_RADIUS;
  const LightCurve with = inject(c, p, limb);
  Search s = before;
  s.light = flatten(with, o.flattening, before.masks());
  BoxSeries left = s.light.without(before.masks());
  const auto here = std::lower_bound(before.grid.begin(), before.grid.end(), p.period, [](const ts::BoxTrial& q, double period) { return q.period < period; }) - before.grid.begin();
  const auto first = std::max<std::ptrdiff_t>(0, here - 20), last = std::min<std::ptrdiff_t>(std::ssize(before.grid), here + 20);
  if (first >= last) throw std::invalid_argument("astronomy::transits::look_for: the planet's period is outside those searched");
  const Dip dip = strongest_dip(left, ts::box_search(left, std::span(before.grid).subspan(static_cast<std::size_t>(first), static_cast<std::size_t>(last - first)), {}));
  r.strength = dip.strength;
  if (!(dip.strength >= before.threshold)) {
    r.reason = "below the threshold";
    return r;
  }
  // As the blind search does with a dip: refined, flattened again without it in the trend, refined.
  Signal signal{ts::refine_box(left, dip.box), dip.strength, 0};
  signal.half = mask_half(left, signal.box);
  s.signals.push_back(signal);
  s.light = flatten(with, o.flattening, s.masks());
  left = s.light.without(before.masks());
  signal.box = ts::refine_box(left, signal.box, 0.5);
  signal.half = mask_half(left, signal.box);
  if (!matches(signal.box, p, left.span())) {
    r.reason = "another dip near its period is stronger";
    return r;
  }
  r.found = true;
  s.signals.back() = signal;
  s.light = flatten(with, o.flattening, s.masks());
  const Vetted v = vet(s, s.signals.size() - 1);
  r.events = v.events.size();
  r.kept = v.disposition == Disposition::candidate;
  r.reason = v.reason;
  return r;
}

// A cell of the plane of periods and sizes.
struct Cell { double period_low = 0, period_high = 0, radius_low = 0, radius_high = 0; };   // days, Earth radii

struct Completeness {
  Cell cell;
  int tried = 0, found = 0, kept = 0;
  std::pair<double, double> found_interval{0, 1}, kept_interval{0, 1};   // Wilson's, 95%
};

// A planet drawn in a cell: period and radius uniform in their logarithms, impact and phase uniform.
template <class Stream>
Transit draw(const Cell& q, const Star& star, double start, Stream& z) {
  Transit p;
  p.period = q.period_low * std::pow(q.period_high / q.period_low, z.uniform());
  p.ratio = q.radius_low * std::pow(q.radius_high / q.radius_low, z.uniform()) * EARTH_RADIUS / star.radius;
  p.impact = z.uniform();
  p.axis = axis_ratio(star, p.period);
  p.epoch = start + p.period * z.uniform();
  return p;
}

// `each` planets in every cell; the answer does not depend on the number of threads.
template <class Limb>
std::vector<Completeness> completeness(const LightCurve& c, const Search& before, std::span<const Cell> cells, int each, const Limb& limb, std::uint64_t seed, std::size_t threads = 1, std::vector<Injected>* all = nullptr) {
  if (each < 1) throw std::invalid_argument("astronomy::transits::completeness: one planet a cell or more");
  std::vector<Injected> r(cells.size() * static_cast<std::size_t>(each));
  calx::scheduler::ThreadPool pool(threads);
  calx::scheduler::parallel_for(pool, r.size(), 1, [&](std::size_t begin, std::size_t end, std::size_t) {
    for (std::size_t i = begin; i < end; i++) {
      calx::random::Stream z(seed, static_cast<std::uint32_t>(i / static_cast<std::size_t>(each)), static_cast<std::uint32_t>(i % static_cast<std::size_t>(each)), 1);
      r[i] = look_for(c, before, draw(cells[i / static_cast<std::size_t>(each)], before.star, c.time.front(), z), limb);
    }
  });
  std::vector<Completeness> out;
  for (std::size_t q = 0; q < cells.size(); q++) {
    Completeness m;
    m.cell = cells[q];
    m.tried = each;
    for (int j = 0; j < each; j++) {
      const auto& x = r[q * static_cast<std::size_t>(each) + static_cast<std::size_t>(j)];
      m.found += x.found;
      m.kept += x.kept;
    }
    m.found_interval = tyche::probability::wilson_interval(m.found, each);
    m.kept_interval = tyche::probability::wilson_interval(m.kept, each);
    out.push_back(m);
  }
  if (all) *all = std::move(r);
  return out;
}

}  // namespace astronomy::transits
