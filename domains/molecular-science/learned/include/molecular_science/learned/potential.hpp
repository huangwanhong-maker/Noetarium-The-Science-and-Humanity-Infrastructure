// A small linear interatomic potential. The same invariant energy features
// generate all force rows by analytic differentiation. See README.md.
#pragma once
#include <molecular_science/geometry/geometry.hpp>
#include <calx/linalg/qr.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <optional>
#include <random>
#include <set>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace molecular_science::learned {
using geometry::Evaluation;
using geometry::Positions;
using geometry::Vec3;

struct PairFeature {
  int a, b;  // unordered species pair
  double peak, width;
};
struct AngleFeature {
  int centre, a, b;  // centre and unordered neighbour species
  double peak, width;
  int degree;        // Legendre order
};
struct Basis {
  double cutoff;
  std::vector<int> species;
  std::vector<PairFeature> pairs;
  std::vector<AngleFeature> angles;

  std::size_t size() const { return species.size() + pairs.size() + angles.size(); }
  void validate() const {
    const std::set<int> types(species.begin(), species.end());
    if (!(cutoff > 0 && std::isfinite(cutoff)) || types.empty() || types.size() != species.size())
      throw std::invalid_argument("need distinct species and finite positive cutoff");
    const auto check_arms = [&](const auto& f) {
      if (!types.contains(f.a) || !types.contains(f.b) ||
          !(f.peak >= 0 && f.peak < cutoff && f.width > 0 && std::isfinite(f.width)))
        throw std::invalid_argument("invalid species, Gaussian centre or width");
    };
    for (auto p : pairs) check_arms(p);
    for (auto q : angles) {
      check_arms(q);
      if (!types.contains(q.centre) || q.degree < 0)
        throw std::invalid_argument("invalid central species or polynomial degree");
    }
  }
};

struct Frame {
  std::vector<int> species;
  Positions positions;
  std::optional<double> energy;
  Positions forces; // empty if only energy was measured
};
struct FitOptions {
  double energy_scale = 1;   // kJ/mol
  double force_scale = 100;  // kJ/(mol nm)
  double ridge = 1e-8;
};

namespace detail {
struct Value { double y, derivative; };

inline Value radial(double r, double peak, double width, double cutoff) {
  const double z = (r - peak) / width;
  const double g = std::exp(-.5 * z * z);
  if (g == 0) return {};
  const double w = std::numbers::pi / cutoff;
  const double y = g * (.5 + .5 * std::cos(w * r));
  return {y, -y * z / width - .5 * g * w * std::sin(w * r)};
}

inline Value legendre(double t, int degree) {
  Value previous{0, 0}, current{1, 0};
  for (int l = 0; l < degree; ++l) {
    const double a = (2.*l + 1) / (l + 1.), b = l / (l + 1.);
    const Value next{a*t*current.y - b*previous.y,
                     a*(current.y + t*current.derivative) - b*previous.derivative};
    previous = current;
    current = next;
  }
  return current;
}

inline bool matches(int a, int b, int i, int j) {
  return (a == i && b == j) || (a == j && b == i);
}

// First row contains energy features, remaining rows their negative gradients.
inline calx::linalg::Rectangular design(const Basis& basis, std::span<const int> types,
                                        std::span<const Vec3> x) {
  if (x.empty() || x.size() != types.size()) throw std::invalid_argument("inconsistent learned system");
  calx::linalg::Rectangular d(1 + 3*x.size(), basis.size());
  for (std::size_t i = 0; i < x.size(); ++i) {
    const auto it = std::find(basis.species.begin(), basis.species.end(), types[i]);
    if (it == basis.species.end() || !finite(x[i]))
      throw std::invalid_argument("unrecognized species or invalid position");
    d(0, static_cast<std::size_t>(it - basis.species.begin())) += 1;
  }
  struct Arm { std::size_t j; double r; Vec3 u; };
  std::vector<Arm> neighbours;
  for (std::size_t i = 0; i < x.size(); ++i) {
    const auto gradient = [&](std::size_t col, std::size_t j, Vec3 g) {
      for (std::size_t c = 0; c < 3; ++c) {
        d(1 + 3*i + c, col) += g[c];
        d(1 + 3*j + c, col) -= g[c];
      }
    };
    neighbours.clear();
    for (std::size_t j = 0; j < x.size(); ++j) if (i != j) {
      const Vec3 delta = x[j] - x[i];
      const double r = norm(delta);
      if (!(r > 0 && std::isfinite(r))) throw std::domain_error("singular learned pair");
      if (r >= basis.cutoff) continue;
      const Vec3 u = delta / r;
      if (i < j) {
        for (std::size_t a = 0; a < basis.pairs.size(); ++a) {
          const auto& p = basis.pairs[a];
          if (!matches(p.a, p.b, types[i], types[j])) continue;
          const auto f = radial(r, p.peak, p.width, basis.cutoff);
          const auto col = basis.species.size() + a;
          d(0, col) += f.y;
          gradient(col, j, f.derivative * u);
        }
      }
      for (const auto& other : neighbours) {
        const double c = std::clamp(dot(u, other.u), -1., 1.);
        for (std::size_t a = 0; a < basis.angles.size(); ++a) {
          const auto& q = basis.angles[a];
          if (q.centre != types[i] || !matches(q.a, q.b, types[j], types[other.j])) continue;
          const auto f = radial(r, q.peak, q.width, basis.cutoff);
          const auto g = radial(other.r, q.peak, q.width, basis.cutoff);
          const auto p = legendre(c, q.degree);
          const double angular = f.y * g.y * p.derivative;
          const auto col = basis.species.size() + basis.pairs.size() + a;
          d(0, col) += f.y * g.y * p.y;
          gradient(col, j, (f.derivative * g.y * p.y) * u + (angular / r) * (other.u - c*u));
          gradient(col, other.j, (g.derivative * f.y * p.y) * other.u + (angular / other.r) * (u - c*other.u));
        }
      }
      if (!basis.angles.empty()) neighbours.push_back({j, r, u});
    }
  }
  for (double v : d.a)
    if (!std::isfinite(v)) throw std::domain_error("unrepresentable learned descriptor");
  return d;
}
}  // namespace detail

class Potential {
 public:
  Potential(Basis basis, std::vector<double> weights) : basis_(std::move(basis)), weights_(std::move(weights)) {
    basis_.validate();
    if (weights_.size() != basis_.size()) throw std::invalid_argument("wrong number of learned coefficients");
    for (double w : weights_)
      if (!std::isfinite(w)) throw std::invalid_argument("invalid learned coefficient");
  }
  const Basis& basis() const { return basis_; }
  const std::vector<double>& weights() const { return weights_; }

  Evaluation operator()(std::span<const int> types, std::span<const Vec3> x) const {
    const auto d = detail::design(basis_, types, x);
    const auto value = [&](std::size_t row) {
      double y = 0;
      for (std::size_t j = 0; j < weights_.size(); ++j) y += d(row, j) * weights_[j];
      return y;
    };
    Evaluation out{value(0), Positions(x.size()), 0};
    for (std::size_t i = 0; i < x.size(); ++i) {
      out.forces[i] = {value(3*i + 1), value(3*i + 2), value(3*i + 3)};
      out.virial += dot(x[i] - x.front(), out.forces[i]);
    }
    geometry::check(out, x.size());
    return out;
  }

  // Own a copy of the parameters and species for use by geometry and dynamics.
  auto bind(std::vector<int> species) const {
    return [model = *this, species = std::move(species)](std::span<const Vec3> x) { return model(species, x); };
  }

 private:
  Basis basis_;
  std::vector<double> weights_;
};

// Minimize the squared scaled residuals plus ridge * ||weights||^2.
// A QR solve of the augmented design avoids forming the normal equations.
inline Potential fit(const Basis& basis, std::span<const Frame> data, FitOptions o = {}) {
  basis.validate();
  if (data.empty() || !(o.energy_scale > 0 && std::isfinite(o.energy_scale) &&
      o.force_scale > 0 && std::isfinite(o.force_scale) && o.ridge > 0 && std::isfinite(o.ridge)))
    throw std::invalid_argument("need labelled frames and positive finite fit scales and ridge");
  const auto n = basis.size();
  std::size_t m = n;
  for (const auto& f : data) {
    if ((!f.energy && f.forces.empty()) || (!f.forces.empty() && f.forces.size() != f.positions.size()))
      throw std::invalid_argument("need a scalar energy or one force per atom");
    m += (f.energy ? 1 : 0) + 3*f.forces.size();
  }
  calx::linalg::Rectangular a(m, n);
  std::vector<double> b(m);
  std::size_t row = 0;
  for (const auto& f : data) {
    const auto d = detail::design(basis, f.species, f.positions);
    const auto add = [&](std::size_t r, double target, double scale) {
      b[row] = target / scale;
      if (!std::isfinite(b[row])) throw std::invalid_argument("invalid scaled training target");
      for (std::size_t j = 0; j < n; ++j) {
        a(row, j) = d(r, j) / scale;
        if (!std::isfinite(a(row, j))) throw std::domain_error("invalid scaled feature");
      }
      ++row;
    };
    if (f.energy) add(0, *f.energy, o.energy_scale);
    for (std::size_t i = 0; i < f.forces.size(); ++i)
      for (std::size_t c = 0; c < 3; ++c) add(1 + 3*i + c, f.forces[i][c], o.force_scale);
  }
  for (std::size_t j = 0; j < n; ++j) a(row + j, j) = std::sqrt(o.ridge);
  const auto qr = calx::linalg::qr(std::move(a));
  if (qr.rank != n) throw std::domain_error("insufficient numerical rank, rescale or increase ridge");
  return Potential(basis, calx::linalg::least_squares(qr, b));
}

struct Prediction {
  Evaluation mean;
  double energy_sd = 0, virial_sd = 0;
  Positions force_sd;  // componentwise sample standard deviations
};

class Committee {
 public:
  explicit Committee(std::vector<Potential> members) : models_(std::move(members)) {
    if (models_.size() < 2) throw std::invalid_argument("need at least two committee members");
  }
  Prediction operator()(std::span<const int> types, std::span<const Vec3> x) const {
    Prediction out{{0, Positions(x.size()), 0}, 0, 0, Positions(x.size())};
    double count = 0;
    for (const auto& model : models_) {
      const auto e = model(types, x);
      count += 1;
      const auto update = [count](double value, double& mean, double& m2) {
        const double d = value - mean;
        mean += d / count;
        m2 += d * (value - mean);
      };
      update(e.energy, out.mean.energy, out.energy_sd);
      update(e.virial, out.mean.virial, out.virial_sd);
      for (std::size_t i = 0; i < x.size(); ++i)
        for (std::size_t c = 0; c < 3; ++c)
          update(e.forces[i][c], out.mean.forces[i][c], out.force_sd[i][c]);
    }
    const auto sd = [count](double sum) { return std::sqrt(sum / (count - 1)); };
    out.energy_sd = sd(out.energy_sd);
    out.virial_sd = sd(out.virial_sd);
    for (auto& f : out.force_sd)
      for (std::size_t c = 0; c < 3; ++c) f[c] = sd(f[c]);
    return out;
  }
 private:
  std::vector<Potential> models_;
};

inline Committee bootstrap(const Basis& basis, std::span<const Frame> data, FitOptions o,
                           std::size_t members, std::uint64_t seed) {
  if (data.empty() || members < 2) throw std::invalid_argument("need frames and at least two bootstrap members");
  std::mt19937_64 rng(seed);
  std::uniform_int_distribution<std::size_t> index(0, data.size() - 1);
  std::vector<Potential> models;
  for (std::size_t i = 0; i < members; ++i) {
    std::vector<Frame> sample;
    sample.reserve(data.size());
    for (std::size_t j = 0; j < data.size(); ++j) sample.push_back(data[index(rng)]);
    models.push_back(fit(basis, sample, o));
  }
  return Committee(std::move(models));
}
}  // namespace molecular_science::learned
