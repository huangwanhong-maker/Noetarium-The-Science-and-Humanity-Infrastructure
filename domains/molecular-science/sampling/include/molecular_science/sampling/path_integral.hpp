// Imaginary-time primitive path integral for distinguishable nuclei in a nonperiodic potential.
#pragma once
#include <molecular_science/geometry/geometry.hpp>
#include <random>
#include <utility>

namespace molecular_science::sampling {
inline constexpr double hbar = 0.063507799235; // kJ ps/mol

struct QuantumEnergy {
  double potential, kinetic;
  geometry::Positions centroid;
};
class Ring {
  using P = geometry::Positions;
  std::vector<P> beads_;
  std::vector<double> mass_;
  double rt_;
  template <class F, class Rng> bool accept(std::vector<P>& trial, F& force, Rng& rng) {
    double difference = 0;
    for (std::size_t j = 0; j < beads_.size(); ++j) {
      if (beads_[j] == trial[j]) continue;
      difference += force(std::as_const(trial[j])).energy - force(std::as_const(beads_[j])).energy;
    }
    if (!std::isfinite(difference)) throw std::domain_error("nonfinite ring energy");
    if (std::log(std::uniform_real_distribution<double>(0, 1)(rng)) < -difference / (beads_.size() * rt_)) {
      beads_.swap(trial);
      return true;
    }
    return false;
  }

public:
  Ring(const P& x, std::vector<double> masses, double temperature, std::size_t count)
      : beads_(count, x), mass_(std::move(masses)), rt_(geometry::gas_constant * temperature) {
    geometry::validate(x, mass_);
    if (!(rt_ > 0 && std::isfinite(rt_)) || !count) throw std::invalid_argument("invalid temperature or bead count");
  }
  const auto& beads() const { return beads_; }
  // Regrow a free Brownian bridge with both ends held fixed. A segment of
  // length P returns to its first bead. Spring weights cancel against the proposal.
  template <class F, class Rng> bool stage(std::size_t atom, std::size_t length, F&& force, Rng& rng) {
    auto n = beads_.size();
    if (atom >= mass_.size() || length < 2 || length > n) throw std::invalid_argument("invalid staging segment");
    auto start = std::uniform_int_distribution<std::size_t>(0, n - 1)(rng);
    auto trial = beads_;
    auto end = beads_[(start + length) % n][atom];
    auto previous = beads_[start][atom];
    std::normal_distribution<double> normal;
    for (std::size_t t = 1; t < length; ++t) {
      double r = length - t;
      double sigma = hbar * std::sqrt(r / ((1 + r) * n * rt_ * mass_[atom]));
      auto x = (r * previous + end) / (1 + r);
      for (int j = 0; j < 3; ++j)
        x[j] += sigma * normal(rng);
      trial[(start + t) % n][atom] = previous = x;
    }
    return accept(trial, force, rng);
  }
  template <class F, class Rng> bool displace(std::size_t atom, double width, F&& force, Rng& rng) {
    if (atom >= mass_.size() || !(width > 0 && std::isfinite(width)))
      throw std::invalid_argument("invalid centroid displacement");
    auto trial = beads_;
    geometry::Vec3 d;
    for (int j = 0; j < 3; ++j)
      d[j] = std::uniform_real_distribution<double>(-width, width)(rng);
    for (auto& x : trial)
      x[atom] += d;
    return accept(trial, force, rng);
  }
  template <class F> QuantumEnergy measure(F&& force) const {
    const auto n = beads_.size();
    QuantumEnergy e{0, 1.5 * mass_.size() * rt_, P(mass_.size())};
    for (auto& x : beads_)
      for (std::size_t i = 0; i < mass_.size(); ++i)
        e.centroid[i] += x[i] / n;
    for (auto& x : beads_) {
      const auto r = force(x);
      check(r, x.size());
      e.potential += r.energy / n;
      for (std::size_t i = 0; i < mass_.size(); ++i)
        e.kinetic -= dot(x[i] - e.centroid[i], r.forces[i]) / (2 * n);
    }
    return e;
  }
};
} // namespace molecular_science::sampling
