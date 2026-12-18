#include <ecology/forest/lidar.hpp>
#include "common.hpp"

#include <array>
#include <cmath>
#include <random>

namespace {
using namespace ecology::forest;
constexpr Grid grid{0, 0, 1, 2, 2};

std::vector<LaserReturn> example() {
  return {{100, 1, 3, .98, .1, 120, 100},   {100, 2, 3, 1.01, .1, 111, 101}, {100, 3, 3, 1.02, .1, 102, 101},
          {101, 1, 1, .1, .1, 100, 100.25}, {102, 1, 3, .2, .1, 108, 100},   {102, 2, 3, .2, .1, 104, 100},
          {102, 3, 3, .2, .1, 100, 100},    {103, 1, 2, 1, .3, 22, 10},      {103, 2, 2, 1, .3, 11, 10},
          {104, 1, 1, 0, 1, 12, 10}};
}

void profile(Suite& s) {
  auto cloud = example();
  const LidarOptions o{2, {0, .25, .5, .75, .95, 1}, {5, 10, 20}};
  const auto r = lidar_metrics(grid, cloud, o);
  s.require("pulses and return counts", r.pulses == 5 && r.returns == 10 && r.below_terrain == 1 && r.canopy_returns == 5);
  s.require("first location owns pulse", r.pulses_by_cell == std::vector<std::size_t>{3, 1, 1, 0});
  s.check("first cover includes singles", r.first_cover - .6, 1e-15);
  s.check("all return ratio", r.all_cover - .5, 1e-15);
  s.check("first ratio in mixed cell", r.cover[0] - 2. / 3, 0);
  s.require("grid boundaries", r.cover[1] == 1 && r.cover[2] == 0 && r.occupied_cells == 3);
  s.require("measured canopy heights", r.maximum_height[0] == 20 && r.maximum_height[1] == 12 && r.maximum_height[2] == 0);
  s.require("unobserved retained as such", std::isnan(r.maximum_height[3]) && std::isnan(r.cover[3]));
  s.require("edges included on left", r.layer_counts == std::vector<std::size_t>{1, 1, 2, 1});
  // NumPy reference in reference.py
  s.check("height mean", r.mean_height - 10.8, 1e-14);
  s.check("population standard deviation", r.sd_height - 5.30659966456864, 1e-14);
  s.check("height entropy", r.layer_entropy - 1.3321790402101223, 1e-14);
  s.check("effective layers", r.effective_layers - 3.7892914162759954, 1e-14);
  std::array q{4., 8., 10., 12., 18.4, 20.};
  double error = 0;
  for (std::size_t j = 0; j < q.size(); ++j)
    error = std::max(error, std::abs(q[j] - r.quantiles[j]));
  s.check("linear canopy quantiles", error, 1e-14);
  auto e = lidar_exposure(r, std::array{30., 10., 40., 20.}, {0, .5, 2. / 3, 1});
  s.check("population represented", e.observed.weight - 80, 0);
  s.check("gap in population support", e.unsurveyed_weight - 20, 0);
  s.check("observed population cover", e.observed.mean - .375, 1e-14);
  s.check("full mean if all unknown open", e.full_mean_min - .3, 1e-14);
  s.check("full mean if all unknown covered", e.full_mean_max - .5, 1e-14);
  s.check("strict threshold", e.observed.share_below[2] - .5, 1e-14);
  s.check("strict zero", e.full_below_max[0], 0);
  s.check("lower vulnerable share", e.full_below_min[1] - .4, 1e-14);
  s.check("upper vulnerable share", e.full_below_max[3] - .9, 1e-14);
  std::mt19937 gen(42);
  bool invariant = true;
  for (int i = 0; i < 100; ++i) {
    std::shuffle(cloud.begin(), cloud.end(), gen);
    for (auto& pt : cloud) {
      pt.elevation += 10;
      pt.terrain += 10;
    }
    const auto p = lidar_metrics(grid, cloud, o);
    invariant &= p.first_cover == r.first_cover && p.quantiles == r.quantiles && p.layer_counts == r.layer_counts &&
                 p.maximum_height[1] == r.maximum_height[1] && p.sd_height == r.sd_height;
  }
  s.require("permutation and vertical datum invariance", invariant);
}

void sparse(Suite& s) {
  const auto none = lidar_metrics(grid, {});
  s.require("tile without observations", !none.pulses && std::isnan(none.first_cover) && std::isnan(none.all_cover));
  auto e = lidar_exposure(none, std::array{1., 1., 1., 1.}, {.25});
  s.require("unobserved population", std::isnan(e.observed.mean) && std::isnan(e.observed.share_below[0]) &&
                                         e.full_mean_min == 0 && e.full_mean_max == 1 && e.full_below_min[0] == 0 &&
                                         e.full_below_max[0] == 1);
  LidarOptions o;
  o.cutoff = 20;
  const auto open = lidar_metrics(grid, example(), o);
  s.require("all below threshold", !open.canopy_returns && open.all_cover == 0 && open.maximum_height[0] == 0);
  s.require("no canopy distribution",
            std::isnan(open.mean_height) && std::isnan(open.quantiles[2]) && std::isnan(open.layer_entropy));
  o.cutoff = 19;
  const auto single = lidar_metrics(grid, example(), o);
  s.require("one canopy return", single.mean_height == 20 && single.sd_height == 0 && single.effective_layers == 1);
  // Four binary cells also admit an exact centre-of-cell crown calculation.
  std::vector<LaserReturn> cloud;
  std::vector<Disc> trees{{.5, .5, .4}, {1.5, 1.5, .4}};
  for (unsigned k = 0; k < 4; ++k)
    cloud.push_back({k, 1, 1, k % 2 + .5, k / 2 + .5, (k == 0 || k == 3) ? 10. : 0., 0});
  const auto r = lidar_metrics(grid, cloud);
  s.require("same support as disc centres", r.cover == crown_cover(grid, trees, 1));
  e = lidar_exposure(r, std::array{2., 3., 7., 8.}, {.5});
  s.require("complete survey collapses bounds", e.full_mean_min == e.full_mean_max && e.full_mean_min == .5);
}

void validate(Suite& s) {
  auto x = example();
  auto bad = [&] { return rejects([&] { lidar_metrics(grid, x); }); };
  x[2].order = 1;
  s.require("duplicate order", bad());
  x = example();
  x[1].count = 4;
  s.require("inconsistent length", bad());
  x = example();
  x[0].count = 0;
  s.require("zero count", bad());
  x = example();
  x[1].pulse = 300;
  s.require("missing echo", bad());
  x = example();
  x.push_back(x.back());
  s.require("repeated pulse ID", bad());
  x = example();
  x.back().count = 2;
  s.require("clipped pulse", bad());
  x = example();
  x[0].x = 2;
  s.require("grid upper edge", bad());
  x = example();
  x[0].y = -.001;
  s.require("grid lower edge", bad());
  x = example();
  x[2].terrain = NAN;
  s.require("missing terrain", bad());
  x = example();
  x[2].x = INFINITY;
  s.require("nonfinite later echo", bad());
  s.require("zero grid width", rejects([&] { lidar_metrics({0, 0, 0, 1, 1}, {}); }));
  s.require("cell count overflow",
            rejects([&] { lidar_metrics({0, 0, 1, std::numeric_limits<std::size_t>::max(), 2}, {}); }));
  s.require("bad quantile", rejects([&] { lidar_metrics(grid, {}, {1, {1.1}, {}}); }));
  s.require("bad cutoff", rejects([&] { lidar_metrics(grid, {}, {-1, {}, {}}); }));
  s.require("repeated edge", rejects([&] { lidar_metrics(grid, {}, {2, {}, {10, 10}}); }));
  s.require("edge below cutoff", rejects([&] { lidar_metrics(grid, {}, {2, {}, {1}}); }));
  auto r = lidar_metrics(grid, example());
  s.require("wrong population shape", rejects([&] { lidar_exposure(r, std::array{1.}, {}); }));
  s.require("negative population", rejects([&] { lidar_exposure(r, std::array{1., 2., 3., -1.}, {}); }));
  s.require("empty population", rejects([&] { lidar_exposure(r, std::array{0., 0., 0., 0.}, {}); }));
  s.require("bad threshold", rejects([&] { lidar_exposure(r, std::array{1., 1., 1., 1.}, {NAN}); }));
}
} // namespace
int main() {
  Suite s;
  profile(s);
  sparse(s);
  validate(s);
  return s.done();
}
