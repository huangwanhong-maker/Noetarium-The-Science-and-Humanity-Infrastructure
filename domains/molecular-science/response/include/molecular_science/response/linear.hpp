// Spin-adapted RHF linear response, length gauge. Atomic units.
#pragma once
#include <molecular_science/electronic/orbital_basis.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <numbers>
#include <stdexcept>
#include <utility>
#include <vector>

namespace molecular_science::response {

using electronic::Matrix;
using electronic::Point;
enum class Spin { singlet, triplet };
enum class Method { cis, tdhf };
using Complex = std::complex<double>;
using Tensor = std::array<std::array<Complex,3>,3>;

struct Root {
  double energy;                      // vertical excitation energy, hartree
  std::vector<double> x, y;           // X^T X - Y^T Y = 1, virtual index fastest
  Point dipole;                       // transition electric dipole, e bohr
  double oscillator_strength;         // dimensionless
  double relative_residual;
};

struct NaturalPair {
  double weight;                      // normalized squared singular value of X
  std::vector<double> hole, particle; // in unfrozen occupied and virtual MO coordinates
};

struct Spectrum {
  Spin spin;
  Method method;
  std::size_t frozen, occupied, virtuals;  // occupied is the unfrozen count
  std::vector<Root> roots;

  // Retarded electric dipole response at z = omega + i gamma.
  // z = i u probes the imaginary-frequency axis.
  Tensor polarizability(Complex z = {}) const {
    if (!(z.imag() >= 0 && std::isfinite(z.imag()) && std::isfinite(z.real())))
      throw std::invalid_argument("response: invalid complex frequency");
    Tensor alpha{};
    for (const auto& r : roots) {
      if (r.dipole == Point{}) continue;
      if (!z.imag() && std::abs(z.real()) == r.energy)
        throw std::domain_error("response: undamped dipole pole");
      const auto factor = (2*r.energy/(r.energy-z))/(r.energy+z);
      for (std::size_t k = 0; k < 3; ++k) for (std::size_t l = 0; l < 3; ++l)
        alpha[k][l] += factor*(r.dipole[k]*r.dipole[l]);
    }
    for (const auto& row : alpha) for (auto a : row)
      if (!std::isfinite(a.real()) || !std::isfinite(a.imag())) throw std::range_error("response: unresolved pole");
    return alpha;
  }

  Complex isotropic(Complex z = {}) const {
    const auto a = polarizability(z);
    return (a[0][0]+a[1][1]+a[2][2])/3.;
  }

  // Singular pairs of the excitation part X only. Normalize after the SVD.
  std::vector<NaturalPair> natural_pairs(std::size_t root) const {
    const auto& x = roots.at(root).x;
    if (!occupied || !virtuals || x.size()/occupied != virtuals || x.size()%occupied)
      throw std::invalid_argument("response: inconsistent root shape");
    Matrix gram(occupied);
    for (std::size_t i = 0; i < occupied; ++i)
      for (std::size_t j = 0; j <= i; ++j)
        for (std::size_t a = 0; a < virtuals; ++a)
          gram(i,j) += x[i*virtuals+a]*x[j*virtuals+a];
    auto [w,u] = calx::linalg::symmetric_eigen(gram);
    double total = 0;
    for (auto t : w) total += t;
    if (!(total > 0 && std::isfinite(total))) throw std::domain_error("response: singular transition");
    std::vector<NaturalPair> pairs;
    for (std::size_t j = occupied; j-- > 0;) {
      if (w[j] <= total*1e-13) break;
      NaturalPair pair{w[j]/total,std::vector<double>(occupied),std::vector<double>(virtuals)};
      for (std::size_t i = 0; i < occupied; ++i) {
        pair.hole[i] = u(i,j);
        for (std::size_t a = 0; a < virtuals; ++a)
          pair.particle[a] += u(i,j)*x[i*virtuals+a]/std::sqrt(w[j]);
      }
      pairs.push_back(std::move(pair));
    }
    return pairs;
  }
};

// Nonretarded isotropic dipole-dipole C6 in hartree bohr^6. Analytic
// integral of the two spectral polarizabilities on the imaginary axis.
inline double dispersion_c6(const Spectrum& a, const Spectrum& b) {
  if (a.spin != Spin::singlet || b.spin != Spin::singlet)
    throw std::invalid_argument("response: dispersion needs singlet spectra");
  double value = 0;
  for (const auto& r : a.roots) for (const auto& s : b.roots)
    value += 1.5*(r.oscillator_strength/r.energy)*(s.oscillator_strength/s.energy)/(r.energy+s.energy);
  if (!(value >= 0 && std::isfinite(value))) throw std::range_error("response: unresolved dispersion");
  return value;
}

struct Stability {
  double minimum_a, minimum_minus, minimum_plus;
};

class Kernel {
 public:
  // Frozen orbitals are the lowest occupied spatial orbitals. Their
  // mean field remains in the orbital energies.
  explicit Kernel(const electronic::OrbitalBasis& mo, Spin spin = Spin::singlet, std::size_t frozen = 0)
      : spin_(spin), frozen_(frozen) {
    const auto n = mo.size(), occ = mo.electrons()/2;
    if (frozen >= occ || occ >= n || (spin != Spin::singlet && spin != Spin::triplet))
      throw std::invalid_argument("response: need a nonempty particle-hole space and valid spin");
    const auto eps = mo.canonical_energies();
    if (!(eps[occ]-eps[occ-1] > 1e-10)) throw std::domain_error("response: unresolved RHF gap");
    occupied_ = occ-frozen;
    virtuals_ = n-occ;
    const auto m = occupied_*virtuals_;
    a_ = Matrix(m);
    b_ = Matrix(m);
    dipoles_.resize(m);
    for (std::size_t p = 0; p < m; ++p) {
      const auto i = frozen+p/virtuals_, a = occ+p%virtuals_;
      if (spin_ == Spin::singlet) for (std::size_t k = 0; k < 3; ++k)
        dipoles_[p][k] = -std::numbers::sqrt2*mo.position()[k](i,a);
      for (std::size_t q = 0; q <= p; ++q) {
        const auto j = frozen+q/virtuals_, b = occ+q%virtuals_;
        const double direct = spin_ == Spin::singlet ? 2*mo.eri(i,a,j,b) : 0;
        a_(p,q) = a_(q,p) = (p == q ? eps[a]-eps[i] : 0)+direct-mo.eri(i,j,a,b);
        b_(p,q) = b_(q,p) = direct-mo.eri(i,b,j,a);
      }
    }
    electronic::detail::largest(a_);
    electronic::detail::largest(b_);
  }

  Kernel(const electronic::Integrals& mol, const electronic::HartreeFock& hf,
         Spin spin = Spin::singlet, std::size_t frozen = 0)
      : Kernel(electronic::OrbitalBasis(mol,hf.coefficients),spin,frozen) {
    if (hf.occupied != mol.electrons/2) throw std::invalid_argument("response: inconsistent RHF occupations");
  }

  const Matrix& a() const { return a_; }
  const Matrix& b() const { return b_; }
  Stability stability() const {
    using calx::linalg::symmetric_eigen;
    return {symmetric_eigen(a_).values.front(),symmetric_eigen(a_-b_).values.front(),
            symmetric_eigen(a_+b_).values.front()};
  }

  Spectrum solve(Method method = Method::tdhf, double floor = 1e-9) const {
    if (!(floor >= 0 && std::isfinite(floor)) || (method != Method::cis && method != Method::tdhf))
      throw std::invalid_argument("response: invalid method or stability threshold");
    using calx::linalg::symmetric_eigen;
    const bool coupled = method == Method::tdhf;
    const auto m = a_.n;
    Matrix minus = coupled ? a_-b_ : a_;
    Matrix plus = coupled ? a_+b_ : a_;
    auto [v,u] = symmetric_eigen(minus);
    if (!(v.front() > floor)) throw std::domain_error("response: nonpositive or unresolved excitation curvature");
    if (coupled) {
      if (!(symmetric_eigen(plus).values.front() > floor))
        throw std::domain_error("response: unstable or unresolved RHF reference");
      Matrix scaled = u;
      for (std::size_t i = 0; i < m; ++i) for (std::size_t j = 0; j < m; ++j)
        scaled(i,j) *= std::sqrt(v[j]);
      const auto square_root = scaled*electronic::detail::transpose(u);
      const auto squared = square_root*plus*square_root;
      electronic::detail::largest(squared);
      auto modes = symmetric_eigen(squared);
      if (!(modes.values.front() > 0)) throw std::domain_error("response: unresolved squared frequency");
      u = square_root*modes.vectors;
      for (std::size_t j = 0; j < m; ++j) {
        v[j] = std::sqrt(modes.values[j]);
        for (std::size_t i = 0; i < m; ++i) u(i,j) /= std::sqrt(v[j]);
      }
    }
    // U = X+Y, V = X-Y. (A+B)U = V omega, (A-B)V = U omega.
    auto diff = coupled ? plus*u : u;
    if (coupled)
      for (std::size_t i = 0; i < m; ++i) for (std::size_t j = 0; j < m; ++j) diff(i,j) /= v[j];
    const auto left = plus*u;
    const auto right = minus*diff;
    Spectrum result{spin_,method,frozen_,occupied_,virtuals_,{}};
    for (std::size_t j = 0; j < m; ++j) {
      Root r{v[j],std::vector<double>(m),std::vector<double>(m),{},0,0};
      double metric = 0, residual = 0, norm = 0;
      for (std::size_t i = 0; i < m; ++i) {
        metric += u(i,j)*diff(i,j);
        norm = std::hypot(norm,u(i,j),diff(i,j));
        residual = std::hypot(residual,left(i,j)-v[j]*diff(i,j),right(i,j)-v[j]*u(i,j));
        r.x[i] = .5*(u(i,j)+diff(i,j));
        r.y[i] = .5*(u(i,j)-diff(i,j));
        for (std::size_t k = 0; k < 3; ++k) r.dipole[k] += u(i,j)*dipoles_[i][k];
      }
      r.relative_residual = residual/(v[j]*norm);
      r.oscillator_strength = (2./3.)*r.energy*electronic::detail::squared(r.dipole);
      if (!(std::abs(metric-1) < 1e-7 && r.relative_residual < 1e-7 && std::isfinite(r.oscillator_strength)))
        throw std::runtime_error("response: unreliable eigenmode or dipole");
      result.roots.push_back(std::move(r));
    }
    return result;
  }

 private:
  Spin spin_;
  std::size_t frozen_, occupied_, virtuals_;
  Matrix a_, b_;
  std::vector<Point> dipoles_;
};

} // namespace molecular_science::response
