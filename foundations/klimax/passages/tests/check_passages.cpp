#include "reference.hpp"

int main() {
  Suite s;
  auto c = sample();
  auto f = paths(c, basins);
  Reference r(c, basins);
  double visits = 0;
  for (std::size_t t = 0; t <= c.step.size(); ++t) {
    compare(s, f.marginal[t], r.marginal[t]);
    compare(s, f.occupancy[t], r.inside[t]);
    visits += sum(f.occupancy[t]);
    for (std::size_t i = 0; i < 4; ++i) {
      s.check("next", f.next_target[t][i] * f.marginal[t][i] - r.next[t][i], 2e-13);
      s.check("last", f.last_source[t][i] * f.marginal[t][i] - r.last[t][i], 2e-13);
      if (t < c.step.size()) {
        compare(s, f.flux[t][i], r.flow[t][i]);
        if (basins[i] == interior) s.check("flow balance", sum(f.flux[t][i]) - f.occupancy[t][i], 1e-14);
      }
    }
  }
  s.check("boundary balance", sum(f.exits) - sum(f.entries), 1e-14);
  s.check("time", visits + f.expected_count - f.expected_steps, 1e-14);
  auto v = first_visit(c, basins);
  compare(s, v.source, r.arrive_a);
  compare(s, v.target, r.arrive_b);
  s.check("censored", v.unresolved - r.unresolved, 1e-14);
  s.check("conservation", sum(v.source) + sum(v.target) + v.unresolved - 1, 1e-14);
  Chain point{{0, 1, 0, 0}, {}};
  s.check("zero horizon", first_visit(point, basins).unresolved - 1, 0.);
  s.check("undefined off support", paths(point, basins).last_source[0][0], 0.);
  s.require("bad sets", rejects([&] { paths(c, {source, target}); }));
  s.require("need target", rejects([&] { paths(c, Partition(4, source)); }));
  c.step[0][1].pop_back();
  s.require("short row", rejects([&] { paths(c, basins); }));
  c = sample();
  c.initial[2] = NAN;
  s.require("invalid probability", rejects([&] { paths(c, basins); }));
  c = sample();
  c.step[1][2][1] += .01;
  s.require("leak", rejects([&] { paths(c, basins); }));
  return s.done();
}
