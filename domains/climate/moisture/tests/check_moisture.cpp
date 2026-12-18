#include <climate/moisture/sensitivity.hpp>
#include <climate/moisture/boundary.hpp>
#include <calx/verification/check.hpp>

namespace {
using namespace climate::moisture;
using calx::verification::Suite;
using Array = std::vector<Sounding>;
constexpr double bad = std::numeric_limits<double>::quiet_NaN();
template <class E = std::invalid_argument, class F> bool rejects(F f) {
  try {
    f();
  } catch (const E&) {
    return true;
  }
  return false;
}

void columns(Suite& s) {
  const Layer layer{90000., 40000., 80000.};
  Sounding data{{100000., .005, {1., -1.}}, {20000., .025, {9., 3.}}};
  auto c = integrate(data, layer);
  // Set x=(1e5-p)/1e4. Then q=.0025(2+x), u=1+x, v=-1+x/2
  // on [1,6]. Integrate exact polynomials in the clipped interval.
  auto moments = [](int j) { return (std::pow(6., j + 1) - 1) / (j + 1.); };
  auto weighted = [&](int j) { return 25. / gravity * (2 * moments(j) + moments(j + 1)); };
  auto w = weighted(0), m = weighted(1) / w, v = weighted(2) / w - m * m;
  s.check("clipped water integral", c.water - w, 1e-12);
  s.check("quadratic eastward moisture transport", c.transport.east - w * (1 + m), 1e-12);
  s.check("quadratic northward moisture transport", c.transport.north - w * (-1 + m / 2), 1e-12);
  s.check("effective wind", c.effective_wind->north + 1 - m / 2, 1e-14);
  s.check("cubic moisture weighted second moment", c.wind_spread.value() - std::sqrt(1.25 * v), 1e-13);
  s.check("bearing north", c.transport.along(360) - c.transport.north, 1e-12);
  s.check("bearing west", c.transport.along(-90) + c.transport.east, 1e-12);
  data.insert(data.begin() + 1, {70000., .0125, {4., .5}});
  auto split = integrate(data, layer);
  s.check("invariance to pressure refinement", split.transport.east - c.transport.east, 1e-12);
  s.check("stable variance under subdivision", split.wind_spread.value() - c.wind_spread.value(), 1e-13);
  const Layer full{100000., 20000., 80000.};
  Sounding opposed{{100000., .002, {3., -6.}}, {20000., .002, {-3., 6.}}};
  auto still = integrate(opposed, full);
  s.check("opposing flows cancel in IVT", still.transport.magnitude(), 1e-13);
  s.check("opposing flows retain shear", still.wind_spread.value() - std::sqrt(15.), 1e-13);
  for (auto& r : opposed)
    r.humidity = 0;
  auto dry = integrate(opposed, full);
  s.require("dry column has no moisture weighted wind", dry.water == 0 && !dry.wind_spread && !dry.effective_wind);
  auto coverage = inspect(data, {110000., 10000., 30000.});
  s.require("upper and lower omissions distinct", coverage.missing_bottom == 10000 && coverage.missing_top == 10000);
  s.require("unsupported pressure interval", coverage.skipped == 50000 && coverage.widest == 50000);
  s.check("available fraction", coverage.fraction - .3, 1e-15);
  auto partial = inspect(data, {95000., 60000., 30000.});
  s.check("partial overlap rejected by full sample interval", partial.skipped - 10000, 0);
  s.check("entirely unobserved pressure range", inspect(data, {19000., 15000., 1000.}).fraction, 0);
  s.require("gap prevents integration", rejects<std::domain_error>([&] { integrate(data, {95000., 60000., 30000.}); }));
  s.require("no extrapolation", rejects<std::domain_error>([&] { integrate(data, {110000., 20000., 80000.}); }));
  auto invalid = [&](Reading r) { return rejects([&] { inspect(Sounding{data[0], r}, full); }); };
  s.require("invalid pressure rejected", invalid({0, .001, {}}));
  s.require("invalid humidity rejected", invalid({80000., 1., {}}));
  s.require("invalid wind rejected", invalid({80000., .001, {bad, 0}}));
  s.require("invalid coordinates rejected", invalid({80000., .001, {}, {-91, 30}}));
  s.require("invalid time rejected", invalid({80000., .001, {}, {}, bad}));
  s.require("repeated levels rejected", invalid(data.front()));
  s.require("inverted levels rejected", invalid({110000., .01, {}}));
  s.require("inverted layer rejected", rejects([&] { inspect(data, {30000., 60000., 20000.}); }));
  s.require("nonpositive gap rejected", rejects([&] { inspect(data, {90000., 60000., 0.}); }));
  s.require("empty profile rejected", rejects([&] { inspect({}, full); }));
  s.require("invalid direction rejected", rejects([&] { c.transport.along(bad); }));
}

void sphere(Suite& s) {
  const auto distance = earth_radius * std::numbers::pi / 180.;
  auto across = local({0, 179.}, {0, -179.}, {1., 2.});
  s.check("short path across date line", across.displacement.east - 2 * distance, 1e-8);
  s.check("unchanged equatorial components", across.wind.east - 1, 1e-15);
  auto polar = local({90, 0}, {89, 90}, {1., 2.});
  s.check("polar displacement", polar.displacement.east - distance, 1e-8);
  s.check("rotate across polar meridians", polar.wind.east + 2, 1e-14);
  s.check("rotate across polar meridians north", polar.wind.north - 1, 1e-14);
  Location a{73.2, -176}, b{84.9, 63};
  Vector v{14, -29};
  auto out = local(b, a, v), back = local(a, b, out.wind);
  s.check("parallel transport inverse east", back.wind.east - v.east, 1e-13);
  s.check("parallel transport inverse north", back.wind.north - v.north, 1e-13);
  s.check("wind norm preserved", v.magnitude() - out.wind.magnitude(), 1e-14);
  s.require("nonlocal chart rejected", rejects([&] { local({0, 0}, {0, 180}, v); }));
}

void boundaries(Suite& s) {
  const auto length = earth_radius * std::numbers::pi;
  std::vector<Station> triangle{{{0, 0}, {0, 1}, 0}, {{0, 90}, {0, 1}, 100}, {{90, 0}, {0, 0}, 50}};
  Limits limits{length, 100};
  auto octant = enclose(triangle, limits);
  s.check("one eighth of a sphere", octant.area / (length * earth_radius) - .5, 1e-15);
  s.check("right angle arc perimeter", octant.gate.length / length - 1.5, 1e-15);
  s.check("Gauss integral of projected polar vector", octant.convergence() * earth_radius - 1, 1e-15);
  s.require("counterclockwise traversal", octant.interior_left);
  s.check("equatorial inflow", octant.inflow() / length - .5, 1e-15);
  s.check("no outward flux", octant.outflow() / length, 1e-15);
  s.check("representative time span", octant.gate.span - 100, 0);
  std::reverse(triangle.begin(), triangle.end());
  auto reverse = enclose(triangle, limits);
  s.require("clockwise traversal", !reverse.interior_left);
  s.check("inward flow independent of order", reverse.convergence() / octant.convergence() - 1, 1e-14);
  std::vector<Station> leg{{{0, 179}, {2, 3}, 10}, {{0, -179}, {9, -1}, 25}};
  auto mixed = crossing(leg, limits);
  s.check("crossing length on short arc", mixed.length / length - 1. / 90, 1e-15);
  s.check("positive lobe of linear profile", mixed.left / mixed.length - 1.125, 1e-15);
  s.check("negative lobe of linear profile", mixed.right / mixed.length - .125, 1e-15);
  s.check("signed flux", mixed.net() / mixed.length - 1, 1e-15);
  std::reverse(leg.begin(), leg.end());
  s.check("reverse open gate changes sign", crossing(leg, limits).net() / mixed.net() + 1, 1e-14);
  s.require("undersampled gate", rejects<std::domain_error>([&] { crossing(leg, {100., 100.}); }));
  s.require("too much elapsed time", rejects<std::domain_error>([&] { crossing(leg, {length, 10.}); }));
  s.require("two vertices cannot enclose area", rejects([&] { enclose(leg, limits); }));
  triangle.push_back(triangle.front());
  s.require("duplicate vertex", rejects([&] { enclose(triangle, limits); }));
  std::vector<Station> bowtie{{{20, 1}, {}, 0}, {{22, 3}, {}, 0}, {{20, 3}, {}, 0}, {{22, 1}, {}, 0}};
  s.require("self intersection", rejects([&] { enclose(bowtie, limits); }));
  std::swap(bowtie[1], bowtie[2]);
  s.require("small convex cap", enclose(bowtie, limits).area > 0);
  bowtie[2].location = {20.1, 2.};
  s.require("nonconvex boundary", rejects([&] { enclose(bowtie, limits); }));
  leg[0].location = {0, 0};
  leg[1].location = {0, 180};
  s.require("ambiguous antipodal arc", rejects([&] { crossing(leg, limits); }));
}

constexpr Layer slab{90000, 50000, 40000};
const Location origin{0, 0};
Array cube() {
  // Eight combinations of independent signs produce orthogonal linear
  // regressors. Quadratic q*u terms are orthogonal to all first derivatives.
  Array sample;
  for (double x : {-1e5, 1e5})
    for (double y : {-8e4, 8e4})
      for (double t : {-1200., 1200.}) {
        const double r = std::hypot(x, y), a = r / earth_radius, deg = 180 / std::numbers::pi;
        Location site{deg * std::asin(y / r * std::sin(a)), deg * std::atan2(x / r * std::sin(a), std::cos(a))};
        auto wind = local(site, origin, {10 + 2e-5 * x + 5e-6 * y, 2 - 1e-5 * y}).wind;
        double q = .004 + 5e-9 * x - 7.5e-9 * y + 2e-7 * t;
        sample.push_back({{slab.bottom, q, wind, site, t}, {slab.top, q, wind, site, t}});
      }
  return sample;
}
void budgets(Suite& s) {
  auto sample = cube();
  const auto settings = uniform(slab, origin, 0., 7);
  auto result = analyze(sample, settings);
  const auto& f = result.integrated;
  const auto thickness = (slab.bottom - slab.top) / gravity;
  s.check("mean humidity", f.water / thickness - .004, 1e-16);
  s.check("zonal advection plus meridional advection", f.advection / thickness + 3.5e-8, 1e-20);
  s.check("mass convergence", f.mass / thickness + 4e-8, 1e-20);
  s.check("divergence of the product", f.convergence / thickness + 7.5e-8, 1e-20);
  s.check("symmetric design cancels quadratic alias", f.mismatch(), 1e-17);
  s.check("material storage tendency", f.tendency.value() / thickness - 2e-7, 1e-19);
  s.check("unexplained source", f.residual().value() / thickness - 2.75e-7, 1e-19);
  s.check("equal leverage design", result.worst.max_leverage - .5, 1e-13);
  s.check("mean prediction leverage", result.worst.center_leverage - .125, 1e-13);
  s.check("independent slopes", result.worst.max_inflation - 1, 1e-13);
  s.check("exact held-out humidity", result.validation->water_rms, 1e-12);
  s.require("nonlinear transport shows prediction error", result.validation->vector_rms > 1);
  s.check("expected radius", result.worst.radius - std::hypot(1e5, 8e4), 1e-8);
  auto steady = settings;
  steady.temporal = false;
  auto fixed = analyze(sample, steady);
  s.require("spatial model suppresses tendency", !fixed.integrated.tendency && !fixed.integrated.residual());
  s.require("ignoring time hurts withheld water RMS", fixed.validation->water_rms > 1.);
  auto perturbed = sample;
  for (auto& row : perturbed[0])
    row.humidity += .0015;
  auto skewed = analyze(perturbed, settings);
  s.require("product and gradient estimates differ", std::abs(skewed.integrated.mismatch()) > 1e-6);
  auto translated = perturbed;
  auto changed = settings;
  changed.seconds = 1.7e9;
  for (auto& profile : translated)
    for (auto& r : profile)
      r.seconds += changed.seconds;
  auto trans = analyze(translated, changed);
  s.check("epoch invariance", trans.integrated.convergence - skewed.integrated.convergence, 1e-18);
  auto other = settings;
  other.seconds = 1200;
  s.check("advance evaluation time", analyze(sample, other).integrated.water - f.water - 1200 * f.tendency.value(), 1e-12);
  auto irregular = settings;
  irregular.pressures = {90000., 89000., 75400., 50000.};
  s.check("irregular pressure grid weights", analyze(sample, irregular).integrated.water - f.water, 1e-12);
  // A linear pressure variation in humidity and velocity gives an
  // analytically quadratic flux and second-order trapezoidal convergence.
  for (auto& profile : sample) {
    for (int j = 0; j < 2; ++j) {
      auto& r = profile[j];
      r.humidity = .004 + .002 * j;
      r.wind = local(r.location, origin, {20. - 10. * j, 0}).wind;
    }
  }
  double exact = integrate(sample.front(), slab, origin).transport.east;
  auto coarse = analyze(sample, uniform(slab, origin, 0, 2));
  auto fine = analyze(sample, uniform(slab, origin, 0, 4));
  s.check("second order convergence toward exact column",
          (coarse.integrated.transport.east - exact) / (fine.integrated.transport.east - exact) - 4, 1e-11);
}

void sensitivity(Suite& s) {
  auto sample = cube();
  auto plan = uniform(slab, origin, 0., 4);
  auto report = jackknife(sample, plan);
  s.require("all profile deletions", report.covariance && report.covariance->n == 9 && report.deletions.size() == 8);
  double omitted = 0;
  for (auto& item : report.deletions)
    omitted += item.retained.value().convergence;
  double var = 0;
  for (auto& item : report.deletions)
    var += std::pow(item.retained.value().convergence - omitted / 8, 2);
  s.check("jackknife error", report.standard_error(Quantity::convergence).value() - std::sqrt(7 * var / 8), 1e-16);
  auto& c = report.covariance.value();
  s.check("residual retains storage and convergence covariance", c(8, 8) - (c(7, 7) + c(3, 3) - 2 * c(3, 7)), 1e-22);
  std::array<std::size_t, 8> groups{0, 1, 2, 3, 3, 2, 1, 0};
  auto blocks = jackknife(sample, plan, groups);
  auto held = analyze(sample, plan, groups);
  s.require("grouped analysis uses the same validation labels",
            blocks.full.validation && blocks.full.validation->groups == 4);
  s.require("complete group holdout", held.validation && held.validation->groups == 4);
  s.check("blocked humidity estimates", held.validation->water_rms, 1e-12);
  s.require("blocked training mean benchmark", held.validation->baseline_water_rms > 1);
  std::array<std::size_t, 8> singles{0, 1, 2, 3, 4, 5, 6, 7};
  auto explicit_scores = analyze(sample, plan, singles);
  s.check("single PRESS agrees with deletion refits",
          explicit_scores.validation->vector_rms - report.full.validation->vector_rms, 1e-11);
  s.check("equal-sample baseline RMS",
          explicit_scores.validation->baseline_vector_rms - report.full.validation->baseline_vector_rms, 1e-12);
  std::array<std::size_t, 8> aliased{0, 1, 0, 1, 0, 1, 0, 1};
  s.require("time holdout removes rank", !analyze(sample, plan, aliased).validation);
  s.require("single group cannot be validated", rejects([&] { analyze(sample, plan, std::array<std::size_t, 8>{}); }));
  s.require("insufficient validation labels", rejects([&] { analyze(sample, plan, std::array<std::size_t, 1>{1}); }));
  s.require("balanced multi-profile omission",
            blocks.covariance && blocks.deletions.size() == 4 && blocks.deletions.front().count == 2);
  groups[0] = 1;
  auto unequal = jackknife(sample, plan, groups);
  s.require("unequal group sizes suppress standard errors",
            !unequal.covariance && !unequal.standard_error(Quantity::mass));
  auto fixed = plan;
  fixed.temporal = false;
  auto spatial = jackknife(sample, fixed);
  s.require("spatial errors omit time", !spatial.standard_error(Quantity::residual) && spatial.covariance->n == 7);
  s.require("wrong label count", rejects([&] { jackknife(sample, plan, std::array<std::size_t, 1>{0}); }));
  for (auto& profile : sample)
    for (auto& r : profile)
      r.seconds = 0;
  for (auto& r : sample[0])
    r.seconds = 30;
  auto dependent = jackknife(sample, plan);
  s.require("one station essential for rank",
            !dependent.full.validation && !dependent.covariance && !dependent.deletions.front().retained);
  // A north-south flight progression can be exactly collinear with time.
  for (auto& profile : sample)
    for (auto& r : profile)
      r.seconds = 1000 * r.location.latitude;
  s.require("temporal alias rejected", rejects<std::domain_error>([&] { analyze(sample, plan); }));
  for (auto& r : sample[0])
    r.seconds += .5;
  for (auto& r : sample[1])
    r.seconds -= .5;
  s.require("near space-time alias is visible", analyze(sample, plan).worst.max_inflation > 1e6);
  for (auto& profile : sample)
    for (auto& r : profile)
      r.seconds = 1000 * r.location.latitude;
  for (auto& r : sample[0])
    r.seconds += 1e-5;
  for (auto& r : sample[1])
    r.seconds -= 1e-5;
  auto marginal = analyze(sample, plan);
  // Two colocated profiles distinguish time. Their differential
  // direction contributes 1/2 on top of the spatial leverage of 3/8.
  s.require("extreme acquisition-time collinearity flagged", marginal.worst.max_inflation > 1e15);
  s.check("bounded leverage under collinearity", marginal.worst.max_leverage - .875, 1e-7);
  auto mesh = plan;
  mesh.pressures[1] = mesh.pressures[2];
  s.require("duplicate mesh nodes", rejects([&] { analyze(sample, mesh); }));
  mesh = plan;
  mesh.pressures.back() += 1;
  s.require("inconsistent pressure endpoint", rejects([&] { analyze(sample, mesh); }));
  s.require("empty grid", rejects([&] { uniform(slab, origin, 0, 0); }));
  s.require("insufficient profiles", rejects([&] { analyze(std::span(sample).first(4), plan); }));
  plan.layer.max_gap = 30000;
  s.require("no silent loss of coverage", rejects<std::domain_error>([&] { analyze(sample, plan); }));
}
} // namespace
int main() {
  Suite s;
  columns(s);
  sphere(s);
  boundaries(s);
  budgets(s);
  sensitivity(s);
  return s.done();
}
