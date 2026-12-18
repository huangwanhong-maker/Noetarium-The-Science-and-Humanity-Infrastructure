#include <calx/verification/check.hpp>
#include <hydrology/stormwater.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {
using namespace hydrology::stormwater;
using calx::verification::Suite;

template <class F> bool rejects(F f) {
  try {
    f();
  } catch (const std::invalid_argument&) {
    return true;
  }
  return false;
}

void wetting_front(Suite& s) {
  constexpr Soil soil{8, 110, .3};
  s.check("rainfall-limited time before ponding", ponding_time_h(soil, 0, 25) - 264. / (17 * 25), 1e-13);
  s.check("ponding immediately beyond critical depth", ponding_time_h(soil, 20, 25), 0);
  s.require("infinite time at conductivity", std::isinf(ponding_time_h(soil, 12, 8)));
  s.check("sealed surface sheds all water", green_ampt({}, 0, 1, 14, .5).remaining_mm - 8, 0);
  s.check("zero capillarity has constant rate", green_ampt({7, 0, .4}, 0, 1, 14, .5).infiltrated_mm - 3.5, 0);
  s.check("rainfall before ponding", green_ampt(soil, 0, 0, 25, .5).infiltrated_mm - 12.5, 0);
  s.check("dry interval after pond exhaustion", green_ampt(soil, 12, 4, 0, 2).remaining_mm, 0);
  // Independent DOP853 integration with detection of an empty pond.
  s.check("ponding during rain", green_ampt(soil, 0, 0, 25, 2).infiltrated_mm - 40.06120788903606, 5e-10, "mm");
  s.check("pond disappears and returns", green_ampt(soil, .3, .7, 25, 2).infiltrated_mm - 40.34290707515128, 5e-10, "mm");
  s.check("infiltration continues without rain", green_ampt(soil, 19, 30, 0, 1).infiltrated_mm - 17.638380774191837, 5e-10,
          "mm");
  // Shallow-front asymptote for dF << a uses the quadratic leading term.
  const auto tiny = green_ampt(soil, 0, 1, 0, 1e-20);
  s.check("tiny wetting front", tiny.infiltrated_mm / std::sqrt(2 * 8 * 33e-20) - 1, 2e-10);
  double worst = 0;
  for (double f : {0., .001, 1., 5., 40., 300.})
    for (double p : {0., .001, 3., 25., 80.})
      for (double r : {0., .1, 7.9, 8., 8.1, 25., 65.})
        for (double h : {.001, .25, 1., 7.}) {
          const auto whole = green_ampt(soil, f, p, r, h);
          const auto left = green_ampt(soil, f, p, r, .2 * h);
          const auto right = green_ampt(soil, f + left.infiltrated_mm, left.remaining_mm, r, .8 * h);
          worst = std::max(worst, std::abs(whole.infiltrated_mm - left.infiltrated_mm - right.infiltrated_mm));
        }
  s.check("constant supply unchanged by a step split", worst, 2e-11, "mm");
}

void reference_cases(Suite& s) {
  const std::vector<Rain> blocks{{.2, 45}, {.6, 25}, {.4, 60}, {.2, 10}};
  s.check("window can begin inside a block", max_mean_intensity(blocks, .8) - 42.5, 1e-12);
  s.check("window shorter than storm maximum", max_mean_intensity(blocks, .01) - 60, 0);
  s.check("window extends into dry weather", max_mean_intensity(blocks, 2) - 25, 1e-12);
  s.check("rational peak in SI", rational_peak_m3_s(blocks, 6000, .7, .25) - .07, 1e-15, "m³/s");
  const District sealed{{{3600, {}, 0, 0, .5, .1}}, {}, 0, .01};
  const std::vector<Rain> pulse{{1, 20}, {.5, 0}, {2, 15}};
  const auto exact = run(sealed, pulse, .125);
  s.check("direct runoff rate", exact.peak_m3_s - .02, 1e-15);
  s.check("direct runoff volume", exact.outlet_m3 - 180, 1e-10);
  s.check("stock washout", exact.surface_g - 1800 * std::exp(-5), 1e-10);
  s.check("first twenty percent of water", mass_share(exact, .2).value() - std::expm1(-1.) / std::expm1(-5.), 2e-13);
  s.require("two service disruptions", exact.overloads.size() == 2);
  s.check("first disruption", exact.overloads.at(0).start_h, 0);
  s.check("dry break", exact.overloads.at(0).end_h - 1, 0);
  s.check("second disruption", exact.overloads.at(1).start_h - 1.5, 0);
  s.check("second volume over capacity", exact.overloads.at(1).excess_m3 - 36, 1e-10);
  s.check("total volume over capacity", exact.excess_m3 - 72, 1e-10);
  const auto dry = run(sealed, std::array{Rain{24, 0}});
  s.require("dry runoff has no exported mass share", !mass_share(dry, .2));
  s.require("dry event leaves stock intact", dry.surface_g == 1800 && dry.outlet_m3 == 0 && dry.overloads.empty());
  auto lagged = sealed;
  lagged.travel_h = .4;
  const auto lag = run(lagged, std::array{Rain{1, 20}, Rain{1, 0}}, .1);
  s.check("analytical linear recession", lag.stored_m3 - 72 * .4 * (-std::expm1(-2.5)) * std::exp(-2.5), 1e-12);
  s.check("tracer balance through recession", lag.mass_error_g, 1e-11);
}

void controls(Suite& s) {
  const District pond{{{900, {}, 0, 0, 1, .1, 1}}, {{100, {}, 100, 20, 1, .001, 0}}, 0, .1};
  const auto closed = run(pond, std::array{Rain{1, 20, 0}}, 1);
  s.check("closed gate emergency spill", closed.spill_m3 - 10, 1e-13);
  s.check("control also receives direct rain", closed.rain_m3 - 20, 1e-13);
  s.check("load divided according to mixed volume", closed.outlet_g - 450 * (-std::expm1(-2)), 1e-11);
  s.check("no controlled discharge at closed gate", closed.drain_m3, 0);
  const auto drain = run(pond, std::array{Rain{1, 20, 0}, Rain{2, 0, 1}}, 2);
  const double storage = 2 + 3.6 * std::exp(-(2 - 4.4 / 3.6));
  s.check("transition from capacity to exponential drainage", drain.stored_m3 - storage, 1e-13);
  s.check("gate routing balance", drain.water_error_m3, 1e-13);
  s.check("gate washout balance", drain.mass_error_g, 1e-10);
  const auto half = run(pond, std::array{Rain{1, 20, 0}, Rain{2, 0, .5}}, 2);
  s.check("half-open drain capacity", half.drain_m3 - 3.6, 1e-12);
  auto rain_garden = pond;
  rain_garden.controls[0].soil = {200, 20, .25};
  const auto soak = run(rain_garden, std::array{Rain{1, 20}}, .1);
  s.check("all mixed water infiltrates", soak.infiltrated_m3 - 20, 1e-12);
  s.check("infiltrated tracer leaves surface system", soak.infiltrated_g - 900 * (-std::expm1(-2)), 1e-10);
  s.require("exfiltration and treatment are distinct", soak.removed_g == 0 && soak.outlet_g == 0);
  rain_garden.controls.push_back(pond.controls[0]);
  rain_garden.surfaces.push_back({900, {}, 0, 0, 1, .1, 1, 1});
  const auto two = run(rain_garden, std::array{Rain{1, 20, 0}}, 1);
  s.check("independent cells hydraulic superposition", two.outlet_m3 - closed.outlet_m3 - soak.outlet_m3, 1e-12);
  s.check("independent cells tracer superposition", two.outlet_g - closed.outlet_g - soak.outlet_g, 1e-11);
}

// Continuous ODE in stormwater_reference.py has a saturated outlet,
// a treatment sink, a dry recession and an independently routed network.
void refinement(Suite& s) {
  const District site{{{900, {}, 0, 0, .3, .04, 1}}, {{100, {}, 1000, 0, .75, .004, .35}}, .2};
  const std::array storm{Rain{1, 30}, Rain{2, 0}};
  const auto coarse = run(site, storm, 1. / 120), fine = run(site, storm, 1. / 1920);
  constexpr double volume = 27.86449067037714, mass = 139.29346193143638;
  s.check("continuous outlet volume", fine.outlet_m3 - volume, .0008, "m³");
  s.check("continuous peak rate", fine.peak_m3_s - .003993508069095993, 2e-9, "m³/s");
  s.check("continuous effluent mass", fine.outlet_g - mass, .012, "g");
  s.check("continuous treatment mass", fine.removed_g - 44.2390824900211, .014, "g");
  s.check("continuous final cell storage", fine.series.back().control_m3 - 1.5665935867700571, .0006, "m³");
  s.require("volume converges near first order",
            std::abs(fine.outlet_m3 - volume) * 14 < std::abs(coarse.outlet_m3 - volume));
  s.require("mass converges near first order", std::abs(fine.outlet_g - mass) * 14 < std::abs(coarse.outlet_g - mass));
  s.check("water conserved after refinement", fine.water_error_m3, 1e-9);
  s.check("tracer conserved after refinement", fine.mass_error_g, 1e-9);
}

void alternatives(Suite& s) {
  const District direct{
      {{6000, {}, 1, .08, .18, .075}, {3500, {6, 120, .25}, 3, .2, .1, .035}, {500, {6, 120, .25}, 3, .2}}, {}, .12, .075};
  District retrofit = direct;
  retrofit.surfaces.pop_back();
  retrofit.surfaces[0].routed_fraction = .8;
  retrofit.controls.push_back({500, {25, 100, .25}, 230, 35, 1.8, .008, .22});
  const std::vector<Rain> storm{{.5, 5}, {.25, 25}, {.5, 70}, {.5, 30}, {.25, 10}, {.5, 4}, {6, 0}};
  const auto grey = run(direct, storm), green = run(retrofit, storm);
  s.check("one hectare rain volume", grey.rain_m3 - 632.5, 1e-11);
  s.check("retrofit preserves footprint", green.area_m2 - grey.area_m2, 0);
  s.check("same available stock", green.initial_g - grey.initial_g, 0);
  s.check("urban water budget", green.water_error_m3, 1e-9);
  s.check("urban tracer budget", green.mass_error_g, 1e-9);
  s.require("credit volume above capacity separately from storage spill",
            green.excess_m3 > 0 && green.spill_m3 > green.excess_m3 && green.excess_m3 < grey.excess_m3);
  s.require("simulated control reduces peak and load", green.peak_m3_s < grey.peak_m3_s && green.outlet_g < grey.outlet_g);
  s.require("first flush changes", mass_share(green, .2).value() < mass_share(grey, .2).value());
  s.require("every reported step within limits", std::all_of(green.series.begin(), green.series.end(), [](Step p) {
              return p.control_m3 >= 0 && p.control_m3 <= 115 && p.drain_m3_s >= 0 && p.drain_m3_s <= .008 + 1e-14 &&
                     p.excess_m3_s >= 0 && p.outlet_g_s >= 0;
            }));
  auto reverse = storm;
  for (auto& r : reverse)
    r.intensity_mm_h *= .8;
  const auto range = compare(std::array{Scenario{direct, retrofit, storm}, Scenario{retrofit, direct, reverse}});
  s.check("paired upper peak benefit", range.peak_m3_s.upper - (grey.peak_m3_s - green.peak_m3_s), 1e-14);
  s.check("paired lower load benefit",
          range.outlet_g.lower - (run(retrofit, reverse).outlet_g - run(direct, reverse).outlet_g), 1e-10);
  s.require("envelope retains adverse outcomes", range.peak_m3_s.lower < 0 && range.outlet_g.upper > 0);
  retrofit.controls[0].area_m2 = 600;
  s.require("reject unequal footprint", rejects([&] { compare(std::array{Scenario{direct, retrofit, storm}}); }));
}

void invalid(Suite& s) {
  const std::array storm{Rain{1, 10}};
  District site{{{1000}}, {}};
  s.require("negative hydraulic conductivity", rejects([] { green_ampt({-1, 0, 0}, 0, 0, 0, 1); }));
  s.require("negative water depth", rejects([] { green_ampt({}, 0, -1, 0, 1); }));
  s.require("invalid deficit", rejects([] { ponding_time_h({5, 30, 1.1}, 0, 25); }));
  s.require("invalid rational coefficient", rejects([&] { rational_peak_m3_s(storm, 1000, 1.3, .5); }));
  s.require("empty catchment", rejects([&] { run({}, storm); }));
  s.require("missing rain series", rejects([&] { run(site, {}); }));
  s.require("zero time resolution", rejects([&] { run(site, storm, 0); }));
  s.require("negative rain", rejects([&] { run(site, std::array{Rain{1, -1}}); }));
  s.require("impossible gate", rejects([&] { run(site, std::array{Rain{1, 5, 1.1}}); }));
  s.require("nonfinite forcing",
            rejects([&] { run(site, std::array{Rain{1, std::numeric_limits<double>::quiet_NaN()}}); }));
  site.surfaces[0].routed_fraction = .6;
  s.require("dangling control index", rejects([&] { run(site, storm); }));
  site.controls.push_back({100, {}, 50, 70});
  s.require("drain offset above rim", rejects([&] { run(site, storm); }));
  s.require("empty comparison", rejects([] { compare({}); }));
}
} // namespace

int main() {
  Suite s;
  wetting_front(s);
  reference_cases(s);
  controls(s);
  refinement(s);
  alternatives(s);
  invalid(s);
  return s.done();
}
