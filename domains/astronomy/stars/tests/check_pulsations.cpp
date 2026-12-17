#include <astronomy/stars/pulsations.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <memory>
#include <numbers>
#include <vector>

using namespace astronomy::stars;
using calx::verification::relative;
using std::numbers::pi;
constexpr double G = physis::spacetime::gravitational_constant;

// Hydrostatic uniform sphere, P = rho GM(1-x²)/(2R).
std::vector<PulsationPoint> homogeneous(int n, double gamma, double mass = solar_mass, double R = solar_radius) {
  const double rho = 3 * mass / (4 * pi * R * R * R);
  std::vector<PulsationPoint> p;
  for (int i = 0; i <= n; ++i) {
    const double x = static_cast<double>(i) / n;
    p.push_back({x * R, mass * x * x * x, rho, 0.5 * rho * G * mass / R * (1 - x * x), gamma});
  }
  return p;
}

// Lane-Emden n=1, theta = sin(pi x)/(pi x), P = K rho². Gamma1 may differ
// from the equilibrium exponent to give a prescribed stable stratification.
std::vector<PulsationPoint> polytrope(int n, double gamma) {
  const double R = solar_radius, M = solar_mass, K = 2 * G * R * R / pi;
  std::vector<PulsationPoint> p;
  for (int i = 0; i <= n; ++i) {
    const double x = static_cast<double>(i) / n, t = pi * x;
    const double theta = i == 0 ? 1 : i == n ? 0 : std::sin(t) / t;
    const double rho = pi * M / (4 * R * R * R) * theta;
    p.push_back({x * R, M * (std::sin(t) - t * std::cos(t)) / pi, rho, K * rho * rho, gamma});
  }
  return p;
}

int main() {
  calx::verification::Suite s;
  constexpr double gamma = 5.0 / 3;
  const double dyn = G * solar_mass / std::pow(solar_radius, 3);
  {
    // Polynomial solutions of degree 2k in fractional radius terminate at
    // omega_k²/(GM/R³) = Gamma1 [k(2k+5)+3] - 4.
    auto worst = [&](int n) {
      const auto modes = radial_modes(homogeneous(n, gamma), 4);
      double error = 0;
      for (int k = 0; k < 4; ++k)
        error = std::max(error, relative(modes[k].omega_squared / dyn, gamma * (k * (2 * k + 5) + 3) - 4));
      return error;
    };
    const double coarse = worst(200), fine = worst(800);
    s.check("first four homogeneous sphere eigenvalues", fine, 5e-5);
    s.require("radial eigenvalues converge at second order", coarse / fine > 12 && coarse / fine < 20);
    const auto stable = radial_modes(homogeneous(400, gamma)).front();
    s.check("fundamental cyclic frequency", relative(stable.frequency_hz().value(), std::sqrt(dyn) / (2 * pi)), 1e-5);
    const auto marginal = radial_modes(homogeneous(400, 4.0 / 3)).front();
    s.check("homologous neutral mode at Gamma1 = 4/3", marginal.omega_squared / dyn, 1e-10);
    const auto unstable = radial_modes(homogeneous(400, 1.2)).front();
    s.require("negative squared frequency reports a growing mode", !unstable.frequency_hz() && unstable.growth_rate() > 0);
    s.check("instability growth rate", relative(unstable.growth_rate(), std::sqrt(0.4 * dyn)), 1e-5);
    const auto scaled = radial_modes(homogeneous(400, gamma, 2 * solar_mass, 0.5 * solar_radius)).front();
    s.check("radial frequency scales with square root of mean density",
            relative(scaled.frequency_hz().value(), 4 * stable.frequency_hz().value()), 1e-11);
    // With P/P0 = 7/3 - x² the nodeless y = 1 - 3x²/5 satisfies both the
    // differential equation and 3y(1) + y'(1) = 0 at finite surface pressure.
    auto confined = homogeneous(400, gamma);
    const double offset = 4 * confined.front().pressure / 3;
    for (auto& p : confined) p.pressure += offset;
    s.check("finite surface pressure and zero Lagrangian perturbation",
            relative(radial_modes(confined).front().omega_squared / dyn, 10 * gamma - 4), 1e-5);
  }
  {
    const auto uniform = seismic_scales(homogeneous(2000, gamma));
    s.check("analytic acoustic large separation at a zero-pressure surface",
            relative(uniform.large_separation_hz(), std::sqrt(2 * gamma * dyn) / (2 * pi)), 2e-5);
    s.require("no stable cavity in homogeneous matter", !uniform.gravity_period_spacing(1));
    s.require("the singular surface log derivative is marked unresolved", !uniform.layers.back().n_squared);
    const auto neutral = seismic_scales(polytrope(1000, 2));
    double worst = 0;
    for (const auto& l : neutral.layers) if (l.n_squared) worst = std::max(worst, std::abs(*l.n_squared) / dyn);
    s.check("zero buoyancy in an isentropic n=1 polytrope", worst, 1e-10);
    s.require("no spurious g-mode cavity from roundoff", !neutral.gravity_period_spacing(1));
    const auto stratified = seismic_scales(polytrope(1000, 2.5));
    const double dipole = stratified.gravity_period_spacing(1, 0.2 * solar_radius, 0.8 * solar_radius).value();
    const double quadrupole = stratified.gravity_period_spacing(2, 0.2 * solar_radius, 0.8 * solar_radius).value();
    // mpmath at 40 digits, integral of -theta'(x)/(x sqrt(theta)) from 0.2 to 0.8.
    const double integral = 1.934665109541712119545716959217987262584 * std::sqrt(0.2 * dyn);
    s.check("dipole spacing in an analytic radiative cavity",
            relative(dipole, 2 * pi * pi / (std::sqrt(2.0) * integral)), 2e-6);
    s.check("degree dependence of asymptotic period spacing", dipole / quadrupole - std::sqrt(3.0), 1e-13);
    bool invalid = false;
    try { (void)uniform.gravity_period_spacing(0); } catch (const std::invalid_argument&) { invalid = true; }
    s.require("gravity modes require nonzero spherical harmonic degree", invalid);
    invalid = false;
    auto broken = homogeneous(10, gamma);
    broken[2].radius = broken[1].radius;
    try { (void)radial_modes(broken); } catch (const std::invalid_argument&) { invalid = true; }
    s.require("reject zero-width shells", invalid);
  }
  const char* env = std::getenv("SCIENCE_CACHE");
  const auto path = std::filesystem::path(env ? env : SCIENCE_DATA) / "products/stellar-opacities/gs98.opacity";
  if (!std::filesystem::exists(path)) {
    s.skip("evolution profile needs gs98.opacity (data/products/stellar_opacities.py)");
    return s.done();
  }
  calx::scheduler::ThreadPool pool(2);
  const StarOptions o;
  Star star(o, std::make_shared<const Opacity>(path.string(), o.metals), pool);
  star.advance();
  const auto p = pulsation_profile(star);
  const auto modes = radial_modes(p, 3);
  const auto scales = seismic_scales(p);
  s.require("evolution profile retains every shell and adds the centre", p.size() == star.points().size() + 1 &&
            p.front().radius == 0 && p.back().pressure > 0 && p.back().mass == star.points().back().m);
  s.require("ordered stable radial modes in the young model", modes[0].omega_squared > 0 &&
            modes[0].omega_squared < modes[1].omega_squared && modes[1].omega_squared < modes[2].omega_squared);
  s.require("finite positive acoustic spacing", scales.large_separation_hz() > 0 && std::isfinite(scales.large_separation_hz()));
  return s.done();
}
