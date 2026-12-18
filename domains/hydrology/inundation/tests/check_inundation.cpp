#include <hydrology/inundation/storm.hpp>
#include <calx/verification/check.hpp>

#include <array>
#include <cmath>
#include <limits>

using namespace hydrology::inundation;
using calx::verification::Suite;
using geography::terrain::Surface;
namespace {
void tank(Suite& s) {
  Surface t({1, 1, 4, 6}, {5});
  District d(t, {{0, {36, 0, 0}}});
  // 10 micrometres/s infiltration. Add 30 micrometres/s for
  // 20 s, then let the 0.4 mm pond drain for 40 s.
  std::array rain{Interval{20, {{108, 0, .2}}}, Interval{5}, Interval{55}};
  auto run = d.simulate(d.dry(), rain, {.125, .00015, 2000, {0}});
  auto& e = run.exposure.at(0);
  s.check("onset in rising limb", e.first_s.value() - 7.5, 1e-11);
  s.check("duration on both limbs", e.above_s - 37.5, 2e-11);
  s.check("peak depth", e.max_depth_m - .0004, 1e-15);
  s.check("peak time", e.peak_s - 20, 1e-12);
  s.check("integral of triangle", e.depth_seconds - .012, 1e-13);
  s.check("gauge depth", run.series[1].gauges[0].h - .00035, 1e-15);
  s.check("gauge concentration", run.series[1].gauges[0].tracer / .00035 - .2, 1e-14);
  s.check("constant hydraulic conductivity", run.final.cumulative_mm[0] - .6, 2e-13);
  s.check("dry after recession", run.final.cells[0].h, 0);
  s.check("water balance", run.residual.water, 1e-14);
  s.check("tracer lost to ground", run.residual.tracer, 1e-14);
  s.require("one record per interval", run.series.size() == 3 && run.series.back().end_s == 80);
  s.check("rain volume", run.series[0].rain.water - 24 * .0006, 1e-15);
  s.check("recession infiltration mass", run.series[1].infiltration.tracer - 24 * .00005 * .2, 1e-15);
}

void soil(Suite& s) {
  Surface t({1, 2, 15, 15}, {0, 1}, {{0, 1}});
  const hydrology::stormwater::Soil soil{15, 120, .2};
  District d(t, {{0, soil}, {}});
  auto initial = d.dry();
  initial.cumulative_mm[0] = 4.2;
  std::array rain{Interval{850, {{80, 0, .6}}}};
  auto r = d.simulate(initial, rain, {2});
  auto ref = hydrology::stormwater::green_ampt(soil, 4.2, 0, 80, 850. / 3600.);
  s.check("many CFL steps match exact Green-Ampt increment", r.final.cumulative_mm[0] - 4.2 - ref.infiltrated_mm, 2e-11);
  s.check("pond after infiltration", 1000 * r.final.cells[0].h - ref.remaining_mm, 2e-11);
  s.check("sealed neighbour", 1000 * r.final.cells[1].h - 80 * 850. / 3600, 2e-11);
  s.check("retained tracer", r.final.cells[0].tracer - .6 * r.final.cells[0].h, 1e-15);
  s.check("unequal soils water balance", r.residual.water, 1e-12);
  s.check("unequal soils tracer balance", r.residual.tracer, 1e-12);
}

void gates(Suite& s) {
  Surface t({1, 5}, {.1, .08, 0, 0, 0}, {{0, 1, 0.}, {1, 2, .2}, {2, 3}}, {1, 1, 1, 1, 0});
  District d(t, std::vector<Ground>(5));
  auto init = d.dry();
  init.cells[0] = {.03, 0, 0, .3};
  auto r = d.simulate(init, std::array{Interval{1.5}}, {.1, .02});
  s.require("source starts wet", r.exposure[0].first_s == 0);
  s.require("below-bed gate uses higher endpoint", r.final.cells[1].h > 0);
  s.require("sill blocks shallow release", !r.exposure[2].first_s && r.final.cells[2].h == 0);
  init.cells[0] = {.75, 0, 0, .3};
  r = d.simulate(init, std::array{Interval{1.5}}, {.1, .02});
  s.require("raised sill opens", r.exposure[2].first_s && *r.exposure[2].first_s > 0);
  s.check("wall remains impermeable", r.final.cells[3].h, 0);
  s.check("crossing water budget", r.residual.water, 1e-14);
  s.check("crossing tracer budget", r.residual.tracer, 1e-14);
  r = d.simulate(d.dry(), std::array{Interval{1, {{36}}}});
  s.check("rain excludes masked area", r.series[0].rain.water - 4e-5, 1e-18);
  s.check("masked storage", r.final.cells[4].h, 0);
}

void compound(Suite& s) {
  Surface t({2, 4, 1.5, .75}, {0, .01, .02, .03, .01, .015, .02, .025}, {{1, 2, .023}});
  std::vector<Ground> g(8, Ground{.025});
  g[1].soil = {5, 120, .3};
  District d(t, g, {{-.1, .1, 0, 5, .0005}}, {{0, 0, .005, .02}, {4, 0, .015, .01}},
             {{3, sheet::Side::east, sheet::Kind::outfall}});
  Interval start{5, std::vector<Input>(8, {60, 0, .25})};
  start.street[0].point_m3_s = .01;
  std::array weather{start, Interval{6, {{10, 0, .5}}, {{.01, .12}}}, Interval{11}};
  Options opt{.11, .002, 20000, {0, 4, 7}};
  auto all = d.simulate(d.dry(), weather, opt);
  s.check("compound water budget", all.residual.water, 2e-13);
  s.check("compound tracer budget", all.residual.tracer, 2e-13);
  s.check("point source", all.series.front().point.water - .05, 2e-15);
  s.check("underground source", all.series[1].underground.tracer - .06 * .12, 2e-15);
  s.require("measured surface discharge", all.series.back().by_face[0].out.water > 0);
  s.require("store outflow present", all.series[0].drainage.outlet[0].water > 0);
  s.require("storage receives street flow", all.series[0].drainage.at_inlet[0].in.water > 0);
  s.require("surcharge during subsurface pulse", all.series[1].drainage.at_inlet[1].out.water > 0);
  s.require("output storage and gauges",
            all.series[1].gauges.size() == 3 && all.series[2].storage[0].water == all.final.storage[0].water);
  auto first = d.simulate(d.dry(), std::span(weather).first(1), opt);
  auto second = d.simulate(first.final, std::span(weather).subspan(1), opt);
  s.check("restart continuity", first.series[0].remaining.water - second.initial.water, 0);
  s.check("soil memory across restart", second.final.cumulative_mm[1] - all.final.cumulative_mm[1], 1e-11);
  s.check("store mass across restart", second.final.storage[0].tracer - all.final.storage[0].tracer, 1e-14);
  for (std::size_t i = 0; i < 8; ++i) {
    s.check("restarted depth", second.final.cells[i].h - all.final.cells[i].h, 2e-14);
    s.check("restarted tracer", second.final.cells[i].tracer - all.final.cells[i].tracer, 2e-14);
    s.check("restarted duration", first.exposure[i].above_s + second.exposure[i].above_s - all.exposure[i].above_s, 3e-12);
  }
}

void errors(Suite& s) {
  auto reject = [&](const char* name, auto f) {
    bool thrown = false;
    try {
      f();
    } catch (const std::invalid_argument&) {
      thrown = true;
    }
    s.require(name, thrown);
  };
  Surface t({1, 2}, {0, 0}, {}, {1, 0});
  District d(t, {{}, {}});
  reject("diagonal links inadmissible",
         [] { District b(Surface({1, 1, 1, 1, geography::terrain::Neighbours::sides_and_corners}, {0}), {{}}); });
  reject("soil input missing", [&] { District b(t, {{}}); });
  reject("soil conductivity negative", [&] { District b(t, {{0, {-1}}, {}}); });
  reject("wrong state size", [&] { (void)d.simulate({}, {}); });
  reject("inactive gauge", [&] { (void)d.simulate(d.dry(), {}, {1, .1, 3, {1}}); });
  reject("negative threshold", [&] { (void)d.simulate(d.dry(), {}, {1, -1}); });
  reject("infeasible clock", [&] { (void)d.simulate(d.dry(), {}, {0}); });
  auto weather = [&](Interval interval) { (void)d.simulate(d.dry(), std::array{interval}); };
  reject("zero duration", [&] { weather({0}); });
  reject("negative rain", [&] { weather({1, {{-1}}}); });
  reject("point cannot broadcast", [&] { weather({1, {{0, 1}}}); });
  reject("point on masked cell", [&] { weather({1, {{}, {0, 1}}}); });
  reject("no storage node", [&] { weather({1, {}, {{.1, 0}}}); });
  reject("wrong spatial field", [&] { weather({1, {{}, {}, {}}}); });
  reject("negative tracer in source", [&] { weather({1, {{1, 0, -.2}}}); });
  auto x = d.dry();
  x.cumulative_mm[1] = 1;
  reject("masked soil history", [&] { (void)d.simulate(x, {}); });
  bool threw = false;
  try {
    (void)d.simulate(d.dry(), std::array{Interval{2}}, {.5, .1, 1});
  } catch (const std::runtime_error&) {
    threw = true;
  }
  s.require("step cap", threw);
  s.require("empty event remains empty", d.simulate(d.dry(), {}).steps == 0);
}
} // namespace

int main() {
  Suite s;
  tank(s);
  soil(s);
  gates(s);
  compound(s);
  errors(s);
  return s.done();
}
