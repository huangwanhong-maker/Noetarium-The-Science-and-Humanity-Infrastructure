// Spin-summed particle densities and fermionic orbital-mode reductions.
// Particle and mode traces have distinct dimensions and normalization.
#pragma once

#include <molecular_science/multireference/determinants.hpp>

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstddef>
#include <map>
#include <stdexcept>
#include <vector>

namespace molecular_science::casscf {

using electronic::Matrix;
using multireference::Determinant;
using multireference::Space;
using multireference::Solution;

struct Densities {
  Matrix one;
  // Spatial, spin-summed Gamma(p,q,r,s) = <a^+_p a^+_r a_s a_q>.
  // The p,q spins agree and r,s spins agree. Contract with (pq|rs)/2.
  std::vector<double> two;
  double gamma(std::size_t p, std::size_t q, std::size_t r, std::size_t s) const {
    const auto m = one.n;
    if (std::max({p,q,r,s}) >= m) throw std::out_of_range("RDM: invalid active orbital");
    return two.at(((p*m+q)*m+r)*m+s);
  }
};

struct Entanglement {
  std::vector<double> single;
  Matrix pair;      // two-orbital entropy, diagonal holds single-orbital values
  Matrix mutual;    // S_i + S_j - S_ij, diagonal zero, natural logarithms
};

namespace detail {
using multireference::detail::bit;
using multireference::detail::toggle;

// Validate determinant labels and norm independently of any stored 1-RDM.
struct Ket {
  std::size_t m;
  const std::vector<Determinant>& basis;
  const std::vector<double>& c;
  std::map<Determinant,std::size_t> index;

  Ket(const Space& space, const Solution& sol, std::size_t root)
      : m(space.active.size()), basis(sol.determinants), c(sol.states.at(root).coefficients) {
    if (!m || m > 32 || c.size() != basis.size()) throw std::invalid_argument("RDM: invalid active wavefunction shape");
    double norm = 0;
    for (std::size_t i = 0; i < basis.size(); ++i) {
      const auto d = basis[i];
      if ((m < 32 && d>>(2*m)) || std::size_t(std::popcount(d&(bit(m)-1))) != space.alpha ||
          std::size_t(std::popcount(d>>m)) != space.beta || !index.emplace(d,i).second)
        throw std::invalid_argument("RDM: inconsistent determinant sector");
      norm += c[i]*c[i];
    }
    if (!(std::abs(norm-1) < 1e-9)) throw std::invalid_argument("RDM: expected normalized CI state");
  }

  Densities particles() const {
    Densities out{Matrix(m),std::vector<double>(m*m*m*m)};
    for (std::size_t j=0; j<basis.size(); ++j) if (c[j] != 0) {
      for (std::size_t q=0; q<2*m; ++q) if (basis[j]&bit(q)) {
        auto after_q = basis[j];
        const int sign_q = toggle(after_q,q);
        for (std::size_t i=0; i<m; ++i) {
          const auto p = i+(q/m)*m;
          if (after_q&bit(p)) continue;
          auto d = after_q;
          const int phase = sign_q*toggle(d,p);
          const auto it = index.find(d);
          if (it != index.end()) out.one(i,q%m) += phase*c[j]*c[it->second];
        }
        for (std::size_t s=0; s<2*m; ++s) if (after_q&bit(s)) {
          auto after_s = after_q;
          const int sign_s = sign_q*toggle(after_s,s);
          for (std::size_t k=0; k<m; ++k) {
            const auto r = k+(s/m)*m;
            if (after_s&bit(r)) continue;
            auto after_r = after_s;
            const int sign_r = sign_s*toggle(after_r,r);
            for (std::size_t i=0; i<m; ++i) {
              const auto p = i+(q/m)*m;
              if (after_r&bit(p)) continue;
              auto d = after_r;
              const int phase = sign_r*toggle(d,p);
              const auto it = index.find(d);
              if (it != index.end()) out.two[((i*m+q%m)*m+k)*m+s%m] += phase*c[j]*c[it->second];
            }
          }
        }
      }
    }
    return out;
  }

  Matrix local(const std::vector<std::size_t>& orbitals) const {
    if (orbitals.empty() || orbitals.size() > 2 || (orbitals.size()==2 && orbitals[0]==orbitals[1]))
      throw std::invalid_argument("RDM: need one or two distinct active orbitals");
    std::vector<std::size_t> modes;
    for (auto p : orbitals) {
      if (p >= m) throw std::out_of_range("RDM: orbital index");
      modes.push_back(p);
      modes.push_back(p+m);
    }
    const auto dim = bit(modes.size());
    std::map<Determinant,std::vector<double>> grouped;
    for (std::size_t i=0; i<basis.size(); ++i) {
      // Move subsystem modes to the front in the requested order.
      // Each crossed occupied mode contributes a fermionic minus sign.
      auto environment = basis[i];
      int sign = 1;
      std::size_t value = 0;
      for (std::size_t k=0; k<modes.size(); ++k) if (environment&bit(modes[k])) {
        sign *= toggle(environment,modes[k]);
        value |= bit(k);
      }
      auto [it,inserted] = grouped.try_emplace(environment,dim,0.);
      it->second[value] += sign*c[i];
    }
    Matrix rho(dim);
    for (const auto& [d,amplitudes] : grouped)
      for (std::size_t i=0; i<dim; ++i) for (std::size_t j=0; j<dim; ++j)
        rho(i,j) += amplitudes[i]*amplitudes[j];
    return rho;
  }
};

inline double entropy(const Matrix& rho) {
  double s = 0;
  for (auto p : calx::linalg::symmetric_eigen(rho).values) {
    if (!(p >= -1e-10 && p <= 1+1e-10)) throw std::domain_error("RDM: invalid reduced spectrum");
    if (p > 0) s -= p*std::log(p);
  }
  return std::max(0.,s);
}
} // namespace detail

inline Densities density_matrices(const Space& space, const Solution& sol, std::size_t root = 0) {
  return detail::Ket(space,sol,root).particles();
}

// Local rows and columns are occupation masks in mode order
// alpha_i,beta_i[,alpha_j,beta_j], with alpha_i the low bit.
inline Matrix orbital_density(const Space& space, const Solution& sol,
                              const std::vector<std::size_t>& orbitals, std::size_t root = 0) {
  return detail::Ket(space,sol,root).local(orbitals);
}

inline Entanglement entanglement(const Space& space, const Solution& sol, std::size_t root = 0) {
  const detail::Ket psi(space,sol,root);
  const auto n = psi.m;
  Entanglement result{std::vector<double>(n),Matrix(n),Matrix(n)};
  for (std::size_t i=0; i<n; ++i) {
    result.pair(i,i) = result.single[i] = detail::entropy(psi.local({i}));
    for (std::size_t j=0; j<i; ++j) {
      result.pair(i,j) = result.pair(j,i) = detail::entropy(psi.local({i,j}));
      const double mutual = result.single[i]+result.single[j]-result.pair(i,j);
      if (mutual < -1e-9) throw std::domain_error("RDM: negative mutual information");
      result.mutual(i,j) = result.mutual(j,i) = std::max(mutual,0.);
    }
  }
  return result;
}

} // namespace molecular_science::casscf
