#include <ecology/distributions/spatial.hpp>
#include <calx/verification/check.hpp>
#include <array>
#include <random>

namespace {
using namespace ecology::distributions;
using calx::verification::Suite;
template <class F> bool rejects(F f) {
  try {
    f();
  } catch (const std::invalid_argument&) {
    return true;
  }
  return false;
}
void blocks(Suite& s) {
  std::vector<Point> p;
  for (int i = 0; i < 50; ++i)
    for (int j = 0; j < 10; ++j)
      p.push_back({i + .5, j + .5});
  for (int i = 0; i < 5; ++i) {
    const double a = i * 10.;
    auto r = holdout(p, {a, 0, a + 10, 10}, 2);
    s.require("ten columns withheld", r.test.size() == 100);
    s.require("one or two buffers", r.buffer.size() == (i == 0 || i == 4 ? 20 : 40));
    for (auto k : r.train)
      if (std::abs(p[k].x - a - 5) < 7) throw std::logic_error("buffer crossing");
  }
  const std::array corners{Point{0, 0}, Point{2, 2}, Point{2.5, 2.5}, Point{2.9, 2.9}};
  auto r = holdout(corners, {0, 0, 2, 2}, 1);
  s.require("round corner", r.buffer.size() == 2 && r.train.size() == 1);
  s.require("zero area", rejects([&] { holdout(p, {0, 0, 0, 1}, 0); }));
  s.require("empty training set", rejects([&] { holdout(p, {0, 0, 20, 20}, 100); }));
}
void counts(Suite& s) {
  const std::array radii{0., 1., 2., 3., 5., 6.5, 7.8};
  Rectangle w{1, -2, 11, 6};
  std::array data{Stem{{2, -1}, .2}, Stem{{5, 3}, .5}, Stem{{5, 3}, .1}};
  auto z = clustering(w, data, radii);
  s.check("coincident pair", z[0].k - 2 / (.5 * .1 * 80), 1e-15);
  s.require("inclusive radius", z[4].pairs == 3 && z[3].pairs == 1);
  s.check("unequal weights and overlap", z[4].k - z[0].k - 2 * (1 / .1 + 1 / .02) / (7 * 4), 1e-14);
  s.require("edge disallowed", rejects([&] { clustering(w, data, std::array{8.}); }));
  s.require("bad radius order", rejects([&] { clustering(w, data, std::array{2., 1.}); }));
  data[0].position.x = 11;
  s.require("upper edge excluded", rejects([&] { clustering(w, data, radii); }));
  std::mt19937 rng(17);
  std::uniform_real_distribution<double> u(0, 1);
  for (int n = 2; n <= 38; n += 3) {
    std::vector<Stem> v;
    for (int j = 0; j < n; ++j)
      v.push_back({{1 + 10 * u(rng), -2 + 8 * u(rng)}, .4 + .6 * u(rng)});
    auto r = clustering(w, v, radii, Reference::fixed_total);
    for (auto q : r) {
      double k = 0;
      int count = 0;
      for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
          if (i != j) {
            auto a = v[i].position, b = v[j].position;
            if (std::hypot(a.x - b.x, a.y - b.y) > q.radius) continue;
            auto lx = 10 + std::min(a.x, b.x) - std::max(a.x, b.x);
            auto ly = 8 + std::min(a.y, b.y) - std::max(a.y, b.y);
            k += 1 / (lx * ly * v[i].intensity * v[j].intensity);
            ++count;
          }
      k *= double(n) / (n - 1);
      s.require("all directed pairs", 2 * q.pairs == static_cast<std::size_t>(count));
      s.check("translation formula", q.k - k, 2e-11);
      s.check("centered L", q.centered_l + q.radius - std::sqrt(k / std::numbers::pi), 3e-13);
    }
  }
}
} // namespace
int main() {
  Suite s;
  blocks(s);
  counts(s);
  return s.done();
}
