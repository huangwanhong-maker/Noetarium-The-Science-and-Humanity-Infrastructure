// One alchemical leg. The Python adapter reads the archived XVG files,
// supplies the cross-state reduced energies, then checks all results.
#include <molecular_science/reweighting/uncertainty.hpp>

#include <array>
#include <iostream>
#include <iomanip>

namespace {
using namespace molecular_science::reweighting;
template <class T> T read() {
  T x;
  if (!(std::cin >> x)) throw std::invalid_argument("expected numeric solvation table");
  return x;
}
void line(View v) {
  for (double x : v)
    std::cout << x << " ";
  std::cout << "\n";
}
} // namespace

int main() {
  std::ios::sync_with_stdio(false);
  const auto k = read<std::size_t>();
  std::vector<Trajectory> runs;
  std::size_t n = 0;
  for (std::size_t i = 0; i < k; ++i) {
    runs.push_back({read<std::size_t>(), {i}});
    n += runs.back().frames;
  }
  Rows u(k, Values(n));
  for (auto& row : u)
    for (double& v : row)
      v = read<double>();
  Values lambda(k), native(n);
  for (auto& x : lambda)
    x = read<double>();
  for (auto& x : native)
    x = read<double>();
  const Ensemble fit(u, runs, Options{1.e-12});
  const auto end = fit.state(k - 1);
  const auto ti = integration(fit, lambda, native);
  const std::array quantities{end, ti, difference(end, ti)};
  const auto start_weights = fit.target(u.front()).support;
  const auto end_weights = fit.target(u.back()).support;
  std::cout << std::setprecision(17);
  line(fit.free_energies());
  line(Values{fit.gap(), fit.error(), double(fit.iterations()), start_weights.effective_count,
              end_weights.effective_count});
  line(start_weights.fraction);
  line(end_weights.fraction);
  line(Values{ti.value, quantities.back().value});
  for (std::size_t width : {1, 10, 50, 200}) {
    const auto s = covariance(fit, quantities, width);
    Values row{double(width), s.standard_error(0), s.standard_error(1), s.standard_error(2), s.covariance(0, 1)};
    for (const auto& m : s.contributions)
      row.push_back(m(0, 0));
    line(row);
  }
  line(end.influence);
}
