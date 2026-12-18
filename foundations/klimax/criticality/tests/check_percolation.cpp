#include <klimax/criticality/percolation.hpp>
#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>
#include <bit>
#include <iomanip>
#include <iostream>
#include <queue>
#include <string>

using namespace klimax::criticality::percolation;

// Flood fill from scratch. Lift all paths, then compute the rank by
// determinants of residual vectors (no union-find or vector reduction).
static Clusters fill(Grid g, unsigned mask) {
  Clusters answer;
  const int w = int(g.columns), h = int(g.rows);
  std::vector<bool> seen(g.size());
  std::vector<int> x(g.size()), y(g.size());
  for (int seed = 0; seed < w * h; ++seed) {
    if (!((mask >> seed) & 1) || seen[seed]) continue;
    std::queue<int> q;
    q.push(seed);
    seen[seed] = true;
    int min_x = w, max_x = -1, min_y = h, max_y = -1, dx = 0, dy = 0;
    std::size_t size = 0;
    bool horizontal = false, vertical = false;
    while (!q.empty()) {
      auto i = q.front();
      q.pop();
      ++size;
      min_x = std::min(min_x, i % w);
      max_x = std::max(max_x, i % w);
      min_y = std::min(min_y, i / w);
      max_y = std::max(max_y, i / w);
      answer.perimeter += 4;
      for (int j = 0; j < w * h; ++j) {
        if (!((mask >> j) & 1) || i == j) continue;
        int a = j % w - i % w, b = j / w - i / w;
        if (g.boundary == Boundary::torus) {
          if (std::abs(a) == w - 1) a = a > 0 ? -1 : 1;
          if (std::abs(b) == h - 1) b = b > 0 ? -1 : 1;
        }
        if (std::abs(a) > 1 || std::abs(b) > 1) continue;
        if (a && b && g.neighbours == Neighbours::sides) continue;
        if (!a || !b) --answer.perimeter;
        if (i < j) ++answer.links;
        if (!seen[j]) {
          seen[j] = true;
          x[j] = x[i] + a;
          y[j] = y[i] + b;
          q.push(j);
        } else {
          auto u = x[i] + a - x[j], v = y[i] + b - y[j];
          horizontal |= u != 0;
          vertical |= v != 0;
          if (u * dy != v * dx) answer.rank_two = true;
          if (u || v) {
            dx = u;
            dy = v;
          }
        }
      }
    }
    if (g.boundary == Boundary::open) {
      horizontal = min_x == 0 && max_x == w - 1;
      vertical = min_y == 0 && max_y == h - 1;
    }
    answer.sites += size;
    answer.sum_squares += size * size;
    answer.largest = std::max(answer.largest, size);
    ++answer.components;
    answer.horizontal |= horizontal;
    answer.vertical |= vertical;
    if (horizontal || vertical) {
      ++answer.crossing_components;
      answer.crossing_sites += size;
      answer.crossing_squares += size * size;
    }
  }
  return answer;
}

static bool same(Clusters a, Clusters b) {
  return a.sites == b.sites && a.components == b.components && a.largest == b.largest && a.sum_squares == b.sum_squares &&
         a.perimeter == b.perimeter && a.links == b.links && a.horizontal == b.horizontal && a.vertical == b.vertical &&
         a.rank_two == b.rank_two && a.crossing_sites == b.crossing_sites && a.crossing_squares == b.crossing_squares &&
         a.crossing_components == b.crossing_components;
}

static int reference() {
  std::cout << std::setprecision(17);
  for (std::size_t side : {3, 6, 12, 24, 48}) {
    calx::random::Stream stream(12345678, 0, 0, std::uint32_t(side));
    const Grid grid{side, side, Boundary::torus};
    const auto trials = simulate(grid, 4096, stream);
    for (auto e : trials)
      std::cout << "trial " << side << " " << e.first << " " << e.second << "\n";
    auto result = solve(grid, trials);
    auto s = result.sectors;
    std::cout << "root " << side << " " << result.probability << " " << result.standard_error << " " << s.zero << " "
              << s.one << " " << s.two << " " << s.polynomial.slope << "\n";
  }
  return 0;
}

int main(int argc, char** argv) {
  if (argc == 2 && std::string(argv[1]) == "--reference") return reference();
  calx::verification::Suite s;
  auto rejects = [&](std::string name, auto fn) {
    try {
      fn();
      s.require(name, false);
    } catch (const std::logic_error&) {
      s.require(name, true);
    }
  };
  calx::random::Stream generator(127, 0, 1, 2);
  for (auto boundary : {Boundary::open, Boundary::torus})
    for (auto stencil : {Neighbours::sides, Neighbours::sides_and_corners}) {
      Grid g{3, 4, boundary, stencil};
      std::string tag =
          std::string(boundary == Boundary::open ? "open " : "periodic ") + (stencil == Neighbours::sides ? "4" : "8");
      std::vector<std::size_t> order(g.size());
      std::iota(order.begin(), order.end(), 0);
      std::array<unsigned, 13> errors{};
      for (unsigned mask = 0; mask < 1U << g.size(); ++mask) {
        for (std::size_t k = order.size(); k > 1; --k)
          std::swap(order[k - 1], order[generator.below(k)]);
        Lattice lattice(g);
        for (auto i : order)
          if (mask & (1U << i)) lattice.add(i);
        if (!same(lattice.counts(), fill(g, mask))) ++errors[std::popcount(mask)];
      }
      for (std::size_t i = 0; i < errors.size(); ++i)
        s.require(tag + " all maps at mass " + std::to_string(i), errors[i] == 0);
    }
  Lattice strip({1, 4});
  s.require("singleton height", strip.add(1).vertical);
  s.require("vertical crossings separate", strip.add(3).crossing_components == 2);
  s.require("merge crossings", strip.add(2).crossing_components == 1);
  s.require("open both axes", strip.add(0).horizontal);
  const Grid torus{4, 4, Boundary::torus};
  Lattice line(torus);
  line.add(0);
  s.require("seam has no winding", !line.add(3).crosses());
  s.require("lifted component", line.label(3) == line.label(0));
  s.require("missing label", !line.label(1));
  line.add(1);
  const auto row = line.add(2);
  s.require("wrap x only", row.horizontal && !row.vertical && !row.rank_two);
  s.require("one cycle", row.cycle_rank() == 1);
  s.require("empty finite mass", !row.finite_mean_mass());
  line.add(8);
  s.check("mean finite mass", *line.add(9).finite_mean_mass() - 2, 0);
  line.add(4);
  s.require("second independent dimension", line.add(12).rank_two);
  Lattice diagonal({4, 4, Boundary::torus, Neighbours::sides_and_corners});
  for (auto i : {0, 5, 10, 15})
    diagonal.add(i);
  auto wind = diagonal.counts();
  s.require("diagonal in both axes is one generator", wind.horizontal && wind.vertical && !wind.rank_two);
  std::array<std::optional<double>, 6> map = {1., 1., std::nullopt, -1., 0., 1.};
  auto levels = sweep({2, 3}, map);
  s.require("ties together", levels.size() == 3 && levels[0].clusters.sites == 3 && levels[0].clusters.components == 2);
  s.require("directed threshold", levels[1].threshold == 0 && levels[1].clusters.horizontal);
  s.require("missing cell never added", levels.back().clusters.sites == 5);
  s.require("empty mask", sweep({2, 2}, std::vector<std::optional<double>>(4)).empty());

  std::vector<double> means(10001);
  for (std::size_t i = 1; i < means.size(); ++i)
    means[i] = double(i) * double(i - 1) / 99990000.;
  for (double p : {0., 1.e-16, .19, .5, .731, .9999999999, 1.}) {
    auto r = convolve(means, p);
    s.check("Bernstein p^2", r.value - p * p, 2e-15);
    s.check("Bernstein slope", r.slope - 2 * p, 1e-12);
  }
  auto constant = convolve(std::array{2.}, .65);
  s.require("zero degree", constant.value == 2 && constant.slope == 0);
  // Complementary site configurations on the matching lattice exchange the
  // zero and rank-two sectors. Reversing the addition order complements sets.
  const Grid matching{4, 4, Boundary::torus, Neighbours::sides_and_corners};
  std::vector<Wrapping> plain, other;
  std::vector<std::size_t> order(torus.size());
  std::iota(order.begin(), order.end(), 0);
  unsigned mismatches = 0;
  for (unsigned i = 0; i < 1200; ++i) {
    for (auto k = order.size(); k > 1; --k)
      std::swap(order[k - 1], order[generator.below(k)]);
    auto a = winding_counts(torus, order);
    std::reverse(order.begin(), order.end());
    auto b = winding_counts(matching, order);
    if (a.first + b.second != 17 || a.second + b.first != 17) ++mismatches;
    plain.push_back(a);
    other.push_back(b);
  }
  s.require("complementary sector boundaries", mismatches == 0);
  auto root = solve(torus, plain), dual = solve(matching, other);
  s.check("dual critical probabilities", root.probability + dual.probability - 1, 2e-15);
  s.check("dual error", root.standard_error - dual.standard_error, 2e-15);
  s.check("dual slopes", root.sectors.polynomial.slope - dual.sectors.polynomial.slope, 2e-14);
  s.check("bracketed root", root.sectors.polynomial.value, 1e-14);
  s.require("physical uncertainties", root.standard_error > 0 && root.standard_error < .01);
  for (double p : {0., .1, .45, .6, .8, 1.}) {
    auto x = estimate(torus, plain, p);
    auto y = estimate(matching, other, 1 - p);
    s.check("sum of sectors", x.zero + x.one + x.two - 1, 1e-15);
    s.check("dual polynomial", x.polynomial.value + y.polynomial.value, 1e-15);
    s.check("dual one", x.one - y.one, 1e-15);
    s.require("monotone", x.polynomial.slope >= 0);
  }
  const std::array rare{Wrapping{4, 8}, Wrapping{4, 8}};
  auto small = estimate(torus, rare, 1e-9);
  s.check("rare rank-one sector", small.one / 1.82e-33 - 1., 1.e-7);
  s.require("no simulated variance with identical outcomes", small.standard_error == 0);
  auto sample = simulate(torus, 100, generator);
  s.require("generated trials", sample.size() == 100);
  rejects("size", [] { Grid{0, 0}.size(); });
  rejects("overflow", [] { Grid{std::numeric_limits<std::size_t>::max(), 4}.size(); });
  rejects("torus loops", [] { Grid{2, 3, Boundary::torus}.size(); });
  rejects("duplicate", [&] { line.add(0); });
  rejects("outside", [&] { line.add(16); });
  rejects("dimension", [&] { sweep({2, 4}, map); });
  map[4] = NAN;
  rejects("nonfinite", [&] { sweep({2, 3}, map); });
  rejects("empty", [] { convolve({}, .5); });
  rejects("infinite", [] { convolve(std::array{INFINITY * 1.}, .3); });
  rejects("probability", [] { binomial_weights(100, -.01); });
  rejects("nan", [] { binomial_weights(0, NAN); });
  rejects("bad winding order", [&] { estimate(torus, std::array{Wrapping{3, 2}, Wrapping{1, 1}}, .4); });
  rejects("single trial", [&] { solve(torus, std::array{Wrapping{3, 4}}); });
  rejects("open", [&] { simulate({3, 3}, 100, generator); });
  rejects("wrong permutation length", [&] { winding_counts(torus, std::array<std::size_t, 1>{1}); });
  order.front() = order.back();
  rejects("invalid permutation", [&] { winding_counts(torus, order); });
  return s.done();
}
