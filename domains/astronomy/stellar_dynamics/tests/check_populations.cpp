#include <astronomy/stellar_dynamics/populations.hpp>
#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>

using namespace astronomy::stellar_dynamics;
using calx::verification::relative;
using std::numbers::pi;

int main() {
  calx::verification::Suite s;
  calx::random::Stream stream(47, 0, 2, 1);
  const MassSpectrum imf = MassSpectrum::kroupa();
  // Independent quadrature of m^-1.3 below 0.5 and 0.5m^-2.3 above it.
  s.check("Kroupa mean mass", relative(imf.moment(1), 0.573864803036433299), 1e-14);
  s.check("Kroupa second moment", relative(imf.moment(2), 4.47070464365556983), 1e-14);
  s.check("continuity at half a solar mass", relative(imf.density(0.5 - 1e-12), imf.density(0.5 + 1e-12)), 1e-11);
  s.check("logarithmic branch", MassSpectrum({1, 100}, {1}).quantile(0.5) - 10, 1e-13);
  double mismatch = 0;
  for (int i = 0; i <= 1000; ++i) {
    const double p = i / 1000.0;
    mismatch = std::max(mismatch, std::abs(imf.cdf(imf.quantile(p)) - p));
  }
  s.check("mass CDF inverts quantiles", mismatch, 1e-13);
  auto stars = plummer_population(100000, imf, 3, 2, stream);
  double mean = 0;
  for (const auto& b : stars) mean += b.gm / 3 / stars.size();
  s.check("sample masses retain their physical scale", mean - imf.moment(1),
          5 * std::sqrt((imf.moment(2) - std::pow(imf.moment(1), 2)) / stars.size()));
  s.require("at least 99% of stars are below 10 solar masses", imf.cdf(10) > 0.99 && imf.cdf(10) < 1);

  const ExponentialPopulation df(0.6, 1.7);
  std::vector<Actions> sample(50000);
  double sign = 0;
  for (auto& a : sample) {
    a = df.draw(stream);
    sign += a.jphi;
  }
  const auto fit = ExponentialPopulation::fit(sample);
  s.check("recover action scale", relative(fit.action_scale(), 0.6), 0.025);
  s.check("recover angular weight", relative(fit.angular_weight(), 1.7), 0.025);
  s.check("no net rotation", sign / sample.size(), 0.012);
  s.check("opposite angular momenta have equal density", df.log_density({0.3, 1, -2}) - df.log_density({0.3, 1, 2}), 0);
  // With u = Jr + eta L, integrating out L and Lz gives u²/eta².
  const auto rule = calx::quadrature::gauss_legendre(96);
  const double mass = rule.on(0, 30, [&](double u) {
    return std::pow(2*pi, 3) * u * u / (1.7 * 1.7) * std::exp(df.log_density({u, 0, 0}));
  });
  s.check("unit phase volume integral", mass - 1, 1e-12);

  // For a Kepler potential and eta=1, Jr+L = GM/sqrt(-2E).
  // The DF is isotropic and the phase integral collapses to one speed integral.
  const SphericalPotential kepler{point_mass(1)};
  const ExponentialPopulation isotropic(0.6, 1);
  const auto p = isotropic.at(kepler, 1, 64);
  const double density = rule.on(0, pi / 2, [&](double theta) {
    const double v = std::sqrt(2.0) * std::sin(theta), u = std::sqrt(2.0) * std::cos(theta);
    return 4*pi * v*v * u * std::exp(-1 / (0.6 * u)) / (2 * std::pow(2*pi*0.6, 3));
  });
  s.check("Kepler space density against one-dimensional quadrature", relative(p.density, density), 2e-8);
  s.check("isotropic Kepler velocity tensor", p.beta(), 1e-11);
  const SphericalPotential field{isochrone(1, 0.5)};
  const auto fine = df.at(field, 1, 40);
  s.check("density convergence in the isochrone", relative(df.at(field, 1, 24).density, fine.density), 2e-5);
  s.require("angular bias changes the anisotropy", fine.beta() > 0 && ExponentialPopulation(0.4, 0.5).at(field, 1).beta() < 0);
  auto pressure = [&](double r) {
    const auto v = df.at(field, r, 40);
    return v.density * v.radial_variance;
  };
  const double h = 1e-4;
  const double acceleration = -(pressure(1+h) - pressure(1-h)) / (2*h*fine.density) - 2 * fine.beta() * fine.radial_variance;
  s.check("reconstruct local force from Jeans pressure gradient", relative(acceleration, field(1).g), 2e-5);
  bool refused = false;
  try { (void)MassSpectrum({0.5, 0.4}, {2}); } catch (const std::invalid_argument&) { refused = true; }
  s.require("unordered breaks rejected", refused);
  refused = false;
  try { (void)df.log_density({-1, 0, 0}); } catch (const std::invalid_argument&) { refused = true; }
  s.require("negative radial action rejected", refused);
  return s.done();
}
