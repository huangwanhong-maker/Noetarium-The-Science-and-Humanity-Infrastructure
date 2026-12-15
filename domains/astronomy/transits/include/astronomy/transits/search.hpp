// Planets looked for in a light curve without being told where: the strongest periodic dip is found, set aside,
// and the rest searched again, until what is left is what noise gives.
//
// THE DURATIONS TRIED. At each period the star's density fixes the longest a small planet's transit lasts on a
// circular orbit (geometry.hpp, central_duration, D₀). Boxes from `shortest` D₀, crossings near the edge of the
// disc, to `longest` D₀ are tried: a catalogue's radius is uncertain by tens of per cent, and the duration
// goes as ρ★^{−1/3}. Never shorter than an exposure and a half, nor longer than three tenths of the period.
//
// THE STRENGTH OF A DIP. Its depth over its error, S (box_search.hpp), is what least squares makes the largest,
// and is not what tells a planet. A light curve holds accidents, a pixel struck, the telescope settling after a
// pause, each a single fall many errors deep; a train of boxes that passes through one of them and through nothing
// else has a large S at thousands of periods. But its events do not agree. So the depth of each event is measured
// (box_events), and if the depths scatter q times as much as their errors say (Birge's ratio), the strength is
//   S* = S/q.
// For one accident of a errors among n events that are otherwise nothing, S = a/√n and q = a/√n: S* = 1, however
// large a. Events that agree have q = 1 and lose nothing. Among hundreds of events a few accidents would still pass,
// each adding its whole depth and hardly any scatter; and one that falls on a real planet's transit would spoil it.
// So what stands more than four errors above the median event is first drawn down to that, and S and q are taken of
// what is left: an accident counts for four errors at most. (Events that stand below it are left as they are: a
// train that meets a planet every second time is to be told from the planet's own.) And to each event's error is
// added, in quadrature, what the sampling does to a depth: an exposure at the edge of a box may hold the dip or half
// miss it, so a depth taken from n exposures is uncertain by a half of 1/n of itself. It is nothing for a shallow
// dip; without it the deepest eclipses, measured to a part in three thousand, would disagree with themselves. With
// fewer than three events S* is 0; it is never more than S.
//
// THE ORDER OF WORK. Flatten; search (tyche's box_search); among all dips take the one of largest S*, which is
// found by going down from the largest S until S itself is no more than the largest S* met, since S* ≤ S; refine it;
// flatten again with its transits kept out of the trend, and refine once more, so that its depth is no longer what
// the trend left of it; widen its mask while the light beside it is still low; set it aside; and again, while the
// largest S* reaches `floor`, at most `most` times, and while a third of the light is left: a star that swings at
// every phase is set aside piece by piece until nothing is.
//
// HOW STRONG A DIP NOISE MAKES. The largest S* of a search among some 10⁵ periods and all their phases grows with
// the trials and with the correlation of the noise. Three thresholds are held together. `floor` is the Kepler
// mission's 7.1, set so that white noise would pass it once among 10⁵ stars searched for four years (Jenkins 2002,
// ApJ 575, 493; Jenkins, Caldwell and Borucki 2002, ApJ 564, 495). And the star's own: what is left when every
// signal has been set aside is cut into blocks longer than any transit tried, the blocks put in a random order, and
// the whole search repeated, `nulls` times, S* and all; what such a shuffled star reaches with probability `alpha` is
// the second. The shuffling destroys what the star and the telescope do over longer than a block; turned upside down
// instead, what is left keeps all of that, and holds no planets, since nothing that crosses a star makes it brighter:
// the strongest periodic rise is the third. A signal counts when it passes all three, by its strength as the search
// first met it: measured again on a trend that leaves it out, any dip deepens, an accident too, and the nulls were
// given no such help.
//
// Circular orbits and strict periods: a planet pulled about by another, whose transits come early and late by
// more than half their duration, is found weakened or not at all.

#pragma once

#include <astronomy/transits/light_curve.hpp>

#include <calx/random/stream.hpp>
#include <calx/scheduler/parallel_for.hpp>

#include <cstdint>
#include <vector>

namespace astronomy::transits {

struct SearchOptions {
  double first = 0.5, last = 200;            // periods, days
  double shortest = 0.35, longest = 1.6;     // durations, in D₀(P)
  double drift = 1.0 / 3;                    // of the period grid (tyche's box_periods)
  double floor = 7.1;
  double alpha = 0.01;
  int nulls = 10;                            // 0: no null and no rise, the floor alone
  int most = 8;
  std::size_t threads = 1;
  std::uint64_t seed = 1;
  Flattening flattening;                     // its window is widened to three of the longest durations tried
};

inline tyche::time_series::BoxTrial trial(const Star& star, double period, double exposure, const SearchOptions& o) {
  const double d = central_duration(star, period);
  const double top = 0.3 * period, low = std::min(top, std::max(1.5 * exposure, o.shortest * d));
  return {period, low, std::max(low, std::min(top, o.longest * d))};
}

inline std::vector<tyche::time_series::BoxTrial> trials(const Star& star, double span, double exposure, const SearchOptions& o) {
  std::vector<tyche::time_series::BoxTrial> out;
  for (double p : tyche::time_series::box_periods(o.first, o.last, span, [&](double q) { return std::max(1.5 * exposure, central_duration(star, q)); }, o.drift)) out.push_back(trial(star, p, exposure, o));
  return out;
}

// S*: a dip's S over the scatter of its events, what stands more than four errors above the median event drawn down.
inline double strength(const BoxSeries& s, const Box& b) {
  namespace ts = tyche::time_series;
  if (!(b.depth > 0)) return 0;
  const auto events = ts::box_events(s, b, 0, 1);
  if (events.size() < 3) return 0;
  std::vector<double> depth;
  for (const auto& e : events) depth.push_back(e.depth);
  const std::size_t half = (depth.size() - 1) / 2;
  std::nth_element(depth.begin(), depth.begin() + static_cast<std::ptrdiff_t>(half), depth.end());
  const double middle = depth[half];
  std::vector<double> error;
  double w = 0, sum = 0;
  for (std::size_t i = 0; i < events.size(); i++) {
    const auto& e = events[i];
    error.push_back(std::hypot(e.error, 0.5 * std::max(0.0, middle) / static_cast<double>(e.inside)));
    depth[i] = std::min(e.depth, middle + 4 * error[i]);
    w += 1 / (e.error * e.error);
    sum += depth[i] / (e.error * e.error);
  }
  const double mean = sum / w;
  double chi2 = 0;
  for (std::size_t i = 0; i < events.size(); i++) chi2 += (depth[i] - mean) * (depth[i] - mean) / (error[i] * error[i]);
  const double q = std::max(1.0, std::sqrt(chi2 / static_cast<double>(events.size() - 1)));
  return std::max(0.0, b.snr * mean / b.depth / q);
}

struct Dip { Box box; double strength = 0; };

// The dip of largest S* among those a search gave, one for each period.
inline Dip strongest_dip(const BoxSeries& s, std::span<const Box> boxes, std::size_t threads = 1) {
  std::vector<std::size_t> order(boxes.size());
  for (std::size_t i = 0; i < order.size(); i++) order[i] = i;
  std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return boxes[a].snr > boxes[b].snr; });
  Dip best;
  if (!order.empty()) best.box = boxes[order.front()];
  calx::scheduler::ThreadPool pool(threads);
  const std::size_t batch = 16 * pool.size();
  std::vector<double> v(batch);
  for (std::size_t at = 0; at < order.size() && boxes[order[at]].snr > best.strength; at += batch) {
    const std::size_t n = std::min(batch, order.size() - at);
    calx::scheduler::parallel_for(pool, n, 1, [&](std::size_t begin, std::size_t end, std::size_t) {
      for (std::size_t i = begin; i < end; i++) v[i] = strength(s, boxes[order[at + i]]);
    });
    for (std::size_t i = 0; i < n; i++) if (v[i] > best.strength) best = {boxes[order[at + i]], v[i]};
  }
  return best;
}

struct Signal {
  Box box;              // measured with every signal's own transits kept out of the trend
  double strength = 0;  // S* as the search met it
  double half = 0;      // half the width set aside, days
  Mask mask() const { return {box.period, box.epoch, half}; }
};

struct Search {
  Star star;
  SearchOptions options;
  std::vector<Signal> signals;                 // in the order found
  Dip next;                                    // the strongest left when the search stopped
  std::optional<tyche::time_series::MaximumLaw> null;
  double risen = 0;                            // the strongest periodic rise (0 when no nulls are asked for)
  double threshold = 0;                        // the largest of the floor, the null's level and the rise
  std::vector<tyche::time_series::BoxTrial> grid;   // the periods tried, rising, with their durations
  std::size_t observations = 0;
  bool exhausted = false;                      // the signals cover two thirds of the light: no null is asked for
  Flattened light;                             // flattened with every signal's transits kept out of the trend
  std::vector<Mask> masks(std::size_t except = static_cast<std::size_t>(-1)) const {
    std::vector<Mask> m;
    for (std::size_t i = 0; i < signals.size(); i++) if (i != except) m.push_back(signals[i].mask());
    return m;
  }
};

// Half the width to set aside: from one duration outward, while the light in the next quarter of a duration on
// both sides together is low by more than three of its errors, to three durations at most (a quarter of the
// period where that is less).
inline double mask_half(const BoxSeries& s, const Box& b) {
  const double step = 0.25 * b.duration, most = std::min(3 * b.duration, 0.25 * b.period);
  double half = std::min(b.duration, most);
  while (half + step <= most) {
    double r = 0, q = 0;
    for (std::size_t i = 0; i < s.size(); i++) {
      const double d = std::fabs(BoxSeries::offset(s.times()[i], b.period, b.epoch));
      if (d >= half && d < half + step) { r += s.weights()[i]; q += s.weights()[i] * (s.value(i) - b.level); }
    }
    if (!(r > 0) || q / std::sqrt(r) > -3) break;
    half += step;
  }
  return half;
}

inline Search search(const LightCurve& c, const Star& star, SearchOptions o = {}) {
  if (!(o.first > 0) || !(o.last > o.first) || !(o.shortest > 0) || !(o.longest >= o.shortest) || !(o.floor > 0) || o.most < 1 || o.nulls < 0 || (o.nulls > 0 && o.nulls < 3))
    throw std::invalid_argument("astronomy::transits::search: 0 < first < last, 0 < shortest ≤ longest, a positive floor, one signal or more, and no nulls or three and more");
  namespace ts = tyche::time_series;
  Search r;
  r.star = star;
  const double span = c.time.back() - c.time.front();
  r.grid = trials(star, span, c.exposure, o);
  const auto& grid = r.grid;
  double longest = 0;
  for (const auto& q : grid) longest = std::max(longest, q.longest);
  o.flattening.window = std::max(o.flattening.window, 3 * longest);
  r.options = o;
  r.light = flatten(c, o.flattening);
  r.observations = r.light.time.size();
  for (;;) {
    const BoxSeries left = r.light.without(r.masks());
    r.next = strongest_dip(left, ts::box_search(left, grid, {}, o.threads), o.threads);
    if (!(r.next.strength >= o.floor) || static_cast<int>(r.signals.size()) == o.most) break;
    const Box first = ts::refine_box(left, r.next.box, 1.0, o.threads);
    Signal s{first, r.next.strength, mask_half(left, first)};
    // Again on a trend that the signal's own transits do not pull.
    auto masks = r.masks();
    masks.push_back(s.mask());
    Flattened light = flatten(c, o.flattening, masks);
    masks.pop_back();
    const BoxSeries again = light.without(masks);
    s.box = ts::refine_box(again, s.box, 0.5, o.threads);
    s.half = mask_half(again, s.box);
    masks.push_back(s.mask());
    const auto kept = std::count_if(r.light.time.begin(), r.light.time.end(), [&](double t) { return std::none_of(masks.begin(), masks.end(), [&](const Mask& m) { return m.holds(t); }); });
    r.signals.push_back(s);
    if (3 * static_cast<std::size_t>(kept) < r.observations) {
      r.exhausted = true;
      break;
    }
    r.light = flatten(c, o.flattening, r.masks());
  }
  r.threshold = o.floor;
  if (o.nulls > 0 && !r.exhausted) {
    const BoxSeries left = r.light.without(r.masks());
    const auto block = static_cast<std::size_t>(std::ceil(std::max(1.0, 2 * longest) / c.exposure));
    std::vector<double> maxima;
    for (int i = 0; i < o.nulls; i++) {
      calx::random::Stream z(o.seed, static_cast<std::uint32_t>(i), 0, 0);
      const BoxSeries shuffled = left.permuted(block, z);
      maxima.push_back(strongest_dip(shuffled, ts::box_search(shuffled, grid, {}, o.threads), o.threads).strength);
    }
    r.null = ts::maximum_law(maxima);
    const BoxSeries inverted = left.reflected();
    r.risen = strongest_dip(inverted, ts::box_search(inverted, grid, {}, o.threads), o.threads).strength;
    r.threshold = std::max({o.floor, r.null->level(o.alpha), r.risen});
  }
  return r;
}

}  // namespace astronomy::transits
