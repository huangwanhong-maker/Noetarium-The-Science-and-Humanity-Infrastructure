// A piece of the universe from nearly smooth to clumped: a cube of matter begun from the linear spectrum, gathered on a mesh, and the
// haloes found in it.
//
// The beginning is at `first` with the waves of today's linear matter carried back by the growth of matter alone (D of growth.hpp), as is the custom:
// light's small hand in the early growth, and the neutrinos' at small scales, are left out, so that the large scales are right today.
// Places and motions to second order (physis, particle_mesh.hpp), so that starting at z ≈ 20 to 50 is early enough; then steps even in a, or in
// ln a, on a mesh finer than the particles.
//
// Haloes are friends nearer than 0.2 of the mean spacing (Davis et al. 1985). Their masses are the particles' alone; few particles make them too heavy,
// and Warren et al. (2006, ApJ 646, 881) take N(1 − N^{−0.6}) for N. Haloes smaller than about two cells of the mesh do not hold
// together, and fewer are found than there are: with a mesh half the spacing, those beneath some hundreds of particles.
//
// Units: Mpc (not over h), solar masses.
//
// Checks: tests/check_simulation.cpp.

#pragma once

#include <cmath>
#include <cstdint>
#include <functional>
#include <vector>

#include <astronomy/cosmology/contents.hpp>
#include <astronomy/cosmology/structure.hpp>
#include <physis/computational_geometry/friends.hpp>
#include <physis/gravitation/particle_mesh.hpp>

namespace astronomy::cosmology {

struct SimulationOptions {
  double side = 200;           // Mpc
  std::size_t particles = 64;  // on a side, a power of two for speed
  std::size_t finer = 2;       // cells of the mesh to a particle's spacing
  double first = 30;           // the redshift of the beginning
  int steps = 40;
  std::uint64_t seed = 1;
  bool paired = false;         // every wave at its mean height (physis, periodic_field.hpp)
  std::size_t threads = 0;
  std::function<void(const physis::gravitation::Particles&)> seen = {};
};

struct Halo { double mass = 0; std::size_t particles = 0; physis::analysis::Point3 centre{}; };

struct Simulation {
  physis::analysis::PeriodicCube cube, mesh;
  physis::gravitation::Particles matter;
  double particle_mass = 0;     // M_☉
  double redshift() const { return 1 / matter.a - 1; }
  // today's spectrum of the matter, and of the waves it began from
  physis::analysis::MeasuredSpectrum spectrum, linear;
  std::vector<Halo> haloes(std::size_t least = 20, double friends = 0.2) const {
    const auto g = physis::computational_geometry::friends_of_friends(matter.x, friends * cube.cell(), cube.length, least);
    std::vector<Halo> out;
    for (const auto& m : g.members) {
      Halo h;
      h.particles = m.size();
      const double n = static_cast<double>(m.size());
      h.mass = particle_mass * n * (1 - std::pow(n, -0.6));
      const auto& o = matter.x[m[0]];
      for (const std::size_t i : m) for (std::size_t a = 0; a < 3; a++) { double d = matter.x[i][a] - o[a]; h.centre[a] += d - cube.length * std::round(d / cube.length); }
      for (std::size_t a = 0; a < 3; a++) { const double v = o[a] + h.centre[a] / n; h.centre[a] = v - cube.length * std::floor(v / cube.length); }
      out.push_back(h);
    }
    return out;
  }
};

// `today` is the linear spectrum of matter at z = 0.
inline Simulation simulate(const Contents& c, const MatterPower& today, const SimulationOptions& o = {}) {
  namespace pg = physis::gravitation;
  calx::scheduler::ThreadPool pool(o.threads ? o.threads : std::max(1u, std::thread::hardware_concurrency()));
  Simulation s;
  s.cube = {o.particles, o.side};
  s.mesh = {o.particles * o.finer, o.side};
  const double omega = matter_density_parameter(c) / (c.h * c.h);
  const auto u = universe(c);
  const pg::Growth growth(u, omega);
  s.particle_mass = matter_density_parameter(c) * critical_density_per_h2() * std::pow(megaparsec * s.cube.cell(), 3) / solar_mass;
  const auto waves = physis::analysis::gaussian_waves(s.cube, [&](double k) { return today(k); }, o.seed, pool, o.paired);
  s.linear = physis::analysis::measure_spectrum(waves, s.cube);
  const double a0 = 1 / (1 + o.first);
  s.matter = pg::lagrangian_particles(waves, s.cube, u, growth, a0, pool);
  // even in ln a at first and in a later: da = a/(1 + a/0.3) times a constant
  std::vector<double> steps{a0};
  const auto clock = [](double a) { return std::log(a) + a / 0.3; };
  const double t0 = clock(a0), t1 = clock(1);
  for (int i = 1; i < o.steps; i++) steps.push_back(calx::solvers::brent([&](double a) { return clock(a) - t0 - (t1 - t0) * i / o.steps; }, a0, 1, 1e-13).x);
  steps.push_back(1);
  pg::gather(s.matter, s.mesh, u, growth, omega, steps, pool, {.seen = o.seen});
  s.spectrum = physis::analysis::measure_spectrum(physis::analysis::waves_of(physis::analysis::density_contrast(s.matter.x, s.mesh, 3), s.mesh, pool), s.mesh, 3, s.matter.x.size());
  return s;
}

}  // namespace astronomy::cosmology
