// Nuclear wavepackets on a product Fourier grid in a fixed orthonormal diabatic basis.
// Atomic units throughout. See quantum_dynamics/wavepackets.md for definitions and checks.
#pragma once

#include <calx/transforms/fft_nd.hpp>
#include <physis/quantum/channels.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <numbers>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace molecular_science::quantum_dynamics::packet {

using Complex = std::complex<double>;
using Matrix = physis::quantum::Operator;
using Spectrum = physis::quantum::HermitianEigen;
using Channel = std::vector<Complex>;
using State = std::vector<Channel>; // [electronic channel][grid index], including sqrt(cell volume)
using Coordinates = std::vector<double>;

namespace detail {
inline bool finite(Complex v) { return std::isfinite(v.real()) && std::isfinite(v.imag()); }
inline double checked(long double x) {
  if (!(std::abs(x) <= std::numeric_limits<double>::max())) throw std::domain_error("wavepacket: unresolved quantity");
  return static_cast<double>(x);
}
inline bool positive(double x) { return x > 0 && std::isfinite(x); }
inline std::size_t product(std::size_t n, std::size_t m) {
  if (m && n > std::numeric_limits<std::size_t>::max() / m) throw std::length_error("wavepacket: size overflow");
  return n * m;
}
inline Complex phase(double angle) {
  if (!(std::abs(angle) < 0x1p40)) throw std::domain_error("wavepacket: phase unresolved");
  return std::polar(1., angle);
}
inline void validate(const State& state, std::size_t channels, std::size_t points) {
  if (!channels || !points || state.size() != channels) throw std::invalid_argument("wavepacket: wrong channel count");
  for (const auto& c : state) {
    if (c.size() != points) throw std::invalid_argument("wavepacket: inconsistent grid size");
    for (auto x : c)
      if (!finite(x)) throw std::domain_error("wavepacket: nonfinite amplitude");
  }
}
inline double check_matrix(const Matrix& v, std::size_t n) {
  if (!n || v.n != n || v.a.size() != product(n, n))
    throw std::invalid_argument("wavepacket: invalid local matrix dimensions");
  double scale = 0;
  for (auto x : v.a) {
    if (!finite(x)) throw std::domain_error("wavepacket: nonfinite potential");
    scale = std::max({scale, std::abs(x.real()), std::abs(x.imag())});
  }
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j <= i; ++j)
      if (std::abs(v(i, j) - std::conj(v(j, i))) > 32 * std::numeric_limits<double>::epsilon() * scale)
        throw std::invalid_argument("wavepacket: Hermitian potential required");
  return scale;
}

// Normalize the local scale for eigensolution, then audit the residual and
// orthonormality before using the eigenvectors in a propagator or a projector.
inline Spectrum diagonalize(const Matrix& v, std::size_t n) {
  const auto scale = check_matrix(v, n);
  if (n == 1) return {{v(0, 0).real()}, {{1.}}};
  product(4, v.a.size());
  auto scaled = v;
  if (scale)
    for (auto& x : scaled.a)
      x /= scale;
  auto e = physis::quantum::hermitian_eigen(scaled);
  if (e.values.size() != n || e.vectors.size() != n) throw std::runtime_error("wavepacket: incomplete local spectrum");
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = 0; j < n; ++j) {
      Complex r = -e.values[i] * e.vectors[i][j], dot = -double(i == j);
      for (std::size_t k = 0; k < n; ++k) {
        r += scaled(j, k) * e.vectors[i][k];
        dot += std::conj(e.vectors[i][k]) * e.vectors[j][k];
      }
      if (!(std::abs(r) < 1.e-10 && std::abs(dot) < 1.e-10))
        throw std::runtime_error("wavepacket: inaccurate local eigensystem");
    }
    e.values[i] = checked(static_cast<long double>(e.values[i]) * scale);
  }
  return e;
}
inline double gap(const Spectrum& e, std::size_t first, std::size_t end) {
  double gap = std::numeric_limits<double>::infinity();
  if (first) gap = e.values[first] - e.values[first - 1];
  if (end < e.values.size()) gap = std::min(gap, e.values[end] - e.values[end - 1]);
  return gap;
}
inline bool separated(const Spectrum& e, std::size_t first, std::size_t end, double threshold) {
  const auto scale = std::max(std::abs(e.values.front()), std::abs(e.values.back()));
  return gap(e, first, end) > std::max(threshold, 128 * std::numeric_limits<double>::epsilon() * scale);
}
} // namespace detail

struct Axis {
  std::size_t points;
  double origin_bohr, spacing_bohr, mass_me; // mass in electron masses
};

class Grid {
  std::vector<Axis> axes_;
  std::vector<std::size_t> shape_, strides_;
  std::vector<Coordinates> momenta_;
  Coordinates kinetic_;
  std::size_t points_ = 1;
  double volume_ = 1;
  calx::transforms::LineTransform line_{1};

  std::size_t subscript(std::size_t d, std::size_t p) const {
    if (d >= axes_.size() || p >= points_) throw std::out_of_range("wavepacket: invalid grid index");
    return (p / strides_[d]) % axes_[d].points;
  }

public:
  explicit Grid(std::vector<Axis> axes) : axes_(std::move(axes)) {
    if (axes_.empty()) throw std::invalid_argument("wavepacket: at least one coordinate required");
    for (auto a : axes_) {
      if (a.points < 2 || a.points > 0xffffffffULL || !detail::positive(a.spacing_bohr) || !detail::positive(a.mass_me) ||
          !std::isfinite(a.origin_bohr))
        throw std::invalid_argument("wavepacket: invalid Fourier axis");
      const double length = a.points * a.spacing_bohr, end = a.origin_bohr + length;
      if (!(std::isfinite(length) && std::isfinite(end) && a.origin_bohr + a.spacing_bohr > a.origin_bohr &&
            end - a.spacing_bohr < end))
        throw std::invalid_argument("wavepacket: unresolved coordinates");
      points_ = detail::product(points_, a.points);
      shape_.push_back(a.points);
      volume_ *= a.spacing_bohr;
      if (!std::isnormal(volume_)) throw std::domain_error("wavepacket: unrepresentable quadrature volume");
    }
    if (points_ > Channel{}.max_size()) throw std::length_error("wavepacket: grid too large");
    std::size_t stride = points_;
    for (auto a : axes_) {
      stride /= a.points;
      strides_.push_back(stride);
      auto& p = momenta_.emplace_back(a.points);
      const double scale = 2 * std::numbers::pi / (a.points * a.spacing_bohr);
      for (std::size_t k = 0; k < a.points; ++k)
        p[k] = scale * (k < (a.points + 1) / 2 ? double(k) : double(k) - double(a.points));
      if (!detail::positive(scale) || !detail::positive(.5 * scale / a.mass_me * scale))
        throw std::domain_error("wavepacket: unresolved momentum grid");
    }
    kinetic_.resize(points_);
    for (std::size_t p = 0; p < points_; ++p) {
      long double sum = 0;
      for (std::size_t d = 0; d < axes_.size(); ++d) {
        const long double k = momentum(d, p);
        sum += .5L * k * k / axes_[d].mass_me;
      }
      kinetic_[p] = detail::checked(sum);
    }
    if (axes_.size() == 1) line_ = calx::transforms::LineTransform(points_);
  }
  const Axis& axis(std::size_t d) const { return axes_.at(d); }
  std::size_t dimensions() const { return axes_.size(); }
  std::size_t size() const { return points_; }
  double volume() const { return volume_; }
  double coordinate(std::size_t d, std::size_t p) const {
    const auto k = subscript(d, p);
    return axes_[d].origin_bohr + axes_[d].spacing_bohr * k;
  }
  Coordinates point(std::size_t p) const {
    Coordinates x(axes_.size());
    for (std::size_t d = 0; d < x.size(); ++d)
      x[d] = coordinate(d, p);
    return x;
  }
  double momentum(std::size_t d, std::size_t p) const {
    const auto k = subscript(d, p);
    return momenta_[d][k];
  }
  double kinetic(std::size_t p) const { return kinetic_.at(p); }
  // Calx convention. Forward unnormalized, inverse divided by grid size.
  void transform(Channel& a, bool inverse = false) const {
    if (a.size() != points_) throw std::invalid_argument("wavepacket: wrong transform size");
    if (axes_.size() == 1) {
      line_(a.data(), inverse);
      if (inverse) {
        const double scale = 1. / points_;
        for (auto& z : a)
          z *= scale;
      }
    } else
      calx::transforms::fft_nd(a, shape_, inverse);
  }
};

inline double probability(const State& state) {
  if (state.empty()) throw std::invalid_argument("wavepacket: empty state");
  detail::validate(state, state.size(), state.front().size());
  long double sum = 0;
  for (const auto& c : state)
    for (auto x : c)
      sum += std::norm(x);
  return detail::checked(sum);
}

inline Complex overlap(const State& bra, const State& ket) {
  if (bra.empty()) throw std::invalid_argument("wavepacket: empty bra");
  detail::validate(bra, bra.size(), bra.front().size());
  detail::validate(ket, bra.size(), bra.front().size());
  std::complex<long double> sum{};
  for (std::size_t c = 0; c < bra.size(); ++c)
    for (std::size_t p = 0; p < bra[c].size(); ++p)
      sum += std::conj(std::complex<long double>(bra[c][p])) * std::complex<long double>(ket[c][p]);
  return {detail::checked(sum.real()), detail::checked(sum.imag())};
}

inline void normalize(State& x) {
  const auto n = std::sqrt(probability(x));
  if (!(n > 0)) throw std::domain_error("wavepacket: zero norm");
  for (auto& c : x)
    for (auto& z : c)
      z /= n;
}

struct Gaussian {
  double center_bohr, sigma_bohr, momentum_au; // sigma of position probability, momenta in hbar/bohr
};

inline State gaussian(const Grid& grid, const std::vector<Gaussian>& factors, const Channel& electronic = {1.}) {
  if (factors.size() != grid.dimensions() || electronic.empty())
    throw std::invalid_argument("wavepacket: Gaussian shape mismatch");
  for (std::size_t d = 0; d < factors.size(); ++d) {
    const auto& f = factors[d];
    const auto a = grid.axis(d);
    if (!std::isfinite(f.center_bohr) || !detail::positive(f.sigma_bohr) ||
        !(std::abs(f.momentum_au) < std::numbers::pi / a.spacing_bohr))
      throw std::invalid_argument("wavepacket: invalid Gaussian or unresolved central momentum");
  }
  State state(electronic.size(), Channel(grid.size()));
  for (std::size_t p = 0; p < grid.size(); ++p) {
    double exponent = 0, argument = 0;
    for (std::size_t d = 0; d < factors.size(); ++d) {
      const auto& f = factors[d];
      const auto r = grid.coordinate(d, p) - f.center_bohr;
      const auto z = r / f.sigma_bohr;
      exponent -= .25 * z * z;
      argument += r * f.momentum_au;
    }
    const auto amp = std::exp(exponent) * detail::phase(argument);
    for (std::size_t c = 0; c < electronic.size(); ++c)
      state[c][p] = electronic[c] * amp;
  }
  normalize(state);
  return state;
}

struct BandPopulation {
  double selected = 0, other = 0, unresolved = 0; // raw probability, selected + other + unresolved = survival
};

class Hamiltonian {
  Grid grid_;
  std::size_t channels_;
  std::vector<Matrix> potential_;
  std::vector<Spectrum> eigen_;

public:
  // Surface(x) returns a Hermitian matrix in hartree at the supplied point in bohr.
  template <typename Surface>
  Hamiltonian(Grid grid, std::size_t channels, Surface surface) : grid_(std::move(grid)), channels_(channels) {
    if (!channels_) throw std::invalid_argument("wavepacket: at least one electronic channel required");
    detail::product(grid_.size(), detail::product(channels_, channels_));
    potential_.reserve(grid_.size());
    eigen_.reserve(grid_.size());
    for (std::size_t p = 0; p < grid_.size(); ++p) {
      auto v = surface(grid_.point(p));
      eigen_.push_back(detail::diagonalize(v, channels_));
      potential_.push_back(std::move(v));
    }
  }
  const Grid& grid() const { return grid_; }
  std::size_t channels() const { return channels_; }
  const Matrix& potential(std::size_t p) const { return potential_.at(p); }
  const Spectrum& spectrum(std::size_t p) const { return eigen_.at(p); }
  void validate(const State& state) const { detail::validate(state, channels_, grid_.size()); }

  State apply(const State& state) const {
    validate(state);
    State out = state;
    for (auto& a : out) {
      grid_.transform(a);
      for (std::size_t p = 0; p < grid_.size(); ++p)
        a[p] *= grid_.kinetic(p);
      grid_.transform(a, true);
    }
    for (std::size_t p = 0; p < grid_.size(); ++p)
      for (std::size_t i = 0; i < channels_; ++i)
        for (std::size_t j = 0; j < channels_; ++j)
          out[i][p] += potential_[p](i, j) * state[j][p];
    validate(out);
    return out;
  }

  // Selected adiabatic labels are [first,end), low to high. Degeneracies
  // within the selected cluster are harmless. Unresolved boundaries are flagged.
  BandPopulation band(const State& state, std::size_t first, std::size_t end, double gap_hartree = 0) const {
    validate(state);
    if (first >= end || end > channels_ || !(gap_hartree >= 0 && std::isfinite(gap_hartree)))
      throw std::invalid_argument("wavepacket: invalid adiabatic cluster");
    long double selected = 0, other = 0, unresolved = 0;
    for (std::size_t p = 0; p < grid_.size(); ++p) {
      const auto& e = eigen_[p];
      if (!detail::separated(e, first, end, gap_hartree)) {
        for (const auto& a : state)
          unresolved += std::norm(a[p]);
        continue;
      }
      for (std::size_t i = 0; i < channels_; ++i) {
        Complex amp{};
        for (std::size_t j = 0; j < channels_; ++j)
          amp += std::conj(e.vectors[i][j]) * state[j][p];
        (i >= first && i < end ? selected : other) += std::norm(amp);
      }
    }
    return {detail::checked(selected), detail::checked(other), detail::checked(unresolved)};
  }
};

struct Diagnostics {
  double survival, kinetic_hartree, potential_hartree, energy_hartree, energy_sigma_hartree;
  Coordinates mean_position_bohr, mean_momentum_au;
  Matrix electronic_density;                          // unit trace, conditional on survival
  double edge_probability, high_momentum_probability; // conditional union across axes
};

inline Diagnostics observe(const Hamiltonian& h, const State& state, double edge_fraction = .05,
                           double nyquist_fraction = .8) {
  h.validate(state);
  if (!(edge_fraction >= 0 && edge_fraction <= .5 && nyquist_fraction > 0 && nyquist_fraction <= 1))
    throw std::invalid_argument("wavepacket: invalid diagnostic bands");
  const auto& grid = h.grid();
  const auto d = grid.dimensions(), n = grid.size(), m = h.channels();
  const double norm = probability(state);
  if (!detail::positive(norm)) throw std::domain_error("wavepacket: no surviving amplitude");
  Diagnostics out{norm, 0, 0, 0, 0, Coordinates(d), Coordinates(d), Matrix(m), 0, 0};
  auto transformed = state;
  for (auto& a : transformed)
    grid.transform(a);
  long double kinetic = 0, potential = 0;
  for (std::size_t p = 0; p < n; ++p) {
    double density = 0, weight = 0;
    for (std::size_t i = 0; i < m; ++i) {
      density += std::norm(state[i][p]) / norm;
      weight += std::norm(transformed[i][p]) / n / norm;
      for (std::size_t j = 0; j < m; ++j) {
        const auto rho = state[i][p] * std::conj(state[j][p]) / norm;
        out.electronic_density(i, j) += rho;
        potential += (rho * h.potential(p)(j, i)).real();
      }
    }
    kinetic += static_cast<long double>(weight) * grid.kinetic(p);
    bool edge = false, high = false;
    for (std::size_t k = 0; k < d; ++k) {
      const auto& a = grid.axis(k);
      const double x = grid.coordinate(k, p), q = grid.momentum(k, p);
      out.mean_position_bohr[k] += density * x;
      out.mean_momentum_au[k] += weight * q;
      const auto u = (x - a.origin_bohr) / (a.spacing_bohr * a.points);
      edge |= u < edge_fraction || u >= 1 - edge_fraction;
      high |= std::abs(q) >= nyquist_fraction * std::numbers::pi / a.spacing_bohr;
    }
    if (edge) out.edge_probability += density;
    if (high) out.high_momentum_probability += weight;
  }
  out.kinetic_hartree = detail::checked(kinetic);
  out.potential_hartree = detail::checked(potential);
  out.energy_hartree = detail::checked(kinetic + potential);
  auto residual = h.apply(state);
  for (std::size_t i = 0; i < m; ++i)
    for (std::size_t p = 0; p < n; ++p)
      residual[i][p] -= out.energy_hartree * state[i][p];
  out.energy_sigma_hartree = detail::checked(std::sqrt(static_cast<long double>(probability(residual)) / norm));
  for (double x : out.mean_position_bohr)
    detail::checked(x);
  for (double x : out.mean_momentum_au)
    detail::checked(x);
  return out;
}

struct Holonomy {
  double phase_rad, minimum_gap_hartree, minimum_overlap;
};

// Discrete Abelian geometric phase for a cyclic sequence of gapped single-band projectors.
// Eigenvector phases cancel in the normalized overlap product, including at closure.
inline Holonomy berry_phase(const std::vector<Matrix>& path, std::size_t band, double gap_hartree = 0,
                            double overlap_floor = 1.e-10) {
  if (path.size() < 3 || path.front().n < 2 || band >= path.front().n ||
      !(gap_hartree >= 0 && std::isfinite(gap_hartree)) || !(overlap_floor > 0 && overlap_floor <= 1))
    throw std::invalid_argument("wavepacket: invalid Berry loop");
  Holonomy out{0, std::numeric_limits<double>::infinity(), 1};
  Channel first, previous;
  Complex product = 1.;
  const auto link = [&](const Channel& a, const Channel& b) {
    Complex dot{};
    for (std::size_t c = 0; c < a.size(); ++c)
      dot += std::conj(a[c]) * b[c];
    const auto magnitude = std::abs(dot);
    if (!(magnitude >= overlap_floor)) throw std::domain_error("wavepacket: Berry loop under-resolved");
    out.minimum_overlap = std::min(out.minimum_overlap, magnitude);
    product *= dot / magnitude;
  };
  for (const auto& v : path) {
    auto e = detail::diagonalize(v, path.front().n);
    if (!detail::separated(e, band, band + 1, gap_hartree))
      throw std::domain_error("wavepacket: Berry loop crosses a degeneracy");
    out.minimum_gap_hartree = std::min(out.minimum_gap_hartree, detail::gap(e, band, band + 1));
    if (first.empty())
      first = e.vectors[band];
    else
      link(previous, e.vectors[band]);
    previous = std::move(e.vectors[band]);
  }
  link(previous, first);
  out.phase_rad = -std::arg(product);
  return out;
}

} // namespace molecular_science::quantum_dynamics::packet
