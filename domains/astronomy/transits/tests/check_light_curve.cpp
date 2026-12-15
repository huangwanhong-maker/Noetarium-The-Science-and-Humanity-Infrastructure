// Checks of the reading and the flattening of a light curve.
//
// - A file written byte by byte is read back; every way of damaging it that is named is refused.
// - A star with little noise: spots and jumps between quarters are gone to within what a running median leaves of a
//   curve, and a transit kept out of the trend keeps its depth to a part in a hundred.
// - The scatter and F(D) of a star whose flicker is known, against the closed form of its autoregression.
// - What is left out: flags, flares, the ends of stretches; and nothing for being low.

#include "star.hpp"

#include <calx/verification/check.hpp>

#include <cstring>
#include <string>

namespace ts = tyche::time_series;

template <class T>
static void put(std::string& s, T v) { s.append(reinterpret_cast<const char*>(&v), sizeof v); }

template <class F>
static bool refuses(F&& f) {
  try { f(); } catch (const std::invalid_argument&) { return true; }
  return false;
}

int main() {
  calx::verification::Suite s;

  // ---- reading ----
  const std::string head = "noetarium.light-curve/1\nname A star\nexposure 0.02\nlogg 4.438\nradius 1\ncount 3\ncolumns time:f8 flux:f4 error:f4 quality:u4 segment:u2\nend\n";
  std::string body;
  for (double v : {1.0, 1.02, 1.04}) put(body, v);
  for (float v : {100.0f, 101.0f, 99.0f}) put(body, v);
  for (float v : {1.0f, 1.0f, 1.0f}) put(body, v);
  for (std::uint32_t v : {0u, 128u, 0u}) put(body, v);
  for (std::uint16_t v : {3, 3, 4}) put(body, static_cast<std::uint16_t>(v));
  const auto c = check::at::read_light_curve(head + body);
  s.require("a file is read back", c.size() == 3 && c.time[2] == 1.04 && c.flux[1] == 101 && c.quality[1] == 128 && c.segment[2] == 4 && c.exposure == 0.02 && c.about.at("name") == "A star");
  s.check("the star by its header: the Sun's mass", c.star().gm / check::at::SUN_GM - 1, 1e-3);
  s.require("and not presumed", !c.star().presumed);
  const auto changed = [&](const std::string& a, const std::string& b) {
    std::string t = head;
    t.replace(t.find(a), a.size(), b);
    return t + body;
  };
  s.require("a damaged file is refused: cut short, too long, no end, another form, no count, an unknown column, a number that is none",
            refuses([&] { check::at::read_light_curve(head + body.substr(0, body.size() - 1)); }) && refuses([&] { check::at::read_light_curve(head + body + "x"); }) &&
                refuses([&] { check::at::read_light_curve(changed("\nend\n", "\n")); }) && refuses([&] { check::at::read_light_curve(changed("light-curve/1", "light-curve/2")); }) &&
                refuses([&] { check::at::read_light_curve(changed("count 3", "counts 3")); }) && refuses([&] { check::at::read_light_curve(changed("segment:u2", "sector:u2")); }) &&
                refuses([&] { check::at::read_light_curve(changed("count 3", "count three")); }));
  std::string backward = body;
  const double late = 0.5;
  std::memcpy(backward.data() + 8, &late, 8);
  s.require("times out of order are refused", refuses([&] { check::at::read_light_curve(head + backward); }));
  s.require("without log g the star is the Sun, presumed", check::at::read_light_curve(changed("logg 4.438\n", "")).star().presumed);

  // ---- flattening, no noise ----
  const check::at::Star sun;
  const check::at::Transit planet{7.3, 133.1, 0.03, 0.2, check::at::axis_ratio(sun, 7.3)};
  const auto light = [&](double t) { return check::at::flux(planet, t, check::at::SUNLIKE, 0.0204336); };
  const check::Making still{.days = 360, .white = 2e-5, .red = 0, .spots = 2e-3, .wander = 0, .seed = 1};
  const check::at::Mask mask{planet.period, planet.epoch, 0.6 * check::at::duration(planet) + 0.02};
  const auto quiet = check::at::flatten(check::star(still), {});
  double worst = 0;
  for (double v : quiet.value) worst = std::max(worst, std::fabs(v));
  // One pass is off by g''V²/24, 2e-3 (2π/11.3)² (1 + 4 · 0.4) · 4/24 = 2.7e-4 at most; three leave a hundredth of the
  // faster wave and less of the other. The noise adds four and a half of its errors at most.
  check::at::Flattening once;
  once.passes = 1;
  double single = 0;
  for (double v : check::at::flatten(check::star(still), once).value) single = std::max(single, std::fabs(v));
  s.check("spots of 0.2% and jumps of 3%: one pass leaves no more than its own error", single, 3.7e-4);
  s.check("three leave little but the noise", worst, 1.5e-4);
  s.require("every quarter has its scatter", quiet.scatter.size() == 4);
  const auto curve = check::star(still, light);
  const auto pulled = check::at::flatten(curve, {}), kept = check::at::flatten(curve, {}, std::span(&mask, 1));
  const auto depth = [&](const check::at::Flattened& f) {
    double sum = 0;
    int n = 0;
    for (std::size_t i = 0; i < f.time.size(); i++)
      if (std::fabs(ts::BoxSeries::offset(f.time[i], planet.period, planet.epoch)) < 0.02) { sum -= f.value[i]; n++; }
    return sum / n;
  };
  const double truth = 1 - light(planet.epoch);
  s.check("a transit kept out of the trend keeps its depth", depth(kept) / truth - 1, 0.01);
  s.require("without that it loses some of it", depth(pulled) < depth(kept), std::to_string(1 - depth(pulled) / truth));

  // ---- noise ----
  const check::Making noisy{.days = 360, .white = 60e-6, .red = 30e-6, .spots = 0, .wander = 0, .seed = 2};
  auto star = check::star(noisy);
  star.flux[5000] *= 1.02;      // a flare
  star.flux[6000] *= 0.98;      // a drop
  const auto f = check::at::flatten(star, {});
  double off = 0;
  for (const auto& [q, sigma] : f.scatter) off = std::max(off, std::fabs(sigma / std::hypot(60e-6, 30e-6) - 1));
  s.check("the scatter of each quarter is the noise put in", off, 0.05);
  off = 0;
  const double keep = std::exp(-star.exposure / 0.125), share = 900.0 / 4500;
  for (const auto& [d, factor] : f.noise) {
    if (d > 0.3) continue;       // beyond, the running median itself takes the slowest of the flicker away
    const int m = std::max(1, static_cast<int>(std::lround(d / star.exposure)));
    double sum = 1, power = 1;
    for (int k = 1; k < m; k++) { power *= keep; sum += 2 * share * (1 - static_cast<double>(k) / m) * power; }
    off = std::max(off, std::fabs(factor / std::sqrt(sum) - 1));
  }
  s.check("F(D) up to seven hours is the autoregression's", off, 0.12);
  const auto has = [&](double t) { return std::any_of(f.time.begin(), f.time.end(), [&](double u) { return std::fabs(u - t) < 1e-9; }); };
  s.require("a flare is left out and a drop is not", f.clipped >= 1 && !has(star.time[5000]) && has(star.time[6000]), std::to_string(f.clipped));
  std::size_t flags = 0;
  for (auto q : star.quality) flags += q != 0;
  s.require("what is flagged is left out, and nothing is lost uncounted", f.flagged == flags && f.time.size() + f.flagged + f.clipped + f.stranded == star.size());
  double nearest = 1e9;
  for (double t : f.time) nearest = std::min(nearest, t - star.time.front());
  s.require("a quarter of a window at the ends of stretches is left out", nearest >= 0.5 && nearest < 0.55);
  s.require("senseless options are refused, and a curve with nothing left", refuses([&] { check::at::flatten(star, {.window = 0}); }) && refuses([&] { check::at::flatten(star, {.least = 1000000}); }));
  return s.done();
}
