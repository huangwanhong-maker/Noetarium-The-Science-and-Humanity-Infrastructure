// Checks for collisional clusters. The large statistical sample never uses O(N²) direct summation.
#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>
#include <vector>

#include <astronomy/stellar_dynamics/clusters.hpp>
#include <calx/quadrature/gauss.hpp>
#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

using namespace astronomy::stellar_dynamics;
using calx::verification::relative;
using std::numbers::pi;
namespace pg = physis::gravitation;

template <class F>
bool refuses(F f) {
  try { f(); }
  catch (const std::logic_error&) { return true; }
  return false;
}

int main() {
  calx::verification::Suite s;
  {
    constexpr std::size_t N = 65536;
    constexpr double gm = 2.5, a = 0.7;
    calx::random::Stream stream(1304, 0, 0, 0);
    const auto sample = plummer_cluster(N, gm, a, stream);
    std::vector<double> ranks;
    double q2 = 0, q4 = 0, radial = 0, projected2 = 0, projected4 = 0, kinetic = 0;
    bool bound = true;
    for (const auto& star : sample) {
      const double r = norm(star.r), speed2 = dot(star.v, star.v), h = std::hypot(r, a);
      ranks.push_back(std::pow(r / h, 3));
      const double u = speed2 * h / (2 * gm);
      bound = bound && u < 1;
      q2 += u / N;
      q4 += u * u / N;
      radial += std::pow(dot(star.r, star.v) / r, 2) / speed2 / N;
      kinetic += 0.5 * star.gm * speed2;
      // Standardise by the analytic projected Plummer moments at each star's own R.
      const double A = std::hypot(star.r[0], star.r[1], a) * star.v[2] * star.v[2] / gm;
      projected2 += A * (64 / (3 * pi)) / N;
      projected4 += A * A * (35.0 / 2) / N;
    }
    std::sort(ranks.begin(), ranks.end());
    double discrepancy = 0;
    for (std::size_t i = 0; i < N; ++i) {
      const double lower = static_cast<double>(i) / N;
      discrepancy = std::max({discrepancy, ranks[i] - lower, lower + 1.0 / N - ranks[i]});
    }
    s.check("sample radii against the full Plummer mass CDF", discrepancy, 2.25 / std::sqrt(N));
    s.require("each sampled star is bound in the smooth potential", bound);
    s.check("mean squared speed in escape units", q2 - 0.25, 0.004);
    s.check("fourth speed moment in escape units", q4 - 5.0 / 56, 0.003);
    s.check("isotropic velocity directions relative to the stars' radii", radial - 1.0 / 3, 0.007);
    s.check("continuum Plummer kinetic energy", relative(kinetic, 3 * pi * gm * gm / (64 * a)), 0.019);
    s.check("sampled line-of-sight velocities recover the projected Jeans dispersion", projected2 - 1, 0.03);
    s.check("sampled line-of-sight velocities recover the projected fourth moment", projected4 - 1, 0.065);
  }
  {
    const System unequal{{1, {0, 0, 0}, {0, 4, 0}}, {3, {4, 0, 0}, {0, 0, 0}}};
    const auto c = cluster_summary(unequal);
    s.require("mass-weighted centre and velocity", c.gm == 4 && c.centre[0] == 3 && c.velocity[1] == 1);
    s.require("discrete Lagrangian radii", c.radius_enclosing(0.5) == 1 && c.radius_enclosing(0.9) == 3);
    s.require("internal energies and dispersion exclude bulk motion",
              c.kinetic == 6 && c.potential == -0.75 && c.dispersion_1d() == 1);
    s.require("individual energies include each other star once", c.specific_energy[0] == 3.75 && c.specific_energy[1] == 0.25);
    calx::random::Stream stream(24, 0, 1, 0);
    auto stars = virialised(plummer_cluster(32, 1, 1, stream));
    const auto initial = cluster_summary(stars);
    s.check("centre and drift removed", norm(initial.centre) + norm(initial.velocity), 1e-14);
    s.check("imposed virial ratio", initial.virial_ratio() - 0.5, 1e-14);
    const double E = initial.kinetic + initial.potential;
    s.check("pair energy agrees with physis", relative(pg::integrals(stars).energy, E), 1e-13);
    const auto evolved = pg::hermite(stars, 0.125, 0.002);
    const auto final = cluster_summary(evolved.system);
    s.check("direct Hermite evolution preserves internal energy", relative(final.kinetic + final.potential, E), 1e-7);
    s.check("direct Hermite evolution preserves centre and momentum", norm(final.centre) + norm(final.velocity), 1e-12);
    s.require("a cold start removes all internal velocities", cluster_summary(virialised(stars, 0)).kinetic == 0);
  }
  {
    const double t = half_mass_relaxation_time(10000, 8, 2, std::log(4000.0));
    s.check("Spitzer-Hart relaxation in half-mass dynamical times", relative(t, 1380 / std::log(4000.0)), 1e-14);
    s.check("relaxation scales as radius to the three-halves power",
            half_mass_relaxation_time(10000, 8, 8, std::log(4000.0)) / t - 8, 1e-13);
    const Galaxy host{{point_mass(1e6)}, {}};
    s.check("Jacobi radius equals the Hill radius about a point host",
            relative(jacobi_radius(host, 30, 3), physis::mechanics::hill_radius(30, 3e-6)), 1e-14);
    const double r = jacobi_radius(host, 30, 3, 0.1);
    const double enclosed = 3 * std::pow(r / std::hypot(r, 0.1), 3);
    s.check("extended satellite encloses just the mass required by its tide", relative(r, jacobi_radius(host, 30, enclosed)), 1e-14);
    s.require("diffuse cluster has no positive tidal solution", jacobi_radius(host, 30, 3, 0.4) == 0);
    const Galaxy mixed{{nfw(3, 2), hernquist(1, 0.4)}, {{2, 1, 0.3}}};
    const double h = 1e-5;
    auto omega2 = [&](double R) { return std::pow(mixed.circular_speed(R) / R, 2); };
    const double tide = (omega2(2 - h) - omega2(2 + h)) / h;  // -R d(Omega²)/dR
    s.check("midplane Jacobi radius from differential circular speeds",
            relative(jacobi_radius(mixed, 2, 1e-5), std::cbrt(1e-5 / tide)), 1e-9);

    const double gm = 2, d = 0.15, n = 4, sigma = 1.1;
    const double cross_section = encounter_cross_section(gm, d, 2);
    s.check("gravitational focusing from angular momentum at pericentre",
            relative(cross_section * 4 / pi, d * d * (4 + 2 * gm / d)), 1e-14);
    const auto rule = calx::quadrature::gauss_legendre(64);
    const double rate = rule.on(0, 12 * sigma, [&](double v) {
      const double density = std::sqrt(2 / pi) * v * v / std::pow(sigma, 3) * std::exp(-0.5 * v * v / (sigma * sigma));
      return n * density * v * encounter_cross_section(gm, d, v);
    });
    s.check("encounter rate from Maxwellian quadrature", relative(maxwellian_encounter_rate(gm, d, n, sigma), rate), 1e-12);
    s.require("reject singular snapshots, invalid rates and nonpositive Coulomb logarithms",
              refuses([] { cluster_summary({{1, {}, {}}, {1, {}, {}}}); })
              && refuses([] { half_mass_relaxation_time(10, 1, 1, 0); })
              && refuses([] { encounter_cross_section(1, 1, 0); })
              && refuses([] { maxwellian_encounter_rate(1, 1, -1, 1); }));
  }
  return s.done();
}
