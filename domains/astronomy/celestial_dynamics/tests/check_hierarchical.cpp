// Double averages by independent quadrature, first eccentricity maximum, conservation, and direct Newtonian comparison.
#include <astronomy/celestial_dynamics/hierarchical.hpp>
#include <calx/verification/check.hpp>
#include <physis/gravitation/n_body.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <stdexcept>
#include <vector>

namespace cd = astronomy::celestial_dynamics;
namespace pg = physis::gravitation;
namespace pm = physis::mechanics;
namespace dy = physis::dynamics;
using namespace physis::geometry::operators;
using pm::Vec3;
using pm::norm;
using pm::dot;
using pm::cross;
using cd::TripleOrder;
constexpr double pi = std::numbers::pi;

static Vec3 block(const cd::TripleState& x, int k) { return {x[k], x[k+1], x[k+2]}; }

static bool invalid(auto operation) {
  try { operation(); }
  catch (const std::invalid_argument&) { return true; }
  return false;
}

// Sample each ellipse at uniform mean anomaly, and average the instantaneous l=2 and l=3
// terms of the Newtonian potential. This uses no secular vector equations.
static std::array<double, 2> legendre_averages(cd::SecularOrbit inner, cd::SecularOrbit outer) {
  auto orbit = [](cd::SecularOrbit o, double a) {
    std::array<Vec3, 128> points;
    for (std::size_t k = 0; k < points.size(); ++k) {
      const double e = o.eccentricity, nu = pm::true_anomaly(2 * pi * k / points.size(), e);
      points[k] = pm::state({a * (1-e*e), e, o.inclination, o.node, o.argp, nu}, 1)[0];
    }
    return points;
  };
  const auto inner_points = orbit(inner, 1), outer_points = orbit(outer, 16);
  double quad = 0, oct = 0;
  for (auto r : inner_points)
    for (auto R : outer_points) {
      const double z = dot(r, R) / (norm(r) * norm(R)), ratio = norm(r) / norm(R);
      const double h = -0.25 * ratio * ratio / norm(R);  // GM_outer = 0.25, sqrt(GM_inner a) = 1
      quad += h * (3 * z * z - 1) / 2;
      oct += h * 0.4 * ratio * (5 * z * z - 3) * z / 2;
    }
  const double n = inner_points.size() * outer_points.size();
  return {quad / n, oct / n};
}

int main() {
  calx::verification::Suite s;
  const cd::SecularOrbit inner{0.2,1.25,0.1,0.4}, outer{0.37,0.25,0.9,0.1};
  const auto x = cd::triple_state(inner, outer);
  const cd::HierarchicalTriple quad(0.7, 0.3, 0.25, 1, 16), oct(0.7, 0.3, 0.25, 1, 16, TripleOrder::octupole);
  const auto initial = quad.inspect(x);
  {
    const auto [q, o] = legendre_averages(inner, outer);
    s.check("quadrupole against independent double quadrature", initial.hamiltonian / q - 1, 1e-11);
    s.check("octupole against independent double quadrature", (oct.inspect(x).hamiltonian - initial.hamiltonian) / o - 1, 1e-11);
    const cd::HierarchicalTriple equal(0.5,0.5,0.25,1,16), equal_oct(0.5,0.5,0.25,1,16,TripleOrder::octupole);
    s.check("equal inner masses remove all octupole torques", calx::verification::max_difference(equal(0,x), equal_oct(0,x)), 0);
    const auto y = cd::triple_state(inner, {});
    s.check("initially circular outer orbit has zero octupole potential",
            oct.inspect(y).hamiltonian - quad.inspect(y).hamiltonian, 0);
    s.require("outer eccentricity vector can nevertheless start growing", norm(block(oct(0,y),9)) > 1e-10);
  }
  {
    const cd::HierarchicalTriple massless(1,0,0.25,1,16);
    const auto dx = massless(0,x);
    const auto axis = (1 / norm(block(x,6))) * block(x,6);
    const auto k = pm::lidov_kozai_rate(1,1,0.25,16,outer.eccentricity);
    const auto reference = pm::LidovKozai{k,axis}(0,std::array{x[0],x[1],x[2],x[3],x[4],x[5]});
    s.check("test particle rate agrees with physis on inclined outer plane",
            calx::verification::max_difference(std::span(dx).first(6), reference) / k, 1e-14);
    s.check("test particle exerts no back-reaction", norm(block(dx,6)) + norm(block(dx,9)), 0);
  }
  {
    // Solve for y = e_max² by eliminating inclination between quadrupole energy and |J|²
    // at ω = π/2 in the limit of a circular inner orbit. Finite inner angular momentum matters.
    const double i = 1.1, c = std::cos(i), eta = 0.21 / 0.2 * std::sqrt(1 / (1.25 * 16));
    const double b = 3 + 4 * c * eta + eta*eta / 4, d = 3 - eta * c - 5 * c * c;
    const double predicted = std::sqrt(2 * d / (b + std::sqrt(b*b + 4 * eta*eta * d)));
    const auto start = cd::triple_state({1e-5,i,0,0.1},{});
    auto turning = [&](double t, const cd::TripleState& y) { return dot(block(y,3), block(quad(t,y),3)); };
    const auto maximum = dy::flow_until<12>(quad, 0, start, 20 / quad.inspect(start).secular_rate, turning, dy::Crossing::falling);
    if (s.require("first eccentricity peak reached", maximum.crossed)) {
      s.check("comparable masses, first peak against analytic maximum", quad.inspect(maximum.x).inner_e - predicted, 1e-8);
      s.require("the fixed-plane formula is distinguishable", std::abs(pm::lidov_kozai_greatest_eccentricity(i) - predicted) > 0.05);
    }
  }
  {
    const cd::HierarchicalTriple relativistic(0.7,0.3,0.25,1,16,TripleOrder::octupole,300);
    const auto difference = block(relativistic(0,x),3) - block(oct(0,x),3);
    const auto direction = cross(block(x,0), block(x,3));
    const double precession = 3 / (300.0 * 300 * (1 - inner.eccentricity * inner.eccentricity));
    s.check("extra apsidal angular velocity from 1PN", norm(difference - (precession / norm(block(x,0))) * direction) / precession, 1e-14);
    const auto first = relativistic.inspect(x);
    std::vector<double> times(401);
    for (std::size_t k = 0; k < times.size(); ++k) times[k] = 0.025 * k / first.secular_rate;
    double angular = 0, energy = 0, constraint = 0, outer_change = 0;
    dy::flow_through<12>(relativistic, 0, x, times, [&](std::size_t, double, const cd::TripleState& y) {
      const auto z = relativistic.inspect(y);
      angular = std::max(angular, norm(z.angular_momentum - first.angular_momentum));
      energy = std::max(energy, std::abs(z.hamiltonian - first.hamiltonian) / first.secular_rate);
      constraint = std::max(constraint, z.constraint_error);
      outer_change = std::max(outer_change, std::abs(z.outer_e - first.outer_e));
    });
    s.check("octupole plus 1PN, normalised angular momentum", angular, 1e-11);
    s.check("normalised secular energy", energy, 1e-9);
    s.check("both vector constraints on both orbits", constraint, 1e-9);
    s.require("octupole exchanges outer eccentricity", outer_change > 1e-3);
    const auto q = quad.evolve(x, times.back());
    s.check("outer eccentricity constant at quadrupole order", quad.inspect(q).outer_e - initial.outer_e, 1e-10);
    s.require("outer plane evolves already at quadrupole order", norm(block(q,6) - block(x,6)) > 0.01);
  }
  {
    // A separate integration in Cartesian coordinates without orbital averaging. Equal inner masses
    // cancel the odd multipoles. Only approximate agreement is expected because short periods remain.
    constexpr double A = 16, e = 0.12, i = 1;
    const cd::HierarchicalTriple model(0.5,0.5,1,1,A);
    const auto start = cd::triple_state({e,i,0,0.45},{});
    const auto [r,v] = pm::state({1-e*e,e,i,0,0.45,0},1);
    pg::System bodies{{0.5,-0.5*r,-0.5*v},{0.5,0.5*r,0.5*v},{1,{A,0,0},{0,std::sqrt(2/A),0}}};
    pg::to_centre_of_mass(bodies);
    const double t = 1 / model.inspect(start).secular_rate;
    const auto secular = model.evolve(start, t);
    const auto direct = pg::move<3>(bodies, t);
    const auto q = direct[1].r - direct[0].r, w = direct[1].v - direct[0].v;
    const auto j = cross(q,w), ecc = cross(w,j) - (1 / norm(q)) * q;
    const auto R = direct[2].r - 0.5 * (direct[0].r + direct[1].r), V = direct[2].v - 0.5 * (direct[0].v + direct[1].v);
    const auto J = (1 / std::sqrt(2*A)) * cross(R,V);
    s.check("direct Newtonian comparison after one secular time, inner j", norm(j - block(secular,0)), 0.015);
    s.check("inner eccentricity vector", norm(ecc - block(secular,3)), 0.015);
    s.check("outer angular momentum vector", norm(J - block(secular,6)), 0.002);
  }
  {
    auto bad = x;
    bad[3] += 0.01;
    s.require("invalid vector rejected at entry", invalid([&] { quad.evolve(bad, 1); }));
    s.require("overlapping radial ranges rejected at entry", invalid([&] { quad.evolve(cd::triple_state(inner, {0.99}), 1); }));
    s.require("unbound initial orbit rejected", invalid([&] { cd::triple_state({1}, outer); }));
    s.require("negative mass rejected", invalid([] { cd::HierarchicalTriple(1,-0.1,0.5,1,12); }));
  }
  return s.done();
}
