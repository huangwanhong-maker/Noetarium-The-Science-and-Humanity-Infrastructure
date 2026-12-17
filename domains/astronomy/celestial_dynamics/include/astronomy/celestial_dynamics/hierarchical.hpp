// Hierarchical triples. Average both Keplerian orbits, keep the mutual quadrupole and optionally
// octupole potential and inner Schwarzschild apsidal advance. Both orbital planes are dynamical.
// Liu, Muñoz & Lai (2015), eqs. 4–16. See README.md for the normalisation and validity limits.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <stdexcept>

#include <calx/differentiation/jet.hpp>
#include <physis/dynamics/transition.hpp>
#include <physis/gravitation/post_newtonian.hpp>
#include <physis/mechanics/perturbations.hpp>
#include <physis/mechanics/two_body.hpp>

namespace astronomy::celestial_dynamics {

// For each Jacobi orbit, j = sqrt(1−e²) times its unit normal and e points to periapsis.
using TripleState = std::array<double, 12>;  // (j_inner, e_inner, j_outer, e_outer)
enum class TripleOrder { quadrupole, octupole };

struct SecularOrbit {
  double eccentricity = 0, inclination = 0, node = 0, argp = 0;
};

inline TripleState triple_state(const SecularOrbit& inner, const SecularOrbit& outer) {
  TripleState x;
  auto set = [&](const SecularOrbit& orbit, std::size_t k) {
    const auto [e, i, node, argp] = orbit;
    if (!(e >= 0 && e < 1 && i >= 0 && i <= std::numbers::pi && std::isfinite(node) && std::isfinite(argp)))
      throw std::invalid_argument("triple_state requires bound orbits with inclinations in [0, pi]");
    const auto axes = physis::mechanics::perifocal_to_inertial(node, i, argp);
    for (std::size_t d = 0; d < 3; ++d) {
      x[k + d] = std::sqrt(1 - e * e) * axes[d][2];
      x[k + 3 + d] = e * axes[d][0];
    }
  };
  set(inner, 0);
  set(outer, 6);
  return x;
}

struct TripleDiagnostics {
  double inner_e, outer_e, mutual_inclination;
  double hamiltonian;  // perturbation energy per unit inner circular angular momentum, inverse time
  physis::mechanics::Vec3 angular_momentum;  // total divided by outer circular angular momentum
  double constraint_error;  // maximum absolute violation of j²+e²=1 and j·e=0 on either orbit
  double secular_rate, octupole_strength, single_averaging_parameter, radial_ratio;
};

class HierarchicalTriple {
  double alpha_, asymmetry_, momentum_ratio_, frequency_, outer_motion_, gr_;
  TripleOrder order_;

  // Differentiate the Hamiltonian as a single scalar. Using |j_outer| instead of sqrt(1−e_outer²)
  // is equivalent on the constrained manifold. No division by either eccentricity is needed.
  template<class T>
  T energy(const std::array<T, 12>& x) const {
    using std::sqrt;
    auto dot = [&](int i, int j) { return x[i] * x[j] + x[i+1] * x[j+1] + x[i+2] * x[j+2]; };
    const T J2 = dot(6, 6), J = sqrt(J2), j2 = dot(0, 0);
    if (!(J2 > 0 && j2 > 0)) throw std::domain_error("radial orbit in secular triple");
    const T ee = dot(3, 3), jn = dot(0, 6) / J, en = dot(3, 6) / J;
    T h = (1 - 6 * ee - 3 * jn * jn + 15 * en * en) / 8;
    if (order_ == TripleOrder::octupole) {
      const T oct = dot(3, 9) * (8 * ee - 1 - 35 * en * en + 5 * jn * jn) + 10 * en * dot(0, 9) * jn;
      h += (15.0 / 64 * asymmetry_ * alpha_) * oct / J2;
    }
    return frequency_ * h / (J2 * J) - gr_ / sqrt(j2);
  }

 public:
  // The inner displacement runs from body 0 to body 1. The outer runs from their barycentre
  // to body 2. Input masses are GM in one consistent system of units. gm1 = 0 is the inner
  // test-particle limit. A finite c in the same units enables the inner 1PN precession.
  HierarchicalTriple(double gm0, double gm1, double gm2, double a, double outer_a,
                     TripleOrder order = TripleOrder::quadrupole, double c = std::numeric_limits<double>::infinity())
      : order_(order) {
    const double m = gm0 + gm1, total = m + gm2;
    if (!(gm0 > 0 && gm1 >= 0 && gm2 > 0 && std::isfinite(total) && a > 0 && outer_a > a &&
          std::isfinite(outer_a) && c > 0))
      throw std::invalid_argument("invalid masses, semimajor axes or light speed in hierarchical triple");
    alpha_ = a / outer_a;
    asymmetry_ = (gm0 - gm1) / m;
    momentum_ratio_ = (gm0 / m) * (gm1 / gm2) * std::sqrt((total / m) * alpha_);
    frequency_ = physis::mechanics::lidov_kozai_rate(a, m, gm2, outer_a, 0);
    outer_motion_ = std::sqrt(total / outer_a) / outer_a;
    gr_ = std::isfinite(c) ? physis::gravitation::periapsis_advance(a, 0, m, c) *
                              (std::sqrt(m / a) / a) / (2 * std::numbers::pi) : 0;
    if (!(frequency_ > 0 && outer_motion_ > 0 && std::isfinite(frequency_ + outer_motion_ + gr_ + momentum_ratio_)))
      throw std::invalid_argument("secular scales out of range");
  }

  // Milankovitch equations, directly usable with physis::dynamics::flow and flow_through.
  TripleState operator()(double, const TripleState& x) const {
    using namespace physis::geometry::operators;
    using physis::mechanics::Vec3;
    using physis::mechanics::cross;
    const auto gradient = energy(calx::differentiation::variables<12, 1>(x)).d;
    TripleState dx;
    auto rates = [&](std::size_t k, double scale) {
      auto block = [](const TripleState& y, std::size_t i) { return Vec3{y[i], y[i+1], y[i+2]}; };
      const auto j = block(x, k), e = block(x, k + 3);
      const auto gj = block(gradient, k), ge = block(gradient, k + 3);
      const auto dj = scale * (cross(gj, j) + cross(ge, e));
      const auto de = scale * (cross(ge, j) + cross(gj, e));
      for (std::size_t d = 0; d < 3; ++d) {
        dx[k + d] = dj[d];
        dx[k + 3 + d] = de[d];
      }
    };
    rates(0, 1);
    rates(6, momentum_ratio_);
    return dx;
  }

  TripleDiagnostics inspect(const TripleState& x) const {
    for (double z : x) if (!std::isfinite(z)) throw std::invalid_argument("nonfinite secular state");
    using namespace physis::geometry::operators;
    using physis::mechanics::Vec3;
    using physis::mechanics::norm;
    using physis::mechanics::dot;
    const Vec3 j{x[0],x[1],x[2]}, e{x[3],x[4],x[5]}, J{x[6],x[7],x[8]}, E{x[9],x[10],x[11]};
    const double a = norm(e), b = norm(E), q = dot(J, J), h = energy(x);
    if (!(a < 1 && b < 1 && std::isfinite(h))) throw std::domain_error("unbound or singular secular state");
    const double error = std::max({std::abs(dot(j, j) + a*a - 1), std::abs(q + b*b - 1),
                                   std::abs(dot(j, e)), std::abs(dot(J, E))});
    const double rate = frequency_ / (q * std::sqrt(q));
    return {a, b, std::acos(std::clamp(dot(j, J) / (norm(j) * norm(J)), -1.0, 1.0)),
            h, J + momentum_ratio_ * j, error, rate, asymmetry_ * alpha_ * b / q,
            rate / outer_motion_, alpha_ * (1 + a) / (1 - b)};
  }

  TripleState evolve(const TripleState& initial, double duration, const physis::dynamics::FlowOptions& options = {}) const {
    const auto d = inspect(initial);
    if (d.constraint_error > 1e-8 || d.radial_ratio >= 1 || !std::isfinite(duration))
      throw std::invalid_argument("initial triple must be consistent and radially nested, duration finite");
    const auto final = physis::dynamics::flow<12>(*this, 0, initial, duration, options).x;
    if (inspect(final).radial_ratio >= 1) throw std::domain_error("final orbits no longer radially nested");
    return final;
  }
};

}  // namespace astronomy::celestial_dynamics
