#include <astronomy/stellar_dynamics/encounters.hpp>
#include <astronomy/stellar_dynamics/populations.hpp>
#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <numbers>
#include <string_view>
#include <vector>

using namespace astronomy::stellar_dynamics;
using namespace physis::geometry::operators;
using calx::verification::relative;
namespace pg = physis::gravitation;

double difference(const System& a, const System& b) {
  double error = 0;
  for (std::size_t k = 0; k < a.size(); ++k)
    error = std::max({error, norm(a[k].r - b[k].r), norm(a[k].v - b[k].v)});
  return error;
}

System at_apocentre(double eccentricity) {
  const double r = 1 + eccentricity, v = std::sqrt((1 - eccentricity) / r);
  return {{0.75, {0.25*r, 0, 0}, {0, 0, 0.25*v}}, {0.25, {-0.75*r, 0, 0}, {0, 0, -0.75*v}}};
}

int main(int argc, char** argv) {
  calx::verification::Suite s;
  // GM=a=1, apocentre to apocentre across a near-collision of r_p=1e-9.
  const auto close = at_apocentre(1 - 1e-9);
  const auto orbit = regularized_encounter<2>(close, 0, 1, 2 * std::numbers::pi, 1e-12);
  s.check("KS closes an orbit with periapse nine orders below a", difference(orbit.stars, close), 1e-10);
  s.check("evolved energy agrees with Cartesian state", orbit.energy_defect, 1e-10);
  s.require("bounded work through periapse", orbit.accepted < 100);

  // A third star feels the two separate masses and perturbs their relative orbit.
  auto triple = at_apocentre(0.75);
  triple.push_back({0.4, {3, 1, 0.5}, {0, 0.65, -0.15}});
  const auto ref = pg::move<3>(triple, 5, {1e-14, 1e-14});
  const auto loose = regularized_encounter<3>(triple, 1, 0, 5, 1e-6);
  const auto fine = regularized_encounter<3>(triple, 1, 0, 5, 1e-12);
  s.check("perturbed binary and perturber against direct Cartesian DOP853", difference(fine.stars, ref), 2e-9);
  s.require("converges as tolerance tightens", difference(fine.stars, ref) < 0.001 * difference(loose.stars, ref));
  s.check("reverse time returns the triple", difference(regularized_encounter<3>(fine.stars, 1, 0, -5, 1e-12).stars, triple), 1e-9);
  s.check("KS bilinear constraint", fine.gauge_defect, 1e-10);
  const auto before = pg::integrals(triple), after = pg::integrals(fine.stars);
  s.check("three-body energy conservation", relative(after.energy, before.energy), 1e-9);
  s.check("linear momentum", norm(after.momentum - before.momentum), 1e-11);
  s.check("angular momentum", norm(after.angular_momentum - before.angular_momentum), 1e-10);

  calx::random::Stream stream(123, 6, 5, 0);
  const auto cluster = virialised(plummer_population(8, MassSpectrum::kroupa(8), 0.1, 1, stream));
  const auto segment = regularized_encounter<8>(cluster, 5, 7, 0.1);
  s.check("nonadjacent pair and six perturbers against direct Hermite",
          difference(segment.stars, pg::hermite(cluster, 0.1, 0.0001).system), 1e-7);

  // Repeated snapshots at fixed total mass and target Plummer scale test the
  // relaxation *estimate*. A short direct integration checks numerical drift.
  double last = 0, max_drift = 0;
  for (std::size_t n : {16, 32, 64}) {
    double mean_time = 0;
    for (int trial = 0; trial < 32; ++trial) {
      const auto stars = virialised(plummer_cluster(n, 1, 1, stream));
      const auto c = cluster_summary(stars);
      mean_time += half_mass_relaxation_time(n, 1, c.radius_enclosing(0.5), std::log(0.4*n)) / 32;
      if (trial == 0) {
        const auto end = pg::hermite(stars, 0.025, 0.001);
        max_drift = std::max(max_drift, relative(pg::integrals(end.system).energy, pg::integrals(stars).energy));
      }
    }
    s.require("mean half-mass relaxation time increases with N", mean_time > last);
    last = mean_time;
  }
  s.check("direct energy conservation at three particle counts", max_drift, 1e-7);
  if (argc > 1 && std::string_view(argv[1]) == "--extended") {
    // Follow the same stars for one Plummer time unit. Specific energies can
    // change substantially through encounters even at fixed total energy.
    calx::random::Stream draws(52, 0, 0, 0);
    double previous = 1;
    for (std::size_t n : {16, 32, 64}) {
      std::vector<double> absolute_changes;
      double drift = 0;
      for (int trial = 0; trial < 32; ++trial) {
        const auto stars = virialised(plummer_cluster(n, 1, 1, draws));
        const auto a = cluster_summary(stars);
        const auto b = cluster_summary(pg::hermite(stars, 1, 0.003).system);
        drift = std::max(drift, relative(b.kinetic + b.potential, a.kinetic + a.potential));
        for (std::size_t i = 0; i < n; ++i)
          absolute_changes.push_back(std::abs(b.specific_energy[i] - a.specific_energy[i]));
      }
      std::sort(absolute_changes.begin(), absolute_changes.end());
      const auto middle = absolute_changes.size() / 2;
      const double median = 0.5 * (absolute_changes[middle-1] + absolute_changes[middle]);
      std::printf("  N = %zu median |delta E| = %.7g\n", n, median);
      s.require("typical specific energy change decreases across the seeded ensembles", median > 0 && median < previous);
      s.check("total energy across 32 direct evolutions", drift, 2e-6);
      previous = median;
    }
  }
  bool refused = false;
  try { (void)regularized_encounter<3>(triple, 0, 0, 5); } catch (const std::invalid_argument&) { refused = true; }
  s.require("distinct pair required", refused);
  return s.done();
}
