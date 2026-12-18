// Real collinear unrestricted Hartree-Fock and canonical UMP2. Atomic units.
// The integer spin input is N_alpha - N_beta = 2 M_s, and can be negative.
#pragma once

#include <molecular_science/electronic/hartree_fock.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <utility>
#include <vector>

namespace molecular_science::open_shell {

using electronic::Integrals;
using electronic::Matrix;
using electronic::Point;

struct Options {
  electronic::ScfOptions scf{150,1e-12,1e-10};
  double mixing_angle = 0; // radians, opposite HOMO-LUMO rotations of an RHF start at M_s = 0
  double damping = 0.2;    // fraction of old density in the first iterations
  std::size_t damped_iterations = 4;
  std::size_t frozen = 0;  // lowest occupied orbitals per spin for Surface UMP2
  double step_nm = 5e-5;   // Surface UMP2 finite-difference displacement
};

struct SpinDensity {
  Matrix alpha, beta;  // one electron per occupied spin orbital
};

struct SpinChannel {
  std::size_t occupied;
  std::vector<double> orbital_energies;
  Matrix coefficients, density, fock;
};

struct Unrestricted {
  double energy;  // including nuclear repulsion
  SpinChannel alpha, beta;
  double spin_squared, spin_contamination;
  std::vector<double> charges, spin_populations; // Mulliken net charge and alpha minus beta
  Point dipole;
  std::size_t iterations;
  double energy_change, density_change, residual; // physical SCF fixed point and commutator
};

namespace detail {
namespace ed = electronic::detail;

inline std::pair<std::size_t,std::size_t> occupations(std::size_t total, std::size_t n, int spin) {
  const auto unpaired = static_cast<std::size_t>(std::abs(static_cast<long long>(spin)));
  if (!total || unpaired > total || (total-unpaired)%2 || (total-unpaired)/2+unpaired > n)
    throw std::invalid_argument("UHF: spin, charge and basis size are incompatible");
  const auto minor = (total-unpaired)/2, major = total-minor;
  return spin >= 0 ? std::pair{major,minor} : std::pair{minor,major};
}

inline SpinDensity focks(const Integrals& mol, const Matrix& core, const SpinDensity& d) {
  SpinDensity f{core,core};
  for (std::size_t i = 0; i < core.n; ++i) for (std::size_t j = 0; j <= i; ++j) {
    double coulomb = 0, ka = 0, kb = 0;
    for (std::size_t k = 0; k < core.n; ++k) for (std::size_t l = 0; l < core.n; ++l) {
      const auto exchange = mol.eri(i,k,j,l);
      coulomb += (d.alpha(k,l)+d.beta(k,l))*mol.eri(i,j,k,l);
      ka += d.alpha(k,l)*exchange;
      kb += d.beta(k,l)*exchange;
    }
    f.alpha(i,j) = f.alpha(j,i) = core(i,j)+coulomb-ka;
    f.beta(i,j) = f.beta(j,i) = core(i,j)+coulomb-kb;
  }
  return f;
}

inline double total_energy(const Integrals& mol, const Matrix& core, const SpinDensity& d, const SpinDensity& f) {
  return mol.nuclear_repulsion + 0.5*(ed::inner(d.alpha,core+f.alpha)+ed::inner(d.beta,core+f.beta));
}

// Use one set of DIIS coefficients for both channels by putting them in
// separate diagonal blocks. The only 2n matrix operations are linear combinations.
inline Matrix block(const SpinDensity& pair) {
  const auto n = pair.alpha.n;
  Matrix out(2*n);
  for (std::size_t i = 0; i < n; ++i) for (std::size_t j = 0; j < n; ++j) {
    out(i,j) = pair.alpha(i,j);
    out(i+n,j+n) = pair.beta(i,j);
  }
  return out;
}
inline SpinDensity unblock(const Matrix& a) {
  const auto n = a.n/2;
  SpinDensity out{Matrix(n), Matrix(n)};
  for (std::size_t i = 0; i < n; ++i) for (std::size_t j = 0; j < n; ++j) {
    out.alpha(i,j) = a(i,j);
    out.beta(i,j) = a(i+n,j+n);
  }
  return out;
}

inline SpinDensity rotated(const electronic::HartreeFock& ref, double angle) {
  const auto n = ref.coefficients.n, o = ref.occupied;
  if (o == 0 || o >= n) throw std::invalid_argument("UHF: frontier rotation needs both occupied and empty orbitals");
  auto ref_density = 0.5*ref.density;
  SpinDensity d{ref_density,ref_density};
  const double c = std::cos(angle), s = std::sin(angle);
  for (std::size_t i = 0; i < n; ++i) for (std::size_t j = 0; j < n; ++j) {
    const double hi = ref.coefficients(i,o-1), hj = ref.coefficients(j,o-1);
    const double li = ref.coefficients(i,o), lj = ref.coefficients(j,o);
    d.alpha(i,j) += (c*hi+s*li)*(c*hj+s*lj)-hi*hj;
    d.beta(i,j) += (c*hi-s*li)*(c*hj-s*lj)-hi*hj;
  }
  return d;
}

inline void populations(const Integrals& mol, Unrestricted& result) {
  const auto& a = result.alpha;
  const auto& b = result.beta;
  const auto overlap = ed::transpose(a.coefficients)*mol.overlap*b.coefficients;
  double common = 0;
  for (std::size_t i = 0; i < a.occupied; ++i) for (std::size_t j = 0; j < b.occupied; ++j)
    common += overlap(i,j)*overlap(i,j);
  const double spin = 0.5*std::abs(static_cast<double>(a.occupied)-static_cast<double>(b.occupied));
  result.spin_contamination = std::min(a.occupied,b.occupied)-common;
  result.spin_squared = spin*(spin+1)+result.spin_contamination;
  const auto total = a.density+b.density;
  result.spin_populations.resize(mol.atoms.size());
  for (const auto& atom : mol.atoms) {
    result.charges.push_back(atom.z);
    for (int k = 0; k < 3; ++k) result.dipole[k] += atom.z*atom.position[k];
  }
  for (std::size_t i = 0; i < total.n; ++i) for (std::size_t j = 0; j < total.n; ++j) {
    result.charges[mol.basis[i].atom] -= total(i,j)*mol.overlap(i,j);
    result.spin_populations[mol.basis[i].atom] += (a.density(i,j)-b.density(i,j))*mol.overlap(i,j);
  }
  for (int k = 0; k < 3; ++k) result.dipole[k] -= ed::inner(total,mol.position[k]);
}

} // namespace detail

// Initial densities, when supplied, take precedence over the guess generator.
// This permits geometry continuation while keeping the electron counts fixed.
inline Unrestricted uhf(const Integrals& mol, int spin, Options options = {}, SpinDensity initial = {}) {
  namespace ed = electronic::detail;
  const auto n = mol.basis.size();
  const auto [na,nb] = detail::occupations(mol.electrons,n,spin);
  const auto& cfg = options.scf;
  if (!(cfg.maximum_iterations && cfg.energy_tolerance > 0 && cfg.density_tolerance > 0 &&
        std::isfinite(cfg.energy_tolerance) && std::isfinite(cfg.density_tolerance) &&
        cfg.overlap_threshold >= 0 && cfg.overlap_threshold < 1 && options.damping >= 0 && options.damping < 1 &&
        std::isfinite(options.mixing_angle)) || (options.mixing_angle != 0 && spin != 0))
    throw std::invalid_argument("UHF: invalid convergence options or rotation outside M_s=0");
  const auto x = ed::orthogonalizer(mol.overlap,cfg.overlap_threshold), xt = ed::transpose(x);
  const auto core = mol.kinetic+mol.attraction;
  auto orbitals = [&](const Matrix& f, std::size_t occupied) {
    auto [eps,c] = calx::linalg::symmetric_eigen(xt*f*x);
    c = x*c;
    auto d = 0.5*ed::density_matrix(c,occupied);
    return SpinChannel{occupied,std::move(eps),std::move(c),std::move(d),f};
  };
  if (initial.alpha.n || initial.beta.n) {
    for (const auto* p : {&initial.alpha,&initial.beta})
      if (p->n != n || p->a.size() != n*n || ed::largest(*p-ed::transpose(*p)) > 1e-9)
        throw std::invalid_argument("UHF: starting densities must match the basis and be symmetric");
  } else if (options.mixing_angle != 0) {
    initial = detail::rotated(electronic::rhf(mol,cfg),options.mixing_angle);
  } else {
    const auto atoms = ed::atomic_guess(mol);
    Matrix guess = core;
    if (atoms.n) guess = ed::fock_matrix(mol,core,atoms);
    initial = {orbitals(guess,na).density,orbitals(guess,nb).density};
  }
  const auto error = [&](const Matrix& f, const Matrix& d) {
    const auto fds = f*d*mol.overlap;
    return xt*(fds-ed::transpose(fds))*x;
  };
  auto d = std::move(initial);
  ed::Diis diis;
  double previous = std::numeric_limits<double>::infinity();
  for (std::size_t iteration = 0; iteration < cfg.maximum_iterations; ++iteration) {
    const auto f = detail::focks(mol,core,d);
    const double energy = detail::total_energy(mol,core,d,f), delta = std::abs(energy-previous);
    if (!std::isfinite(energy)) throw std::domain_error("UHF: nonfinite energy");
    auto a = orbitals(f.alpha,na), b = orbitals(f.beta,nb);
    const auto change = std::max(ed::largest(a.density-d.alpha),ed::largest(b.density-d.beta));
    if (delta <= cfg.energy_tolerance && change <= cfg.density_tolerance) {
      const SpinDensity next{a.density,b.density};
      auto final_fock = detail::focks(mol,core,next);
      const double total = detail::total_energy(mol,core,next,final_fock);
      const double residual = std::max(ed::largest(error(final_fock.alpha,next.alpha)),
                                       ed::largest(error(final_fock.beta,next.beta)));
      a.fock = std::move(final_fock.alpha);
      b.fock = std::move(final_fock.beta);
      Unrestricted result{total,std::move(a),std::move(b),0,0,{},{},{},iteration+1,delta,change,residual};
      detail::populations(mol,result);
      return result;
    }
    previous = energy;
    if (iteration < options.damped_iterations && options.damping > 0) {
      const double w = options.damping;
      d = {w*d.alpha+(1-w)*a.density, w*d.beta+(1-w)*b.density};
    } else if (cfg.diis_history >= 2 && change > cfg.density_tolerance) {
      const auto err = detail::block({error(f.alpha,d.alpha),error(f.beta,d.beta)});
      const auto mixed = detail::unblock(diis.extrapolate(detail::block(f),err,cfg.diis_history));
      d = {orbitals(mixed.alpha,na).density,orbitals(mixed.beta,nb).density};
    } else {
      d = {std::move(a.density),std::move(b.density)};
    }
  }
  throw std::runtime_error("UHF: SCF iteration budget exhausted");
}

inline double spin_density(const Integrals& mol, const Unrestricted& hf, Point at) {
  const auto chi = electronic::atomic_orbitals(mol,at);
  const auto& a = hf.alpha.density;
  const auto& b = hf.beta.density;
  if (chi.size() != a.n || a.n != b.n) throw std::invalid_argument("spin density: incompatible orbitals");
  double value = 0;
  for (std::size_t i = 0; i < a.n; ++i)
    for (std::size_t j = 0; j < a.n; ++j) value += chi[i]*(a(i,j)-b(i,j))*chi[j];
  return value;
}

// Opposite spin rotations +theta and -theta of one occupied and one empty
// RHF orbital give a quadratic in sin^2(theta). Only this single direction
// is probed. A negative curvature certifies an instability of the RHF state.
struct FrontierRotation {
  double reference, linear, quadratic;
  double curvature() const { return 2*linear; }
  double at(double angle) const {
    const double s = std::sin(angle);
    return reference + s*s*(linear+s*s*quadratic);
  }
  double minimum_angle() const {
    const double t = quadratic > 0 ? std::clamp(-0.5*linear/quadratic,0.,1.) : (linear+quadratic < 0 ? 1. : 0.);
    return std::asin(std::sqrt(t));
  }
};

inline FrontierRotation frontier_rotation(const Integrals& mol, const electronic::HartreeFock& ref) {
  if (ref.coefficients.n != mol.basis.size() || ref.occupied*2 != mol.electrons)
    throw std::invalid_argument("frontier_rotation: incompatible RHF reference");
  const auto core = mol.kinetic+mol.attraction;
  const auto energy = [&](double angle) {
    const auto d = detail::rotated(ref,angle);
    return detail::total_energy(mol,core,d,detail::focks(mol,core,d));
  };
  const double half = energy(std::numbers::pi/4)-ref.energy, full = energy(std::numbers::pi/2)-ref.energy;
  return {ref.energy,4*half-full,2*full-4*half};
}

struct CorrelationEnergy {
  double alpha_alpha, beta_beta, alpha_beta;
  double same_spin() const { return alpha_alpha+beta_beta; }
  double total() const { return same_spin()+alpha_beta; }
};

namespace detail {

inline void validate(const Integrals& mol, const Unrestricted& hf) {
  const auto n = mol.basis.size();
  if (hf.alpha.occupied+hf.beta.occupied != mol.electrons) throw std::invalid_argument("UHF: electron count mismatch");
  for (const auto* channel : {&hf.alpha,&hf.beta})
    if (channel->occupied > n || channel->orbital_energies.size() != n ||
        channel->coefficients.n != n || channel->density.n != n)
      throw std::invalid_argument("UHF: incompatible basis");
}

// (ia|jb) for an alpha occupied/virtual transition on the first electron and
// a beta transition on the second. Four successive contractions, O(n^5) time.
// A single occupied index at a time keeps the workspace at O(n^3).
inline double opposite_spin(const Integrals& mol, const SpinChannel& a, const SpinChannel& b, std::size_t frozen) {
  const auto n = mol.basis.size();
  if (a.occupied == n || b.occupied == n || a.occupied == frozen || b.occupied == frozen) return 0;
  double energy = 0;
  const auto bt = ed::transpose(b.coefficients);
  for (std::size_t i = frozen; i < a.occupied; ++i) {
    std::vector<Matrix> partial(n,Matrix(n));
    for (std::size_t p = 0; p < n; ++p) for (std::size_t q = 0; q < n; ++q)
      for (std::size_t r = 0; r < n; ++r) for (std::size_t s = 0; s < n; ++s)
        partial[q](r,s) += a.coefficients(p,i)*mol.eri(p,q,r,s);
    for (std::size_t u = a.occupied; u < n; ++u) {
      Matrix pair(n);
      for (std::size_t q = 0; q < n; ++q)
        for (std::size_t k = 0; k < n*n; ++k) pair.a[k] += a.coefficients(q,u)*partial[q].a[k];
      const auto integrals = bt*pair*b.coefficients;
      for (std::size_t j = frozen; j < b.occupied; ++j) for (std::size_t v = b.occupied; v < n; ++v) {
        const double denominator = a.orbital_energies[i]-a.orbital_energies[u]+b.orbital_energies[j]-b.orbital_energies[v];
        if (!(denominator < -1e-10)) throw std::domain_error("UMP2: unresolved opposite-spin denominator");
        energy += integrals(j,v)*integrals(j,v)/denominator;
      }
    }
  }
  return energy;
}

// For equal spin, sum unordered pairs i<j and a<b with antisymmetrized integrals.
inline double same_spin(const Integrals& mol, const SpinChannel& channel, std::size_t frozen) {
  const auto occ = channel.occupied, no = occ-frozen, nv = mol.basis.size()-occ;
  if (no < 2 || nv < 2) return 0;
  const auto v = ed::transform(mol,channel.coefficients,frozen,occ,occ);
  const auto& e = channel.orbital_energies;
  double energy = 0;
  for (std::size_t i = 0; i < no; ++i) for (std::size_t j = 0; j < i; ++j) {
    const auto index = (i*no+j)*nv*nv;
    for (std::size_t a = 0; a < nv; ++a) for (std::size_t b = 0; b < a; ++b) {
      const auto vbar = v[index+a*nv+b]-v[index+b*nv+a];
      const double denominator = e[i+frozen]+e[j+frozen]-e[occ+a]-e[occ+b];
      if (!(denominator < -1e-10)) throw std::domain_error("UMP2: unresolved same-spin denominator");
      energy += vbar*vbar/denominator;
    }
  }
  return energy;
}
} // namespace detail

inline CorrelationEnergy ump2_components(const Integrals& mol, const Unrestricted& hf, std::size_t frozen = 0) {
  detail::validate(mol,hf);
  if (frozen > std::min(hf.alpha.occupied,hf.beta.occupied))
    throw std::invalid_argument("UMP2: too many frozen orbitals");
  return {detail::same_spin(mol,hf.alpha,frozen),detail::same_spin(mol,hf.beta,frozen),
          detail::opposite_spin(mol,hf.alpha,hf.beta,frozen)};
}
inline double ump2(const Integrals& mol, const Unrestricted& hf, std::size_t frozen = 0) {
  return ump2_components(mol,hf,frozen).total();
}

} // namespace molecular_science::open_shell
