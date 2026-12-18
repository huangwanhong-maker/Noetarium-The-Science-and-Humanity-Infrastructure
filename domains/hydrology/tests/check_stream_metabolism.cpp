#include "metabolism_case.hpp"

namespace {
void dense_reference(Suite& s) {
  // Dense Gaussian conditioning from independently exponentiated matrices
  // and the joint covariance (tests/metabolism_reference.py).
  const auto y = filter(example(), parameters, noise);
  const auto x = forecast(example(), parameters, noise);
  s.require("missing reading excluded from likelihood", y.observations == 7 && y.states.size() == 8);
  s.check("joint Gaussian likelihood", y.negative_log_likelihood - 7.434374270375903, 2e-10);
  s.check("first filtered mean", y.states[0].filtered.mean - 8.313533619057656, 1e-11);
  s.check("first smoothed mean", y.states[0].smoothed.mean - 8.298433544560053, 1e-11);
  s.check("first smoothed variance", y.states[0].smoothed.variance - .00373683946358904, 1e-13);
  s.check("fourth prior", y.states[3].predicted.mean - 9.546078654708797, 1e-11);
  s.check("fourth predictive variance", y.states[3].measurement_variance - (.01300567043460654 + .0064), 1e-13);
  s.check("fourth posterior", y.states[3].filtered.mean - 9.193501008454314, 1e-11);
  s.check("fourth posterior variance", y.states[3].filtered.variance - .004289276738053058, 1e-13);
  s.check("fourth smoothed", y.states[3].smoothed.mean - 9.160047016689997, 1e-11);
  s.check("fourth smoothed variance", y.states[3].smoothed.variance - .00399387674403608, 1e-13);
  const auto& gap = y.states[6];
  s.require("no innovation while missing", !gap.standardized_innovation);
  s.check("gap prior", gap.predicted.mean - 8.371110316347133, 1e-11);
  s.check("gap carries prior", gap.predicted.mean - gap.filtered.mean, 0);
  s.check("gap covariance", gap.filtered.variance - .013302892668664745, 1e-13);
  s.check("gap smoother", gap.smoothed.mean - 8.51326782334727, 1e-11);
  s.check("smoothing uses both neighbors", gap.smoothed.variance - .009562889994772653, 1e-13);
  s.check("final posterior", y.states.back().filtered.mean - 8.38150629366377, 1e-11);
  s.check("final variance", y.states.back().smoothed.variance - .004604649380099525, 1e-13);
  s.check("final forecast", x.states.back().predicted.mean - 8.25245384050312, 1e-11);
  s.check("forecast variance", x.states.back().predicted.variance - .01888859005328, 1e-13);
  s.require("forecast uses no sensors", x.observations == 0 && x.negative_log_likelihood == 0);
  const std::array reference{8.32095865360186, 8.1714478495677,  8.56598017520858, 9.67049208202577,
                             10.0203413942213, 9.29005138921179, 8.54905489803184, 8.25245384050312};
  double ll = 0;
  for (std::size_t j = 0; j < reference.size(); ++j) {
    const auto& z = y.states[j];
    s.check("unconditioned propagation", x.states[j].filtered.mean - reference[j], 1e-11);
    s.require("covariances shrink", z.smoothed.variance >= 0 && z.smoothed.variance <= z.filtered.variance &&
                                        z.filtered.variance <= z.predicted.variance);
    if (z.standardized_innovation)
      ll += (std::log(2 * std::numbers::pi * z.measurement_variance) + std::pow(*z.standardized_innovation, 2)) / 2;
  }
  s.check("recover likelihood", ll - y.negative_log_likelihood, 1e-13);
  auto modified = example();
  modified.intervals.back().observed_mg_l = 20;
  const auto updated = filter(modified, parameters, noise);
  s.check("forecast ignores changed readings",
          forecast(modified, parameters, noise).states[7].smoothed.mean - x.states[7].smoothed.mean, 0);
  s.check("causal filtering", updated.states[6].filtered.mean - y.states[6].filtered.mean, 0);
  s.require("smoother sees future", updated.states[6].smoothed.mean > gap.smoothed.mean);
}

void limits(Suite& s) {
  const Window w{8, {{.25, 2, 0, 20, {}}, {.75, 2, 6, 20, {}}}};
  const auto sealed = forecast(w, {4, 3, 0}, {.1, .6, .2});
  s.check("dark respiration", sealed.states[0].predicted.mean - 7.625, 1e-13);
  s.check("duration-weighted light sum", sealed.states[1].predicted.mean - 8.5, 1e-13);
  s.check("zero exchange Brownian variance", sealed.states[1].predicted.variance - .4, 1e-13);
  auto dark = w;
  dark.intervals[1].light = 0;
  s.check("all dark", forecast(dark, {4, 3, 0}, noise).states.back().predicted.mean - 6.5, 1e-13);
  const Window one{8, {{1, 2, 1, 20, {}}}};
  auto more = w;
  more.intervals[0].light = 6;
  const auto split = forecast(more, parameters, noise).states.back().predicted;
  const auto single = forecast(one, parameters, noise).states.back().predicted;
  s.check("constant forcing composition", split.mean - single.mean, 1e-13);
  s.check("variance composition", split.variance - single.variance, 1e-13);
  const auto fixed = filter(example(), parameters, {.1, 0, 0});
  s.check("deterministic trajectory", fixed.states.back().filtered.mean - 8.25245384050312, 1e-11);
  s.check("zero state uncertainty", fixed.states[1].smoothed.variance, 0);
  const auto fast = forecast(one, {0, 0, 1e5}, noise).states.back();
  s.check("fast equilibration", fast.predicted.mean - hydrology::oxygen::saturation_mg_l(20), 1e-13);
  s.check("stationary variance", fast.predicted.variance - .35 * .35 / (2 * hydrology::oxygen::exchange_per_day(1e5, 20)),
          1e-16);
  s.require("report negative model prediction", forecast(one, {0, 30, 0}, noise).states[0].predicted.mean < 0);
}

void validation(Suite& s) {
  auto test = [&](auto change) {
    auto w = example();
    change(w.intervals[0]);
    return rejects([&] { filter(w, parameters, noise); });
  };
  s.require("negative time", test([](auto& x) { x.days = -1; }));
  s.require("dry", test([](auto& x) { x.depth_m = 0; }));
  s.require("negative light", test([](auto& x) { x.light = -1; }));
  s.require("observation NaN", test([](auto& x) { x.observed_mg_l = NAN; }));
  s.require("bad pressure", test([](auto& x) { x.pressure_kpa = -1; }));
  s.require("empty window", rejects([] { forecast({}, parameters, noise); }));
  s.require("negative respiration", rejects([] { filter(example(), {1, -1, 0}, noise); }));
  s.require("zero measurement noise", rejects([] { filter(example(), parameters, {0, .1}); }));
  s.require("negative process noise", rejects([] { filter(example(), parameters, {.1, -.1}); }));
  s.require("infinite initial variance", rejects([] { filter(example(), parameters, {.1, 0, INFINITY}); }));
}
} // namespace
int main() {
  Suite s;
  dense_reference(s);
  limits(s);
  validation(s);
  return s.done();
}
