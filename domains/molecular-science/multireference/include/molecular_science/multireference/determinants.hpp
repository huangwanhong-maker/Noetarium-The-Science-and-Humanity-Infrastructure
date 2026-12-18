// Complete and perturbatively selected configuration interaction in a fixed
// set of real orthonormal spatial orbitals. Energies include the frozen core
// and nuclear repulsion. Bit order is alpha, then beta, low to high.
#pragma once

#include <molecular_science/electronic/orbital_basis.hpp>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace molecular_science::multireference {

using electronic::Matrix;
using electronic::OrbitalBasis;
using Determinant = std::uint64_t;

struct Space {
  std::vector<std::size_t> core;    // doubly occupied, in the input orbital basis
  std::vector<std::size_t> active;  // order sets the local indices used in determinants
  std::size_t alpha, beta;           // active electrons of each spin
};

// The first core orbitals are doubly occupied. The next count form the
// active space. Remaining virtuals are excluded. twice_ms = N_alpha-N_beta.
inline Space contiguous(const OrbitalBasis& mo, std::size_t core, std::size_t count, int twice_ms = 0) {
  if (core > mo.electrons()/2 || !count || count > mo.size()-core || count > 32)
    throw std::invalid_argument("CI: invalid active or frozen space");
  const auto ne = static_cast<long long>(mo.electrons()-2*core);
  if (ne+twice_ms < 0 || ne-twice_ms < 0 || (ne+twice_ms)%2 ||
      ne+twice_ms > 2*static_cast<long long>(count) || ne-twice_ms > 2*static_cast<long long>(count))
    throw std::invalid_argument("CI: incompatible spin projection");
  Space s{{},{},static_cast<std::size_t>((ne+twice_ms)/2),static_cast<std::size_t>((ne-twice_ms)/2)};
  for (std::size_t i=0; i<core; ++i) s.core.push_back(i);
  for (std::size_t i=0; i<count; ++i) s.active.push_back(i+core);
  return s;
}

struct State {
  double energy, spin_squared;
  std::vector<double> coefficients;
  Matrix density;  // spin-summed active one-particle density
  std::vector<double> occupations;  // descending natural occupations
  Matrix natural_orbitals;          // active coordinates, columns in occupation order
};

struct Solution {
  std::vector<Determinant> determinants;
  std::vector<State> states;
};

struct Transition {
  Matrix density; // <lower|sum_spin c^+_p c_q|upper>
  electronic::Point dipole;
  double energy, oscillator_strength;
};

struct Selection {
  std::size_t max_determinants = 128, batch = 8;
  double residual_tolerance = 1e-8;  // ||Q H psi|| in hartree
  double denominator_floor = 1e-10;
  std::size_t max_external = 250000;
};

struct Iteration {
  std::size_t determinants, external, intruders;
  double energy, residual;
  std::optional<double> correction; // Epstein-Nesbet PT2, absent for unsafe denominators
};

struct Selected {
  Solution solution;
  std::vector<Iteration> history;
  bool converged; // residual criterion only, may be in a disconnected symmetry sector
};

namespace detail {

inline std::uint64_t binomial(std::size_t n, std::size_t k) {
  std::uint64_t value = 1;
  for (std::size_t i = 1; i <= std::min(k,n-k); ++i) value = value*(n-i+1)/i;
  return value;
}

inline std::vector<Determinant> strings(std::size_t n, std::size_t k) {
  std::vector<Determinant> out;
  auto visit = [&](auto&& self, std::size_t start, std::size_t left, Determinant d) -> void {
    if (!left) { out.push_back(d); return; }
    for (std::size_t i = start; i <= n-left; ++i) self(self,i+1,left-1,d|(Determinant{1}<<i));
  };
  visit(visit,0,k,0);
  return out;
}

inline Determinant bit(std::size_t i) { return Determinant{1}<<i; }

// Caller supplies an occupied orbital for annihilation, or a vacant
// orbital for creation. Both signs count all lower occupied spin orbitals.
inline int toggle(Determinant& d, std::size_t i) {
  const auto b = bit(i);
  const int sign = std::popcount(d&(b-1))%2 ? -1 : 1;
  d ^= b;
  return sign;
}

} // namespace detail

class Hamiltonian {
 public:
  explicit Hamiltonian(const OrbitalBasis& mo, int twice_ms = 0)
      : Hamiltonian(mo,contiguous(mo,0,mo.size(),twice_ms)) {}

  Hamiltonian(const OrbitalBasis& mo, Space space)
      : space_(std::move(space)), n_(space_.active.size()), constant_(mo.nuclear_repulsion()) {
    if (!n_ || n_ > 32 || space_.alpha > n_ || space_.beta > n_ || space_.core.size() > mo.electrons()/2 ||
        space_.alpha+space_.beta+2*space_.core.size() != mo.electrons())
      throw std::invalid_argument("CI: invalid active orbitals or electron counts");
    std::vector<bool> used(mo.size());
    for (const auto* indices : {&space_.core,&space_.active}) for (auto i : *indices) {
      if (i >= mo.size() || used[i]) throw std::invalid_argument("CI: absent or repeated orbital");
      used[i] = true;
    }
    for (auto i : space_.core) {
      constant_ += 2*mo.core()(i,i);
      for (auto j : space_.core) constant_ += 2*mo.eri(i,i,j,j)-mo.eri(i,j,j,i);
    }
    h_ = Matrix(n_);
    for (auto& r : position_) r = Matrix(n_);
    v_.resize(n_*n_*n_*n_);
    const auto& a = space_.active;
    for (std::size_t i=0; i<n_; ++i) for (std::size_t j=0; j<n_; ++j) {
      h_(i,j) = mo.core()(a[i],a[j]);
      for (auto k : space_.core) h_(i,j) += 2*mo.eri(a[i],a[j],k,k)-mo.eri(a[i],k,k,a[j]);
      for (std::size_t k=0; k<3; ++k) position_[k](i,j) = mo.position()[k](a[i],a[j]);
      for (std::size_t k=0; k<n_; ++k) for (std::size_t l=0; l<n_; ++l)
        v_[((i*n_+j)*n_+k)*n_+l] = mo.eri(a[i],a[j],a[k],a[l]);
    }
    if (!std::isfinite(constant_)) throw std::range_error("CI: nonfinite core energy");
    electronic::detail::largest(h_);
  }

  const Space& space() const { return space_; }
  double core_energy() const { return constant_; }
  std::uint64_t dimension() const {
    return detail::binomial(n_,space_.alpha)*detail::binomial(n_,space_.beta);
  }

  Determinant reference() const {
    return (detail::bit(space_.alpha)-1)|((detail::bit(space_.beta)-1)<<n_);
  }

  double diagonal(Determinant d) const {
    validate(d);
    double energy = constant_;
    for (std::size_t i=0; i<2*n_; ++i) if (d&detail::bit(i)) {
      energy += h_(i%n_,i%n_);
      for (std::size_t j=0; j<i; ++j) if (d&detail::bit(j))
        energy += eri(i,i,j,j)-(i/n_ == j/n_ ? eri(i,j,j,i) : 0);
    }
    if (!std::isfinite(energy)) throw std::range_error("CI: nonfinite diagonal");
    return energy;
  }

  // Dense variational diagonalization in an explicitly chosen subspace.
  Solution project(std::vector<Determinant> basis, std::size_t roots = 1,
                   std::size_t max_determinants = 512) const {
    const auto n = basis.size();
    if (!roots || roots > n || n > max_determinants || n > std::vector<double>().max_size()/n)
      throw std::invalid_argument("CI: invalid root count or dense determinant budget");
    const auto index = positions(basis);
    Matrix h(n);
    for (std::size_t j=0; j<n; ++j) {
      h(j,j) = diagonal(basis[j]);
      connections(basis[j],[&](auto d, double x) {
        auto it = index.find(d);
        if (it != index.end() && it->second > j) h(it->second,j) = h(j,it->second) = x;
      });
    }
    electronic::detail::largest(h);
    auto [energy,c] = calx::linalg::symmetric_eigen(h);
    Solution result{std::move(basis),{}};
    for (std::size_t j=0; j<roots; ++j) {
      std::vector<double> v(n);
      for (std::size_t i=0; i<n; ++i) v[i] = c(i,j);
      double residual = 0;
      for (std::size_t i=0; i<n; ++i) {
        double r = -energy[j]*v[i];
        for (std::size_t k=0; k<n; ++k) r += h(i,k)*v[k];
        residual = std::hypot(residual,r);
      }
      if (!(residual < 1e-9*(1+std::abs(energy[j]))))
        throw std::runtime_error("CI: unresolved variational eigenvector");
      auto gamma = density(result.determinants,index,v,v);
      auto [occ,u] = calx::linalg::symmetric_eigen(gamma);
      std::reverse(occ.begin(),occ.end());
      for (std::size_t i=0; i<n_; ++i)
        std::reverse(u.a.begin()+i*n_,u.a.begin()+(i+1)*n_);
      const auto s2 = spin_squared(result.determinants,v);
      result.states.push_back({energy[j],s2,std::move(v),std::move(gamma),std::move(occ),std::move(u)});
    }
    return result;
  }

  Solution full(std::size_t roots = 1, std::size_t max_determinants = 512) const {
    if (dimension() > max_determinants || dimension() > std::vector<double>().max_size()/dimension())
      throw std::length_error("CI: determinant sector exceeds dense budget");
    const auto alpha = detail::strings(n_,space_.alpha), beta = detail::strings(n_,space_.beta);
    std::vector<Determinant> basis;
    for (auto b : beta) for (auto a : alpha) basis.push_back(a|(b<<n_));
    return project(std::move(basis),roots,max_determinants);
  }

  Transition transition(const Solution& sol, std::size_t lower, std::size_t upper) const {
    const auto& a = sol.states.at(lower);
    const auto& b = sol.states.at(upper);
    if (lower >= upper || a.coefficients.size() != sol.determinants.size() ||
        b.coefficients.size() != sol.determinants.size())
      throw std::invalid_argument("CI: inconsistent transition states");
    auto gamma = density(sol.determinants,positions(sol.determinants),a.coefficients,b.coefficients);
    electronic::Point dipole{};
    // The nuclear and core terms are multiples of the identity, hence
    // vanish between different orthonormal eigenstates.
    for (std::size_t k=0; k<3; ++k) dipole[k] = -electronic::detail::inner(gamma,position_[k]);
    const auto gap = b.energy-a.energy;
    const auto strength = (2./3.)*gap*electronic::detail::squared(dipole);
    if (!(gap >= 0 && std::isfinite(strength))) throw std::domain_error("CI: invalid transition");
    return {std::move(gamma),dipole,gap,strength};
  }

  // Deterministic, single-state CIPSI-style selection. Accumulate all
  // couplings to an external determinant before scoring its contribution.
  Selected selected(Selection opt = {}, std::vector<Determinant> seeds = {}) const {
    if (!opt.batch || !opt.max_determinants || !opt.max_external ||
        !(opt.residual_tolerance >= 0 && std::isfinite(opt.residual_tolerance) &&
          opt.denominator_floor > 0 && std::isfinite(opt.denominator_floor)))
      throw std::invalid_argument("CI: invalid selection parameters");
    if (seeds.empty()) seeds.push_back(reference());
    Selected out;
    for (;;) {
      auto sol = project(std::move(seeds),1,opt.max_determinants);
      const auto& state = sol.states.front();
      const auto index = positions(sol.determinants);
      std::map<Determinant,double> external;
      for (std::size_t i=0; i<sol.determinants.size(); ++i) {
        if (state.coefficients[i] == 0) continue;
        connections(sol.determinants[i],[&](auto d, double h) {
          if (index.contains(d)) return;
          external[d] += h*state.coefficients[i];
          if (external.size() > opt.max_external) throw std::length_error("CI: external determinant budget exceeded");
        });
      }
      struct Candidate { Determinant d; bool intruder; double score; };
      std::vector<Candidate> candidates;
      double norm = 0, pt2 = 0;
      std::size_t intruders = 0;
      for (const auto& [d,value] : external) {
        if (value == 0) continue;
        norm = std::hypot(norm,value);
        const double gap = diagonal(d)-state.energy;
        const bool intruder = gap <= opt.denominator_floor;
        // Promote intruders first, sorted by coupling, without dividing
        // by a vanishing or sign-reversed gap.
        const double score = intruder ? std::abs(value) : value*value/gap;
        if (intruder) ++intruders;
        else pt2 -= score;
        candidates.push_back({d,intruder,score});
      }
      if (!std::isfinite(norm) || !std::isfinite(pt2))
        throw std::range_error("CI: nonfinite external correction");
      out.history.push_back({sol.determinants.size(),candidates.size(),intruders,state.energy,norm,
                             intruders ? std::nullopt : std::optional<double>{pt2}});
      out.converged = norm <= opt.residual_tolerance;
      if (out.converged || sol.determinants.size() == opt.max_determinants) {
        out.solution = std::move(sol);
        return out;
      }
      std::sort(candidates.begin(),candidates.end(),[](const auto& a, const auto& b) {
        if (a.intruder != b.intruder) return a.intruder;
        if (a.score != b.score) return a.score > b.score;
        return a.d < b.d;
      });
      seeds = std::move(sol.determinants);
      const auto add = std::min({opt.batch,candidates.size(),opt.max_determinants-seeds.size()});
      for (std::size_t i=0; i<add; ++i) seeds.push_back(candidates[i].d);
    }
  }

 private:
  using Index = std::map<Determinant,std::size_t>;
  Space space_;
  std::size_t n_;
  double constant_;
  Matrix h_;
  std::array<Matrix,3> position_;
  std::vector<double> v_;

  double eri(std::size_t p, std::size_t q, std::size_t r, std::size_t s) const {
    return v_[(((p%n_)*n_+q%n_)*n_+r%n_)*n_+s%n_];
  }
  void validate(Determinant d) const {
    if ((n_ < 32 && (d>>(2*n_))) ||
        std::size_t(std::popcount(d&(detail::bit(n_)-1))) != space_.alpha ||
        std::size_t(std::popcount(d>>n_)) != space_.beta)
      throw std::invalid_argument("CI: determinant outside requested spin sector");
  }
  Index positions(const std::vector<Determinant>& basis) const {
    Index index;
    for (std::size_t i=0; i<basis.size(); ++i) {
      validate(basis[i]);
      if (!index.emplace(basis[i],i).second) throw std::invalid_argument("CI: duplicate determinant");
    }
    return index;
  }

  // Slater-Condon singles and doubles, each neighboring determinant once.
  template<class Visitor>
  void connections(Determinant d, Visitor visit) const {
    std::vector<std::size_t> occ, vacant;
    for (std::size_t i=0; i<2*n_; ++i)
      (d&detail::bit(i) ? occ : vacant).push_back(i);
    for (auto i : occ) for (auto a : vacant) {
      if (i/n_ != a/n_) continue;
      auto e = d;
      int sign = detail::toggle(e,i);
      sign *= detail::toggle(e,a);
      double x = h_(a%n_,i%n_);
      for (auto j : occ) if (j != i)
        x += eri(a,i,j,j)-(i/n_ == j/n_ ? eri(a,j,j,i) : 0);
      if (x != 0) visit(e,sign*x);
    }
    for (auto i : occ) for (auto j : occ) if (i < j)
      for (auto a : vacant) if (i/n_ == a/n_)
        for (auto b : vacant) if (a < b && j/n_ == b/n_) {
          auto e = d;
          int sign = detail::toggle(e,i);
          sign *= detail::toggle(e,j);
          sign *= detail::toggle(e,b);
          sign *= detail::toggle(e,a);
          const double x = eri(a,i,b,j)-(i/n_ == j/n_ ? eri(a,j,b,i) : 0);
          if (x != 0) visit(e,sign*x);
        }
  }

  Matrix density(const std::vector<Determinant>& basis, const Index& index,
                 const std::vector<double>& bra, const std::vector<double>& ket) const {
    Matrix gamma(n_);
    for (std::size_t i=0; i<basis.size(); ++i) {
      for (std::size_t q=0; q<2*n_; ++q) if (basis[i]&detail::bit(q)) {
        auto dest = basis[i];
        const int sign = detail::toggle(dest,q);
        for (std::size_t p=q/n_*n_; p<q/n_*n_+n_; ++p) if (!(dest&detail::bit(p))) {
          auto d = dest;
          const int final_sign = sign*detail::toggle(d,p);
          auto j = index.find(d);
          if (j != index.end()) gamma(p%n_,q%n_) += final_sign*bra[j->second]*ket[i];
        }
      }
    }
    return gamma;
  }

  double spin_squared(const std::vector<Determinant>& basis, const std::vector<double>& c) const {
    // S^2 = S_z(S_z+1) + S_- S_+. Intermediate determinants need
    // not be members of the current variational space.
    const double ms = .5*(double(space_.alpha)-double(space_.beta));
    std::map<Determinant,double> raised;
    for (std::size_t j=0; j<basis.size(); ++j) for (std::size_t i=0; i<n_; ++i)
      if ((basis[j]&detail::bit(n_+i)) && !(basis[j]&detail::bit(i))) {
        auto d = basis[j];
        const int sign = detail::toggle(d,n_+i);
        const int value = sign*detail::toggle(d,i);
        raised[d] += value*c[j];
      }
    double s2 = ms*(ms+1);
    for (const auto& [d,amp] : raised) s2 += amp*amp;
    return s2;
  }
};

} // namespace molecular_science::multireference
