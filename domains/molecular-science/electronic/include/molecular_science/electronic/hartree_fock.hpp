// Restricted, closed-shell Roothaan equations for isolated molecules in atomic units.
// Orbital coefficients are columns. The AO density includes both spin directions.
#pragma once

#include <molecular_science/electronic/integrals.hpp>
#include <calx/linalg/eigen.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

namespace molecular_science::electronic {

struct ScfOptions {
  std::size_t maximum_iterations = 100;
  double energy_tolerance = 1e-11;    // absolute, hartree
  double density_tolerance = 1e-9;    // largest change in an AO density element
  std::size_t diis_history = 8;       // zero disables extrapolation
  double overlap_threshold = 1e-9;   // relative to the largest eigenvalue
};

struct ClosedShell {
  double energy;                 // total energy including nuclei, hartree
  std::size_t occupied;          // doubly occupied spatial orbitals
  std::vector<double> orbital_energies;
  Matrix coefficients, density, fock;
  std::vector<double> charges;   // Mulliken net atomic charges, e
  Point dipole;                  // electronic plus nuclear, e bohr
  std::size_t iterations;
  double density_change, energy_change;
};

namespace detail {

inline Matrix transpose(const Matrix& a) {
  Matrix t(a.n);
  for (std::size_t i = 0; i < a.n; ++i)
    for (std::size_t j = 0; j < a.n; ++j) t(i,j) = a(j,i);
  return t;
}

inline double inner(const Matrix& a, const Matrix& b) {
  double value = 0;
  for (std::size_t i = 0; i < a.a.size(); ++i) value += a.a[i]*b.a[i];
  return value;
}

inline double largest(const Matrix& a) {
  double result = 0;
  for (double v : a.a) {
    if (!std::isfinite(v)) throw std::domain_error("electronic: nonfinite matrix element");
    result = std::max(result, std::abs(v));
  }
  return result;
}

inline Matrix orthogonalizer(const Matrix& overlap, double threshold) {
  auto [s,x] = calx::linalg::symmetric_eigen(overlap);
  if (s.empty() || !(s.front() > 0 && s.front() > threshold*s.back()))
    throw std::domain_error("electronic: singular or poorly conditioned overlap");
  for (std::size_t j = 0; j < x.n; ++j)
    for (std::size_t i = 0; i < x.n; ++i) x(i,j) /= std::sqrt(s[j]);
  return x;
}

inline Matrix density_matrix(const Matrix& c, std::size_t occupied) {
  Matrix d(c.n);
  for (std::size_t i = 0; i < d.n; ++i)
    for (std::size_t j = 0; j <= i; ++j) {
      double v = 0;
      for (std::size_t k = 0; k < occupied; ++k) v += c(i,k)*c(j,k);
      d(i,j) = d(j,i) = 2*v;
    }
  return d;
}

inline Matrix fock_matrix(const Integrals& mol, const Matrix& core, const Matrix& d) {
  auto f = core;
  for (std::size_t i = 0; i < d.n; ++i)
    for (std::size_t j = 0; j <= i; ++j) {
      double g = 0;
      for (std::size_t k = 0; k < d.n; ++k)
        for (std::size_t l = 0; l < d.n; ++l)
          g += d(k,l) * (mol.eri(i,j,k,l) - 0.5 * mol.eri(i,k,j,l));
      f(i,j) = f(j,i) = core(i,j) + g;
    }
  return f;
}

// Pulay DIIS in the orthonormal basis. Minimize the squared commutator
// norm subject to sum c_i=1. Scale before the small diagonal regularization.
class Diis {
 public:
  Matrix extrapolate(const Matrix& f, Matrix error, std::size_t capacity) {
    if (capacity < 2) return f;
    if (history_.size() == capacity) history_.erase(history_.begin());
    history_.push_back({f, std::move(error)});
    const auto n = history_.size();
    if (n < 2) return f;
    Matrix gram(n+1);
    double scale = 0;
    for (std::size_t i = 0; i < n; ++i) {
      for (std::size_t j = 0; j <= i; ++j)
        gram(i,j) = gram(j,i) = inner(history_[i].error, history_[j].error);
      scale = std::max(scale,gram(i,i));
    }
    if (scale == 0) return f;
    for (std::size_t i = 0; i < n; ++i) {
      for (std::size_t j = 0; j < n; ++j) gram(i,j) /= scale;
      gram(i,i) += 1e-14;
      gram(n,i) = gram(i,n) = 1;
    }
    std::vector<double> rhs(n+1);
    rhs[n] = 1;
    const auto c = calx::linalg::solve(std::move(gram),std::move(rhs));
    Matrix mixed(f.n);
    for (std::size_t j = 0; j < n; ++j) {
      if (!(std::abs(c[j]) < 1e4)) { history_.clear(); return f; }
      for (std::size_t k = 0; k < f.a.size(); ++k) mixed.a[k] += c[j]*history_[j].fock.a[k];
    }
    return mixed;
  }
 private:
  struct Entry { Matrix fock, error; };
  std::vector<Entry> history_;
};

// Spherically averaged neutral-atom occupations for the minimal shell pattern.
// Orthogonalize each valence s against its own core s. Custom shell patterns
// fall back to diagonalizing the core Hamiltonian.
inline Matrix atomic_guess(const Integrals& mol) {
  const auto n = mol.basis.size();
  Matrix d(n);
  std::size_t i = 0;
  for (std::size_t k = 0; k < mol.atoms.size(); ++k) {
    const auto z = mol.atoms[k].z;
    if (i >= n || mol.basis[i].atom != k || mol.basis[i].orbital != Orbital::s || z > 10) return {};
    d(i,i) = std::min(z,2);
    ++i;
    if (z <= 2) continue;
    if (i+4 > n) return {};
    for (const auto orbital : {Orbital::s,Orbital::px,Orbital::py,Orbital::pz}) {
      if (mol.basis[i].atom != k || mol.basis[i].orbital != orbital) return {};
      if (orbital == Orbital::s) {
        const double s = mol.overlap(i,i-1);
        d(i,i) = std::min(z-2,2)/(1-s*s);
        d(i-1,i-1) += s*s*d(i,i);
        d(i-1,i) = d(i,i-1) = -s*d(i,i);
      } else d(i,i) = std::max(0,z-4)/3.0;
      ++i;
    }
  }
  if (i != n) return {};
  return d;
}

struct MeanField {
  Matrix fock;
  double energy; // including nuclei
};

// The driver is shared with restricted Kohn-Sham. The callback supplies the
// physical operator AND its own energy functional at the given density.
template <typename Builder>
inline ClosedShell closed_shell(const Integrals& mol, ScfOptions options, Matrix initial, Builder build) {
  const std::size_t n = mol.basis.size(), occ = mol.electrons/2;
  if (!occ || mol.electrons%2 || occ > n)
    throw std::invalid_argument("SCF: need positive even electron count accommodated by the basis");
  if (!(options.maximum_iterations && options.density_tolerance > 0 && options.energy_tolerance > 0 &&
        std::isfinite(options.density_tolerance) && std::isfinite(options.energy_tolerance) &&
        options.overlap_threshold >= 0 && options.overlap_threshold < 1))
    throw std::invalid_argument("SCF: invalid convergence options");
  const auto x = detail::orthogonalizer(mol.overlap,options.overlap_threshold), xt = detail::transpose(x);
  const auto core = mol.kinetic + mol.attraction;
  auto diagonalize = [&](const Matrix& f) {
    auto eig = calx::linalg::symmetric_eigen(xt * f * x);
    eig.vectors = x * eig.vectors;
    return eig;
  };
  if (initial.n && (initial.n != n || detail::largest(initial - detail::transpose(initial)) > 1e-9))
    throw std::invalid_argument("SCF: starting density must be symmetric and match the basis");
  if (!initial.n) initial = atomic_guess(mol);
  Matrix d = initial.n ? std::move(initial) : detail::density_matrix(diagonalize(core).vectors,occ);
  detail::Diis diis;
  double previous = std::numeric_limits<double>::infinity();
  for (std::size_t iter = 0; iter < options.maximum_iterations; ++iter) {
    const auto [f,energy] = build(core,d);
    if (!std::isfinite(energy)) throw std::domain_error("SCF: nonfinite energy");
    // Check the fixed point of the physical Fock operator, independently
    // of how close the extrapolated matrices happen to one another.
    auto [eps,c] = diagonalize(f);
    auto next = detail::density_matrix(c,occ);
    const double change = detail::largest(next-d);
    const double delta = std::abs(energy-previous);
    if (change <= options.density_tolerance && delta <= options.energy_tolerance) {
      auto [final_fock,total] = build(core,next);
      std::vector<double> charges;
      Point dipole{};
      for (const auto& atom : mol.atoms) {
        charges.push_back(atom.z);
        for (int k = 0; k < 3; ++k) dipole[k] += atom.z * atom.position[k];
      }
      for (std::size_t i = 0; i < n; ++i)
        for (std::size_t j = 0; j < n; ++j) charges[mol.basis[i].atom] -= next(i,j)*mol.overlap(i,j);
      for (int k = 0; k < 3; ++k) dipole[k] -= detail::inner(next,mol.position[k]);
      return {total,occ,std::move(eps),std::move(c),std::move(next),std::move(final_fock),
              std::move(charges),dipole,iter+1,change,delta};
    }
    previous = energy;
    if (options.diis_history >= 2 && change > options.density_tolerance) {
      const auto fds = f*d*mol.overlap;
      const auto mixed = diis.extrapolate(f,xt*(fds-detail::transpose(fds))*x,options.diis_history);
      d = detail::density_matrix(diagonalize(mixed).vectors,occ);
    } else {
      d = std::move(next);
    }
  }
  throw std::runtime_error("SCF: exceeded SCF iteration budget");
}

}  // namespace detail

struct HartreeFock : ClosedShell {};

// Optional initial spin-summed density, e.g. from an adjacent geometry with
// the same basis order. Nonconvergence is an error, never a reported energy.
inline HartreeFock rhf(const Integrals& mol, ScfOptions options = {}, Matrix initial = {}) {
  return {detail::closed_shell(mol,options,std::move(initial),[&](const Matrix& core, const Matrix& d) {
    auto f = detail::fock_matrix(mol,core,d);
    const auto energy = mol.nuclear_repulsion + 0.5 * detail::inner(d,core+f);
    return detail::MeanField{std::move(f),energy};
  })};
}

inline std::vector<double> atomic_orbitals(const Integrals& mol, Point at) {
  if (!std::isfinite(detail::squared(at))) throw std::invalid_argument("atomic_orbitals: invalid point");
  std::vector<double> values;
  values.reserve(mol.basis.size());
  for (const auto& f : mol.basis) {
    const auto d = detail::difference(at,mol.atoms[f.atom].position);
    const double r2 = detail::squared(d);
    double radial = 0;
    for (auto [a,c] : f.terms) radial += c*detail::primitive_norm(a,f.orbital)*std::exp(-a*r2);
    values.push_back(f.orbital == Orbital::s ? radial : radial*d[static_cast<int>(f.orbital)-1]);
  }
  return values;
}

inline double electron_density(const Integrals& mol, const ClosedShell& hf, Point at) {
  const auto chi = atomic_orbitals(mol,at);
  if (hf.coefficients.n != chi.size() || hf.occupied > chi.size()) throw std::invalid_argument("density: inconsistent basis");
  double rho = 0;
  for (std::size_t j = 0; j < hf.occupied; ++j) {
    double psi = 0;
    for (std::size_t i = 0; i < chi.size(); ++i) psi += hf.coefficients(i,j) * chi[i];
    rho += 2*psi*psi;
  }
  return rho;
}

namespace detail {

// Transform one AO index at a time. The returned tensor stores (ia|jb)
// with i,j in [first,last) and a,b in [virtual_begin,n), in order i,j,a,b.
// For two-electron CI both ranges cover the full basis.
inline std::vector<double> transform(const Integrals& mol, const Matrix& c, std::size_t first,
                                     std::size_t last, std::size_t virtual_begin) {
  const auto n = c.n, no = last-first, nv = n-virtual_begin;
  if (n && n > std::numeric_limits<std::size_t>::max()/n/n/n)
    throw std::length_error("transform: tensor storage overflow");
  std::vector<double> left(no*n*n*n), right(no*no*n*n);
  for (std::size_t i = 0; i < no; ++i)
    for (std::size_t p = 0; p < n; ++p)
      for (std::size_t q = 0; q < n; ++q)
        for (std::size_t r = 0; r < n; ++r)
          for (std::size_t s = 0; s < n; ++s)
            left[((i*n+q)*n+r)*n+s] += c(p,i+first)*mol.eri(p,q,r,s);
  for (std::size_t i = 0; i < no; ++i)
    for (std::size_t j = 0; j < no; ++j)
      for (std::size_t q = 0; q < n; ++q)
        for (std::size_t r = 0; r < n; ++r)
          for (std::size_t s = 0; s < n; ++s)
            right[((i*no+j)*n+q)*n+s] += c(r,j+first)*left[((i*n+q)*n+r)*n+s];
  left.assign(no*no*nv*n,0);
  for (std::size_t ij = 0; ij < no*no; ++ij)
    for (std::size_t a = 0; a < nv; ++a)
      for (std::size_t q = 0; q < n; ++q)
        for (std::size_t s = 0; s < n; ++s)
          left[(ij*nv+a)*n+s] += c(q,a+virtual_begin)*right[(ij*n+q)*n+s];
  right.assign(no*no*nv*nv,0);
  for (std::size_t ija = 0; ija < no*no*nv; ++ija)
    for (std::size_t b = 0; b < nv; ++b)
      for (std::size_t s = 0; s < n; ++s)
        right[ija*nv+b] += c(s,b+virtual_begin)*left[ija*n+s];
  return right;
}

}  // namespace detail

// Canonical restricted MP2 correlation energy, excluding the RHF reference.
// Freeze the requested number of lowest occupied spatial orbitals.
inline double mp2(const Integrals& mol, const HartreeFock& hf, std::size_t frozen = 0) {
  const auto n = mol.basis.size(), occ = hf.occupied;
  if (!occ || occ > n || 2*occ != mol.electrons || frozen > occ ||
      hf.coefficients.n != n || hf.orbital_energies.size() != n)
    throw std::invalid_argument("mp2: incompatible RHF solution or frozen count");
  if (occ == n || occ == frozen) return 0;
  const auto& e = hf.orbital_energies;
  if (!(e[occ] - e[occ-1] > 1e-10)) throw std::domain_error("mp2: unresolved occupied-virtual gap");
  const auto v = detail::transform(mol,hf.coefficients,frozen,occ,occ);
  const auto nv = n-occ, no = occ-frozen;
  double correlation = 0;
  for (std::size_t i = 0; i < no; ++i) for (std::size_t j = 0; j < no; ++j) {
    const auto index = (i*no+j)*nv*nv;
    for (std::size_t a = 0; a < nv; ++a) for (std::size_t b = 0; b < nv; ++b) {
      const double direct = v[index+a*nv+b], exchange = v[index+b*nv+a];
      const double denominator = e[i+frozen]+e[j+frozen]-e[a+occ]-e[b+occ];
      correlation += direct*(2*direct-exchange)/denominator;
    }
  }
  return correlation;
}

// Full configuration interaction for exactly two electrons in a spin singlet.
// Symmetric spatial products (|ij> + |ji>) / sqrt(2(1+delta_ij)) span this sector.
inline double two_electron_ci(const Integrals& mol) {
  if (mol.electrons != 2) throw std::invalid_argument("two_electron_ci: two electrons required");
  const auto x = detail::orthogonalizer(mol.overlap,1e-9);
  const auto n = x.n;
  const auto h = detail::transpose(x)*(mol.kinetic+mol.attraction)*x;
  const auto v = detail::transform(mol,x,0,n,0);
  const auto element = [&](std::size_t i, std::size_t j, std::size_t k, std::size_t l) {
    return (j == l ? h(i,k) : 0) + (i == k ? h(j,l) : 0) + v[((i*n+j)*n+k)*n+l];
  };
  Matrix hamiltonian(detail::triangular(n));
  for (std::size_t i = 0; i < n; ++i) for (std::size_t j = 0; j <= i; ++j)
    for (std::size_t k = 0; k < n; ++k) for (std::size_t l = 0; l <= k; ++l)
      hamiltonian(detail::pair_index(i,j),detail::pair_index(k,l)) =
          (element(i,j,k,l) + element(i,j,l,k)) / std::sqrt((1.0+(i==j))*(1.0+(k==l)));
  return mol.nuclear_repulsion + calx::linalg::symmetric_eigen(hamiltonian).values.front();
}

}  // namespace molecular_science::electronic
