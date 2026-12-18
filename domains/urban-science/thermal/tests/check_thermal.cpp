#include <urban/thermal/thermal.hpp>
#include <calx/verification/check.hpp>

#include <array>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {
using namespace urban::thermal;
using namespace std::chrono;
using calx::verification::Suite;

template <class F> bool rejects(F f) {
  try {
    f();
  } catch (const std::invalid_argument&) {
    return true;
  }
  return false;
}

// Optional external check, prepared by validate_melbourne.py.
int observations() {
  std::vector<Interval> intervals;
  std::uint64_t place;
  long long start, end;
  int day, available;
  double a, b;
  while (std::cin >> place) {
    if (!(std::cin >> start >> end >> day >> available >> a >> b)) return 2;
    intervals.push_back({place,
                         Instant{Seconds{start}},
                         Instant{Seconds{end}},
                         day ? Period::day : Period::night,
                         0,
                         {Field::air, available ? a : missing, available ? b : missing}});
  }
  if (!std::cin.eof() || intervals.empty()) return 2;
  auto report = integrate(intervals, {Field::air, 30}, minutes{30});
  std::cout << std::setprecision(17);
  for (const auto& [id, t] : report.by_place) {
    auto show = [&](int day, const WeightedHours& h) {
      std::cout << id << ' ' << day << ' ' << h.requested << ' ' << h.baseline.hours << ' ' << h.baseline.mean_c() << ' '
                << h.baseline.above_hours << ' ' << h.baseline.degree_hours << '\n';
    };
    show(1, t.day.place);
    show(0, t.night.place);
  }
  return 0;
}

void measurements(Suite& s) {
  SurfaceScreen screen{2, 1};
  auto st = landsat_temperature(44947, 200, 100, 64, screen);
  s.require("Landsat is surface temperature", st.temperature.field == Field::surface);
  s.check("USGS C2 worked DN to Celsius", st.temperature.celsius - 29.47974494, 1e-12);
  s.check("uncertainty in kelvin", st.uncertainty_k - 2, 1e-15);
  s.check("cloud distance in km", st.cloud_distance_km - 1, 1e-15);
  auto masked = [&](int t, int q, int d, int mask) {
    return std::isnan(landsat_temperature(t, q, d, mask, screen).temperature.celsius);
  };
  s.require("ST range and fill", masked(0, 100, 150, 64) && masked(292, 100, 150, 64) && !masked(293, 100, 150, 64));
  s.require("uncertainty absent or too large", masked(44947, -9999, 150, 64) && masked(44947, 201, 150, 64));
  s.require("cloud buffer", masked(44947, 10, 99, 64) && masked(44947, 10, -9999, 64));
  for (int bit : {0, 1, 2, 3, 4, 5, 9, 11, 13, 15})
    s.require("thermal QA screen", masked(44947, 20, 500, 64 | (1 << bit)));
  s.require("low confidence retained", !masked(44947, 10, 200, 64 + (1 << 8)));
  s.require("water policy", masked(44947, 20, 500, 192) &&
                                !std::isnan(landsat_temperature(44947, 20, 500, 192, {2, 1, true}).temperature.celsius));
  s.require("invalid screening", rejects([] { landsat_temperature(44947, 20, 500, 64, {1, -1}); }));

  Instant t{};
  std::vector<Sample> records = {{t, Zone::urban, 3, {Field::air, 32}, .4},
                                 {t + seconds{30}, Zone::urban, 1, {Field::air, 36}, .2},
                                 {t, Zone::urban, 6, {Field::air}, missing},
                                 {t, Zone::reference, 2, {Field::air, 29}, .3}};
  s.require("exact contemporaneity by default", rejects([&] { contrast(records); }));
  auto result = contrast(records, seconds{30});
  s.check("weighted urban reference difference", result.urban_minus_reference - 4, 1e-14);
  s.check("independent measurement errors", result.measurement_se - std::sqrt(.1825), 1e-14);
  s.check("missing support", result.urban.coverage() - .4, 1e-14);
  s.require("observed site count", result.urban.valid_count == 2 && result.reference.valid_count == 1);
  records.back().instrument_sd = missing;
  s.require("unknown uncertainty remains missing", std::isnan(contrast(records, minutes{1}).measurement_se));
  records.back().temperature.celsius = missing;
  s.require("unmeasured reference", std::isnan(contrast(records, minutes{1}).urban_minus_reference));
  records.back().temperature = st.temperature;
  s.require("surface and air never pooled", rejects([&] { contrast(records, minutes{1}); }));
  records.pop_back();
  s.require("reference support required", rejects([&] { contrast(records, minutes{1}); }));
}

void integration(Suite& s) {
  const Instant t = sys_days{year{2025} / January / 20};
  Reading base{Field::air, 30.};
  const Segment a{Field::air, 24, 39}, b{Field::air, 36, 26};
  std::vector<Interval> w = {{10, t, t + minutes{90}, Period::day, 17, a, b}};
  auto first = integrate(w, base);
  const auto& h = first.city.day.people;
  s.check("requested person time", h.requested - 25.5, 1e-13);
  s.check("exact time above base", h.baseline.above_hours - 15.3, 1e-13);
  s.check("exact integral above base", h.baseline.degree_hours - 68.85, 1e-12);
  s.check("average temperature", h.baseline.mean_c() - 31.5, 1e-13);
  s.check("design time above base", h.design.above_hours - 15.3, 1e-13);
  s.check("design integral above base", h.design.degree_hours - 45.9, 1e-12);
  s.check("crossing time", h.paired.cooler_hours - 13.26, 1e-12);
  s.check("SciPy paired cooling", h.paired.cooling_degree_hours - 86.19, 1e-11);
  s.check("SciPy paired warming", h.paired.warming_degree_hours - 73.44, 1e-11);
  s.check("SciPy avoided excess", h.paired.avoided_degree_hours - 65.79, 1e-11);
  s.check("SciPy added excess", h.paired.added_degree_hours - 42.84, 1e-11);
  s.check("paired net excess",
          h.paired.avoided_degree_hours - h.paired.added_degree_hours - h.baseline.degree_hours + h.design.degree_hours,
          1e-12);
  s.check("mean cooling", h.paired.mean_cooling_c() - .5, 1e-13);
  s.check("paired coverage", h.paired_coverage() - 1, 1e-14);
  s.require("zero support", std::isnan(first.city.night.people.paired_coverage()));
  w.push_back({11, t, t + hours{1}, Period::night, 0, {Field::air, 30, 30}, Segment{Field::air, 27, 30}});
  w.push_back({10, t + minutes{90}, t + minutes{150}, Period::night, 2, {Field::air, 39, 33}});
  w.push_back({11, t + hours{1}, t + hours{2}, Period::night, 3, {Field::air, missing, 34}, b});
  w.push_back({10, t + minutes{150}, t + minutes{450}, Period::night, 4, {Field::air, 33, 33}, b});
  auto totals = integrate(w, base);
  s.require("one observation gap", totals.long_intervals == 1 && totals.by_place.size() == 2);
  s.check("independent baseline coverage", totals.city.all.people.baseline.hours - 27.5, 1e-14);
  s.check("independent design coverage", totals.city.all.people.design.hours - 28.5, 1e-14);
  s.check("paired common support only", totals.city.all.people.paired.hours - 25.5, 1e-14);
  s.check("pair availability with missing data", totals.city.all.people.paired_coverage() - 25.5 / 50.5, 1e-14);
  s.check("day and night closure",
          totals.city.all.people.baseline.degree_hours - totals.city.day.people.baseline.degree_hours -
              totals.city.night.people.baseline.degree_hours,
          1e-13);
  s.check("unoccupied location counts in place-hours", totals.city.all.place.paired.hours - 2.5, 1e-13);
  s.check("exact equality is outside strict threshold", totals.by_place.at(11).night.place.baseline.above_hours, 1e-14);
  s.check("cooling below threshold still reported", totals.by_place.at(11).all.place.paired.cooling_degree_hours - 1.5,
          1e-13);
  s.check("no avoided excess below base", totals.by_place.at(11).all.place.paired.avoided_degree_hours, 1e-13);
  s.require("no inferred cooling with missing design",
            std::isnan(totals.by_place.at(10).night.people.paired.mean_cooling_c()));

  s.require("missing threshold", rejects([&] { integrate(w, {Field::air}); }));
  s.require("reject wrong physical quantity", rejects([&] { integrate(w, {Field::surface, 30}); }));
  s.require("reject mixed endpoints", rejects([&] { segment(base, {Field::surface, 30}); }));
  w.back().start += seconds{1};
  s.require("gap rejected", rejects([&] { integrate(w, base); }));
  w.back().start -= seconds{2};
  s.require("overlap rejected", rejects([&] { integrate(w, base); }));
  w.resize(1);
  w[0].occupants = -1;
  s.require("occupancy", rejects([&] { integrate(w, base); }));
  w[0].occupants = 1;
  w[0].design = Segment{Field::surface, 2, 3};
  s.require("reject incompatible intervention", rejects([&] { integrate(w, base); }));
  w[0].design = Segment{Field::air, -300, 1};
  s.require("absolute zero bound", rejects([&] { integrate(w, base); }));
}

void geometry(Suite& s) {
  constexpr double pi = std::numbers::pi;
  constexpr double deg = pi / 180;
  using architecture::environment::Sun;
  auto section = urban::section::read(
      {{0, 0}, {60, 0}}, {{{{0, 10}, {60, 10}, {60, 30}, {0, 30}}, 20}, {{{0, -22}, {60, -22}, {60, -8}, {0, -8}}, 8}});
  const auto& station = section.stations.at(5);
  const Receiver r{4, 1.5};
  const Environment day{850, {125, 360}, {110, 540}, {65, 475}, {50, 445}};
  const Environment night{0, {0, 360}, {0, 540}, {0, 475}, {0, 445}};
  Awning a{1, 6, 4, .1, {20, 470}};
  Sun sun{60 * deg, pi};
  auto bare = street_radiation(station, r, sun, day);
  auto shade = street_radiation(station, r, sun, day, a);
  auto sum = [](Views v) { return v.sky + v.left_wall + v.right_wall + v.awning + v.ground; };
  s.check("unshaded sphere closure", sum(bare.views) - 1, 1e-14);
  s.check("covered sphere closure", sum(shade.views) - 1, 1e-14);
  s.require("unobstructed sky to south", !bare.wall_shadow && bare.beam_transmission == 1);
  s.require("translucent awning", shade.awning_intercepts && shade.beam_transmission == .1);
  s.require("sphere field distinct", shade.sphere.temperature.field == Field::radiant_sphere);
  s.check("ray tracer sky", bare.views.sky - .22090614198832, 1e-12);
  s.check("ray tracer ground", bare.views.ground - .44121872273103, 1e-12);
  s.check("ray tracer left wall", bare.views.left_wall - .23907528813269, 1e-12);
  s.check("ray tracer right wall", bare.views.right_wall - .09879984714796, 1e-12);
  s.check("ray tracer screened sky", shade.views.sky - .03156289574417, 1e-12);
  s.check("ray tracer partially hidden wall", shade.views.left_wall - .18160120892732, 1e-12);
  s.check("ray tracer awning", shade.views.awning - .24681732544951, 1e-12);
  s.check("shortwave before", bare.sphere.incident.shortwave - 309.127213334976, 1e-10);
  s.check("longwave before", bare.sphere.incident.longwave - 475.31101523442203, 1e-10);
  s.check("transmitted shortwave", shade.sphere.incident.shortwave - 98.15021100798597, 1e-10);
  s.check("canopy longwave", shade.sphere.incident.longwave - 495.851401925251, 1e-10);
  s.check("daytime sphere before", bare.sphere.temperature.celsius - 59.98630084681213, 1e-7);
  s.check("daytime sphere covered", shade.sphere.temperature.celsius - 43.028121723636104, 1e-7);
  auto along = street_radiation(station, r, {5 * deg, pi / 2}, day);
  s.require("along-street projected ray", !along.wall_shadow && along.beam_transmission == 1);
  auto shadow = street_radiation(station, r, {60 * deg, 0}, day, a);
  s.require("left wall blocks the sun", shadow.wall_shadow && !shadow.awning_intercepts && shadow.beam_transmission == 0);
  shadow = street_radiation(station, r, {15 * deg, pi}, day);
  s.require("right wall blocks the sun", shadow.wall_shadow);
  sun.altitude = -5 * deg;
  a.underside.shortwave = 0;
  auto dark = street_radiation(station, r, sun, night);
  auto warm = street_radiation(station, r, sun, night, a);
  s.check("night bare", dark.sphere.temperature.celsius - 29.430917626545124, 1e-7);
  s.check("night covered", warm.sphere.temperature.celsius - 32.64821934928551, 1e-7);
  s.require("nighttime reversal", warm.sphere.temperature.celsius > dark.sphere.temperature.celsius);
  s.require("sun below horizon", !dark.wall_shadow && !dark.awning_intercepts && dark.beam_transmission == 0);

  auto open = urban::section::read({{0, 0}, {30, 0}}, {}).stations.front();
  auto flat = street_radiation(open, r, {pi / 2, 0}, day);
  s.check("open sky fraction", flat.views.sky - .5, 1e-14);
  s.check("beam projection and two hemispheres", flat.sphere.incident.shortwave - 330, 1e-12);
  Flux isotropic{0, longwave_exitance(26)};
  Environment uniform{0, isotropic, isotropic, isotropic, isotropic};
  s.check("canyon thermal equilibrium", street_radiation(station, r, sun, uniform).sphere.temperature.celsius - 26, 1e-12);
  s.require("receiver inside wall", rejects([&] { street_radiation(station, {10, 1}, sun, day); }));
  s.require("receiver above a roof", rejects([&] { street_radiation(station, {0, 9}, sun, day); }));
  s.require("negative flux", rejects([&] {
              auto f = day;
              f.ground.shortwave = -1;
              street_radiation(station, r, sun, f);
            }));
  s.require("canopy crossing wall", rejects([&] {
              auto invalid = a;
              invalid.max_offset = 11;
              street_radiation(station, r, sun, day, invalid);
            }));
  s.require("canopy below sensor", rejects([&] {
              auto invalid = a;
              invalid.height = .8;
              street_radiation(station, r, sun, day, invalid);
            }));
  s.require("invalid attenuation", rejects([&] {
              auto invalid = a;
              invalid.solar_transmittance = 2;
              street_radiation(station, r, sun, day, invalid);
            }));

  std::array<Flux, 6> directions;
  directions.fill(isotropic);
  auto reference = standing(directions);
  s.check("six-direction equilibrium", reference.temperature.celsius - 26, 1e-12);
  directions[0].shortwave = 300;
  directions[3].shortwave = 100;
  reference = standing(directions);
  s.require("directional receiver", reference.temperature.field == Field::radiant_standing);
  s.check("projection weights", reference.incident.shortwave - 40, 1e-12);
  s.check("absorbed flux", reference.absorbed - (.97 * isotropic.longwave + 28), 1e-10);
  s.require("reject zero emissivity", rejects([&] { standing(directions, {.7, 0}); }));
  s.require("reject missing flux", rejects([&] {
              directions[1].longwave = missing;
              standing(directions);
            }));
  s.require("invalid temperature", rejects([&] { longwave_exitance(missing); }));
}

} // namespace

int main(int argc, char** argv) {
  if (argc == 2 && std::string_view(argv[1]) == "--melbourne") return observations();
  if (argc != 1) return 2;
  Suite s;
  measurements(s);
  integration(s);
  geometry(s);
  return s.done();
}
