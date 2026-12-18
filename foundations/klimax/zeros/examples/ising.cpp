// Reproducible thermodynamic finite-size experiment. Each row begins
// with its observable and the linear size. See README.md for units.
#include <klimax/criticality/ising.hpp>
#include <klimax/zeros/cumulants.hpp>
#include <klimax/zeros/lee_yang.hpp>
#include <klimax/zeros/ring.hpp>

#include <iomanip>
#include <iostream>

int main() {
  using namespace klimax::zeros;
  const auto bc = .5L * std::asinh(1.L);
  std::cout << std::setprecision(17);
  Histogram previous{};
  for (int L = 2; L <= 7; ++L) {
    auto h = klimax::criticality::ising_torus(L, L);
    // Locate the first two field zeros on the positive imaginary axis.
    // The independent transfer-matrix comparison uses other brackets.
    auto ly = ratio(h, bc, 1.45L);
    const auto& a = ly.field.roots.at(0);
    const auto& b = ly.field.roots.at(1);
    std::cout << "field " << L << ' ' << a.theta << ' ' << b.theta << ' ' << a.slope << ' ' << b.slope << ' ' << ly.value
              << ' ' << ly.slope << '\n';

    // A prescribed beta box with a single nearby zero. The winding
    // and disk tests must succeed before any root is reported.
    auto temp = Transform(h, {Axis::beta, 0});
    auto root = isolate(temp, {.15L, .56L, .5L / L, 1.16L / L}, {.location = 2e-12L});
    std::cout << "fisher " << L << ' ' << root.z.real() << ' ' << root.z.imag() << ' ' << root.radius << ' '
              << root.boundary.zeros << '\n';
    auto beta_series = expand(temp, bc, 28);
    auto field_series = expand(Transform(h, {Axis::field, bc}), 0, 28);
    for (auto n : {8u, 24u}) {
      auto t = nearest_pair(beta_series, n), f = nearest_pair(field_series, n);
      std::cout << "pair " << L << ' ' << n << ' ' << t.upper.real() << ' ' << t.upper.imag() << ' '
                << t.prediction_error.value() << ' ' << f.upper.imag() << ' ' << f.prediction_error.value() << '\n';
    }

    if (L >= 3) {
      klimax::criticality::Bracket bracket{.4, .5, double(L) / (L - 1)};
      auto c = ratio_crossing(previous, h, bracket, 1.45L);
      std::cout << "cross " << L << ' ' << c.small.beta << ' ' << c.small.value << ' ' << c.slope_difference << ' '
                << c.field_exponent << ' ' << c.inverse_nu.value() << '\n';
    }
    previous = std::move(h);
  }

  // A finite field edge persists in one dimension at every finite beta.
  for (int n : {4, 8, 16, 32, 60, 63}) {
    auto r = ratio(ising_ring(n), 1, 1.5L);
    std::cout << "chain " << n << ' ' << r.field.roots[0].theta << ' ' << r.field.roots[1].theta << ' ' << r.value << '\n';
  }
}
