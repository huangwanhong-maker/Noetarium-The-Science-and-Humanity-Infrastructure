#include "reference.hpp"

int main() {
  Suite s;
  auto c = sample();
  Table y(7, Vector(4, 1));
  y[0] = {1, .5, 0, .25};
  y[2] = {0, 0, 1, 0};
  y[6] = {0, .4, .5, 1};
  auto law = condition(c, y);
  Reference ref(c, basins, y);
  s.check("evidence", law.log_evidence - std::log(ref.z), 1e-12);
  auto f = paths(law.posterior, basins);
  auto e = excursions(law.posterior, basins);
  compare(s, e.count, ref.count, ref.z);
  compare(s, e.duration, ref.duration, ref.z);
  for (std::size_t t = 0; t <= 6; ++t) {
    compare(s, f.marginal[t], ref.marginal[t], ref.z);
    if (t < 6)
      for (int i = 0; i < 4; ++i)
        compare(s, f.flux[t][i], ref.flow[t][i], ref.z);
  }
  auto g = count_gradient(c, basins);
  for (std::size_t t = 0; t < c.step.size(); ++t) {
    for (int i = 0; i < 4; ++i) {
      s.check("row shift", sum(g[t][i]), 1e-15);
      for (int j = 0; j < 4; ++j) {
        auto change = [&](double delta) {
          auto cp = c;
          auto& row = cp.step[t][i];
          row[j] *= std::exp(delta);
          const double z = sum(row);
          for (auto& x : row)
            x /= z;
          return paths(cp, basins).expected_count;
        };
        s.check("derivative", g[t][i][j] - (change(.0001) - change(-.0001)) / .0002, 1.e-10);
      }
    }
  }
  for (auto& row : y)
    for (auto& w : row)
      w *= 1e-200;
  auto small = condition(c, y);
  s.check("scale factors", small.log_evidence - law.log_evidence - 7 * std::log(1.e-200), 2e-12);
  compare(s, excursions(small.posterior, basins).count, e.count);
  y[0].assign(4, 0.);
  s.require("impossible", rejects<std::domain_error>([&] { condition(c, y); }));
  y[0][0] = -1.;
  s.require("negative", rejects([&] { condition(c, y); }));
  y.pop_back();
  s.require("length", rejects([&] { condition(c, y); }));
  return s.done();
}
