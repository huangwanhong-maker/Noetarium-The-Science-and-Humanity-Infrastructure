// Optional public validation. tests/reference.py checks the input archive,
// separates boundary nodes and supplies the numeric arrays on stdin.
#include <ecology/foodweb/flows.hpp>
#include <ecology/foodweb/trophic.hpp>
#include <ecology/foodweb/uncertainty.hpp>
#include <iomanip>
#include <iostream>

int main() {
  using namespace ecology::foodweb;
  constexpr std::size_t n = 36;
  Network w{Matrix(n), Vector(n), Vector(n), Vector(n)};
  for (auto v : {&w.internal.a, &w.input, &w.exported, &w.dissipated})
    for (double& x : *v)
      if (!(std::cin >> x)) return 1;

  const auto raw = audit(w);
  const auto closure = close_boundary(w, 6e-5);
  const auto f = throughflow(closure.network);
  const auto org = organization(closure.network);

  // Type 2 nodes 33..35 are nonliving organic pools. They enter the
  // diets of living consumers but are not themselves consumers.
  auto food = w.internal;
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 33; j < n; ++j)
      food(i, j) = 0;
  const auto t = trophic(food);
  const auto d = directionality(food);
  DietBounds bounds{t.diet, t.diet};
  for (auto& v : bounds.lower.a)
    v *= .9;
  for (auto& v : bounds.upper.a)
    v = std::min(1., 1.1 * v);
  const auto e = trophic_envelope(bounds);

  std::cout << std::setprecision(17) << raw.largest_relative << ' ' << f.total << ' ' << f.cycling_index << ' '
            << f.average_visits << ' ' << org.throughput << ' ' << org.entropy << ' ' << org.mutual_information << ' '
            << *t.incoherence << ' ' << *d.incoherence << '\n';
  for (std::size_t i = 0; i < n; ++i) {
    std::cout << t.level[i] << ' ' << t.path_variance[i] << ' ' << t.omnivory[i] << ' ' << d.height[i] << ' '
              << f.return_probability[i] << ' ' << f.mean_visits[i] << ' ' << e.minimum.level[i] << ' '
              << e.maximum.level[i];
    for (auto b : t.basal)
      std::cout << ' ' << t.source(i, b);
    std::cout << '\n';
  }
}
