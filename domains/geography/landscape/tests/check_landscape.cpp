#include <geography/landscape/thresholds.hpp>
#include <calx/verification/check.hpp>
#include <iomanip>
#include <iostream>
#include <string>

using namespace geography::landscape;

static int scene() {
  Field field;
  for (int i = 0; i < 128 * 128; ++i) {
    int present;
    double value;
    if (!(std::cin >> present >> value)) return 2;
    field.push_back(present ? std::optional{value} : std::nullopt);
  }
  std::vector<double> levels;
  for (int i = 3; i <= 16; ++i)
    levels.push_back(i / 20.);
  std::cout << std::setprecision(17);
  for (auto stencil : {Neighbours::sides, Neighbours::sides_and_corners}) {
    Frame f{128, 128, 20, 20, stencil};
    int degree = stencil == Neighbours::sides ? 4 : 8;
    for (auto b : bounds(f, field, levels)) {
      auto a = analyse(f, classify(field, b.threshold));
      std::cout << "level " << degree << " " << b.threshold << " " << a.target << " " << a.patches.size() << " "
                << a.mesh_m2 << " " << a.edge.background_m << " " << a.edge.unknown_m << " " << a.edge.exterior_m;
      for (auto state : {b.observed, b.completed})
        std::cout << " " << state.largest << " " << state.sum_squares << " " << state.horizontal << " " << state.vertical;
      std::cout << "\n";
      if (b.threshold == .5) {
        for (std::size_t i = 0; i < field.size(); ++i)
          if (a.change[i])
            std::cout << "site " << degree << " " << i << " " << a.change[i]->through_pairs << " "
                      << a.change[i]->all_pairs << "\n";
      }
    }
    for (std::size_t side : {1, 4, 8, 16}) {
      auto test = randomization(f, field, levels, {side, side, {}}, 199, 3312);
      std::cout << "blocks " << degree << " " << side << " " << test.movable_blocks << " " << test.movable_sites << " "
                << test.global_p << "\n";
      for (auto p : test.curve)
        std::cout << "test " << degree << " " << side << " " << p.threshold << " " << p.observed << " " << p.pooled_mean
                  << " " << p.pooled_sd << " " << p.standardized << " " << p.pointwise_p << " " << p.adjusted_p << "\n";
    }
  }
  return 0;
}

int main(int argc, char** argv) {
  if (argc == 2 && std::string(argv[1]) == "--scene") return scene();
  calx::verification::Suite s;
  auto rejects = [&](std::string name, auto fn) {
    try {
      fn();
      s.require(name, false);
    } catch (const std::invalid_argument&) {
      s.require(name, true);
    }
  };
  const Frame frame{3, 4, 5, 10};
  const auto T = Cell::target, B = Cell::background, U = Cell::unknown;
  Map raster = {T, T, U, B, T, B, T, B, B, T, B, B};
  auto a = analyse(frame, raster);
  s.require("patches", a.target == 5 && a.unknown == 1 && a.patches.size() == 3);
  s.require("first patch", a.patches[0].sites == 3 && a.patches[0].first == 0 && a.patches[0].area_m2 == 150);
  s.check("left and top", a.patches[0].edge.exterior_m - 30, 0);
  s.check("unknown contact", a.edge.unknown_m - 15, 0);
  s.check("all exposed", a.edge.total_m() - 120, 0);
  s.check("probability", a.pair_probability - 11. / 144, 1e-15);
  s.check("conditional", *a.conditional_probability - 11. / 25, 1e-15);
  s.check("mesh", a.mesh_m2 - 550. / 12, 1e-14);
  s.require("unknown not a candidate", !a.change[2] && !a.label[2]);
  s.require("corner bottleneck", a.change[0]->through_pairs == 2 && a.change[0]->all_pairs == 7);
  s.require("merge three components once", a.change[5]->through_pairs == 14 && a.change[5]->all_pairs == 25);
  s.require("isolated deletion", a.change[6]->through_pairs == 0 && a.change[6]->all_pairs == 1);
  s.require("isolated addition", a.change[3]->through_pairs == 0 && a.change[3]->all_pairs == 1);
  auto diagonal = frame;
  diagonal.neighbours = Neighbours::sides_and_corners;
  auto d = analyse(diagonal, raster);
  s.require("diagonal access", d.patches.size() == 1 && d.sum_squares == 25 && d.edge.total_m() == a.edge.total_m());
  s.require("corner now redundant", d.change[0]->through_pairs == 0);
  s.require("empty map", !analyse(frame, Map(12, U)).conditional_probability);
  s.check("full mesh", analyse(frame, Map(12, T)).mesh_m2 - frame.area_m2(), 0);
  auto path = analyse({1, 50001, 1, 1}, Map(50001, T));
  s.require("long corridor", path.change[25000]->through_pairs == 1250000000);
  // Compare each local influence to a fresh union-find solve, including
  // the individual ordered endpoint pairs lost or gained on the toggle.
  for (auto f : {frame, diagonal}) {
    std::array<int, 12> failures{};
    for (unsigned bits = 0; bits < 4096; ++bits) {
      Map m(12, B);
      pc::Lattice baseline(f.grid());
      for (int i = 0; i < 12; ++i)
        if (bits & (1u << i)) {
          m[i] = T;
          baseline.add(i);
        }
      auto old = analyse(f, m);
      for (int i = 0; i < 12; ++i) {
        pc::Lattice toggle(f.grid());
        for (int j = 0; j < 12; ++j)
          if ((m[j] == T) != (i == j)) toggle.add(j);
        bool removal = m[i] == T;
        const auto before = baseline.counts().sum_squares, after = toggle.counts().sum_squares;
        const auto change = removal ? before - after : after - before;
        auto& larger = removal ? baseline : toggle;
        std::uint64_t endpoints = 1;
        for (int j = 0; j < 12; ++j)
          if (j != i && larger.label(i) == larger.label(j)) endpoints += 2;
        if (before != old.sum_squares || change != old.change[i]->all_pairs ||
            change - endpoints != old.change[i]->through_pairs)
          ++failures[i];
      }
    }
    for (int i = 0; i < 12; ++i)
      s.require("all toggle effects " + std::to_string(i), failures[i] == 0);
  }

  const std::array levels{.6, .2, .5, .5, 2., -1.};
  const Field field = {.4, .9, {}, .5, .1, {}, .3, .6, .3, {}, .7, .55};
  auto extremes = bounds(frame, field, levels);
  s.require("input order and ties", extremes[0].threshold == .6 && extremes[0].observed.sites == 3 &&
                                        extremes[2].observed.sites == 5 &&
                                        extremes[2].observed.sites == extremes[3].observed.sites);
  for (auto b : extremes) {
    bool encloses = true;
    for (unsigned mask = 0; mask < 8; ++mask) {
      Map cells = classify(field, b.threshold);
      int k = 0;
      pc::Lattice grid(frame.grid());
      for (std::size_t i = 0; i < cells.size(); ++i)
        if (cells[i] == T || (cells[i] == U && (mask & (1u << k++)))) grid.add(i);
      auto sample = grid.counts();
      encloses &= b.observed.sum_squares <= sample.sum_squares && sample.sum_squares <= b.completed.sum_squares &&
                  b.observed.largest <= sample.largest && sample.largest <= b.completed.largest &&
                  b.observed.horizontal <= sample.horizontal && sample.horizontal <= b.completed.horizontal &&
                  b.observed.vertical <= sample.vertical && sample.vertical <= b.completed.vertical;
    }
    s.require("every missing-cell completion", encloses);
  }

  const auto r = randomization(frame, field, levels, {}, 199, 123);
  s.require("mobile", r.movable_blocks == 9 && r.movable_sites == 9);
  s.require("ties and searches",
            r.curve[2].pointwise_p == r.curve[3].pointwise_p && r.curve[2].adjusted_p == r.curve[3].adjusted_p);
  auto reordered = levels;
  std::reverse(reordered.begin(), reordered.end());
  const auto reverse = randomization(frame, field, reordered, {}, 199, 123);
  double best = 1;
  for (std::size_t i = 0; i < levels.size(); ++i) {
    const auto& p = r.curve[i];
    const auto& other = reverse.curve[levels.size() - 1 - i];
    s.require("same random numbers", p.standardized == other.standardized && p.adjusted_p == other.adjusted_p);
    s.require("conservative maximum", p.adjusted_p >= p.pointwise_p && p.pointwise_p >= .005 && p.adjusted_p <= 1);
    s.check("observed pair sum", p.observed - analyse(frame, classify(field, levels[i])).pair_probability, 1e-16);
    best = std::min(best, p.adjusted_p);
  }
  s.check("global p", r.global_p - best, 0);
  s.require("saturated levels", r.curve[4].pooled_sd == 0 && r.curve[4].adjusted_p == 1 && r.curve[5].pointwise_p == 1);
  const auto frozen = randomization(frame, field, levels, {3, 4, {}}, 99, 123);
  s.require("too few blocks", frozen.movable_sites == 0 && frozen.global_p == 1 && frozen.curve[0].pooled_sd == 0);
  auto groups = randomization(frame, field, levels, {1, 2, {1, 2, 1, 2, 1, 2}}, 199, 222);
  s.require("only matching masks and strata", groups.movable_blocks == 4 && groups.movable_sites == 6);

  // Two equiprobable orders. Reproduce the randomization law.
  Field two = {1., 1., 0., 1., 1., 1., 0., 0.};
  // Swap middle two cells of the first row. Initially 0,1,3,4,5 are
  // occupied. After exchange 0,2,3,4,5 are occupied.
  Frame small{2, 4, 1, 1};
  Blocks paired{1, 1, {0, 1, 1, 3, 4, 5, 6, 7}};
  const std::array single{.9};
  auto permuted = two;
  std::swap(permuted[1], permuted[2]);
  auto p0 = analyse(small, classify(two, .9)).pair_probability;
  auto p1 = analyse(small, classify(permuted, .9)).pair_probability;
  auto dist = randomization(small, two, single, paired, 123, 555);
  int count = 1;
  for (unsigned sample = 1; sample <= 123; ++sample) {
    calx::random::Stream stream(555, 0x4c414e44u, 0, sample);
    if (stream.below(2) == 1) ++count;
  }
  s.check("independent two-outcome average", dist.curve[0].pooled_mean - (p0 * count + p1 * (124 - count)) / 124, 1e-15);
  s.require("two different values", p0 != p1);
  s.check("single threshold exact tail", dist.global_p - (p0 > p1 ? count / 124. : 1.), 0);

  rejects("wrong dimensions", [&] { analyse(frame, Map(1, T)); });
  rejects("shape overflow", [&] { Frame{1, 2, 1e308, 1}.grid(); });
  rejects("zero height", [&] { Frame{2, 2, 1, 0}.grid(); });
  rejects("bad cell", [&] { analyse(frame, Map(12, Cell(12))); });
  rejects("bad threshold", [&] { classify(field, NAN); });
  rejects("missing thresholds", [&] { bounds(frame, field, {}); });
  rejects("bad field", [&] { bounds(frame, Field(12, INFINITY), levels); });
  rejects("uneven blocks", [&] { randomization(frame, field, levels, {2, 2, {}}, 5, 3); });
  rejects("missing strata", [&] { randomization(frame, field, levels, {1, 2, {1, 2}}, 5, 3); });
  rejects("missing draws", [&] { randomization(frame, field, levels, {}, 0, 3); });
  return s.done();
}
