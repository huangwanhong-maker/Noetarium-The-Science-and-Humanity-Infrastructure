#include "cases.hpp"
#include <tides/surges.hpp>

namespace {
void water(Suite& s) {
  std::vector<Level> v{{0, 1, 1},   {1, 0, 0}, {2, 0, 0}, {3, 2, 1.8}, {4, 1, 2.5},
                       {5, 0, 1.9}, {6, 2, 2}, {7, 2, 1}, {8, 0, 3},   {9, 1, 1}};
  auto a = cycles(v, 1);
  s.require("prefix and suffix", a.uncovered_samples == 2 && a.cycles.size() == 2);
  const auto& c = a.cycles[0];
  s.require("first of a low plateau", c.begin == 1 && c.end == 5 && c.predicted.index == 3);
  const auto& x = c.surge.value();
  s.require("later interior peak", !x.boundary_peak && x.observed.index == 4);
  s.check("lag", x.lag - 1, 0);
  s.check("skew", x.skew - .5, 0);
  s.check("different times", x.at_high + .2, 1e-15);
  s.check("maximum simultaneous residual", x.max_residual.height - 1.9, 0);
  s.require("earliest high", a.cycles[1].predicted.index == 6);
  s.require("observed boundary ties flagged", a.cycles[1].surge->boundary_peak);
  v[5].observed.reset();
  auto b = cycles(v, 1);
  for (auto& q : b.cycles)
    s.require("missing common low", q.missing && !q.gap && !q.surge);
  v[5].observed = 1;
  v[6].hour = 6.5;
  auto gap = cycles(v, 1);
  s.require("long gap only suppresses affected interval",
            gap.cycles[0].surge && gap.cycles[1].gap && !gap.cycles[1].surge);
  s.require("no complete cycle", cycles(std::span(v).first(6), 1).cycles.empty());
  s.require("no gaps permitted", rejects([&] { cycles(v, 0); }));
  s.require("nonfinite prediction", rejects([&] {
              v[6].prediction = NAN;
              cycles(v, 1);
            }));
}
void audit(Suite& s, const std::vector<Atom>& x, const std::vector<Atom>& y, double t, const Extremum& plan) {
  Vector r(x.size()), c(y.size());
  double p = 0;
  for (auto z : plan.joint) {
    r.at(z.tide) += z.probability;
    c.at(z.surge) += z.probability;
    if (x[z.tide].value + y[z.surge].value > t) p += z.probability;
  }
  s.check("witness probability", p - plan.probability, 1e-14);
  s.require("sparse witness", plan.joint.size() < r.size() + c.size());
  for (bool row : {false, true}) {
    const auto& a = row ? x : y;
    const auto& sums = row ? r : c;
    double mass = 0, err = 0;
    for (auto z : a)
      mass += z.weight;
    for (std::size_t i = 0; i < a.size(); ++i)
      err += std::abs(sums[i] - a[i].weight / mass);
    s.check("matching marginal", err, 1e-14);
  }
}
void bounds(Suite& s) {
  for (int z = 1; z <= 16; ++z) {
    std::vector<Atom> x{{double(z % 5), 1}, {-1, 2}, {double(z % 3), 4}};
    std::vector<Atom> y{{0, 9}, {1, 3}, {double(-z % 4), 6}, {2, 3}};
    Vector a, b;
    for (auto q : x)
      a.insert(a.end(), static_cast<int>(q.weight), q.value);
    for (auto q : y)
      b.insert(b.end(), static_cast<int>(q.weight / 3), q.value);
    std::sort(b.begin(), b.end());
    for (double t : {-3., -1., 0., .5, 1., 2., 3., 6.}) {
      auto u = exposure(x, y, t);
      double p = 0, e = 0;
      for (double q : a)
        for (double r : b) {
          p += (q + r > t);
          e += std::max(q + r - t, 0.);
        }
      s.check("independence", u.independent - p / 49, 1e-15);
      s.check("mean excess", u.independent_excess - e / 49, 1e-15);
      int lo = 7, hi = 0;
      do {
        int n = 0;
        for (int i = 0; i < 7; ++i)
          n += (a[i] + b[i] > t);
        lo = std::min(lo, n);
        hi = std::max(hi, n);
      } while (std::next_permutation(b.begin(), b.end()));
      s.check("min over permutations", u.lower.probability - lo / 7., 1e-15);
      s.check("max over permutations", u.upper.probability - hi / 7., 1e-15);
      audit(s, x, y, t, u.lower);
      audit(s, x, y, t, u.upper);
    }
  }
  std::array a{Atom{1}, Atom{0, 2}};
  s.require("empty marginal", rejects([&] { exposure(a, {}, 0); }));
  s.require("finite threshold", rejects([&] { exposure(a, a, INFINITY); }));
  a[1].weight = 0;
  s.require("zero mass", rejects([&] { exposure(a, a, 0); }));
}
} // namespace
int main() {
  Suite s;
  water(s);
  bounds(s);
  return s.done();
}
