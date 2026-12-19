#include "reference.hpp"

int main() {
  Suite s;
  for (const auto& sets :
       {basins, Partition{source, source, target, target}, Partition{interior, target, source, interior}}) {
    for (std::size_t h = 0; h <= 6; ++h) {
      auto c = sample();
      c.step.resize(h);
      Reference ref(c, sets);
      const auto f = excursions(c, sets);
      compare(s, f.count, ref.count);
      compare(s, f.duration, ref.duration);
      compare(s, f.returned, ref.returned);
      compare(s, f.pending, ref.pending);
      const auto g = paths(c, sets);
      s.check("mean", f.mean - g.expected_count, 2e-13);
      s.check("duration total", sum(f.duration) - f.mean, 2e-13);
      double steps = 0, var = 0;
      for (std::size_t i = 0; i <= h; ++i)
        steps += i * f.duration[i];
      for (std::size_t i = 0; i < ref.count.size(); ++i)
        var += ref.count[i] * (i - f.mean) * (i - f.mean);
      s.check("variance", f.variance - var, 2e-13);
      s.check("steps", steps - g.expected_steps, 2e-13);
    }
  }
  Chain alternating{{1, 0}, std::vector<Table>(51, {{0, 1}, {1, 0}})};
  auto f = excursions(alternating, {source, target});
  s.check("upper edge", f.count.back() - 1., 0.);
  s.check("adjacent", f.duration[1] - 26., 0.);
  s.check("deterministic", f.variance, 0.);
  return s.done();
}
