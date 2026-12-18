// Shared orthonormal spatial-orbital integrals. Atomic units, real coefficients.
#pragma once

#include <molecular_science/electronic/hartree_fock.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

namespace molecular_science::electronic {

class OrbitalBasis {
 public:
  // Columns of c are spatial orbitals in the AO basis. They need not be
  // canonical or a self-consistent solution when used for general CI.
  OrbitalBasis(const Integrals& mol, const Matrix& c, std::size_t max_orbitals = 40)
      : electrons_(mol.electrons), nuclear_(mol.nuclear_repulsion) {
    const auto n = mol.basis.size();
    if (!n || n > max_orbitals || mol.packed.size() != detail::triangular(detail::triangular(n)) ||
        electrons_ > 2*n || !std::isfinite(nuclear_))
      throw std::invalid_argument("orbital basis: invalid dimensions, orbital budget or electron count");
    const auto check = [&](const Matrix& a, bool symmetric = true) {
      if (a.n != n || a.a.size() != n*n)
        throw std::invalid_argument("orbital basis: malformed matrix");
      const auto size = detail::largest(a);
      if (symmetric && detail::largest(a-detail::transpose(a)) > 1e-12*(1+size))
        throw std::invalid_argument("orbital basis: asymmetric one-electron integrals");
    };
    check(mol.overlap);
    check(mol.kinetic);
    check(mol.attraction);
    check(c,false);
    for (const auto& r : mol.position) check(r);
    const auto ct = detail::transpose(c);
    if (detail::largest(ct*mol.overlap*c-Matrix::identity(n)) > 1e-8)
      throw std::invalid_argument("orbital basis: nonorthonormal coefficient columns");
    core_ = ct*(mol.kinetic+mol.attraction)*c;
    detail::largest(core_);
    for (std::size_t k = 0; k < 3; ++k) {
      position_[k] = ct*mol.position[k]*c;
      detail::largest(position_[k]);
    }
    values_ = detail::transform(mol,c,0,n,0);
    for (auto v : values_) if (!std::isfinite(v)) throw std::domain_error("orbital basis: nonfinite repulsion");
  }

  std::size_t size() const { return core_.n; }
  std::size_t electrons() const { return electrons_; }
  double nuclear_repulsion() const { return nuclear_; }
  const Matrix& core() const { return core_; }
  const std::array<Matrix,3>& position() const { return position_; }
  double eri(std::size_t p, std::size_t q, std::size_t r, std::size_t s) const {
    const auto n = size();
    if (std::max({p,q,r,s}) >= n) throw std::out_of_range("orbital basis: ERI index");
    // detail::transform stores (ia|jb) in i,j,a,b order.
    return values_[((p*n+r)*n+q)*n+s];
  }

  // Rebuild F in the candidate basis. Expect occupied columns first,
  // then virtuals, each set ordered by increasing canonical RHF energy.
  std::vector<double> canonical_energies() const {
    if (!electrons_ || electrons_%2) throw std::invalid_argument("orbital basis: RHF requires positive even count");
    const auto n = size();
    std::vector<double> e(n);
    for (std::size_t i = 0; i < n; ++i) for (std::size_t j = 0; j <= i; ++j) {
      double f = core_(i,j);
      for (std::size_t k = 0; k < electrons_/2; ++k)
        f += 2*eri(i,j,k,k)-eri(i,k,k,j);
      if (!std::isfinite(f) || (i != j && std::abs(f) > 1e-7))
        throw std::invalid_argument("orbital basis: noncanonical RHF orbitals");
      if (i == j) e[i] = f;
    }
    for (std::size_t i = 1; i < n; ++i) if (e[i] < e[i-1]-1e-7)
      throw std::invalid_argument("orbital basis: expected orbitals in canonical order");
    return e;
  }

 private:
  std::size_t electrons_;
  double nuclear_;
  Matrix core_;
  std::array<Matrix,3> position_;
  std::vector<double> values_;
};

} // namespace molecular_science::electronic
