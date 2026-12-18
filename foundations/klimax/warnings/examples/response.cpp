// Simulated persistence versus changing forcing, common shocks across cases.
#include <calx/random/stream.hpp>
#include <klimax/warnings/evidence.hpp>
#include <iostream>
#include <string_view>

int main() {
  using namespace klimax::warnings;
  constexpr size_t trials = 600, steps = 240, start = 120;
  const std::vector<Prior> predictors{{{.8L}, {1}, 2, 1, 1}, {{.8L}, {1}, 2, 1, .98L}, {{.8L}, {1}, 2, 1, .90L}};
  std::cout << "scenario band any_slope empty_sequence median_first\n";
  for (std::string_view model : {"null", "persistent", "step", "ramp", "scale", "colored"}) {
    size_t band = 0, any = 0, empty = 0;
    Row first;
    for (size_t k = 0; k < trials; ++k) {
      calx::random::Stream rng(1742, 0, k, 0);
      Monitor monitor(.25L, .05L, predictors, {-.5L, .5L}, .01L);
      Real x = 0, force = 0;
      bool unrestricted = false, detected = false, lost = false;
      for (size_t t = 0; t < steps; ++t) {
        Real phi = model == "persistent" ? .92L : .2L, q = 0, sd = 1;
        if (t >= start) {
          if (model == "step") phi = .92L;
          if (model == "ramp") phi += .77L * (t + 1 - start) / (steps - start);
          if (model == "scale") sd = 3;
          if (model == "colored") q = .90L;
        }
        force = q * force + std::sqrt(1 - q * q) * rng.normal();
        const Real lag = x;
        x = phi * lag + sd * force;
        const auto r = monitor.observe(Row{lag}, x);
        if (!detected && r.log_e >= monitor.evidence().threshold()) {
          detected = true;
          first.push_back(t + 1);
        }
        unrestricted |= r.unrestricted_log_e >= monitor.evidence().threshold();
        lost |= r.sequence.empty();
      }
      band += detected;
      any += unrestricted;
      empty += lost;
    }
    std::sort(first.begin(), first.end());
    const auto median = first.empty() ? 0 : (first[(first.size() - 1) / 2] + first[first.size() / 2]) / 2;
    std::cout << model << ' ' << band << ' ' << any << ' ' << empty << ' ' << median << '\n';
  }
}
