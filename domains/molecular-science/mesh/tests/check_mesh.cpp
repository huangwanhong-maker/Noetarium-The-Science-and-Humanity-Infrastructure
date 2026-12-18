#include <molecular_science/mesh/particle_mesh.hpp>
#include <molecular_science/mechanics/water.hpp>
#include <calx/verification/check.hpp>
#include "../../mechanics/tests/fixtures/openmm.hpp"
#include "fixtures/pme.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>
#include <stdexcept>

namespace mm = molecular_science::mechanics;
namespace mesh = molecular_science::mesh;
using namespace molecular_science::geometry;
using calx::verification::Suite;
using mesh::Grid;
using mesh::ParticleMesh;

namespace {
mm::Parameters chain() {
  mm::Parameters p;
  p.particles = {{.35,.33,.5}, {-.2,.30,.32}, {.16,.28,.24}, {-.31,.32,.6}, {.25,.34,.7}, {-.25,.27,.33}};
  p.bonds = {{0,1,.15,53500}, {1,2,.15,53500}, {2,3,.15,53500}};
  p.angles = {{0,1,2,1.81,347}, {1,2,3,1.99,210}};
  p.torsions = {{0,1,2,3,3,.43,2.4}, {0,1,2,3,1,-.5,.72}};
  return p;
}

mm::Nonbonded settings() {
  mm::Nonbonded o;
  o.coulomb14 = 1 / 1.2;
  o.lj14 = .5;
  o.box = Box{{2.2,2.4,2.6}};
  o.cutoff = .95;
  o.switch_distance = .73;
  o.ewald = mm::Ewald{5.2, {18,19,20}};
  return o;
}

double maximum_error(const Positions& a, const Positions& b) {
  double err = 0;
  for (std::size_t i = 0; i < a.size(); ++i) err = std::max(err, norm(a[i] - b[i]));
  return err;
}

void assignment(Suite& s) {
  double worst = 0;
  for (int p = 4; p <= 10; ++p) for (double f : {0., .057, .37, .5, .913, .99999999}) {
    const auto w = mesh::detail::spline(f, p);
    double charge = 0, dipole = 0, dcharge = 0, ddipole = 0;
    for (std::size_t i = 0; i < std::size_t(p); ++i) {
      const double dx = static_cast<double>(i) + 1 - .5 * p - f;
      charge += w.value[i];
      dipole += dx * w.value[i];
      dcharge += w.slope[i];
      ddipole += dx * w.slope[i];
    }
    worst = std::max({worst, std::abs(charge-1), std::abs(dipole), std::abs(dcharge), std::abs(ddipole-1)});
  }
  s.check("spline charge and dipole identities and derivatives", worst, 2e-15);
}

void reference_cases(Suite& s, const mm::Parameters& p, const Positions& x,
                     const Evaluation& pme, double ewald_energy, const Positions& ewald_forces) {
  const auto o = settings();
  const auto a = ParticleMesh(p, o, {5.2, {64,64,64}, 5})(x);
  s.check("order-five OpenMM PME energy", a.energy - pme.energy, 2e-8, "kJ/mol");
  s.check("OpenMM PME forces", maximum_error(a.forces, pme.forces), 2e-7, "kJ/mol/nm");
  s.check("OpenMM PME numerical dilation virial", a.virial - pme.virial, 2e-6, "kJ/mol");

  const auto b = ParticleMesh(p, o, {5.2, {64,64,64}, 10})(x);
  s.check("order-ten energy vs OpenMM direct Ewald", b.energy - ewald_energy, 1e-7, "kJ/mol");
  s.check("forces vs OpenMM direct Ewald", maximum_error(b.forces, ewald_forces), 3e-6, "kJ/mol/nm");
  const auto target = mm::ForceField(p, o)(x);
  s.check("order-ten virial vs direct Ewald", b.virial - target.virial, 4e-7, "kJ/mol");

  double previous_e = 0, previous_f = 0;
  for (std::size_t n : {16,32,64}) {
    const auto y = ParticleMesh(p, o, {5.2, {n,n,n}, 6})(x);
    const double e = std::abs(y.energy - target.energy), f = maximum_error(y.forces, target.forces);
    s.check("order-six refinement in energy", e, n == 16 ? 2 : previous_e/10, "kJ/mol");
    s.check("order-six refinement in force", f, n == 16 ? 25 : previous_f/10, "kJ/mol/nm");
    previous_e = e;
    previous_f = f;
  }
  s.check("fine order-six force convergence", previous_f, 4e-3, "kJ/mol/nm");
}

// Minus the derivative at zero. Use coarse meshes to expose differentiation
// errors that comparison at a fine, nearly translation-invariant mesh could hide.
double response(auto energy) {
  constexpr double h = 2e-5;
  return (8*(energy(-h) - energy(h)) - (energy(-2*h) - energy(2*h))) / (12*h);
}

void derivatives(Suite& s, Grid grid) {
  const auto p = chain();
  const auto o = settings();
  const auto x = reference::chain_xyz;
  const ParticleMesh field(p, o, grid);
  const auto y = field(x);
  Positions numerical(x.size());
  for (std::size_t i = 0; i < x.size(); ++i)
    for (std::size_t d = 0; d < 3; ++d)
      numerical[i][d] = response([&](double h) {
        auto r = x;
        r[i][d] += h;
        return field(r).energy;
      });
  s.check("analytic PME force vs Cartesian differences", maximum_error(numerical, y.forces), 3e-7, "kJ/mol/nm");
  const double w = response([&](double h) {
    auto r = x;
    auto strained = o;
    strained.box->lengths *= std::exp(h);
    for (auto& v : r) v *= std::exp(h);
    return ParticleMesh(p, strained, grid)(r).energy;
  });
  s.check("analytic virial vs logarithmic cell differences", y.virial - w, 3e-7, "kJ/mol");
  auto moved = x;
  moved[0] += Vec3{-4.4, 2.4, 0};
  moved[4].z -= 2.6;
  const auto remapped = field(moved);
  s.check("periodic image energy", remapped.energy - y.energy, 2e-10, "kJ/mol");
  s.check("periodic image forces", maximum_error(remapped.forces, y.forces), 2e-9, "kJ/mol/nm");
  s.require("periodic remap reuses list", field.neighbour_builds() == 1);
}

void interlaced(Suite& s) {
  const auto p = mm::flexible_tip3p(2);
  const auto o = settings();
  auto x = reference::water_xyz;
  const ParticleMesh single(p, o, {5.2});
  const auto a = single(x), c = ParticleMesh(p, o, {5.2, {32,32,32}, 6, true})(x);
  for (auto& r : x) r -= o.box->lengths / 64;
  const auto b = single(x);
  s.check("interlace averages mesh energies", c.energy - .5 * (a.energy + b.energy), 2e-10, "kJ/mol");
  auto mean = a.forces;
  for (std::size_t i = 0; i < x.size(); ++i) mean[i] = .5 * (a.forces[i] + b.forces[i]);
  s.check("interlace averages gradients", maximum_error(c.forces, mean), 2e-9, "kJ/mol/nm");
  const auto net = [](const Positions& f) { return norm(std::accumulate(f.begin(), f.end(), Vec3{})); };
  s.check("alias force reduced on this water configuration", net(c.forces), .05 * net(a.forces), "kJ/mol/nm");
}

void exceptions(Suite& s) {
  auto o = settings();
  o.ewald.reset();  // mesh activates the real-space split
  mm::Parameters p;
  p.particles = {{.5,.3,.4}, {-.5,.4,.9}};
  p.exceptions = {{0,1,0,0}};
  constexpr double r = 1.02; // beyond real-space cutoff
  const Positions x{{0,0,0}, {r,0,0}};
  const auto excluded = ParticleMesh(p, o, {5.2})(x);
  p.exceptions = {{1,0,.4,.5}};
  const auto scaled = ParticleMesh(p, o, {5.2})(x);
  const double q = -.25 * .4 * mm::coulomb_constant / r, y = std::pow(.35 / r, 6);
  const double e = q + 4 * .3 * y * (y - 1), w = q + 24 * .3 * y * (2*y - 1);
  s.check("Coulomb and LJ exceptions beyond cutoff", scaled.energy - excluded.energy - e, 1e-11, "kJ/mol");
  s.check("exception virial", scaled.virial - excluded.virial - w, 1e-11, "kJ/mol");
  s.check("exception force", scaled.forces[1].x - excluded.forces[1].x - w/r, 1e-11, "kJ/mol/nm");
  p.particles.push_back({0,0,0});
  const auto spectator = ParticleMesh(p, o, {5.2})(Positions{x[0],x[1],{.2,.4,.5}});
  s.check("neutral spectator leaves energy unchanged", spectator.energy - scaled.energy, 1e-11, "kJ/mol");
  s.check("zero force on spectator", norm(spectator.forces[2]), 1e-12, "kJ/mol/nm");
}

bool rejects(auto f) {
  try { f(); } catch (const std::logic_error&) { return true; }
  return false;
}

void validation(Suite& s) {
  auto p = chain();
  auto o = settings();
  const auto bad = [&](Grid g) { return rejects([&] { ParticleMesh field(p, o, g); }); };
  s.require("mismatched direct and mesh splits", bad({4.}));
  s.require("invalid spline order", bad({5.2, {32,32,32}, 11}));
  s.require("grid too short", bad({5.2, {5,32,32}}));
  s.require("odd real-transform axis", bad({5.2, {32,32,31}}));
  s.require("grid extent overflow", bad({5.2, {32,std::numeric_limits<std::size_t>::max(),32}}));
  s.require("particle count mismatch", rejects([&] { ParticleMesh(p, o, {5.2})(Positions(2)); }));
  o.ewald.reset();
  s.require("negative split", bad({-1.}));
  o.box.reset();
  s.require("periodic box required", bad({5.2}));
  o = settings();
  p.particles[0].charge += .01;
  s.require("charged cell rejected", bad({5.2}));
}
}  // namespace

int main() {
  Suite s;
  assignment(s);
  reference_cases(s, chain(), reference::chain_xyz,
                  {pme_reference::chain_energy, pme_reference::chain_forces, pme_reference::chain_virial},
                  reference::chain_ewald_energy, reference::chain_ewald_forces);
  reference_cases(s, mm::flexible_tip3p(2), reference::water_xyz,
                  {pme_reference::water_energy, pme_reference::water_forces, pme_reference::water_virial},
                  reference::water_ewald_energy, reference::water_ewald_forces);
  derivatives(s, {5.2, {16,16,32}, 6});
  derivatives(s, {5.2, {19,20,22}, 5, true});
  interlaced(s);
  exceptions(s);
  validation(s);
  return s.done();
}
