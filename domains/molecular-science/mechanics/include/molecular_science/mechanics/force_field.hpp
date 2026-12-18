// Fixed-charge mechanics in nm, kJ/mol, elementary charges and radians. See README.md.
#pragma once
#include <molecular_science/mechanics/ewald.hpp>
#include <molecular_science/mechanics/verlet.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <map>
#include <numbers>
#include <optional>
#include <set>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace molecular_science::mechanics {
using geometry::Vec3;
using geometry::Evaluation;

struct Particle { double charge = 0, sigma = 0, epsilon = 0; };
struct Bond { std::size_t i, j; double length, stiffness; };    // 1/2 K (r-r0)^2
struct Angle { std::size_t i, j, k; double radians, stiffness; }; // vertex j
struct Torsion {
  std::size_t i, j, k, l;
  int periodicity;
  double phase, amplitude; // A [1 + cos(n phi - phase)]
};
struct PairScale { std::size_t i, j; double coulomb, lj; };

struct Parameters {
  std::vector<Particle> particles;
  std::vector<Bond> bonds;
  std::vector<Angle> angles;
  std::vector<Torsion> torsions;
  std::vector<PairScale> exceptions; // override the shortest bond paths below
};
struct Nonbonded {
  std::optional<geometry::Box> box;
  double cutoff = 0;           // zero for isolated all-pairs, required for a periodic system
  double skin = 0.15;
  double switch_distance = 0;  // onset of quintic LJ taper, zero for hard truncation
  double coulomb14 = 1, lj14 = 1;
  bool auto_exclusions = true;
  std::optional<Ewald> ewald;
};
struct EnergyTerms {
  double bonds = 0, angles = 0, torsions = 0, lj = 0;
  double coulomb = 0, reciprocal = 0, self = 0; // coulomb includes pair corrections
  double total() const { return bonds + angles + torsions + lj + coulomb + reciprocal + self; }
};
struct Breakdown { Evaluation state; EnergyTerms terms; };

// Holds the neighbour cache. Give concurrent trajectories separate ForceField instances.
template<class Reciprocal>
class BasicForceField {
 public:
  template<class... Args>
  explicit BasicForceField(Parameters parameters, Nonbonded options = {}, Args&&... reciprocal_options)
      : p_(std::move(parameters)), opt_(options) {
    validate();
    setup_pairs();
    if (opt_.box) list_.emplace(*opt_.box, opt_.cutoff, opt_.skin);
    if (opt_.ewald) {
      if (!opt_.box) throw std::invalid_argument("Ewald requires a periodic box");
      double net = 0, absolute = 0, square = 0;
      for (auto a : p_.particles) {
        charges_.push_back(a.charge);
        net += a.charge;
        absolute += std::abs(a.charge);
        square += a.charge * a.charge;
      }
      if (!(std::abs(net) <= 1e-12 * absolute && std::isfinite(square)))
        throw std::invalid_argument("Ewald requires a neutral cell");
      reciprocal_.emplace(*opt_.box, *opt_.ewald, std::forward<Args>(reciprocal_options)...);
      self_ = -coulomb_constant * opt_.ewald->alpha / std::sqrt(std::numbers::pi) * square;
    }
  }

  std::size_t neighbour_builds() const { return list_ ? list_->builds() : 0; }
  Evaluation operator()(std::span<const Vec3> x) const { return detailed(x).state; }
  Breakdown detailed(std::span<const Vec3> x) const {
    if (x.size() != p_.particles.size()) throw std::invalid_argument("force field particle count mismatch");
    for (auto v : x)
      if (!finite(v)) throw std::invalid_argument("force field requires finite coordinates");
    Breakdown out;
    out.state.forces.resize(x.size());
    bonded(x, out);
    const auto ordinary = [&](std::size_t i, std::size_t j) {
      if (!scales_.empty() && scales_.contains({i, j})) return;
      const Vec3 d = displacement(x[i], x[j]);
      if (!opt_.cutoff || norm2(d) < opt_.cutoff * opt_.cutoff)
        nonbonded({i, j, 1, 1}, d, false, out);
    };
    if (list_) {
      for (const auto& [i, j] : list_->update(x)) ordinary(i, j);
    } else {
      for (std::size_t j = 1; j < x.size(); ++j)
        for (std::size_t i = 0; i < j; ++i) ordinary(i, j);
    }
    // Exceptions are intramolecular terms and survive the regular cutoff.
    for (const auto& [pair, scale] : scales_)
      nonbonded(scale, displacement(x[pair.first], x[pair.second]), true, out);
    if (reciprocal_) {
      out.terms.reciprocal = reciprocal_->add(x, charges_, out.state);
      out.terms.self = self_;
    }
    out.state.energy = out.terms.total();
    geometry::check(out.state, x.size());
    return out;
  }

 private:
  using Pair = VerletList::Pair;
  Parameters p_;
  Nonbonded opt_;
  std::map<Pair, PairScale> scales_;
  mutable std::optional<VerletList> list_;
  std::optional<Reciprocal> reciprocal_;
  std::vector<double> charges_;
  double self_ = 0;

  Vec3 displacement(Vec3 x, Vec3 y) const {
    return opt_.box ? opt_.box->minimum_image(x - y) : x - y;
  }
  void validate() const {
    const auto positive = [](double v) { return std::isfinite(v) && v > 0; };
    const auto nonnegative = [](double v) { return std::isfinite(v) && v >= 0; };
    if (p_.particles.empty()) throw std::invalid_argument("force field needs particles");
    if (!nonnegative(opt_.cutoff) || !nonnegative(opt_.skin) || !nonnegative(opt_.switch_distance) ||
        (opt_.switch_distance > 0 && opt_.switch_distance >= opt_.cutoff) ||
        !nonnegative(opt_.coulomb14) || !nonnegative(opt_.lj14))
      throw std::invalid_argument("invalid nonbonded options");
    for (auto a : p_.particles)
      if (!std::isfinite(a.charge) || !nonnegative(a.epsilon) || !nonnegative(a.sigma) ||
          (a.epsilon > 0 && a.sigma == 0))
        throw std::invalid_argument("invalid charge or Lennard-Jones parameters");
    const auto indices = [&](std::initializer_list<std::size_t> ids) {
      for (auto i : ids)
        if (i >= p_.particles.size() || std::count(ids.begin(), ids.end(), i) > 1)
          throw std::invalid_argument("invalid or repeated atom index");
    };
    std::set<Pair> seen;
    for (auto a : p_.bonds) {
      indices({a.i, a.j});
      if (!positive(a.length) || !nonnegative(a.stiffness) || !seen.insert(std::minmax(a.i, a.j)).second)
        throw std::invalid_argument("invalid or duplicate bond");
    }
    for (auto a : p_.angles) {
      indices({a.i, a.j, a.k});
      if (!nonnegative(a.radians) || a.radians > std::numbers::pi || !nonnegative(a.stiffness))
        throw std::invalid_argument("invalid angle restraint");
    }
    for (auto a : p_.torsions) {
      indices({a.i, a.j, a.k, a.l});
      if (a.periodicity <= 0 || !std::isfinite(a.phase) || !std::isfinite(a.amplitude))
        throw std::invalid_argument("invalid periodic torsion");
    }
    seen.clear();
    for (auto a : p_.exceptions) {
      indices({a.i, a.j});
      if (!nonnegative(a.coulomb) || !nonnegative(a.lj) || !seen.insert(std::minmax(a.i, a.j)).second)
        throw std::invalid_argument("invalid or duplicate nonbonded exception");
    }
  }

  void setup_pairs() {
    if (opt_.auto_exclusions && !p_.bonds.empty()) {
      const auto n = p_.particles.size();
      std::vector<std::vector<std::size_t>> neighbours(n);
      for (auto b : p_.bonds) {
        neighbours[b.i].push_back(b.j);
        neighbours[b.j].push_back(b.i);
      }
      // Breadth-first search to three bonds. For rings the shortest path wins.
      std::vector<std::size_t> visited(n, n), frontier, next;
      for (std::size_t i = 0; i < n; ++i) {
        frontier.assign(1, i);
        visited[i] = i;
        for (int depth = 1; depth <= 3; ++depth) {
          next.clear();
          for (auto j : frontier)
            for (auto k : neighbours[j]) if (visited[k] != i) {
              visited[k] = i;
              next.push_back(k);
              if (k > i) scales_[{i,k}] = {i, k, depth == 3 ? opt_.coulomb14 : 0, depth == 3 ? opt_.lj14 : 0};
            }
          frontier.swap(next);
        }
      }
    }
    for (auto p : p_.exceptions) {
      if (p.j < p.i) std::swap(p.i, p.j);
      scales_[{p.i, p.j}] = p;
    }
  }

  void bonded(std::span<const Vec3> x, Breakdown& out) const {
    auto& f = out.state.forces;
    for (auto b : p_.bonds) if (b.stiffness != 0) {
      const Vec3 d = displacement(x[b.i], x[b.j]);
      const double r = norm(d), dr = r - b.length;
      if (!(r > 0)) throw std::domain_error("zero bond length");
      const Vec3 force = (-b.stiffness * dr / r) * d;
      f[b.i] += force;
      f[b.j] -= force;
      out.terms.bonds += .5 * b.stiffness * dr * dr;
      out.state.virial += dot(d, force);
    }
    // Angles and torsions are invariant under uniform dilation and give no scalar virial.
    for (auto a : p_.angles) if (a.stiffness != 0) {
      const Vec3 u = displacement(x[a.i], x[a.j]), v = displacement(x[a.k], x[a.j]);
      const Vec3 eu = unit(u), ev = unit(v), normal = cross(eu, ev);
      const double delta = std::atan2(norm(normal), dot(eu, ev)) - a.radians;
      if (delta == 0) continue;
      const Vec3 moment = (a.stiffness * delta) * unit(normal);
      const Vec3 left = cross(moment, eu) / norm(u), right = cross(ev, moment) / norm(v);
      f[a.i] += left;
      f[a.j] -= left + right;
      f[a.k] += right;
      out.terms.angles += .5 * a.stiffness * delta * delta;
    }
    for (auto t : p_.torsions) if (t.amplitude != 0) {
      const Vec3 p = displacement(x[t.i], x[t.j]), axis = displacement(x[t.k], x[t.j]);
      const Vec3 q = displacement(x[t.l], x[t.k]), e = unit(axis);
      const Vec3 a = cross(e, p), b = cross(e, q);
      const Vec3 n = unit(a), m = unit(b);
      const double phi = std::atan2(dot(e, cross(n, m)), dot(n, m));
      const double phase = t.periodicity * phi - t.phase;
      out.terms.torsions += t.amplitude * (1 + std::cos(phase));
      const double torque = t.periodicity * t.amplitude * std::sin(phase);
      const Vec3 left = (-torque / norm2(a)) * a, right = (torque / norm2(b)) * b;
      const Vec3 rotation = -(dot(e, p) * left + dot(e, q) * right) / norm(axis);
      f[t.i] += left;
      f[t.j] -= left + rotation;
      f[t.k] += rotation - right;
      f[t.l] += right;
    }
  }

  void nonbonded(PairScale scale, Vec3 d, bool exception, Breakdown& out) const {
    const auto& a = p_.particles[scale.i];
    const auto& b = p_.particles[scale.j];
    const double charge = coulomb_constant * a.charge * b.charge;
    const double epsilon = scale.lj * std::sqrt(a.epsilon) * std::sqrt(b.epsilon);
    const bool electrostatic = charge != 0 && (scale.coulomb != 0 || opt_.ewald);
    if (epsilon == 0 && !electrostatic) return;
    const double r2 = norm2(d), r = std::sqrt(r2);
    if (!(r2 > 0 && std::isfinite(r2))) throw std::domain_error("singular nonbonded distance");
    double virial = 0;  // -r dU/dr
    if (epsilon != 0) {
      const double s = .5 * (a.sigma + b.sigma), y = s * s / r2, y6 = y * y * y;
      double energy = 4 * epsilon * y6 * (y6 - 1);
      double w = 24 * epsilon * y6 * (2 * y6 - 1);
      if (!exception && opt_.switch_distance > 0 && r > opt_.switch_distance) {
        const double width = opt_.cutoff - opt_.switch_distance;
        const double z = (r - opt_.switch_distance) / width, t = 1 - z;
        const double taper = t * t * t * (1 + 3*z + 6*z*z);
        w = taper * w + 30 * z * z * t * t * energy * r / width;
        energy *= taper;
      }
      out.terms.lj += energy;
      virial += w;
    }
    if (electrostatic) {
      double energy = charge * scale.coulomb / r;
      if (opt_.ewald) {
        const double alpha = opt_.ewald->alpha, z = alpha * r;
        // Reciprocal space contains the full erf complement even for excluded pairs.
        const double factor = exception ? scale.coulomb - std::erf(z) : std::erfc(z);
        energy = charge * factor / r;
        virial += 2 * charge * alpha * std::exp(-z*z) / std::sqrt(std::numbers::pi);
      }
      out.terms.coulomb += energy;
      virial += energy;
    }
    const Vec3 force = (virial / r2) * d;
    out.state.forces[scale.i] += force;
    out.state.forces[scale.j] -= force;
    out.state.virial += virial;
  }
};
using ForceField = BasicForceField<detail::ReciprocalSum>;
}  // namespace molecular_science::mechanics
