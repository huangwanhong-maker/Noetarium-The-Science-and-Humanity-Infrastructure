#include <molecular_science/mechanics/water.hpp>
#include <calx/verification/check.hpp>
#include "fixtures/openmm.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>
#include <random>
#include <set>

namespace mm = molecular_science::mechanics;
using namespace molecular_science::geometry;
using calx::verification::Suite;

namespace {
mm::Parameters chain() {
  mm::Parameters p;
  p.particles = {{.35,.33,.5}, {-.2,.30,.32}, {.16,.28,.24}, {-.31,.32,.6}, {.25,.34,.7}, {-.25,.27,.33}};
  p.bonds = {{0,1,.15,53500}, {1,2,.15,53500}, {2,3,.15,53500}};
  p.angles = {{0,1,2,1.81,347}, {1,2,3,1.99,210}};
  p.torsions = {{0,1,2,3,3,.43,2.4}, {0,1,2,3,1,-.5,.72}};
  return p;
}
mm::Nonbonded setting(bool periodic) {
  mm::Nonbonded o;
  o.coulomb14 = 1 / 1.2;
  o.lj14 = .5;
  if (periodic) {
    o.box = Box{{2.2,2.4,2.6}};
    o.cutoff = .95;
    o.switch_distance = .73;
    o.ewald = mm::Ewald{5.2, {18,19,20}};
  }
  return o;
}
bool rejects(auto operation) {
  try { operation(); } catch (const std::logic_error&) { return true; }
  return false;
}
double maximum_error(const Positions& a, const Positions& b) {
  double err = 0;
  for (std::size_t i = 0; i < a.size(); ++i) err = std::max(err, norm(a[i] - b[i]));
  return err;
}
void oracle(Suite& s, const mm::Parameters& p, const Positions& x, bool periodic,
            double energy, const Positions& forces) {
  const auto o = setting(periodic);
  const mm::ForceField field(p, o);
  const auto y = field(x);
  s.check("energy difference from OpenMM Reference", y.energy - energy, periodic ? 2e-8 : 2e-10, "kJ/mol");
  s.check("maximum force vector error relative to OpenMM", maximum_error(y.forces, forces),
          periodic ? 1e-7 : 2e-9, "kJ/mol/nm");
  Vec3 total{}, torque{};
  double virial = 0;
  for (std::size_t i = 0; i < x.size(); ++i) {
    total += y.forces[i];
    torque += cross(x[i], y.forces[i]);
    virial += dot(x[i], y.forces[i]);
  }
  s.check("zero net force", norm(total), 2e-10);
  if (!periodic) {
    s.check("zero torque in vacuum", norm(torque), 1e-10);
    s.check("isolated virial from Cartesian forces", y.virial - virial, 1e-10);
  } else {
    auto shifted = x;
    shifted[1] += Vec3{2.2, -4.8, 2.6};
    shifted[3] += Vec3{-2.2, 0, 5.2};
    const auto wrapped = field(shifted);
    s.check("lattice remapping across molecules and bonds", wrapped.energy - y.energy, 2e-10);
    s.check("remapped forces", maximum_error(wrapped.forces, y.forces), 1e-9);
    s.require("no list rebuild for whole-box displacements", field.neighbour_builds() == 1);
  }
}

void derivatives(Suite& s, const mm::Parameters& p, const Positions& x, mm::Nonbonded o) {
  // Deliberately truncate reciprocal space. The virial must differentiate this
  // finite series, including its explicit dependence on cell dimensions.
  if (o.ewald) o.ewald = mm::Ewald{4.6, {5,6,7}};
  const mm::ForceField field(p, o);
  const auto a = field(x);
  double worst = 0;
  const double h = 2e-5;
  const auto derivative = [h](auto energy) {
    return (8 * (energy(h) - energy(-h)) - (energy(2*h) - energy(-2*h))) / (12*h);
  };
  for (std::size_t i = 0; i < x.size(); ++i)
    for (std::size_t j = 0; j < 3; ++j) {
      const double f = -derivative([&](double dx) {
        auto displaced = x;
        displaced[i][j] += dx;
        return field(displaced).energy;
      });
      worst = std::max(worst, std::abs(f - a.forces[i][j]));
    }
  s.check("Cartesian forces vs energy differences", worst, 3e-7, "kJ/mol/nm");
  auto scaled = [&](double delta) {
    auto y = x;
    auto options = o;
    for (auto& r : y) r *= std::exp(delta);
    if (options.box) options.box->lengths *= std::exp(delta);
    return mm::ForceField(p, options)(y).energy;
  };
  s.check("virial vs isotropic dilation", a.virial + derivative(scaled), 3e-7, "kJ/mol");
}

void exceptions(Suite& s) {
  auto p = chain();
  p.particles.resize(4);
  for (auto& a : p.particles) a = {.1,.3,.2};
  auto o = setting(false);
  o.cutoff = .2;
  const Positions x(reference::chain_xyz.begin(), reference::chain_xyz.begin() + 4);
  const auto v = mm::ForceField(p, o).detailed(x);
  const double r = norm(x[0] - x[3]), t = std::pow(.3 / r, 6);
  s.check("1-4 Coulomb scaling beyond ordinary cutoff", v.terms.coulomb - .01 * mm::coulomb_constant / (1.2*r), 1e-13);
  s.check("1-4 Lennard-Jones scaling", v.terms.lj - .4 * (t*t - t), 1e-14);
  p.bonds.push_back({3,0,.2,0});
  const auto ring = mm::ForceField(p, o).detailed(x);
  s.check("shorter ring path overrides 1-4", std::abs(ring.terms.lj) + std::abs(ring.terms.coulomb), 0);
  p.exceptions.push_back({3,0,.3,0});
  const auto overridden = mm::ForceField(p, o).detailed(x);
  s.check("explicit reversed override", overridden.terms.coulomb - .003 * mm::coulomb_constant / r, 1e-13);
  p.exceptions.push_back({0,3,0,0});
  s.require("duplicate override rejected", rejects([&] { mm::ForceField field(p, o); }));
}

void lattice(Suite& s) {
  // NaCl conventional cell, eight point charges. At alpha*d=6 the neglected
  // real contribution at the first shell is below 10^-15 in Madelung units.
  constexpr double d = .282;
  mm::Parameters p;
  Positions x;
  for (int i : {0, 1}) for (int j : {0, 1}) for (int k : {0, 1}) {
    x.push_back({i*d, j*d, k*d});
    p.particles.push_back({(i+j+k)%2 ? -1. : 1., 0, 0});
  }
  mm::Nonbonded o;
  o.box = Box{{2*d,2*d,2*d}};
  o.cutoff = .99*d;
  o.ewald = mm::Ewald{6/d, {24,24,24}};
  const auto a = mm::ForceField(p,o)(x);
  const double conversion = d / (4 * mm::coulomb_constant);
  constexpr double madelung = 1.747564594633182;
  s.check("NaCl Madelung constant", -a.energy * conversion - madelung, 2e-11);
  s.check("converged lattice virial equals energy", (a.virial - a.energy) * conversion, 2e-10);
  s.check("centrosymmetric lattice forces", maximum_error(a.forces, Positions(8)), 1e-9);
  o.ewald = mm::Ewald{5.5/d, {8,8,8}};
  const double coarse = mm::ForceField(p,o)(x).energy;
  o.ewald->modes = {23,23,23};
  const double refined = mm::ForceField(p,o)(x).energy;
  s.require("reciprocal refinement and split-parameter independence",
            std::abs(coarse - a.energy) > .01 && std::abs(refined - a.energy) < 2e-8);
  p.particles[0].charge = 0;
  s.require("charged periodic Ewald cell rejected", rejects([&] { mm::ForceField field(p,o); }));
}

void neighbours(Suite& s) {
  std::mt19937_64 rng(1981);
  std::uniform_real_distribution<double> unif(-.5, 1.5);
  double worst = 0;
  for (const Vec3 side : {Vec3{1.6,1.7,2.4}, Vec3{4.2,5.4,6.4}}) {
    const Box box{side};
    constexpr double cutoff = .79, skin = .2;
    Positions x(110);
    mm::Parameters p;
    for (auto& r : x) {
      r = {side.x * unif(rng), side.y * unif(rng), side.z * unif(rng)};
      p.particles.push_back({0, .027, .4});
    }
    mm::VerletList list(box, cutoff, skin);
    using Pairs = std::set<mm::VerletList::Pair>;
    Pairs expected;
    for (std::size_t i = 0; i < x.size(); ++i)
      for (std::size_t j = i + 1; j < x.size(); ++j)
        if (norm(box.minimum_image(x[i] - x[j])) <= cutoff + skin) expected.emplace(i,j);
    const auto actual = list.update(x);
    s.require("sparse periodic cell list matches brute force without duplicates",
              Pairs(actual.begin(), actual.end()) == expected && actual.size() == expected.size());
    mm::Nonbonded o;
    o.box = box;
    o.cutoff = cutoff;
    o.skin = skin;
    o.switch_distance = .61;
    const mm::ForceField cached(p,o);
    o.skin = 0;
    for (int step = 0; step < 8; ++step) {
      for (auto& r : x) r = box.wrap(r + Vec3{unif(rng)*.035, unif(rng)*.035, .015});
      const auto a = cached(x), b = mm::ForceField(p,o)(x);
      worst = std::max(worst, std::abs(a.energy - b.energy) / (1 + std::abs(b.energy)));
      for (std::size_t i = 0; i < x.size(); ++i)
        worst = std::max(worst, norm(a.forces[i] - b.forces[i]) / (1 + norm(b.forces[i])));
    }
    s.require("skin reused and rebuilt during motion", cached.neighbour_builds() > 1 && cached.neighbour_builds() < 8);
  }
  s.check("moving cached list vs forced refresh", worst, 2e-12);
  mm::VerletList small({{2,2,2}}, .8, .1);
  Positions wrapped{{1.99,0,0},{.95,0,0}};
  small.update(wrapped);
  wrapped[0].x = .01;
  small.update(wrapped);
  s.require("wrapped move below half skin", small.builds() == 1);
  wrapped[0].x = .06;
  small.update(wrapped);
  s.require("half skin crossing rebuilds", small.builds() == 2);
}

void pair_limits(Suite& s) {
  mm::Parameters p;
  p.particles = {{0,.3,.25},{0,.4,1}};
  const auto minimum = mm::ForceField(p)(Positions{{},{.35 * std::pow(2.,1./6),0,0}});
  s.check("Lorentz-Berthelot well depth", minimum.energy + .5, 1e-14);
  s.check("force vanishes at well minimum", norm(minimum.forces[0]), 1e-13);
  mm::Nonbonded o;
  o.box = Box{{2,2,2}};
  o.cutoff = .9;
  o.switch_distance = .7;
  const mm::ForceField v(p,o);
  const auto edge = v(Positions{{},{.9 - 1e-8,0,0}});
  s.check("switched energy vanishes at outer edge", edge.energy, 1e-20);
  s.check("switched force vanishes at outer edge", norm(edge.forces[0]), 1e-12);
  s.check("minimum-image LJ across a face", v(Positions{{.1,0,0},{1.7,0,0}}).energy -
          mm::ForceField(p)(Positions{{},{.4,0,0}}).energy, 1e-14);
  o.cutoff = 1.01;
  s.require("unsafe cutoff rejected", rejects([&] { mm::ForceField field(p,o); }));
  s.require("wrong coordinate count", rejects([&] { v(Positions(3)); }));
  s.require("singular contact", rejects([&] { v(Positions(2)); }));
  s.require("nonfinite position", rejects([&] { v(Positions{{},{NAN,0,0}}); }));
  p.bonds.push_back({0,2,.1,3});
  s.require("invalid bond index", rejects([&] { mm::ForceField field(p); }));
  const Positions line{{}, {.15,0,0}, {.30,0,0}, {.45,0,0}, {.61,0,0}, {.8,0,0}};
  s.require("collinear torsion plane", rejects([&] {
    auto collinear = chain();
    collinear.angles.clear();
    mm::ForceField field(collinear);
    field(line);
  }));
}
}  // namespace

int main() {
  Suite s;
  oracle(s, chain(), reference::chain_xyz, false, reference::chain_vacuum_energy, reference::chain_vacuum_forces);
  oracle(s, chain(), reference::chain_xyz, true, reference::chain_ewald_energy, reference::chain_ewald_forces);
  const auto waters = mm::flexible_tip3p(2);
  oracle(s, waters, reference::water_xyz, false, reference::water_vacuum_energy, reference::water_vacuum_forces);
  oracle(s, waters, reference::water_xyz, true, reference::water_ewald_energy, reference::water_ewald_forces);
  derivatives(s, chain(), reference::chain_xyz, setting(false));
  derivatives(s, chain(), reference::chain_xyz, setting(true));
  derivatives(s, waters, reference::water_xyz, setting(true));
  exceptions(s);
  lattice(s);
  neighbours(s);
  pair_limits(s);
  return s.done();
}
