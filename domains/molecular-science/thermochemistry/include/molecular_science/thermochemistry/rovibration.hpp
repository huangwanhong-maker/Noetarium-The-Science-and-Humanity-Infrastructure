// Bound rovibrational levels of a diatomic on one uncoupled Sigma-state
// curve. A sine DVR acts on the reduced radial function u(r) = r R(r).
#pragma once

#include <molecular_science/thermochemistry/nuclear.hpp>
#include <calx/linalg/eigen.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <optional>
#include <stdexcept>
#include <vector>

namespace molecular_science::thermochemistry {

struct MorseWell {
  double depth_cm, equilibrium_nm, inverse_nm;

  void validate() const {
    nuclear_detail::positive(depth_cm);
    nuclear_detail::positive(equilibrium_nm);
    nuclear_detail::positive(inverse_nm);
  }

  // spectroscopic inputs omega_e and omega_e*x_e are both in cm^-1
  static MorseWell from_constants(double reduced_mass_da, double equilibrium_nm,
                                  double harmonic_cm, double anharmonic_cm) {
    const auto k = nuclear_detail::kinetic / nuclear_detail::positive(reduced_mass_da);
    nuclear_detail::positive(harmonic_cm);
    nuclear_detail::positive(anharmonic_cm);
    MorseWell well{.25 * harmonic_cm * harmonic_cm / anharmonic_cm,
                   equilibrium_nm, std::sqrt(anharmonic_cm / k)};
    well.validate();
    return well;
  }

  double operator()(double r_nm) const {
    validate();
    nuclear_detail::positive(r_nm);
    const double d = std::expm1(-inverse_nm * (r_nm - equilibrium_nm));
    const double value = depth_cm * d * d;
    if (!std::isfinite(value)) throw std::range_error("Morse energy overflow");
    return value;
  }

  // Analytic solution on the entire line, useful when the physical origin
  // lies deep inside the repulsive wall. No centrifugal term here.
  double full_line_energy(unsigned v, double reduced_mass_da) const {
    validate();
    const auto k = nuclear_detail::kinetic / nuclear_detail::positive(reduced_mass_da);
    const auto t = (v + .5) * inverse_nm * std::sqrt(k);
    if (!(t < std::sqrt(depth_cm))) throw std::domain_error("unbound Morse quantum number");
    return t * (2 * std::sqrt(depth_cm) - t);
  }
};

struct RadialGrid {
  double lower_nm, upper_nm;  // Dirichlet boundaries, excluded from the grid
  std::size_t points;        // number of interior points
};

struct RovibrationalLevel {
  std::size_t v;
  unsigned j;
  double energy_cm;
  double mean_radius_nm;
  double rotation_cm;    // expectation of h/(8 pi^2 c mu r^2)
  double wall_weight;    // first and last three coordinate samples
  double high_frequency_weight;  // highest three sine basis functions
};

struct SpinWeights {
  unsigned even = 1, odd = 1;
  std::uint64_t degeneracy(unsigned j) const {
    return (2ULL * j + 1) * (j % 2 ? odd : even);
  }
};

struct RovibrationalSum {
  NuclearPartition partition;
  double odd_fraction;
  double angular_tail_bound;
  double wall_weight, high_frequency_weight;
  double ceiling_over_kt;
};

class RovibrationalLevels {
 public:
  // The supplied energy ceiling is usually the curve's dissociation limit.
  // Any other finite ceiling deliberately truncates the bound-state sum.
  template<class Potential>
  RovibrationalLevels(double reduced_mass_da, const Potential& potential, double ceiling_cm,
                      RadialGrid grid, unsigned maximum_j)
      : ceiling_(ceiling_cm), maximum_j_(maximum_j) {
    const auto [lo, hi, n] = grid;
    if (!(lo >= 0 && hi > lo && std::isfinite(hi) && n >= 8 && n <= 512 &&
          maximum_j <= 2048 && std::isfinite(ceiling_)))
      throw std::invalid_argument("invalid radial grid, energy ceiling or rotational cutoff");
    const auto k = nuclear_detail::positive(nuclear_detail::kinetic / nuclear_detail::positive(reduced_mass_da));
    minimum_b_ = nuclear_detail::positive(k / hi / hi);
    const double length = hi - lo;
    const auto kinetic = nuclear_detail::positive(k * std::numbers::pi * std::numbers::pi / length / length);
    std::vector<double> r(n), b(n), potential_cm(n);
    for (std::size_t i = 0; i < n; ++i) {
      r[i] = lo + length * ((i + 1.) / (n + 1));
      if (!(r[i] > (i ? r[i - 1] : lo) && r[i] < hi)) throw std::domain_error("unresolved radial grid");
      b[i] = nuclear_detail::positive(k / r[i] / r[i]);
      potential_cm[i] = potential(r[i]);
      if (!std::isfinite(potential_cm[i])) throw std::domain_error("nonfinite radial potential");
    }
    // Product-to-sum in the discrete sine transform gives T_ij from two
    // cosine moments. Precomputation keeps kinetic assembly quadratic.
    const auto period = 2 * (n + 1);
    std::vector<long double> cosine(period), moment(period);
    const auto angle = std::numbers::pi_v<long double> / (n + 1);
    for (std::size_t i = 0; i < period; ++i) cosine[i] = std::cos(angle * i);
    for (std::size_t i = 0; i < period; ++i)
      for (std::size_t m = 1; m <= n; ++m) moment[i] += m * m * cosine[(i * m) % period];
    calx::linalg::Matrix h0(n);
    for (std::size_t i = 0; i < n; ++i) {
      for (std::size_t j = 0; j <= i; ++j) {
        h0(i, j) = double(kinetic * (moment[i - j] - moment[i + j + 2]) / (n + 1));
        if (!std::isfinite(h0(i, j))) throw std::range_error("radial kinetic energy overflow");
      }
      h0(i, i) += potential_cm[i];
    }
    std::vector<double> high(3 * n);
    for (std::size_t m = 0; m < 3; ++m)
      for (std::size_t i = 0; i < n; ++i)
        high[m * n + i] = double(std::sqrt(2.L / (n + 1)) * std::sin(angle * ((n - m) * (i + 1) % period)));

    for (unsigned j = 0; j <= maximum_j; ++j) {
      auto h = h0;
      for (std::size_t i = 0; i < n; ++i) {
        h(i, i) += b[i] * j * (j + 1);
        if (!std::isfinite(h(i, i))) throw std::range_error("radial Hamiltonian overflow");
      }
      const auto eigen = calx::linalg::symmetric_eigen(h);
      if (eigen.values.front() >= ceiling_) break;  // later J only raises the potential
      for (std::size_t v = 0; v < n; ++v) {
        const double energy = eigen.values[v];
        if (!std::isfinite(energy)) throw std::domain_error("invalid radial eigenvalue");
        if (energy >= ceiling_) break;
        double radius = 0., rotation = 0., wall = 0., edge = 0.;
        for (std::size_t i = 0; i < n; ++i) {
          const double probability = eigen.vectors(i, v) * eigen.vectors(i, v);
          radius += probability * r[i];
          rotation += probability * b[i];
          if (i < 3 || i + 3 >= n) wall += probability;
        }
        for (std::size_t m = 0; m < 3; ++m) {
          double projection = 0.;
          for (std::size_t i = 0; i < n; ++i) projection += high[m * n + i] * eigen.vectors(i, v);
          edge += projection * projection;
        }
        if (!(std::isfinite(radius) && std::isfinite(rotation) && std::isfinite(wall) && std::isfinite(edge)))
          throw std::domain_error("invalid radial eigenfunction");
        levels_.push_back({v, j, energy, radius, rotation, wall, edge});
      }
    }
    if (levels_.empty()) throw std::domain_error("no states below the energy ceiling");
  }

  const std::vector<RovibrationalLevel>& levels() const { return levels_; }

  const RovibrationalLevel& at(std::size_t v, unsigned j) const {
    for (const auto& level : levels_)
      if (level.v == v && level.j == j) return level;
    throw std::out_of_range("requested (v,J) absent from the calculated spectrum");
  }

  RovibrationalSum sum(double temperature, SpinWeights spin = {}) const {
    NuclearSpectrum included;
    for (const auto& l : levels_) {
      const auto g = spin.degeneracy(l.j);
      if (g) included.levels.push_back({l.energy_cm, g});
    }
    const auto q = nuclear_partition(included, temperature);
    const long double beta = static_cast<long double>(kelvin_per_cm) / temperature;
    long double odd = 0., wall = 0., edge = 0., tail = 0.;
    for (const auto& l : levels_) {
      const auto g = spin.degeneracy(l.j);
      if (g) {
        const long double delta = static_cast<long double>(l.energy_cm) - q.ground_cm;
        const long double w = g * std::exp(-beta * delta);
        if (l.j % 2) odd += w;
        wall += w * l.wall_weight;
        edge += w * l.high_frequency_weight;
      }
      if (l.j == maximum_j_) {
        // At every grid point B(r) >= B(upper boundary). By min-max,
        // each next J shifts every eigenvalue up by at least 2(J+1) B_min.
        const long double first = maximum_j_ + 1;
        const long double gap = 2 * first * minimum_b_;
        if (l.energy_cm + gap >= ceiling_) continue;
        const auto x = beta * (static_cast<long double>(l.energy_cm) - q.ground_cm + gap);
        const auto step = beta * 2 * (first + 1) * minimum_b_;
        tail += std::max(spin.even, spin.odd) * nuclear_detail::tail(x, step, 2 * first + 1, 2);
      }
    }
    const auto z = std::exp(q.log_q);
    return {q, double(odd / z), double(tail / z), double(wall / z), double(edge / z),
            double(beta * (static_cast<long double>(ceiling_) - q.ground_cm))};
  }

 private:
  std::vector<RovibrationalLevel> levels_;
  double ceiling_, minimum_b_;
  unsigned maximum_j_;
};

// Replace the entire external rotation and stretch. The coupled log q goes
// into the vibration slot. Spin weights supersede the classical divisor.
inline MolecularState rovibrational_gas(const Molecule& molecule, const RovibrationalLevels& levels,
                                        double temperature, double pressure = bar,
                                        std::optional<SpinWeights> spin = std::nullopt,
                                        double tolerance = 1e-7) {
  if (molecule.rotation_cm.size() != 1 || molecule.vibration_cm.size() != 1 ||
      (molecule.symmetry != 1 && molecule.symmetry != 2) || (molecule.symmetry == 2 && !spin) ||
      !(tolerance > 0 && tolerance < 1))
    throw std::invalid_argument("expected a diatomic, explicit homonuclear spin weights and valid tolerance");
  nuclear_detail::positive(molecule.rotation_cm.front());
  nuclear_detail::positive(molecule.vibration_cm.front());
  // The coupled spectrum already includes rotation, vibration and spin weights.
  const Molecule external{molecule.molar_mass, {}, 1, {}, molecule.electronic, molecule.electronic_energy};
  auto state = ideal_gas(external, temperature, pressure);
  const auto q = levels.sum(temperature, spin.value_or(SpinWeights{}));
  if (!(q.angular_tail_bound <= tolerance && q.wall_weight <= tolerance && q.high_frequency_weight <= tolerance))
    throw std::runtime_error("unresolved rotational cutoff, radial interval or sine basis");
  nuclear_detail::add(state, q.partition);
  return state;
}

} // namespace molecular_science::thermochemistry
