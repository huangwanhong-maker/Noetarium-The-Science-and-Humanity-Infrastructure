// Resonant angles, the 1:1 problem along trajectories and by averaging, and quasiperiodic decomposition.
#include <astronomy/celestial_dynamics/coorbital.hpp>
#include <astronomy/celestial_dynamics/frequency_map.hpp>
#include <calx/verification/check.hpp>

#include <array>
#include <cmath>
#include <complex>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <vector>

namespace cd = astronomy::celestial_dynamics;
namespace pm = physis::mechanics;
using Complex = std::complex<double>;
constexpr double pi = std::numbers::pi;

template<class Exception, class F>
bool rejects(F test) {
  try { test(); }
  catch (const Exception&) { return true; }
  return false;
}

int main() {
  calx::verification::Suite s;
  {
    // Outer 3:2 argument at periapsis of the outer body, λ_inner = 0.4, ϖ_outer = 0.7.
    auto inner = pm::elements({std::cos(0.4), std::sin(0.4), 0}, {-std::sin(0.4), std::cos(0.4), 0}, 1);
    pm::Elements outer{1.2, 0.2, 0.1, 0.4, 0.3, 0};
    auto argument = [&] { return cd::critical_angle({{outer, 3, -1}, {inner, -2}}); };
    s.check("3:2 argument uses the mean longitudes and the outer periapsis", argument() - 0.6, 2e-15);
    inner.nu += 2.1;
    outer.raan += 2.1;
    s.check("rotation of the axes cancels", argument() - 0.6, 5e-15);
    outer.nu = pm::true_anomaly(1.9, outer.e);
    s.check("away from periapsis, mean anomaly differs from true anomaly",
            std::remainder(argument() - 0.6 - 3 * 1.9, 2 * pi), 5e-15);
    pm::Elements middle{1, 0, 0, 0, 0, 3.5, pm::OrbitKind::circular_equatorial};
    s.check("three-body Laplace argument", cd::critical_angle({{inner, 1}, {middle, -3}, {outer, 2}}) - 1.4, 1e-14);
    s.require("undefined periapsis rejected", rejects<std::invalid_argument>([&] {
      cd::critical_angle({{inner, 1, -1}});
    }));
    s.require("D'Alembert total and node parity checked",
      rejects<std::invalid_argument>([&] { cd::critical_angle({{inner, 2}, {outer, -1}}); }) &&
      rejects<std::invalid_argument>([&] { cd::critical_angle({{outer, 1, 0, -1}}); }));
    outer.i = pi;
    s.require("retrograde conventions excluded", rejects<std::invalid_argument>(argument));
  }
  {
    std::vector<double> a;
    for (int j = 0; j <= 128; ++j) a.push_back(std::remainder(pi - 2.7 * std::cos(j * pi / 16), 2 * pi));
    const auto motion = cd::analyse_angle(a);
    s.require("a wide libration across the branch cut", cd::coorbital_family(motion) == cd::CoorbitalFamily::horseshoe &&
              motion.traversals == 8);
    s.check("angle half-range", motion.half_range - 2.7, 2e-15);
    s.check("angle midpoint", std::abs(motion.centre) - pi, 2e-15);
    for (int j = 0; j <= 128; ++j) a[j] = -j * (2 * pi / 32);
    const auto circulation = cd::analyse_angle(a);
    s.require("retrograde drift of a resonant argument", cd::coorbital_family(circulation) == cd::CoorbitalFamily::circulation);
    s.check("net winding", circulation.net_turns + 4, 1e-14);
    s.require("a short arc is inconclusive", cd::analyse_angle(std::span(a).first(10)).motion == cd::AngleMotion::unresolved);
    s.require("a fixed angle is distinguished", cd::analyse_angle(std::array{1., 1., 1.}).motion == cd::AngleMotion::stationary);
    s.require("unwrapping guard", cd::analyse_angle(std::array{0., pi, 0.}).motion == cd::AngleMotion::undersampled);
    a.front() = std::numeric_limits<double>::quiet_NaN();
    s.require("nonfinite samples rejected", rejects<std::invalid_argument>([&] { cd::analyse_angle(a); }));
  }
  {
    constexpr double mu = 1e-4;
    const auto average = cd::average_coorbital(mu, 1, 0, 0, 0, pi / 3);
    s.check("equilateral configuration, direct minus indirect term", average.disturbing_function - 0.5, 1e-14);
    s.check("equilateral configuration stationary in σ", average.dK_dsigma, 1e-18);
    // Planar circles give R = (2 − 2 cos σ)^(-1/2) − cos σ and R''(π/3) = 9/4.
    const double h = 1e-5;
    auto force = [](double x) { return cd::average_coorbital(mu, 1, 0, 0, 0, x).dK_dsigma; };
    s.check("curvature at the Trojan equilibrium", (force(pi / 3 - h) - force(pi / 3 + h)) / (2 * h * mu) - 2.25, 1e-9);
    auto inclined = [](double x) { return cd::average_coorbital(mu, 1.002, 0.14, pi / 18, 285 * pi / 180, x); };
    const auto p = inclined(0.55);
    // Independent 40-decimal quadrature in true anomaly, described in README.md.
    s.check("inclined eccentric orbit, true-anomaly reference", p.disturbing_function - 1.19250901831757765315, 1e-13);
    s.check("averaged Hamiltonian σ derivative",
            (inclined(0.55 + h).disturbing_function - inclined(0.55 - h).disturbing_function) / (2 * h) + p.dK_dsigma / mu, 1e-8);
    s.require("distance bound and grid convergence", p.separation_lower_bound > 0 && p.quadrature_change <= 1e-11);
    s.require("collision singularity rejected", rejects<std::domain_error>([&] { cd::average_coorbital(mu, 1, 0, 0, 0, 0); }));
    // The ellipse and circle meet at E = 1, strictly between nodes on every quadrature grid.
    const double e = 0.2, a = 1 / (1 - e * std::cos(1.0)), sigma = 1 - e * std::sin(1.0) - pm::true_from_eccentric(1, e);
    s.require("off-grid collision rejected", rejects<std::domain_error>([&] { cd::average_coorbital(mu, a, e, 0, 0, sigma); }));
  }
  {
    constexpr double dt = 0.17;
    const Complex a{1.2, -0.6}, b{0.35, 0.45};
    std::vector<Complex> x(1009);
    for (std::size_t j = 0; j < x.size(); ++j) x[j] = a * std::polar(1.0, 1.37 * dt * j) + b * std::polar(1.0, -2.13 * dt * j);
    const auto fit = cd::frequency_analysis(x, dt, 2);
    if (s.require("two off-grid frequencies resolved", fit.lines.size() == 2 && !fit.unresolved)) {
      s.check("positive frequency", fit.lines[0].omega - 1.37, 1e-10);
      s.check("negative frequency", fit.lines[1].omega + 2.13, 1e-10);
      s.check("complex amplitudes at sample zero", std::max(std::abs(fit.lines[0].amplitude - a),
                                                           std::abs(fit.lines[1].amplitude - b)), 1e-8);
      s.check("joint weighted residual", fit.relative_residual, 1e-8);
    }
    const auto smooth = cd::frequency_analysis(x, dt, 2, cd::Taper::exponential);
    s.require("smooth taper resolves both tones", smooth.lines.size() == 2 && smooth.relative_residual < 1e-8);
    for (std::size_t j = 0; j < x.size(); ++j) x[j] = a * std::polar(1.0, 1.37 * dt * j);
    const auto pure = cd::frequency_analysis(x, dt, 4);
    s.require("one frequency leaves no further significant line", pure.lines.size() == 1 && pure.relative_residual <= 1e-12);
    s.check("unchanged mean motion", cd::frequency_drift(x, dt).delta, 1e-13);
    for (std::size_t j = 0; j < x.size(); ++j) x[j] = std::polar(1.0, (j < 504 ? pi - 0.01 : -pi + 0.02) * j);
    s.check("change across Nyquist boundary", cd::frequency_drift(x, dt).delta - 0.03 / dt, 1e-12);
    std::fill(x.begin(), x.end(), Complex{});
    s.require("zero signal has no frequency", rejects<std::domain_error>([&] { cd::frequency_analysis(x, dt); }));
    x[500] = 1;
    s.require("flat spectrum of an impulse unresolved", cd::frequency_analysis(x, dt).unresolved);
    s.require("invalid sample spacing rejected", rejects<std::invalid_argument>([&] { cd::frequency_analysis(x, 0); }));
  }
  {
    constexpr double mu = 1e-4, dt = 0.25;
    auto circle = [](double a, double theta) {
      const double u = std::sqrt((1 - mu) / a) - a;
      return pm::RotatingState{a * std::cos(theta) - mu, a * std::sin(theta), 0, -u * std::sin(theta), u * std::cos(theta), 0};
    };
    const auto lead = cd::follow_coorbital(mu, circle(1.000001, pi / 3), dt, 8192);
    const auto trail = cd::follow_coorbital(mu, circle(1.002, -pi / 3), dt, 4096);
    const auto wide = cd::follow_coorbital(mu, circle(1.02, pi / 3), dt, 4096);
    const double e = 0.2, r = 1.001 * (1 - e);
    const auto near = cd::follow_coorbital(mu, {r - mu, 0, 0, 0, std::sqrt((1 - mu) * (1 + e) / r) - r, 0}, dt, 2048);
    s.require("leading and trailing tadpoles", cd::coorbital_family(lead.angle) == cd::CoorbitalFamily::leading_tadpole &&
              cd::coorbital_family(trail.angle) == cd::CoorbitalFamily::trailing_tadpole);
    s.require("horseshoe visits both sides of opposition", cd::coorbital_family(wide.angle) == cd::CoorbitalFamily::horseshoe);
    s.require("quasi-satellite with sampled separation above the Hill radius",
              cd::coorbital_family(near.angle) == cd::CoorbitalFamily::quasi_satellite && near.min_planet_distance > std::cbrt(mu / 3));
    s.check("maximum sampled Jacobi error", std::max({lead.max_jacobi_error, trail.max_jacobi_error,
                                                     wide.max_jacobi_error, near.max_jacobi_error}), 1e-9);
    // Independent slow eigenfrequency of the linearised equations about L4.
    const double slow = std::sqrt((1 - std::sqrt(1 - 27 * mu * (1 - mu))) / 2);
    std::vector<Complex> signal;
    for (double sigma : lead.sigma) signal.emplace_back(sigma - pi / 3);
    const auto spectrum = cd::frequency_analysis(signal, dt);
    if (s.require("slow libration peak found", spectrum.lines.size() == 1))
      s.check("small-tadpole frequency against linearisation", std::abs(spectrum.lines.front().omega) / slow - 1, 1e-4);
  }
  return s.done();
}
