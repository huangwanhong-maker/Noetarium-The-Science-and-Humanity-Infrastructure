// A star's light over time, read and made ready for a search.
//
// READING. noetarium.light-curve/1 (the data library's products/light_curves.py): lines of text, each a key, a
// space and a value, the first the form's name, ended by a line "end"; then the columns that the line "columns"
// names, one after another, little-endian, each of "count" numbers. Needed: time (days, barycentric, from the
// "epoch", a Julian date in the "scale"), flux and error. Read where there: quality (0 where nothing was
// flagged) and segment (a stretch in which one detector's level holds: a Kepler quarter).
//
// FLATTENING. What is looked for is a fall of parts in ten thousand on a star that itself varies by more, over
// days, as spots cross it, and whose measured level jumps from one quarter to the next. So:
//   1. flagged observations are left out;
//   2. the rest is cut into stretches at every change of segment and every gap longer than `gap`;
//   3. each stretch is divided by its slow course over a window V (tyche::time_series::running_trend: a median
//      first, then straight lines fitted in the window, `passes` times, without the outliers), and 1 is taken away:
//      what remains is the light relative to the star's own. Of a spot that turns in P days a part
//      ((πV/P)²/6)^passes of the swing is left: at three passes 10⁻⁴ of it at 11 days, 1% at five and a half, and
//      at three days and less it stays. What lies within `edge` windows of either end is then left out: the course
//      there is fitted from one side only, and the telescope, after a pause, is still settling (on Kepler-10 the mean
//      of three hours scatters within half a day of a pause 2.2 to 3 times as much as white noise would, and 1.3
//      elsewhere; wotan's edge_cutoff is the same remedy: Hippke et al. 2019, AJ 158, 143);
//   4. each segment's scatter σ is measured from the median of |x| (1.4826 times it, the standard deviation of a
//      Gaussian with that median), and 1/σ² is the weight of all its observations: a quarter in which the star fell
//      on a worse detector counts for less;
//   5. observations above `clip`·σ are left out (flares, cosmic rays). Nothing is left out for being low: that is
//      what is looked for;
//   6. the light of a star flickers over hours, so that the mean of six hours scatters by more than that of twelve
//      independent half-hours would: by how much, F(D), is measured at durations from an exposure and a half to
//      a third of the window (tyche::time_series::measure_noise), and is in every error from here on.
// A transit of duration D pulls the course down after it, and loses about D/V of its depth, unless it is deep enough
// for its points to be left out as outliers; so V is three of the longest durations looked for or more, and transits
// already found (`masks`) take no part in the course nor in the scatter. What is lost all the same is measured by
// putting transits in (injection.hpp).
//
// The errors the mission gives are not used as weights: they are the errors of counting and of the correction of
// trends, and leave out the star's own flicker, which for a bright star is most of the scatter.

#pragma once

#include <astronomy/transits/geometry.hpp>

#include <tyche/time_series/box_search.hpp>
#include <tyche/time_series/running.hpp>

#include <algorithm>
#include <bit>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <optional>
#include <span>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace astronomy::transits {

using tyche::time_series::Box;
using tyche::time_series::BoxSeries;

struct LightCurve {
  std::map<std::string, std::string> about;   // every key of the header
  double exposure = 0;                        // days
  std::vector<double> time, flux, error;
  std::vector<std::uint32_t> quality;
  std::vector<std::uint16_t> segment;

  std::size_t size() const { return time.size(); }
  std::optional<double> number(const std::string& key) const {
    const auto i = about.find(key);
    if (i == about.end()) return std::nullopt;
    double v = 0;
    const auto [end, error_code] = std::from_chars(i->second.data(), i->second.data() + i->second.size(), v);
    if (error_code != std::errc{} || end != i->second.data() + i->second.size()) throw std::invalid_argument("astronomy::transits::LightCurve: " + key + " is not a number: " + i->second);
    return v;
  }
  // The star by its header's log g and radius, or the Sun, marked presumed, where either is missing.
  Star star() const {
    const auto g = number("logg"), r = number("radius");
    return g && r ? Star::from_gravity(*g, *r) : Star{};
  }
};

inline LightCurve read_light_curve(std::string_view bytes) {
  static_assert(std::endian::native == std::endian::little, "the columns are little-endian");
  const auto refuse = [](const std::string& why) -> void { throw std::invalid_argument("astronomy::transits::read_light_curve: " + why); };
  LightCurve c;
  std::size_t at = 0;
  bool first = true, ended = false;
  while (at < bytes.size()) {
    const auto stop = bytes.find('\n', at);
    if (stop == std::string_view::npos) break;
    const auto line = bytes.substr(at, stop - at);
    at = stop + 1;
    if (first) {
      if (line != "noetarium.light-curve/1") refuse("not a noetarium.light-curve/1");
      first = false;
    } else if (line == "end") {
      ended = true;
      break;
    } else {
      const auto space = line.find(' ');
      if (space == std::string_view::npos || space == 0) refuse("a line of the header without a key and a value");
      c.about[std::string(line.substr(0, space))] = std::string(line.substr(space + 1));
    }
  }
  if (first) refuse("not a noetarium.light-curve/1");
  if (!ended) refuse("the header does not end");
  if (!c.about.contains("columns") || !c.number("count") || !c.number("exposure")) refuse("the header lacks columns, count or exposure");
  const double count = *c.number("count");
  if (!(count >= 1) || count != std::floor(count) || count > 1e9) refuse("a count of observations");
  const auto n = static_cast<std::size_t>(count);
  c.exposure = *c.number("exposure");
  if (!(c.exposure > 0)) refuse("a positive exposure");
  const auto take = [&]<class T>(auto& out, T) {
    if (bytes.size() - at < n * sizeof(T)) refuse("the columns are cut short");
    out.resize(n);
    for (std::size_t i = 0; i < n; i++) {
      T v;
      std::memcpy(&v, bytes.data() + at + i * sizeof(T), sizeof(T));
      out[i] = static_cast<typename std::remove_reference_t<decltype(out)>::value_type>(v);
    }
    at += n * sizeof(T);
  };
  std::istringstream columns(c.about["columns"]);
  for (std::string item; columns >> item;) {
    if (item == "time:f8") take(c.time, double{});
    else if (item == "flux:f4") take(c.flux, float{});
    else if (item == "error:f4") take(c.error, float{});
    else if (item == "quality:u4") take(c.quality, std::uint32_t{});
    else if (item == "segment:u2") take(c.segment, std::uint16_t{});
    else refuse("a column this reader does not know: " + item);
  }
  if (at != bytes.size()) refuse("more bytes than the columns declared");
  if (c.time.empty() || c.flux.empty()) refuse("no time or no flux");
  if (c.quality.empty()) c.quality.assign(n, 0);
  if (c.segment.empty()) c.segment.assign(n, 0);
  for (std::size_t i = 0; i < n; i++)
    if (!std::isfinite(c.time[i]) || !std::isfinite(c.flux[i]) || (i > 0 && !(c.time[i] > c.time[i - 1]))) refuse("times in order and no missing values");
  return c;
}

inline LightCurve load_light_curve(const std::string& path) {
  std::ifstream in(path, std::ios::binary);
  if (!in) throw std::invalid_argument("astronomy::transits::load_light_curve: cannot read " + path);
  return read_light_curve(std::string(std::istreambuf_iterator<char>(in), {}));
}

struct Flattening {
  double window = 2.0;       // days
  int passes = 3;
  double gap = 0.5;          // days
  double edge = 0.25;        // of the window
  double clip = 5.0;         // standard deviations, upward only
  std::size_t least = 50;    // observations a stretch must hold
};

// Transits to leave out: the box's own times, within `half` days of each centre.
struct Mask {
  double period = 1, epoch = 0, half = 0;
  bool holds(double t) const { return std::fabs(BoxSeries::offset(t, period, epoch)) < half; }
};

struct Flattened {
  std::vector<double> time, value, weight;   // value: the light relative to the star's course, less 1
  std::map<std::uint16_t, double> scatter;   // σ of each segment
  double exposure = 0, window = 0;
  std::size_t flagged = 0, clipped = 0, stranded = 0;   // left out: flagged; high; at a stretch's ends, or with no median
  std::vector<std::pair<double, double>> noise;         // F(D)
  BoxSeries series() const { return BoxSeries(time, value, weight).with_noise(noise); }
  BoxSeries without(std::span<const Mask> masks) const {
    std::vector<double> t, v, w;
    for (std::size_t i = 0; i < time.size(); i++) {
      if (std::any_of(masks.begin(), masks.end(), [&](const Mask& m) { return m.holds(time[i]); })) continue;
      t.push_back(time[i]);
      v.push_back(value[i]);
      w.push_back(weight[i]);
    }
    return BoxSeries(t, v, w).with_noise(noise);
  }
};

inline Flattened flatten(const LightCurve& c, const Flattening& o = {}, std::span<const Mask> masks = {}) {
  if (!(o.window > 0) || !(o.gap > 0) || !(o.clip > 0) || !(o.edge >= 0) || !(o.edge <= 0.5) || o.passes < 1) throw std::invalid_argument("astronomy::transits::flatten: a positive window, gap and clip, one pass or more, and an edge of 0 to half the window");
  Flattened f;
  f.exposure = c.exposure;
  f.window = o.window;
  const double edge = o.edge * o.window;
  std::vector<double> t, y, value;
  std::vector<std::uint16_t> segment, kept_segment;
  std::vector<unsigned char> used, kept_used;
  for (std::size_t i = 0; i < c.size(); i++) {
    if (c.quality[i] != 0) { f.flagged++; continue; }
    t.push_back(c.time[i]);
    y.push_back(c.flux[i]);
    segment.push_back(c.segment[i]);
    used.push_back(std::none_of(masks.begin(), masks.end(), [&](const Mask& m) { return m.holds(c.time[i]); }));
  }
  for (std::size_t a = 0; a < t.size();) {
    std::size_t b = a + 1;
    while (b < t.size() && segment[b] == segment[a] && t[b] - t[b - 1] <= o.gap) b++;
    if (b - a < o.least) {
      f.stranded += b - a;
    } else {
      tyche::time_series::TrendOptions how;
      how.window = o.window;
      how.passes = o.passes;
      how.narrowest = std::max(edge, 1e-6);
      const auto course = tyche::time_series::running_trend(std::span(t).subspan(a, b - a), std::span(y).subspan(a, b - a), how, std::span<const unsigned char>(used).subspan(a, b - a));
      for (std::size_t i = a; i < b; i++) {
        if (!(course[i - a] > 0) || t[i] - t[a] < edge || t[b - 1] - t[i] < edge) { f.stranded++; continue; }
        f.time.push_back(t[i]);
        value.push_back(y[i] / course[i - a] - 1);
        kept_segment.push_back(segment[i]);
        kept_used.push_back(used[i]);
      }
    }
    a = b;
  }
  std::map<std::uint16_t, std::vector<double>> sizes;
  for (std::size_t i = 0; i < value.size(); i++) if (kept_used[i]) sizes[kept_segment[i]].push_back(std::fabs(value[i]));
  for (auto& [s, v] : sizes) {
    std::nth_element(v.begin(), v.begin() + static_cast<std::ptrdiff_t>(v.size() / 2), v.end());
    f.scatter[s] = 1.4826 * v[v.size() / 2];
  }
  std::vector<double> time;
  time.swap(f.time);
  for (std::size_t i = 0; i < value.size(); i++) {
    const auto s = f.scatter.find(kept_segment[i]);
    if (s == f.scatter.end() || !(s->second > 0)) { f.stranded++; continue; }
    if (value[i] > o.clip * s->second) { f.clipped++; continue; }
    f.time.push_back(time[i]);
    f.value.push_back(value[i]);
    f.weight.push_back(1 / (s->second * s->second));
  }
  if (f.time.size() < 3) throw std::invalid_argument("astronomy::transits::flatten: nothing left to search");
  std::vector<double> durations;
  for (double d = 1.5 * c.exposure; d < o.window / 3; d *= 1.25) durations.push_back(d);
  f.noise = tyche::time_series::measure_noise(f.without(masks), durations);
  return f;
}

}  // namespace astronomy::transits
