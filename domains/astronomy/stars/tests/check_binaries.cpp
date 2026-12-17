#include <astronomy/stars/binaries.hpp>
#include <calx/verification/check.hpp>
#include <calx/solvers/roots.hpp>

#include <cmath>
#include <numbers>
#include <stdexcept>

using namespace astronomy::stars;
using calx::verification::relative;
using std::numbers::pi;

int main() {
  calx::verification::Suite s;
  // Independent volume of one lobe in the equal-mass restricted problem.
  // Each GM=1, separation=1, Omega²=2. The L1 equipotential has Phi=-4.
  const auto rule = calx::quadrature::gauss_legendre(40);
  const double volume_radius = std::cbrt(rule.on(-1, 1, [&](double u) {
    return rule.on(0, 2*pi, [&](double phi) {
      const auto surface = [&](double r) {
        const double x = r*u, y = r * std::sqrt(1 - u*u) * std::cos(phi);
        return 4 - 1/r - 1/std::sqrt(1 - 2*x + r*r) - (x - 0.5) * (x - 0.5) - y*y;
      };
      return std::pow(calx::solvers::brent(surface, 1e-8, 0.5).x, 3);
    });
  }) / (4*pi));
  s.check("Eggleton radius against the volume of the equal-mass L1 equipotential",
          relative(roche_fraction(1), volume_radius), 0.005);
  s.check("small donor mass limit", relative(roche_fraction(1e-18), 0.49e-6), 1e-6);
  const CircularBinary pair{2, 1, 10};
  const auto swapped = transfer_mass(pair, 1);
  s.check("conservative reversal of mass ratio restores the separation", relative(swapped.separation, pair.separation), 1e-14);
  s.check("conservative transfer keeps orbital angular momentum",
          relative(transfer_mass(pair, 0.4).angular_momentum(), pair.angular_momentum()), 1e-14);
  const auto equal = transfer_mass(pair, 0.5);
  s.check("smallest separation at equal masses", relative(equal.separation / pair.separation, 64.0/81), 1e-14);
  s.check("circular orbital energy from kinetic energy",
          relative(-pair.orbital_energy(), 0.5 * solar_mass * 2 / 3 * std::pow(2*pi*10*solar_radius / pair.period_seconds(), 2)), 1e-14);

  const TransferLaw law{0.4, 1.3};
  const auto next = transfer_mass(pair, 0.7, law);
  s.check("lost mass accounted for", next.donor + next.accretor + 0.6 * 0.7 - 3, 1e-15);
  s.check("specified escaping angular momentum",
          relative(next.angular_momentum() / pair.angular_momentum(), std::pow((3 - 0.6 * 0.7)/3, 1.3)), 1e-14);
  const auto split = transfer_mass(transfer_mass(pair, 0.3, law), 0.4, law);
  s.check("composition of two transfer episodes with constant loss parameters", relative(split.separation, next.separation), 1e-14);
  const double h = 1e-6;
  const auto after = transfer_mass(pair, h, law);
  s.check("Roche-lobe response against finite mass transfer",
          relative(lobe_response(pair, law), std::log(after.donor_lobe() / pair.donor_lobe()) / std::log(after.donor/pair.donor)), 4e-6);

  const double lobe = pair.donor_lobe();
  const EvolutionTrack donor(2, 0.01, {{0, lobe/2, 2, 0.71}, {1e6, 2*lobe, 5, 0.6}, {2e6, 0.5*lobe, 2, 0.5}});
  s.check("first of two lobe crossings", first_overflow_age(pair, donor).value() - 5e5, 1e-8);
  s.require("detached across the tabulated interval", !first_overflow_age({2, 1, 50}, donor));

  // Integral of G m dm/r in a uniform sphere outside a fractional mass boundary.
  std::vector<PulsationPoint> profile;
  for (int i = 0; i <= 1000; ++i) {
    const double x = i / 1000.0;
    profile.push_back({100 * solar_radius * x, 2 * solar_mass * x*x*x, 1, 1 - x*x, 5.0/3});
  }
  const auto binding = envelope_binding(profile, 0.5);
  const double expected = 0.6 * nominal_solar_mass_parameter * solar_mass * 4 / (100 * solar_radius) * (1 - std::pow(0.25, 5.0/3));
  s.check("core radius inside a partial mass shell", relative(binding.core_radius, 100 * std::cbrt(0.25)), 1e-6);
  s.check("gravitational binding outside a uniform core", relative(binding.energy, expected), 2e-6);
  const CircularBinary giant{2, 1, 100 / roche_fraction(2)};
  const auto envelope = parameterized_envelope(2, 100, 0.5, 0.1, 0.5);
  const auto outcome = common_envelope(giant, envelope, 0.2, 0.8);
  s.check("alpha-lambda energy balance",
          relative(0.8 * (giant.orbital_energy() - outcome.candidate.orbital_energy()), envelope.energy), 1e-14);
  s.require("components fit in both lobes", outcome.detached);
  s.require("insufficient space for the companion after inefficient ejection", !common_envelope(giant, envelope, 1, 0.01).detached);
  bool refused = false;
  try { (void)transfer_mass(pair, pair.donor); } catch (const std::invalid_argument&) { refused = true; }
  s.require("donor cannot transfer more than the available mass", refused);
  refused = false;
  try { (void)common_envelope(giant, envelope, 0.2, 1.1); } catch (const std::invalid_argument&) { refused = true; }
  s.require("pure orbital model requires efficiency at most one", refused);
  return s.done();
}
