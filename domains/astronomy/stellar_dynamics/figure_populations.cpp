// CSV for the astronomy gallery. Each stationary tracer population integrates to unit number.
#include <astronomy/stellar_dynamics/populations.hpp>
#include <cmath>
#include <cstdio>

int main() {
  using namespace astronomy::stellar_dynamics;
  const SphericalPotential potential{isochrone(1, 0.5)};
  std::puts("r,eta,density,sigma_radial,sigma_tangential,beta");
  for (double eta : {0.5, 1.0, 2.0}) {
    const ExponentialPopulation population(0.6, eta);
    for (int i = 0; i <= 72; ++i) {
      const double r = 0.03 * std::pow(1000.0, i / 72.0);
      const auto m = population.at(potential, r, 36);
      std::printf("%.12g,%.12g,%.12g,%.12g,%.12g,%.12g\n", r, eta, m.density,
                  std::sqrt(m.radial_variance), std::sqrt(m.tangential_variance), m.beta());
    }
  }
}
