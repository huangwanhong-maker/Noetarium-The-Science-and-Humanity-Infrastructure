#include <ecology/forest/estimation.hpp>
#include <ecology/forest/remeasurement.hpp>
#include <ecology/forest/lidar.hpp>
#include <peira/surveys/surveys.hpp>
#include "common.hpp"

#include <array>
#include <cmath>
#include <random>

namespace {
using namespace ecology::forest;

const std::vector<InventoryStratum> frame{{11, 1, 4, DensityPair{25, 28}}, {21, 2, 5, DensityPair{17.2, 18.4}}};

const std::vector<InventoryPlot> population{
    {"A", 11, {12, 13}, DensityPair{10, 12}}, {"B", 11, {22, 25}, DensityPair{20, 21}},
    {"C", 11, {31, 34}, DensityPair{30, 31}}, {"D", 11, {42, 47}, DensityPair{40, 48}},
    {"E", 21, {4, 7}, DensityPair{3, 4}},     {"F", 21, {10, 9}, DensityPair{8, 8}},
    {"G", 21, {19, 24}, DensityPair{20, 21}}, {"H", 21, {42, 46}, DensityPair{40, 42}},
    {"I", 21, {18, 21}, DensityPair{15, 17}}};

std::vector<InventoryPlot> selected() {
  return {population[0], population[2], population[4], population[5], population[8]};
}

void example(Suite& s) {
  auto plots = selected();
  const auto inv = stratified_inventory(frame, plots, .25);
  const auto& r = inv.overall;
  s.require("design counts",
            r.plots == 5 && r.units == 9 && r.area_ha == 2.25 && inv.regions.size() == 2 && inv.strata.size() == 2);
  const auto& d = r.direct;
  const auto& m = r.assisted.value();
  s.check("direct opening", d.opening.total - 34.833333333333333, 1e-13);
  s.check("direct closing", d.closing.total - 38.916666666666667, 1e-13);
  s.check("direct net", d.change.total - 4.083333333333333, 1e-13);
  s.check("direct covariance", d.covariance_per_ha * r.area_ha * r.area_ha - 60.43055555555556, 1e-12);
  s.check("corrected opening", m.opening.total - 50.5, 1e-13);
  s.check("corrected closing", m.closing.total - 56.333333333333333, 1e-13);
  s.check("corrected change", m.change.total - 5.833333333333333, 1e-13);
  s.check("corrected covariance", m.covariance_per_ha * r.area_ha * r.area_ha + .14583333333333331, 1e-12);
  s.check("means convert to totals", m.change.per_ha * r.area_ha - m.change.total, 1e-13);
  s.check("stratum rollup", inv.strata.at(11).direct.change.total + inv.strata.at(21).direct.change.total - d.change.total,
          1e-13);

  // Cross-check Peira's general ultimate-cluster estimator on this SRSWOR design.
  const auto design = peira::surveys::stratified_srswor(std::array{11, 11, 21, 21, 21}, {{11, 4}, {21, 5}});
  std::vector<double> y0, y1, residual;
  for (const auto& p : plots) {
    y0.push_back(p.field.opening);
    y1.push_back(p.field.closing);
    residual.push_back(p.field.closing - p.prediction->closing);
  }
  std::vector<double> one(plots.size(), 1);
  const auto delta = peira::surveys::difference(y1, one, y0, one, design);
  s.check("Peira paired estimate", d.change.per_ha - delta.value, 1e-12);
  s.check("Peira paired SE", d.change.se_per_ha - delta.se, 1e-12);
  s.check("Peira opening SE", d.opening.se_per_ha - peira::surveys::mean(y0, design).se, 1e-12);
  s.check("Peira residual SE", m.closing.se_per_ha - peira::surveys::mean(residual, design).se, 1e-12);
  s.check("stable identity V(delta)",
          m.change.se_per_ha * m.change.se_per_ha - (m.opening.se_per_ha * m.opening.se_per_ha +
                                                     m.closing.se_per_ha * m.closing.se_per_ha - 2 * m.covariance_per_ha),
          1e-13);

  auto h = frame;
  h[1].region = 1;
  for (auto& stratum : h) {
    stratum.map_mean->opening -= 1;
    stratum.map_mean->closing += 100;
  }
  for (auto& p : plots) {
    p.prediction->opening -= 1;
    p.prediction->closing += 100;
  }
  std::reverse(plots.begin(), plots.end());
  auto grouped = stratified_inventory(h, plots, .25);
  s.require("whole strata nested", grouped.regions.size() == 1 && grouped.regions.at(1).units == 9);
  s.check("map offset cancellation", grouped.regions.at(1).assisted->change.per_ha - m.change.per_ha, 1e-13);
  s.check("permutation and offset invariant SE", grouped.overall.assisted->change.se_per_ha - m.change.se_per_ha, 1e-13);
  for (auto& row : h)
    row.map_mean.reset();
  for (auto& p : plots)
    p.prediction.reset();
  auto bare = stratified_inventory(h, plots, .25);
  s.require("direct only", !bare.overall.assisted);
  s.check("direct independent of map", bare.overall.direct.change.total - d.change.total, 1e-13);
}

struct SamplingMoments {
  std::array<double, 3> totals{}, squared_errors{}, variances{};
  double covariance = 0, cross = 0;
  void add(const PairedEstimate& e) {
    const std::array target{50., 56.5, 6.5};
    const std::array x{e.opening, e.closing, e.change};
    for (std::size_t t = 0; t < 3; ++t) {
      const auto error = x[t].total - target[t];
      totals[t] += x[t].total;
      squared_errors[t] += error * error;
      variances[t] += x[t].se_total * x[t].se_total;
    }
    covariance += 2.25 * 2.25 * e.covariance_per_ha;
    cross += (x[0].total - target[0]) * (x[1].total - target[1]);
  }
};

void enumerate(Suite& s) {
  SamplingMoments d, m;
  int n = 0;
  for (int a = 0; a < 4; ++a)
    for (int b = a + 1; b < 4; ++b)
      for (int i = 4; i < 9; ++i)
        for (int j = i + 1; j < 9; ++j)
          for (int k = j + 1; k < 9; ++k) {
            const std::array plots{population[a], population[b], population[i], population[j], population[k]};
            const auto r = stratified_inventory(frame, plots, .25).overall;
            ++n;
            d.add(r.direct);
            m.add(*r.assisted);
          }
  s.require("all independent sample combinations", n == 60);
  const std::array truth{50., 56.5, 6.5};
  const std::array v_direct{84.39583333333333, 102.25, 1.75};
  const std::array v_assisted{.5416666666666666, 1.5416666666666667, 2.1875};
  for (std::size_t t = 0; t < 3; ++t) {
    const std::string name = std::array{"opening", "closing", "change"}[t];
    s.check(name + " design expectation", d.totals[t] / n - truth[t], 1e-12);
    s.check(name + " corrected expectation", m.totals[t] / n - truth[t], 1e-12);
    s.check(name + " sampling variance", d.squared_errors[t] / n - v_direct[t], 1e-11);
    s.check(name + " corrected sampling variance", m.squared_errors[t] / n - v_assisted[t], 1e-11);
    s.check(name + " unbiased variance", d.variances[t] / n - v_direct[t], 1e-11);
    s.check(name + " unbiased residual variance", m.variances[t] / n - v_assisted[t], 1e-11);
  }
  s.check("unbiased paired covariance", (d.covariance - d.cross) / n, 1e-11);
  s.check("unbiased residual covariance", (m.covariance - m.cross) / n, 1e-11);
  s.require("a map can worsen change", m.variances[1] < d.variances[1] && m.variances[2] > d.variances[2]);
}

void edge_cases(Suite& s) {
  const auto census = stratified_inventory(frame, population, .25);
  s.require("census variances", !census.overall.direct.opening.se_per_ha && !census.overall.assisted->change.se_total);
  s.check("census exact change", census.overall.direct.change.total - 6.5, 1e-13);
  auto frame2 = frame;
  auto plots = population;
  frame2.push_back({30, 3, 1, DensityPair{1, 2}});
  plots.push_back({"J", 30, {0, 0}, DensityPair{1, 2}});
  auto singleton = stratified_inventory(frame2, plots, .25);
  s.check("empty plot belongs to denominator", singleton.overall.direct.opening.per_ha - 20, 1e-13);
  s.check("certainty singleton", singleton.strata.at(30).assisted->opening.se_total, 0);
  const std::array h{InventoryStratum{1, 1, 10, std::nullopt}};
  const std::array sample{InventoryPlot{"A", 1, {0, 1}, std::nullopt},
                          InventoryPlot{"B", 1, {1e12, 1e12 + 2}, std::nullopt}};
  const auto e = stratified_inventory(h, sample, 1);
  s.check("small changes despite large levels", e.overall.direct.change.se_per_ha - std::sqrt(.2), 1e-14);

  std::vector<InventoryPlot> observed;
  Scheme equation;
  Group group;
  group.aboveground = Power{0, 2, 1};
  equation.fallback = equation.add(group);
  const std::array initial{TaggedTree{"p", Tree{Taxon{}, 10}}};
  const std::array now{TaggedTree{"p", Tree{Taxon{}, 11}}};
  const auto measured = remeasure(initial, now, equation, .1, 2, 5);
  observed.push_back(
      {"1", 1, {measured.opening.aboveground_kg / 100, measured.closing.aboveground_kg / 100}, std::nullopt});
  observed.push_back({"2", 1, {0, 0}, std::nullopt});
  const auto result = stratified_inventory(h, observed, .1);
  s.check("tree kg to plot Mg per ha to region Mg", result.overall.direct.change.total - .105, 1e-14);
}

void regions(Suite& s) {
  std::vector<InventoryStratum> h;
  std::vector<InventoryPlot> plots;
  const std::array means{10., 14., 20., 22., 34.};
  std::map<int, std::vector<double>> x;
  for (int i = 0; i < 5; ++i) {
    h.push_back({i, 90 - i, 4, std::nullopt});
    x[90 - i] = {static_cast<double>(i)};
    for (double a : {-1., 1.}) {
      const auto v = means[i] + a * std::sqrt(2.);
      plots.push_back({std::to_string(plots.size()), i, {v, 2 * v}, std::nullopt});
    }
  }
  const auto inventory = stratified_inventory(h, plots, 1);
  const auto model = small_area_inventory(inventory, Period::opening);
  const auto& fit = model.fit;
  s.require("region key order", model.region == std::vector<int>{86, 87, 88, 89, 90});
  s.require("balanced REML", fit.converged && !fit.truncated);
  s.check("unbiased between-area spread", fit.A - 83, 1e-10);
  s.check("regional grand mean", fit.beta[0] - 20, 1e-12);
  s.check("regional shrinkage", fit.gamma[0] - 83. / 84, 1e-12);
  s.check("highest predicted region", fit.eblup.front() - 33.83333333333333, 1e-12);
  s.check("lowest predicted region", fit.eblup.back() - 10.119047619047619, 1e-12);
  s.require("variance components retained", fit.mse[0] > fit.g1[0] && fit.g2[0] > 0 && fit.g3[0] > 0);
  s.check("proportional closing model", small_area_inventory(inventory, Period::closing).fit.A - 4 * 83, 1e-9);
  s.check("change model", small_area_inventory(inventory, Period::change).fit.A - 83, 1e-10);
  const auto with_covariate = small_area_inventory(inventory, Period::opening, x);
  s.check("auxiliary trend", with_covariate.fit.beta[1] - 5.6, 1e-10);

  x[90] = {NAN};
  s.require("no missing auxiliary", rejects([&] { small_area_inventory(inventory, Period::opening, x); }));
  x.erase(90);
  s.require("incomplete auxiliary", rejects([&] { small_area_inventory(inventory, Period::opening, x); }));
  x[91] = {1.};
  s.require("wrong region", rejects([&] { small_area_inventory(inventory, Period::opening, x); }));
  h[0].units = 2;
  s.require("no area smoothing of certainty units",
            rejects([&] { small_area_inventory(stratified_inventory(h, plots, 1), Period::opening); }));
}

void allocation(Suite& s) {
  const std::array pilot{PilotStratum{8, 5, 3, 6}, PilotStratum{9, 10}, PilotStratum{15, 3, 2, 8}, PilotStratum{1, 0}};
  double error = 0;
  bool feasible = true;
  for (std::size_t budget = 8; budget <= 24; ++budget) {
    double best = INFINITY;
    for (int a = 3; a <= 6; ++a)
      for (int b = 2; b <= 9; ++b)
        for (int c = 2; c <= 8; ++c)
          if (a + b + c + 1 == static_cast<int>(budget)) {
            const auto variance =
                8. * 8 * 25 * (1. / a - 1. / 8) + 9. * 9 * 100 * (1. / b - 1. / 9) + 15. * 15 * 9 * (1. / c - 1. / 15);
            best = std::min(best, variance);
          }
    const auto result = allocate_plots(pilot, budget);
    const auto& n = result.plots;
    feasible &= n[0] >= 3 && n[0] <= 6 && n[1] >= 2 && n[1] <= 9 && n[2] >= 2 && n[2] <= 8 && n[3] == 1 &&
                n[0] + n[1] + n[2] + n[3] == budget;
    error = std::max(error, std::abs(result.expected_se_per_ha - std::sqrt(best) / 33.));
  }
  s.require("feasible integer allocation", feasible);
  s.check("optimal against exhaustive enumeration", error, 1e-13);
  const auto same = allocate_plots(std::array{PilotStratum{5, 1}, PilotStratum{5, 1}}, 5);
  s.require("stable tie order", same.plots == std::vector<std::size_t>{3, 2});
  s.require("inadequate budget", rejects([&] { allocate_plots(pilot, 7); }));
  s.require("excessive budget", rejects([&] { allocate_plots(pilot, 25); }));
  s.require("invalid pilot SD", rejects([&] { allocate_plots(std::array{PilotStratum{10, NAN}}, 5); }));
  s.require("invalid bounds", rejects([&] { allocate_plots(std::array{PilotStratum{10, 1, 6, 5}}, 5); }));
  s.require("non-census singleton refused", rejects([&] { allocate_plots(std::array{PilotStratum{10, 1, 1}}, 5); }));
  s.require("zero pilot frame", rejects([&] { allocate_plots({}, 0); }));
}

void validate(Suite& s) {
  auto h = frame;
  auto p = selected();
  const auto bad = [&] { return rejects([&] { stratified_inventory(h, p, .25); }); };
  s.require("no frame", rejects([&] { stratified_inventory({}, p, .25); }));
  s.require("invalid unit support", rejects([&] { stratified_inventory(h, p, 0); }));
  h[1].id = 11;
  s.require("duplicate stratum", bad());
  h = frame;
  h[1].units = 0;
  s.require("empty stratum", bad());
  h[1].units = 2;
  s.require("oversample", bad());
  h = frame;
  h[1].map_mean.reset();
  s.require("mixed map frame", bad());
  h = frame;
  h[1].map_mean->closing = NAN;
  s.require("missing map mean", bad());
  h = frame;
  h[0].units = 2;
  s.require("inconsistent census map mean", bad());
  h = frame;
  p[0].id = p.back().id;
  s.require("duplicate plot across strata", bad());
  p = selected();
  p[0].stratum = 100;
  s.require("unknown stratum", bad());
  p = selected();
  p[0].prediction.reset();
  s.require("incomplete prediction", bad());
  p = selected();
  p[0].prediction->opening = NAN;
  s.require("invalid map value", bad());
  p = selected();
  p[0].field.closing = NAN;
  s.require("missing paired field observation", bad());
  p = selected();
  p[0].field.opening = -1;
  s.require("negative field stock", bad());
  p = selected();
  p.erase(p.begin());
  s.require("noncertainty singleton", bad());
  p.erase(p.begin());
  s.require("stratum unrepresented", bad());
}
} // namespace
int main() {
  Suite s;
  example(s);
  enumerate(s);
  edge_cases(s);
  regions(s);
  allocation(s);
  validate(s);
  return s.done();
}
