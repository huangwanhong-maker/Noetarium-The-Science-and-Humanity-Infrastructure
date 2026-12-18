// The optional reference script supplies a square purchasing matrix on
// standard input. No public dataset or network access is needed to build.
#include <economics/equilibrium/exposure.hpp>

#include <iomanip>
#include <iostream>

int main() {
  using namespace economics::equilibrium;
  constexpr std::size_t n = 30;
  Benchmark b{{Matrix(n)}, {Matrix(n)}, std::vector<Matrix>(n, Matrix(1)), {4}};
  for (double& v : b.purchases.front().a)
    if (!(std::cin >> v)) return 1;
  auto s = unchanged(b);
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j < n; ++j)
      if (i != j) s.transport_hat.front()(i, j) = 1.10;
  const auto after = simulate(b, s);
  const auto first_order = local_response(b, s);
  // Equal country weights. The sum of bilateral gradients gives the
  // response to the simultaneous transport shock in one projection.
  const auto a = exposure(b, Vector(n, 1. / n));
  double check = 0;
  for (std::size_t i = 0; i < n; ++i) {
    check -= first_order.real_consumption[i] / n;
    for (std::size_t j = 0; j < n; ++j)
      if (i != j) check += std::log(1.1) * a.transport[0](i, j);
  }
  if (!std::isfinite(check) || std::abs(check) > 1e-11) return 2;
  std::cout << std::setprecision(17);
  for (std::size_t i = 0; i < n; ++i)
    std::cout << after.wage_hat[i] << ' ' << after.consumer_price_hat[i] << ' ' << after.real_consumption_hat[i] << ' '
              << first_order.real_consumption[i] << '\n';
}
