// Determinant-space reference for conventional spin-orbital CCSD, (T),
// the CCSD left state and the neutral EOM Jacobian, in atomic units.
#pragma once
#include <molecular_science/multireference/determinants.hpp>
#include <calx/linalg/eigenvalues.hpp>

#include <algorithm>
#include <bit>
#include <cmath>
#include <complex>
#include <cstddef>
#include <map>
#include <stdexcept>
#include <utility>
#include <vector>

namespace molecular_science::coupled_cluster {

using electronic::Matrix;
using multireference::Determinant;
using Vector = std::vector<double>;

struct Excitation {
  Determinant holes, particles;  // absolute MO masks, alpha then beta
  std::size_t rank, target;      // target is a row in the full determinant sector
  double gap;                    // sum particle energies minus sum hole energies
};

struct Options {
  std::size_t max_iterations = 25;
  double residual_tolerance = 1e-10;
  double maximum_step = 1;       // Euclidean amplitude step cap
};

struct Evaluation {
  double energy, correlation, norm; // norm of the projected residual
  Vector residual;
};

struct Iteration {
  double energy, residual, step; // norm of the accepted step into this point
};

struct Result {
  double reference, mp2, energy, correlation, triples; // mp2 and triples are corrections
  Vector amplitudes;
  std::vector<Iteration> history;
};

struct LeftState {
  Vector lambda;
  double residual, overlap;
  Matrix density; // symmetric one-body response density in the full spatial MO basis
};

namespace detail {
using multireference::detail::bit;
using multireference::detail::toggle;

inline double norm(const Vector& v) {
  double result = 0;
  for (double x : v) result = std::hypot(result,x);
  if (!std::isfinite(result)) throw std::range_error("CCSD: nonfinite vector norm");
  return result;
}

inline int excite(Determinant source, Determinant holes, Determinant particles) {
  int sign = 1;
  // Annihilate occupied indices in ascending order, then create the
  // virtuals in descending order. The reference phase is removed later.
  while (holes) {
    sign *= toggle(source,std::countr_zero(holes));
    holes &= holes-1;
  }
  while (particles) {
    auto p = std::bit_width(particles)-1;
    sign *= toggle(source,p);
    particles ^= bit(p);
  }
  return sign;
}
} // namespace detail

class CCSD {
 public:
  explicit CCSD(const electronic::OrbitalBasis& mo, std::size_t frozen = 0,
                std::size_t max_determinants = 512)
      : n_(mo.size()), frozen_(frozen) {
    const auto occ = mo.electrons()/2;
    if (n_ > 32 || !occ || mo.electrons()%2 || frozen > occ)
      throw std::invalid_argument("CCSD: need a closed shell and at most 32 spatial orbitals");
    const auto eps = mo.canonical_energies();
    if (occ < n_ && frozen < occ && !(eps[occ]-eps[occ-1] > 1e-9))
      throw std::domain_error("CCSD: unresolved occupied-virtual gap");
    const auto count = multireference::detail::binomial(n_-frozen,occ-frozen);
    const auto size = count*count;
    if (size > max_determinants || size > std::vector<double>().max_size()/size)
      throw std::length_error("CCSD: determinant sector exceeds dense budget");
    const auto strings = multireference::detail::strings(n_-frozen,occ-frozen);
    const auto core = detail::bit(frozen)-1;
    for (auto beta : strings) for (auto alpha : strings) {
      const auto d = (core|(alpha<<frozen)) | ((core|(beta<<frozen))<<n_);
      index_.emplace(d,basis_.size());
      basis_.push_back(d);
    }
    // The enumeration starts at the canonical closed-shell determinant.
    nilpotency_ = 2*std::min(occ-frozen,n_-occ);
    for (std::size_t j=1; j<size; ++j) {
      const auto holes = basis_[0]&~basis_[j], particles = basis_[j]&~basis_[0];
      const auto rank = std::size_t(std::popcount(holes));
      if (rank > 3) continue;
      double gap = 0;
      for (std::size_t p=0; p<2*n_; ++p) {
        if (holes&detail::bit(p)) gap -= eps[p%n_];
        if (particles&detail::bit(p)) gap += eps[p%n_];
      }
      if (!(gap > 1e-9 && std::isfinite(gap))) throw std::domain_error("CCSD: singular denominator");
      Excitation e{holes,particles,rank,j,gap};
      if (rank == 3) {
        triples_.push_back(e);
        continue;
      }
      excitations_.push_back(e);
      auto& actions = actions_.emplace_back();
      const int phase = detail::excite(basis_[0],holes,particles);
      for (std::size_t i=0; i<size; ++i) {
        const auto d = basis_[i];
        if ((d&holes) != holes || (d&particles)) continue;
        const auto dest = index_.at(d^holes^particles);
        actions.push_back({i,dest,phase*detail::excite(d,holes,particles)});
      }
    }
    build_hamiltonian(mo);
  }

  CCSD(const electronic::Integrals& mol, const electronic::HartreeFock& hf,
       std::size_t frozen = 0, std::size_t max_determinants = 512)
      : CCSD(electronic::OrbitalBasis(mol,hf.coefficients),frozen,max_determinants) {
    if (hf.occupied != mol.electrons/2) throw std::invalid_argument("CCSD: inconsistent occupations");
  }

  double reference_energy() const { return reference_; }
  std::size_t frozen() const { return frozen_; }
  const auto& determinants() const { return basis_; }
  const auto& excitations() const { return excitations_; }
  const auto& triple_excitations() const { return triples_; }
  const Matrix& shifted_hamiltonian() const { return h_; } // H - E_ref I

  Vector mp2_guess() const {
    Vector t(excitations_.size());
    for (std::size_t i=0; i<t.size(); ++i) {
      const auto& e = excitations_[i];
      if (e.rank == 2) t[i] = -h_(e.target,0)/e.gap;
    }
    return t;
  }

  // CI expansion with intermediate normalization, ordered as determinants().
  Vector wavefunction(const Vector& t) const {
    validate(t);
    return exponential(unit(0),t,1.);
  }

  Evaluation evaluate(const Vector& t) const {
    validate(t);
    const auto bar = similarity_column(t,0);
    Vector r;
    for (const auto& e : excitations_) r.push_back(bar[e.target]);
    const double energy = reference_+bar[0];
    if (!std::isfinite(energy)) throw std::range_error("CCSD: nonfinite energy");
    return {energy,bar[0],detail::norm(r),std::move(r)};
  }

  Matrix jacobian(const Vector& t) const {
    validate(t);
    return derivatives(t,nullptr);
  }

  Result solve(Options opt = {}, Vector start = {}) const {
    if (!opt.max_iterations || !(opt.residual_tolerance > 0 && std::isfinite(opt.residual_tolerance) &&
                                 opt.maximum_step > 0 && std::isfinite(opt.maximum_step)))
      throw std::invalid_argument("CCSD: invalid convergence controls");
    auto guess = mp2_guess();
    double mp2 = 0;
    for (std::size_t i=0; i<guess.size(); ++i) mp2 += h_(0,excitations_[i].target)*guess[i];
    auto t = start.empty() ? std::move(guess) : std::move(start);
    auto current = evaluate(t);
    std::vector<Iteration> history{{current.energy,current.norm,0}};
    while (current.norm > opt.residual_tolerance) {
      if (history.size() > opt.max_iterations) throw std::runtime_error("CCSD: iteration budget exhausted");
      Vector rhs = current.residual;
      for (auto& x : rhs) x = -x;
      const auto direction = calx::linalg::solve(jacobian(t),std::move(rhs));
      const auto length = detail::norm(direction);
      if (!length) throw std::runtime_error("CCSD: zero step with nonzero residual");
      double scale = std::min(1.,opt.maximum_step/length);
      bool accepted = false;
      for (int k=0; k<20; ++k,scale*=.5) {
        Vector trial = t;
        for (std::size_t j=0; j<t.size(); ++j) trial[j] += scale*direction[j];
        auto next = evaluate(trial);
        if (next.norm <= opt.residual_tolerance || next.norm < (1-1e-4*scale)*current.norm) {
          current = std::move(next);
          t = std::move(trial);
          history.push_back({current.energy,current.norm,scale*length});
          accepted = true;
          break;
        }
      }
      if (!accepted) throw std::runtime_error("CCSD: Newton residual did not decrease");
    }
    return {reference_,mp2,current.energy,current.correlation,triples_correction(t),
            std::move(t),std::move(history)};
  }

  // Neutral spin-projection-preserving roots. Retain negative and complex
  // values to expose unstable or non-Hermitian solutions.
  std::vector<std::complex<double>> eom(const Vector& t, double tolerance = 1e-8) const {
    check_stationary(t,tolerance);
    auto roots = calx::linalg::eigenvalues(jacobian(t));
    for (auto z : roots) if (!std::isfinite(z.real()) || !std::isfinite(z.imag()))
      throw std::runtime_error("EOM-CCSD: unresolved spectrum");
    std::sort(roots.begin(),roots.end(),[](auto a, auto b) {
      return a.real() != b.real() ? a.real() < b.real() : a.imag() < b.imag();
    });
    return roots;
  }

  // Lambda equations and the unrelaxed derivative with respect to a
  // symmetric one-electron operator at fixed reference orbitals.
  LeftState left(const Vector& t, double tolerance = 1e-8) const {
    check_stationary(t,tolerance);
    Vector gradient(t.size());
    const auto j = derivatives(t,&gradient);
    Vector rhs = gradient;
    for (auto& x : rhs) x = -x;
    const auto lambda = calx::linalg::solve(electronic::detail::transpose(j),rhs);
    for (std::size_t i=0; i<t.size(); ++i)
      for (std::size_t k=0; k<t.size(); ++k) gradient[i] += j(k,i)*lambda[k];
    const double residual = detail::norm(gradient);
    Vector left = unit(0);
    for (std::size_t i=0; i<t.size(); ++i) left[excitations_[i].target] = lambda[i];
    left = exponential(std::move(left),t,-1.,true);
    const auto right = wavefunction(t);
    Matrix density(n_);
    double overlap = 0;
    for (std::size_t i=0; i<basis_.size(); ++i) {
      overlap += left[i]*right[i];
      for (std::size_t q=0; q<2*n_; ++q) if (basis_[i]&detail::bit(q)) {
        auto d = basis_[i];
        const int sign = detail::toggle(d,q);
        for (std::size_t p=(q/n_)*n_; p<(q/n_+1)*n_; ++p) if (!(d&detail::bit(p))) {
          auto a = d;
          const int phase = sign*detail::toggle(a,p);
          auto it = index_.find(a);
          if (it != index_.end()) density(p%n_,q%n_) += phase*left[it->second]*right[i];
        }
      }
    }
    if (!(std::abs(overlap-1.) < 1e-9 && residual < 1e-8))
      throw std::runtime_error("CCSD: unreliable adjoint solution");
    electronic::detail::largest(density);
    return {lambda,residual,overlap,.5*(density+electronic::detail::transpose(density))};
  }

 private:
  struct Action { std::size_t from, to; int phase; };
  std::size_t n_, frozen_, nilpotency_;
  double reference_;
  std::vector<Determinant> basis_;
  std::map<Determinant,std::size_t> index_;
  std::vector<Excitation> excitations_, triples_;
  std::vector<std::vector<Action>> actions_;
  Matrix h_;

  // Explicit second quantization on the fixed-spin, frozen-core sector.
  // This provides a direct reference independent of Slater-Condon casework.
  void build_hamiltonian(const electronic::OrbitalBasis& mo) {
    h_ = Matrix(basis_.size());
    for (std::size_t i=0; i<basis_.size(); ++i) {
      h_(i,i) = mo.nuclear_repulsion();
      for (std::size_t q=0; q<2*n_; ++q) if (basis_[i]&detail::bit(q)) {
        auto d = basis_[i];
        const int sq = detail::toggle(d,q);
        for (std::size_t p=(q/n_)*n_; p<(q/n_+1)*n_; ++p) if (!(d&detail::bit(p))) {
          auto a = d;
          const int phase = sq*detail::toggle(a,p);
          auto it = index_.find(a);
          if (it != index_.end()) h_(it->second,i) += phase*mo.core()(p%n_,q%n_);
        }
        for (std::size_t s=0; s<2*n_; ++s) if (d&detail::bit(s)) {
          auto a = d;
          const int ss = sq*detail::toggle(a,s);
          for (std::size_t r=(s/n_)*n_; r<(s/n_+1)*n_; ++r) if (!(a&detail::bit(r))) {
            auto b = a;
            const int sr = ss*detail::toggle(b,r);
            for (std::size_t p=(q/n_)*n_; p<(q/n_+1)*n_; ++p) if (!(b&detail::bit(p))) {
              auto c = b;
              const int phase = sr*detail::toggle(c,p);
              auto it = index_.find(c);
              if (it != index_.end()) h_(it->second,i) += .5*phase*mo.eri(p%n_,q%n_,r%n_,s%n_);
            }
          }
        }
      }
    }
    h_ = .5*(h_+electronic::detail::transpose(h_));
    reference_ = h_(0,0);
    for (std::size_t i=0; i<h_.n; ++i) h_(i,i) -= reference_;
    electronic::detail::largest(h_);
  }

  void validate(const Vector& t) const {
    if (t.size() != excitations_.size()) throw std::invalid_argument("CCSD: wrong amplitude count");
    detail::norm(t);
  }

  void check_stationary(const Vector& t, double tol) const {
    if (!(tol > 0 && std::isfinite(tol) && evaluate(t).norm <= tol))
      throw std::domain_error("CCSD: amplitudes are not stationary to the requested tolerance");
  }

  Vector unit(std::size_t i) const {
    Vector out(basis_.size());
    out[i] = 1;
    return out;
  }

  Vector multiply_h(const Vector& x) const {
    Vector y(h_.n);
    for (std::size_t i=0; i<h_.n; ++i) if (x[i] != 0)
      for (std::size_t j=0; j<h_.n; ++j) y[j] += h_(i,j)*x[i];
    return y;
  }

  Vector exponential(Vector x, const Vector& t, double sign, bool transpose = false) const {
    Vector total = x, term(x.size());
    for (std::size_t k=1; k<=nilpotency_; ++k) {
      std::fill(term.begin(),term.end(),0.);
      for (std::size_t mu=0; mu<t.size(); ++mu) if (t[mu] != 0) {
        const auto scale = sign*t[mu]/k;
        for (const auto& a : actions_[mu]) {
          if (transpose) term[a.from] += a.phase*scale*x[a.to];
          else term[a.to] += a.phase*scale*x[a.from];
        }
      }
      for (std::size_t i=0; i<x.size(); ++i) total[i] += term[i];
      x.swap(term);
    }
    return total;
  }

  Vector similarity_column(const Vector& t, std::size_t col) const {
    return exponential(multiply_h(exponential(unit(col),t,1.)),t,-1.);
  }

  // Pure excitation operators commute. The exact column derivative of
  // Hbar|0> is [Hbar,tau_mu]|0>, even away from convergence.
  Matrix derivatives(const Vector& t, Vector* energy_gradient) const {
    Matrix j(t.size());
    const auto ref = similarity_column(t,0);
    for (std::size_t k=0; k<t.size(); ++k) {
      auto col = similarity_column(t,excitations_[k].target);
      for (const auto& a : actions_[k]) col[a.to] -= a.phase*ref[a.from];
      if (energy_gradient) (*energy_gradient)[k] = col[0];
      for (std::size_t i=0; i<t.size(); ++i) j(i,k) = col[excitations_[i].target];
    }
    electronic::detail::largest(j);
    return j;
  }

  double triples_correction(const Vector& t) const {
    if (triples_.empty()) return 0;
    Vector all(h_.n), doubles(h_.n);
    for (std::size_t i=0; i<t.size(); ++i) {
      const auto& e = excitations_[i];
      all[e.target] = t[i];
      if (e.rank == 2) doubles[e.target] = t[i];
    }
    // Connected triples <3|[H,T2]|0>, left moment <3|H(T1+T2)|0>.
    // Unique spin determinants already account for the (3!)^2 permutations.
    auto connected = multiply_h(doubles);
    const auto total = multiply_h(all);
    for (std::size_t i=0; i<t.size(); ++i) if (excitations_[i].rank == 2)
      for (const auto& a : actions_[i]) connected[a.to] -= a.phase*t[i]*h_(a.from,0);
    double delta = 0;
    for (const auto& e : triples_) delta -= connected[e.target]*total[e.target]/e.gap;
    if (!std::isfinite(delta)) throw std::range_error("CCSD(T): unresolved triples correction");
    return delta;
  }
};

} // namespace molecular_science::coupled_cluster
