#include <geography/remote_sensing/remote_sensing.hpp>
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
using namespace geography::remote_sensing;
using calx::verification::Suite;

template <class F> bool rejects(F f) {
  try {
    f();
  } catch (const std::invalid_argument&) {
    return true;
  }
  return false;
}

// Optional stdin protocol for the external Sentinel-2 scene comparison.
int scene() {
  std::cout << std::setprecision(17);
  DigitalNumbers dn{};
  unsigned scl;
  while (std::cin >> dn[0]) {
    for (std::size_t i = 1; i < dn.size(); ++i)
      if (!(std::cin >> dn[i])) return 2;
    if (!(std::cin >> scl) || scl > 11) return 2;
    const Pixel p = sentinel2(dn, static_cast<std::uint8_t>(scl), {});
    const auto x = indices(p);
    std::cout << p.clear() << " " << x.ndvi << " " << x.evi << " " << x.ndmi << " " << x.nbr << " " << x.ndwi << " "
              << x.mndwi << "\n";
  }
  return std::cin.eof() ? 0 : 2;
}

void optical(Suite& s) {
  DigitalNumbers landsat = {18639, 7273, 24000, 30000, 43636, 9100};
  auto pixel = landsat89(landsat, 64 + 128, 0, 2);
  s.require("USGS valid range and water retained", pixel.clear() && pixel.water_hint);
  s.check("USGS collection 2 worked DN", pixel.reflectance[0] - .3125725, 1e-14);
  s.check("offset survives NDVI", indices(pixel).ndvi - .165 / 1.085, 1e-14);
  s.require("coastal and cirrus saturation outside six bands", landsat89(landsat, 64, 257).clear());
  for (int bit = 1; bit <= 6; ++bit)
    s.require("OLI selected-band saturation", landsat89(landsat, 64, 1 << bit).has(Mask::saturated));
  s.require("terrain occlusion", landsat89(landsat, 64, 2048).has(Mask::terrain));
  s.require("aerosol fill", landsat89(landsat, 64, 0, 1).has(Mask::fill));
  s.require("high aerosol", landsat89(landsat, 64, 0, 192).has(Mask::aerosol));
  for (int bit = 0; bit < 6; ++bit)
    s.require("QA_PIXEL clear summary cannot override a hazard", !landsat89(landsat, 64 | (1 << bit), 0).clear());
  for (int bit : {8, 10, 12, 14}) {
    s.require("confidence field high", !landsat89(landsat, 64 | (3 << bit), 0).clear());
    s.require("medium cloud or reserved confidence", !landsat89(landsat, 64 | (2 << bit), 0).clear());
    s.require("low confidence retained", landsat89(landsat, 64 | (1 << bit), 0).clear());
  }
  landsat[1] = 7272;
  s.require("low DN excluded without clipping",
            !landsat89(landsat, 64, 0).clear() && landsat89(landsat, 64, 0).reflectance[1] < 0);
  landsat[1] = 43637;
  s.require("high DN excluded", landsat89(landsat, 64, 0).has(Mask::range));
  landsat[1] = 0;
  s.require("Landsat fill", landsat89(landsat, 64, 0).has(Mask::fill));

  DigitalNumbers native = {1300, 2000, 3000, 6000, 4000, 2000};
  Spectrum offset{};
  offset.fill(-1000);
  pixel = sentinel2(native, 4, offset);
  const auto x = indices(pixel);
  s.check("NDVI narrow NIR", x.ndvi - 3. / 7, 1e-14);
  s.check("EVI scaled inputs", x.evi - .75 / 2.475, 1e-14);
  s.check("NDMI SWIR1", x.ndmi - .25, 1e-14);
  s.check("NBR SWIR2", x.nbr - 2. / 3, 1e-14);
  s.check("NDWI green", x.ndwi + 2. / 3, 1e-14);
  s.check("MNDWI SWIR1", x.mndwi + .5, 1e-14);
  offset[2] = 0;
  s.check("per-band Sentinel offsets", indices(sentinel2(native, 4, offset)).ndvi - .25, 1e-14);
  for (int i = 0; i <= 11; ++i)
    s.require("SCL policy", sentinel2(native, i, {}).clear() == (i >= 4 && i <= 6));
  s.require("SCL water", sentinel2(native, 6, {}).water_hint);
  s.require("SCL bounds", rejects([&] { sentinel2(native, 12, {}); }));
  s.require("invalid scale", rejects([&] { sentinel2(native, 4, {}, 0); }));
  offset[0] = missing;
  s.require("invalid calibration metadata", rejects([&] { sentinel2(native, 4, offset); }));
  native[0] = 0;
  s.require("S2 zero DN reserved", sentinel2(native, 4, {}).has(Mask::fill));

  std::array<std::int16_t, 6> dn = {300, 1000, 2000, 5000, 3000, 1000};
  s.check("HLS v2 reflectance", indices(hls(dn, 1)).ndvi - x.ndvi, 1e-14);
  s.require("HLS water with moderate aerosol", hls(dn, 160).clear() && hls(dn, 160).water_hint);
  s.require("HLS high aerosol", hls(dn, 192).has(Mask::aerosol));
  s.require("HLS fill masks all", hls(dn, 255).has(Mask::fill) && !hls(dn, 255).water_hint);
  const auto invalid = hls(dn, 62);
  s.require("combined Fmask", invalid.has(Mask::cloud) && invalid.has(Mask::shadow) && invalid.has(Mask::adjacent) &&
                                  invalid.has(Mask::snow) && invalid.water_hint && std::isnan(indices(invalid).ndvi));
  dn[2] = -9999;
  s.require("HLS signed fill", hls(dn, 0).has(Mask::fill));
  s.require("empty pixel unavailable", !Pixel{}.clear());
  s.require("masked NaN reflectance", !Pixel{{0, missing, .3, .5, .1, .1}}.clear());
  const auto dark = indices(Pixel{{0, .2, 0, 0, .1, .1}});
  s.require("denominator checks are independent", std::isnan(dark.ndvi) && dark.ndmi == -1);
  s.require("nonpositive EVI denominator excluded", std::isnan(indices(Pixel{{.8, .1, .05, .1, .1, .1}}).evi));
  s.require("floor validation", rejects([&] { indices(pixel, -1); }));
}

void coverage(Suite& s) {
  std::array<double, 4> area = {1, 4, 3, 2}, value = {.25, missing, .75, .5};
  auto summary = summarize_area(value, area, .5);
  s.check("unequal-area support", summary.coverage - .6, 1e-14);
  s.check("weighted mean observed only", summary.observed_mean - 3.5 / 6, 1e-14);
  s.require("strict threshold and missingness bounds", summary.above_area_lower == 3 && summary.above_area_upper == 7);
  value.fill(missing);
  summary = summarize_area(value, area, .5);
  s.require("all masked", summary.coverage == 0 && std::isnan(summary.observed_mean) && summary.above_area_upper == 10);
  area[2] = 0;
  s.require("reject nonpositive cell area", rejects([&] { summarize_area(value, area, .5); }));
  s.require("reject mismatched support", rejects([&] { summarize_area(value, {}, .5); }));
}

void composites(Suite& s) {
  std::vector<Pixel> stack(1);
  s.require("no composite of masked data", !composite(stack));
  for (int i = 0; i < 11; ++i) {
    Pixel p;
    for (int j = 0; j < 6; ++j)
      p.reflectance[j] = (300 + (7 * i * i + 153 * i * (j + 2) + 73 * j * j) % 4500) / 10000.;
    stack.push_back(p);
  }
  auto x = composite(stack, 1e-12).value();
  s.require("observed medoid and original index", x.clear_count == 11 && x.medoid_index == 2);
  s.require("geometric median stationarity", x.converged && x.stationarity <= 1e-12);
  const Spectrum reference = {.1931512254176, .19862847543344, .22572794964451,
                              .2154191279258, .25994174014273, .29061109976207};
  for (int j = 0; j < 6; ++j)
    s.check("SciPy geometric median", x.geomedian[j] - reference[j], 1e-11);
  s.check("Euclidean MAD", x.median_distance - .31339632360470754, 1e-11);
  const auto cutoff = composite(stack, 1e-12, 1).value();
  s.require("iteration limit exposed", !cutoff.converged && std::isnan(cutoff.median_distance));
  s.require("invalid tolerance", rejects([&] { composite(stack, 0); }));
  Pixel green = stack[1], dry = stack[2];
  stack = {green, dry};
  x = composite(stack).value();
  s.require("ties select the earliest clear pixel", x.medoid_index == 0 && x.geomedian == green.reflectance);
  stack = {green, dry, dry, dry, Pixel{}};
  x = composite(stack).value();
  s.require("coincident geometric median",
            x.converged && x.iterations == 0 && x.geomedian == dry.reflectance && x.median_distance == 0);
}

void seasonal(Suite& s) {
  const Day origin = std::chrono::year{2019} / std::chrono::January / 1;
  std::vector<Observation> training;
  for (int i = 0; i < 56; ++i) {
    const int day = 19 * i + (7 * i) % 11;
    const double t = day / 365.2425, a = 2 * std::numbers::pi * t;
    double y = .4 - .013 * t + .07 * std::cos(a) + .21 * std::sin(a) + .032 * std::cos(2 * a) - .07 * std::sin(2 * a) +
               .003 * ((5 * i) % 11 - 5);
    if (i == 4) y += .38;
    if (i == 23) y -= .51;
    if (i == 42) y -= .44;
    training.push_back({origin + Days{day}, i % 9 == 1 ? missing : y});
  }
  training.push_back({origin + Days{1080}, missing});
  FitOptions opts;
  opts.harmonics = 2;
  const auto fit = fit_baseline(training, .02, opts);
  s.require("clear support and end of training", fit.clear_count() == 49 && fit.training_end() == origin + Days{1080} &&
                                                     fit.last_clear() == origin + Days{1030} &&
                                                     fit.downweighted_count() == 3);
  const std::array<double, 6> b = {.40056992442876, -.01455380036313, .06939724388786,
                                   .20839593067124, .03087788929769,  -.07155522224717};
  for (std::size_t j = 0; j < b.size(); ++j)
    s.check("SciPy direct Huber optimum", fit.coefficients()[j] - b[j], 2e-10);
  s.check("conditional slope variance", fit.covariance()(1, 1) - 1.3698133636971716e-05, 1e-12);
  s.check("noise floor", fit.noise() - .02, 1e-14);
  const auto cycle = annual_cycle(fit).value();
  s.check("annual amplitude", cycle.amplitude - .21964708370375066, 1e-10);
  s.check("annual amplitude error", cycle.amplitude_se - .004202642384886655, 1e-10);
  s.check("annual phase", cycle.peak_days - 72.6243067456282, 1e-7);
  s.check("phase error", cycle.peak_se_days - 1.1505818757162942, 1e-8);
  auto pred = fit.predict(origin + Days{1111});
  s.check("held-out mean", pred.mean - .4682592984216253, 1e-10);
  s.check("held-out mean error", pred.mean_se - .009687874742213056, 1e-10);
  s.check("held-out observation SD", pred.observation_sd - .022222846735303958, 1e-10);

  std::vector<Observation> future;
  auto add = [&](int day, double z) {
    const Day date = origin + Days{day};
    const auto p = fit.predict(date);
    future.push_back({date, p.mean + z * p.observation_sd});
  };
  add(1092, -4);
  add(1100, 0);
  add(1101, -4);
  add(1108, missing);
  add(1112, -5);
  add(1113, -4);
  add(1117, -6);
  add(1130, -4);
  add(1140, 4);
  add(1160, 4);
  add(1240, 4);
  add(1250, 5);
  add(1260, 4);
  add(1360, missing);
  const auto events = monitor(fit, future);
  s.require("separate excursions despite gaps",
            events.events.size() == 2 && events.clear_count == 12 && events.longest_gap == Days{100});
  s.require("innovations align with NaNs", events.z.size() == future.size() && std::isnan(events.z[3]));
  const auto e = events.events.at(0);
  s.require("duration and count required",
            e.first == future[2].date && e.confirmed == future[6].date && e.last == future[7].date && e.count == 5);
  s.require("previous normal", e.last_in_band == future[1].date);
  s.check("signed peak", e.peak_z + 6, 1e-13);
  s.require("gap resets the count", events.events.at(1).first == future[10].date);
  s.require("higher cutoff", monitor(fit, future, MonitorOptions{7}).events.empty());
  s.require("no held-out data", monitor(fit, {}).events.empty());
  s.require("masked training tail excluded from testing", rejects([&] { monitor(fit, std::span(training).last(1)); }));
  s.require("extrapolation guard", rejects([&] { monitor(fit, future, {.max_horizon = Days{100}}); }));
  s.require("no single-date alarms", rejects([&] { monitor(fit, future, {.min_observations = 1}); }));
  s.require("empty baseline", rejects([&] { fit_baseline({}, .01); }));
  s.require("noise must be positive", rejects([&] { fit_baseline(training, 0); }));
  s.require("short baseline", rejects([&] { fit_baseline(std::span(training).first(26), .02); }));
  bool failed = false;
  opts.max_iterations = 1;
  try {
    fit_baseline(training, .02, opts);
  } catch (const std::runtime_error&) {
    failed = true;
  }
  s.require("IRLS failure is surfaced", failed);

  for (auto& x : training)
    x.value = .25;
  auto flat = fit_baseline(training, .02);
  s.require("suppress phase of flat signal", !annual_cycle(flat));
  s.check("uncontaminated constant prediction", flat.predict(origin + Days{500}).mean - .25, 1e-13);
  training[5].value = std::numeric_limits<double>::infinity();
  s.require("reject infinite observation", rejects([&] { fit_baseline(training, .02); }));
  training[5] = training[6];
  s.require("reject duplicate dates", rejects([&] { fit_baseline(training, .02); }));
  training.clear();
  for (int yr = 0; yr < 4; ++yr)
    for (int j = 0; j < 12; ++j)
      training.push_back({origin + Days{365 * yr + j * 6}, .2});
  s.require("insufficient phase coverage", rejects([&] { fit_baseline(training, .02); }));
}

void validation(Suite& s) {
  std::vector<Stratum> rows = {{100, {9, 1}}, {20, {2, 3}}};
  auto x = estimate_area(rows, .25, Stratum{4, {1, 3}});
  s.check("mapped area", x.mapped_area - 30, 1e-14);
  s.check("target area", x.total_area - 31, 1e-14);
  s.check("raw area", x.map_area[1] - 5, 1e-14);
  s.check("class 1 reference-adjusted", x.adjusted_area[1] - 6.25, 1e-14);
  s.check("area closure", x.adjusted_area[0] + x.adjusted_area[1] - 31, 1e-14);
  s.check("off-diagonal area", x.confusion_area(1, 0) - 2, 1e-14);
  s.check("unmapped stratum", x.unmapped_by_reference[1] - .75, 1e-14);
  s.check("user accuracy", x.user_accuracy[1] - .6, 1e-14);
  s.check("producer accuracy mapped", x.producer_accuracy[1] - 3. / 5.5, 1e-14);
  s.check("overall accuracy mapped", x.overall_accuracy - .85, 1e-14);
  s.check("negative covariance", x.covariance(1, 0) + 6.75, 1e-14);
  s.check("total area variance", x.covariance(0, 0) + x.covariance(0, 1) + x.covariance(1, 0) + x.covariance(1, 1), 1e-14);
  s.check("accuracy SE mapped", x.overall_se - std::sqrt(6.75) / 30, 1e-14);

  // Enumerate the 60 equiprobable samples from reference.py, aggregated by multiplicity.
  double sum = 0, area_var = 0, accuracy = 0, acc_var = 0;
  const int ways[3] = {1, 4, 1};
  for (int a = 0; a <= 1; ++a)
    for (int b = 0; b <= 2; ++b) {
      const double weight = (a == 0 ? 4 : 6) * ways[b] / 60.;
      rows = {{5, {3u - a, unsigned(a)}}, {4, {2u - b, unsigned(b)}}};
      x = estimate_area(rows, 2);
      sum += weight * x.adjusted_area[1];
      area_var += weight * x.covariance(1, 1);
      accuracy += weight * x.overall_accuracy;
      acc_var += weight * x.overall_se * x.overall_se;
    }
  s.check("enumerated design mean", sum - 6, 1e-14);
  s.check("enumerated unbiased class variance", area_var - 8, 1e-14);
  s.check("enumerated accuracy", accuracy - 2. / 3, 1e-14);
  s.check("enumerated unbiased accuracy variance", acc_var - 8. / 324, 1e-14);
  rows = {{1, {1, 0}}, {0, {0, 0}}};
  x = estimate_area(rows, 2);
  s.require("one cell census",
            x.standard_error[0] == 0 && std::isnan(x.user_accuracy[1]) && std::isnan(x.producer_accuracy[1]));
  rows = {{10, {1, 0}}, {5, {1, 2}}};
  s.require("single reference outside census", rejects([&] { estimate_area(rows, 2); }));
  rows[0] = {10, {5, 6}};
  s.require("oversampling", rejects([&] { estimate_area(rows, 2); }));
  rows[0] = {10, {5}};
  s.require("matrix alignment", rejects([&] { estimate_area(rows, 2); }));
  s.require("empty area sample", rejects([&] { estimate_area({}, 2); }));
}
} // namespace

int main(int argc, char** argv) {
  if (argc == 2 && std::string_view(argv[1]) == "--scene") return scene();
  if (argc != 1) return 2;
  Suite s;
  optical(s);
  coverage(s);
  composites(s);
  seasonal(s);
  validation(s);
  return s.done();
}
