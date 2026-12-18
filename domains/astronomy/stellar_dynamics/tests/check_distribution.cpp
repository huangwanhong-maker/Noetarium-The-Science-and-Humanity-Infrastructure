#include <astronomy/stellar_dynamics/distribution.hpp>
#include <calx/verification/check.hpp>

#include <array>
#include <limits>

using namespace astronomy::stellar_dynamics;
using calx::verification::relative;
using std::numbers::pi;

namespace {
template <class F> bool rejects(F f) {
  try {
    f();
  } catch (const std::exception&) {
    return true;
  }
  return false;
}
// Analytic isotropic Hernquist DF, unit mass and scale.
double hernquist_exact(double q) {
  const auto x = std::sqrt(q);
  return (3 * std::asin(x) + std::sqrt(q * (1 - q)) * (1 - 2 * q) * (8 * q * q - 8 * q - 3)) /
         (8 * std::sqrt(2.) * pi * pi * pi * std::pow(1 - q, 2.5));
}
} // namespace
int main() {
  calx::verification::Suite s;
  auto p = SphericalDF::plummer_model(1, 1);
  auto h = SphericalDF::hernquist_model(1, 1, 1, std::numeric_limits<double>::infinity(), 80);
  for (double q : {.05, .25, .5, .85, .99}) {
    const auto analytic = 24 * std::sqrt(2.) / (7 * pi * pi * pi) * std::pow(q, 3.5);
    s.check("analytic Plummer DF", relative(p.distribution(q), analytic), 3e-14);
    s.check("analytic primitive", relative(p.cumulative(q), analytic * q / 4.5), 4e-14);
    s.check("analytic Hernquist DF", relative(h.distribution(q), hernquist_exact(q)), 3e-11);
  }
  for (double q : {.9999, 1. - 1e-8, 1. - 1e-12})
    s.check("high binding cusp asymptotics", relative(h.distribution(q), hernquist_exact(q)), 2e-10);
  for (double r : {1.e-4, 1.e-7})
    s.check("cusped density reconstruction", relative(h.reconstruct(r).density, h.density(r)), 3e-8);
  for (double r : {1e-6, .04, .35}) {
    const auto d = 1 - r * r;
    const auto exact = ((2 + r * r) * std::acosh(1 / r) / std::sqrt(d) - 3) / (2 * pi * d * d);
    s.check("resolved cusp column", relative(h.projected(r, .3).surface_density, exact), 3e-10);
  }
  // Tracer density 3 Psi in an external potential. The entire DF
  // comes from the slope at zero. A finite total is not needed locally.
  auto linear = SphericalDF({point_mass(1)}, {[](double u) { return 3 * u; }, [](double) { return 0.; }, 3,
                                              std::numeric_limits<double>::infinity(), 1});
  s.check("surface term", relative(linear.distribution(.7), 3 / (std::sqrt(8 * .7) * pi * pi)), 2e-14);
  s.check("primitive surface term", relative(linear.cumulative(.7), 1.4 * linear.distribution(.7)), 2e-14);
  s.check("integrable divergence at escape", relative(linear.reconstruct(2).density, 1.5), 4e-14);
  auto m = SphericalDF::plummer_model(1, 1, 1, 1.3);
  const auto halo = SphericalDF::hernquist_model(1, 1, 1, 1.3);
  // Independent radial differentiation and quadrature with galpy 1.12.2.
  constexpr double h_ref[]{.0022089197234626866, .005933004077847286, .467282123617744};
  constexpr double p_ref[]{.00021065308764597662, .0044962546444388875, .052930590823807716};
  for (int j = 0; j < 3; ++j) {
    auto q = std::array{.03, .22, .77}[j];
    s.check("anisotropic Hernquist vs galpy", relative(halo.distribution(q), h_ref[j]), 4e-10);
    s.check("anisotropic Plummer vs galpy", relative(m.distribution(q), p_ref[j]), 4e-10);
  }
  auto jeans = SphericalJeans({plummer(1, 1)}, plummer_tracer(1), {0, 1, 1.3});
  for (double r : {.015, .23, 1., 4., 80.}) {
    const auto result = m.reconstruct(r);
    const auto a = jeans.intrinsic(r);
    s.check("reconstruct tracer", relative(result.density, plummer_tracer(1).density(r)), 3e-13);
    s.check("anisotropy", m.anisotropy(r) - (1 - result.moments.tangential.second / result.moments.radial.second), 5e-15);
    s.check("Jeans radial dispersion", relative(result.moments.radial.second, a.radial.second), 2e-10);
    s.check("Jeans tangential dispersion", relative(result.moments.tangential.second, a.tangential.second), 2e-10);
    s.check("Jeans mixed fourth moment", relative(result.moments.mixed, a.mixed), 2e-9);
    s.check("Jeans fourth moment", relative(result.moments.tangential.fourth, a.tangential.fourth), 2e-9);
  }
  auto scaled = SphericalDF::plummer_model(18, 2, 5, 2.6);
  s.check("mass, length, tracer and phase volume scaling",
          relative(scaled.phase_density(1, .9, 1.2), 5. / (8 * 27) * m.phase_density(.5, .3, .4)), 3e-14);
  s.check("Hernquist density from DF", relative(h.reconstruct(.25).density, 1 / (2 * pi * .25 * std::pow(1.25, 3))),
          3e-13);
  s.check("uniform limit", p.anisotropy(2), 0);
  s.check("spherical symmetry", p.marginal(.7, .3, 1) - p.marginal(.7, .3, 0), 1e-15);
  s.require("bound support", m.distribution(-1) == 0 && m.distribution(0) == 0 && m.phase_density(0, 2, 0) == 0 &&
                                 m.marginal(4, 1, 0) == 0 && m.projected(.1, 2).density == 0);
  // Independent full velocity quadrature in distribution_reference.py.
  constexpr double ref[3][3] = {{1.0658394768794115, 1.0841448590482314, 1.2729810039820713},
                                {.6750086438530655, .6338690864840173, .6224473685677469},
                                {.0556396458584429, .09487984132196736, .03334600459572291}};
  const auto projected = jeans.projected(.8);
  for (int i = 0; i < 3; ++i) {
    const auto channel = static_cast<VelocityChannel>(i);
    for (int j = 0; j < 3; ++j) {
      double v = std::array{0., .38, .83}[j];
      auto result = m.projected(.8, v, channel, 16);
      s.check("projected velocity distribution vs SciPy", result.density - ref[j][i], 2e-9);
      s.check("surface density", relative(result.surface_density, projected.surface_density), 5e-14);
    }
    const auto truth = std::array{projected.line_of_sight, projected.pm_radial, projected.pm_tangential}[i];
    const auto rule = calx::quadrature::gauss_legendre(100);
    const auto esc = std::sqrt(2 * m.relative_potential(.8));
    double m0 = 0, m2 = 0, m4 = 0;
    for (size_t j = 0; j < rule.x.size(); ++j) {
      auto v = .5 * esc * (1 + rule.x[j]);
      auto weight = esc * rule.w[j] * m.projected(.8, -v, channel).density;
      m0 += weight;
      m2 += weight * v * v;
      m4 += weight * v * v * v * v;
    }
    s.check("line profile integrates to one", m0 - 1., 2e-7);
    s.check("profile variance vs Jeans", m2 - truth.second, 2e-7);
    s.check("profile fourth moment vs Jeans", m4 - truth.fourth, 2e-7);
  }
  s.check("critical Plummer anisotropy radius", SphericalDF::plummer_model(1, 1, 1, .75).distribution(1), 1e-14);
  auto radial = SphericalDF::plummer_model(1, 1, 1, .65);
  s.require("negative values visible", radial.distribution(.99) < 0);
  s.require("refuse negative probability",
            rejects([&] { radial.phase_density(0, 0, 0); }) && rejects([&] { radial.reconstruct(.1); }));
  s.require("central cusp", rejects([&] { h.distribution(1); }) && rejects([&] { h.projected(0, .1); }));
  s.require("domain restrictions", rejects([&] { p.distribution(1.1); }) && rejects([&] { p.density(-2); }) &&
                                       rejects([&] { m.projected(-1, 0); }) &&
                                       rejects([&] { m.projected(1, 0, VelocityChannel::sky_radial, 0); }) &&
                                       rejects([&] { p.marginal(0, .2, 1.01); }) &&
                                       rejects([&] { p.phase_density(0, 0, -1); }));
  s.require("invalid model", rejects([] { SphericalDF::plummer_model(1, -1); }) &&
                                 rejects([] { SphericalDF::hernquist_model(1, 1, 1, 0); }) &&
                                 rejects([] { SphericalDF::plummer_model(1, 1, 1, 2, 4); }) &&
                                 rejects([] { SphericalDF invalid({plummer(1, 1)}, {{}, {}, 1, 1, 1}); }));
  return s.done();
}
