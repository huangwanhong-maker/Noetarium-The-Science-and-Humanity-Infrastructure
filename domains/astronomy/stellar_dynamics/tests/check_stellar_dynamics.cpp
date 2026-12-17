// Independent field derivatives, integrals of motion, analytic actions and projected moments.
#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>

#include <astronomy/stellar_dynamics/actions.hpp>
#include <astronomy/stellar_dynamics/jeans.hpp>
#include <calx/verification/check.hpp>

using namespace astronomy::stellar_dynamics;
using calx::verification::relative;
using std::numbers::pi;

template <class F>
bool refuses(F f) {
  try { f(); }
  catch (const std::logic_error&) { return true; }
  return false;
}

int main() {
  calx::verification::Suite s;
  {
    double force = 0, poisson = 0;
    for (const auto p : {plummer(2, 1), isochrone(1.5, 0.7), hernquist(3, 0.5), nfw(5, 2)}) {
      const SphericalPotential sphere{p};
      for (double r : {0.1, 0.7, 2.0, 8.0}) {
        const double h = 1e-5 * r;
        const auto plus = sphere(r + h), minus = sphere(r - h), at = sphere(r);
        force = std::max(force, relative((plus.phi - minus.phi) / (2 * h), at.g));
        poisson = std::max(poisson, relative((plus.g - minus.g) / (2 * h) + 2 * at.g / r, at.four_pi_g_rho));
      }
    }
    s.check("spherical forces from potential differences", force, 2e-8);
    s.check("spherical densities from Poisson's equation", poisson, 5e-8);
    const SphericalPotential halo{nfw(2, 3)};
    s.check("NFW inner force tends to GM_s/(2 r_s²)", relative(halo(1e-12).g, 1.0/9), 1e-12);
    s.check("NFW mass inside r_s", relative(halo(3).g * 9, 2 * std::log(2.0) - 1), 1e-14);

    const Galaxy galaxy{{hernquist(0.1, 0.2), nfw(3, 2)}, {{1.2, 1, 0.2}}};
    const Vec3 initial{1, 0.5, 0.2};
    const auto f = galaxy(initial);
    double gradient = 0;
    for (int i = 0; i < 3; ++i) {
      auto plus = initial, minus = initial;
      plus[i] += 1e-5;
      minus[i] -= 1e-5;
      gradient = std::max(gradient, relative((galaxy(minus).phi - galaxy(plus).phi) / 2e-5, f.acceleration[i]));
    }
    s.check("disc, bulge and halo acceleration from the full potential", gradient, 1e-8);
    const Galaxy round{{}, {{2, 0, 1}}};
    s.check("a disc with a=0 gives the Plummer rotation curve", relative(round.circular_speed(1), std::pow(2, -0.25)), 1e-14);
    Vec3 x = initial, v{0, 0.76, 0.04};
    const auto v0 = v;
    const auto energy = [&]() { return galaxy(x).phi + 0.5 * dot(v, v); };
    const double lz = cross(x, v)[2], e0 = energy();
    double drift = 0;
    for (int i = 0; i < 5000; ++i) {
      galaxy.step(x, v, 0.005);
      drift = std::max(drift, relative(energy(), e0));
    }
    s.check("bounded tracer energy error over 5000 steps", drift, 1e-5);
    s.check("vertical angular momentum in the axisymmetric field", relative(cross(x, v)[2], lz), 1e-12);
    for (int i = 0; i < 5000; ++i) galaxy.step(x, v, -0.005);
    s.check("tracer retraces its path", calx::verification::max_difference(x, initial)
            + calx::verification::max_difference(v, v0), 1e-11);
  }
  {
    // Kepler orbits with a=1, GM=1, starting at either apsis, including a circle.
    double apses = 0, actions = 0, frequencies = 0;
    for (double e : {0., 1e-10, 1e-5, 0.5, 0.99}) {
      for (double r : {1 - e, 1 + e}) {
        const double L = std::sqrt(1 - e * e);
        const auto a = spherical_actions({point_mass(1)}, {r, 0, 0}, {0, -L / r, 0});
        apses = std::max({apses, relative(a.pericentre, 1 - e), relative(a.apocentre, 1 + e)});
        actions = std::max({actions, std::abs(a.jr + L - 1), std::abs(a.jphi + L), std::abs(a.jtheta)});
        frequencies = std::max({frequencies, std::abs(a.omega_r - 1), std::abs(a.omega_plane - 1)});
      }
    }
    s.check("Kepler turning radii at both apsides", apses, 1e-10);
    s.check("Kepler radial and retrograde angular actions", actions, 1e-10);
    s.check("Kepler angular and radial frequencies coincide", frequencies, 1e-8);
    const SphericalPotential sphere{isochrone(2, 0.7)};
    const Vec3 x{0.9, 0.2, 0.7}, v{0.2, 0.8, -0.1};
    const auto a = spherical_actions(sphere, x, v);
    const double E = sphere(norm(x)).phi + 0.5 * dot(v, v), L = norm(cross(x, v)), B = std::sqrt(L * L + 4 * 2 * 0.7);
    s.check("isochrone Jr from Hénon's Hamiltonian", relative(a.jr, 2 / std::sqrt(-2 * E) - (L + B) / 2), 1e-11);
    s.check("inclined orbit polar action", relative(a.jtheta, L - std::abs(cross(x, v)[2])), 1e-13);
    s.check("isochrone radial frequency", relative(a.omega_r, std::pow(-2 * E, 1.5) / 2), 1e-10);
    s.check("isochrone apsidal advance", relative(a.omega_plane / a.omega_r, (1 + L / B) / 2), 1e-10);
    s.require("exclude unbound or radial states", refuses([&] { spherical_actions(sphere, x, {0, 20, 0}); })
              && refuses([&] { spherical_actions(sphere, x, x); }));
  }
  {
    // A unit Plummer tracer in its own potential. Moments by direct integration of powers of 1+r².
    const SphericalJeans isotropic({plummer(1, 1)}, plummer_tracer(1));
    const SphericalJeans om({plummer(1, 1)}, plummer_tracer(1), {0, 1, 1});
    double surface = 0, isotropic2 = 0, isotropic4 = 0, radial = 0, los = 0, pmr = 0, pmt = 0;
    for (double R : {0.0, 0.1, 1.0, 10.0}) {
      const auto p = isotropic.projected(R), m = om.projected(R);
      const double A = 1 + R * R, y = R * R / A;
      surface = std::max(surface, relative(p.surface_density, 1 / (pi * A * A)));
      for (const auto c : {p.line_of_sight, p.pm_radial, p.pm_tangential}) {
        isotropic2 = std::max(isotropic2, relative(c.second, 3 * pi / (64 * std::sqrt(A))));
        isotropic4 = std::max(isotropic4, relative(c.fourth, 2 / (35 * A)));
      }
      if (R > 0) {
        const auto u = om.intrinsic(R);
        radial = std::max({radial, relative(u.radial.second, 1 / (4 * std::sqrt(A))), relative(u.radial.fourth, 3 / (20 * A))});
      }
      const double k = 3.0 / (25 * A);
      los = std::max({los, relative(m.line_of_sight.second, 9 * pi / (128 * std::sqrt(A)) * (1 - 5 * y / 6)),
                      relative(m.line_of_sight.fourth, k * (1 - 12 * y / 7 + 16 * y * y / 21))});
      pmr = std::max({pmr, relative(m.pm_radial.second, 15 * pi / (256 * std::sqrt(A))), relative(m.pm_radial.fourth, k * 16 / 21)});
      pmt = std::max({pmt, relative(m.pm_tangential.second, 15 * pi / (256 * A * std::sqrt(A))),
                      relative(m.pm_tangential.fourth, k * 16 / (21 * A * A))});
    }
    s.check("projected Plummer tracer density", surface, 1e-11);
    s.check("isotropic projected dispersions squared in all three channels", isotropic2, 1e-11);
    s.check("isotropic projected fourth moments", isotropic4, 1e-11);
    s.check("Osipkov-Merritt radial moments", radial, 1e-11);
    s.check("Osipkov-Merritt line-of-sight moments", los, 1e-11);
    s.check("Osipkov-Merritt radial proper-motion moments", pmr, 1e-11);
    s.check("Osipkov-Merritt tangential proper-motion moments", pmt, 1e-11);

    // Independent fourth-order anisotropy. For a power-law tracer in a point field
    // both radial Jeans integrals are power laws. No finite total number is needed at R>0.
    const SphericalJeans power({point_mass(1)}, {1, [](double r) { return 1 / (r * r * r); }}, {}, Anisotropy{0.2, 0.2, 1});
    const auto z = power.intrinsic(1);
    s.check("independent fourth-order radial anisotropy", relative(z.radial.fourth, 3 / (4 * 4.6)), 1e-11);
    s.check("tangential fourth moment includes the anisotropy difference", relative(z.tangential.fourth, 0.72 * 3 / (4 * 4.6) + 0.15 / 4), 1e-11);
    const auto a = power.projected(1);
    s.check("power-law projected second moment", relative(a.line_of_sight.second, pi / 16), 1e-11);
    const auto inner = power.projected(1e-3);
    s.check("resolve the central cusp below the tracer scale", relative(inner.line_of_sight.second, pi * 1000 / 16), 1e-10);

    const VelocityMoments gaussian{4, 48};
    s.check("independent Gaussian uncertainty preserves Gaussian kurtosis", gaussian.observed(3).kurtosis() - 3, 1e-14);
    s.check("normalised Gaussian velocity likelihood", gaussian.gaussian_log_likelihood(5, std::sqrt(21.0))
            + 0.5 * (std::log(50 * pi) + 1), 1e-14);
    s.require("reject nonphysical parameters and undefined central projections",
              refuses([&] { SphericalPotential{nfw(-1, 1)}; }) && refuses([&] { gaussian.observed(-1); })
              && refuses([&] { power.projected(0); }) && refuses([&] { isotropic.projected(-1); })
              && refuses([&] { SphericalJeans({plummer(1, 1)}, plummer_tracer(1), {2, 0, 1}); }));
  }
  return s.done();
}
