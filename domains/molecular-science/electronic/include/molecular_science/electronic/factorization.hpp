// Double factorization of real spatial Coulomb integrals. Atomic units.
// Pivoted Cholesky in AO pair space, then spectral truncation of each
// factor in an orthonormal orbital basis. See electronic/factorization.md.
#pragma once

#include <molecular_science/electronic/hartree_fock.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

namespace molecular_science::electronic::factorization {

struct Options {
  double cholesky_tolerance = 1e-10;       // absolute residual diagonal, hartree
  double eigenvalue_tolerance = 0;         // absolute factor eigenvalue, hartree^(1/2)
  std::size_t max_rank = std::numeric_limits<std::size_t>::max();
  double overlap_threshold = 1e-9;         // smallest/largest overlap eigenvalue
};

struct Leaf {
  // A symmetric factor B = sum_i weights[i] * u_i u_i^T.
  // Each u_i is an orthonormal-basis orbital, not an AO coefficient column.
  std::vector<double> weights;
  std::vector<std::vector<double>> orbitals;
};

struct Diagnostics {
  std::size_t cholesky_rank = 0, retained_factors = 0;
  std::size_t total_secondary_rank = 0, maximum_secondary_rank = 0;
  std::size_t packed_doubles = 0, leaf_doubles = 0;
  bool cholesky_converged = false;
  double residual_diagonal = 0;            // before spectral truncation
  double maximum_error = 0, frobenius_error = 0; // final AO tensor, all ordered indices
  double energy_bound = 0; // fixed-electron-number spectral perturbation bound, hartree
};

enum class NumberShift { none, median };

struct Resources {
  std::size_t spin_orbitals;
  double lambda_one, lambda_two, lambda;   // double-factorized normalization, hartree
  double number_shift, sector_offset;       // H' = H - shift*N, add back shift*N_e
  std::uint64_t queries;                   // qubitized walk query estimate
};

class DoubleFactorization {
 public:
  explicit DoubleFactorization(const Integrals& mol, Options opt = {})
      : model_{mol.atoms,mol.basis,mol.electrons,mol.nuclear_repulsion,mol.overlap,
               mol.kinetic,mol.attraction,mol.position,{}} {
    const auto n = mol.basis.size();
    const auto pairs = detail::triangular(n);
    if (!n || mol.packed.size() != detail::triangular(pairs) ||
        !(opt.cholesky_tolerance >= 0 && std::isfinite(opt.cholesky_tolerance) &&
          opt.eigenvalue_tolerance >= 0 && std::isfinite(opt.eigenvalue_tolerance) &&
          opt.overlap_threshold >= 0 && opt.overlap_threshold < 1))
      throw std::invalid_argument("factorization: invalid dimension, integral count or tolerance");
    if (mol.electrons > 2*n || !std::isfinite(mol.nuclear_repulsion))
      throw std::invalid_argument("factorization: invalid electron count or nuclear energy");
    for (const auto& b : mol.basis)
      if (b.atom >= mol.atoms.size()) throw std::invalid_argument("factorization: invalid AO center");
    for (const auto& atom : mol.atoms)
      if (atom.z <= 0 || !std::isfinite(detail::squared(atom.position)))
        throw std::invalid_argument("factorization: invalid nucleus");
    check_matrix(mol.overlap);
    check_matrix(mol.kinetic);
    check_matrix(mol.attraction);
    for (const auto& a : mol.position) check_matrix(a);
    for (double v : mol.packed)
      if (!std::isfinite(v)) throw std::invalid_argument("factorization: nonfinite Coulomb integral");

    auto [s,x] = calx::linalg::symmetric_eigen(mol.overlap);
    if (!(s.front() > opt.overlap_threshold*s.back() && s.front() > 0))
      throw std::domain_error("factorization: singular or poorly conditioned overlap");
    inverse_transpose_ = x;
    for (std::size_t j = 0; j < n; ++j) {
      const double root = std::sqrt(s[j]);
      for (std::size_t i = 0; i < n; ++i) {
        x(i,j) /= root;
        inverse_transpose_(i,j) *= root;
      }
    }
    x_ = std::move(x);
    const auto xt = detail::transpose(x_);
    const auto factors = cholesky(mol.packed,pairs,opt);
    for (const auto& col : factors) {
      Matrix l(n);
      for (std::size_t i = 0; i < n; ++i) for (std::size_t j = 0; j <= i; ++j)
        l(i,j) = l(j,i) = col[detail::pair_index(i,j)];
      const auto b = xt*l*x_;
      detail::largest(b);
      auto [weights,u] = calx::linalg::symmetric_eigen(b);
      Leaf leaf;
      for (std::size_t j = 0; j < n; ++j) {
        if (!std::isfinite(weights[j])) throw std::range_error("factorization: unresolved spectral factor");
        if (std::abs(weights[j]) <= opt.eigenvalue_tolerance) continue;
        leaf.weights.push_back(weights[j]);
        auto& orbital = leaf.orbitals.emplace_back(n);
        for (std::size_t i = 0; i < n; ++i) orbital[i] = u(i,j);
      }
      if (leaf.weights.empty()) continue;
      info_.total_secondary_rank += leaf.weights.size();
      info_.maximum_secondary_rank = std::max(info_.maximum_secondary_rank,leaf.weights.size());
      leaves_.push_back(std::move(leaf));
    }
    info_.retained_factors = leaves_.size();
    info_.packed_doubles = mol.packed.size();
    info_.leaf_doubles = (n+1)*info_.total_secondary_rank;
    measure(mol,s.front());
  }

  const Diagnostics& diagnostics() const { return info_; }
  const std::vector<Leaf>& leaves() const { return leaves_; }
  const Matrix& orthogonalizer() const { return x_; }  // X^T S X = I

  Matrix ao_factor(std::size_t r) const {
    const auto b = spectral_matrix(leaves_.at(r));
    auto l = inverse_transpose_*b*detail::transpose(inverse_transpose_);
    for (std::size_t i = 0; i < l.n; ++i) for (std::size_t j = 0; j < i; ++j)
      l(i,j) = l(j,i) = std::midpoint(l(i,j),l(j,i));
    return l;
  }

  // Explicit materialization is useful for small-system CI or comparisons.
  // The factorized SCF and MP2 routines never call it.
  Integrals reconstruct() const {
    auto mol = model_;
    mol.packed.resize(info_.packed_doubles);
    const auto cols = packed_columns();
    const auto pairs = detail::triangular(x_.n);
    for (std::size_t i = 0; i < pairs; ++i) for (std::size_t j = 0; j <= i; ++j)
      mol.packed[detail::pair_index(i,j)] = contract(cols,i,j);
    return mol;
  }

  Matrix fock(const Matrix& density) const {
    check_matrix(density);
    return build_fock(model_.kinetic+model_.attraction,density,ao_factors());
  }

  HartreeFock rhf(ScfOptions options = {}, Matrix initial = {}) const {
    if (initial.n || !initial.a.empty()) check_matrix(initial);
    const auto ls = ao_factors();
    return {detail::closed_shell(model_,options,std::move(initial),[&](const Matrix& core, const Matrix& d) {
      auto f = build_fock(core,d,ls);
      const double energy = model_.nuclear_repulsion+0.5*detail::inner(d,core+f);
      return detail::MeanField{std::move(f),energy};
    })};
  }

  // Canonical restricted MP2 correlation energy in the factorized model.
  // Only occupied-virtual blocks of MO factors are retained.
  double mp2(const HartreeFock& hf, std::size_t frozen = 0) const {
    const auto n = x_.n, occ = hf.occupied;
    const auto& c = hf.coefficients;
    const auto& eps = hf.orbital_energies;
    if (!occ || occ > n || 2*occ != model_.electrons || frozen > occ || eps.size() != n ||
        !std::is_sorted(eps.begin(),eps.end()) ||
        !std::all_of(eps.begin(),eps.end(),[](double v){return std::isfinite(v);}))
      throw std::invalid_argument("factorization: inconsistent MP2 reference or frozen count");
    check_matrix(c,false);
    const auto ct = detail::transpose(c);
    if (detail::largest(ct*model_.overlap*c-Matrix::identity(n)) > 1e-7)
      throw std::invalid_argument("factorization: nonorthonormal MP2 orbitals");
    auto check = ct*fock(detail::density_matrix(c,occ))*c;
    for (std::size_t i = 0; i < n; ++i) check(i,i) -= eps[i];
    if (detail::largest(check) > 1e-7)
      throw std::invalid_argument("factorization: MP2 requires canonical orbitals of the same model");
    if (occ == n || frozen == occ) return 0;
    if (!(eps[occ]-eps[occ-1] > 1e-10)) throw std::domain_error("factorization: unresolved MP2 gap");
    const auto no = occ-frozen, nv = n-occ;
    Columns blocks;
    for (std::size_t r = 0; r < leaves_.size(); ++r) {
      const auto l = ct*ao_factor(r)*c;
      auto& block = blocks.emplace_back(no*nv);
      for (std::size_t i = 0; i < no; ++i) for (std::size_t a = 0; a < nv; ++a)
        block[i*nv+a] = l(i+frozen,occ+a);
    }
    double e = 0;
    for (std::size_t i = 0; i < no; ++i) for (std::size_t j = 0; j < no; ++j)
      for (std::size_t a = 0; a < nv; ++a) for (std::size_t b = 0; b < nv; ++b) {
        const double direct = contract(blocks,i*nv+a,j*nv+b);
        const double exchange = contract(blocks,i*nv+b,j*nv+a);
        e += direct*(2*direct-exchange)/(eps[i+frozen]+eps[j+frozen]-eps[a+occ]-eps[b+occ]);
      }
    if (!std::isfinite(e)) throw std::range_error("factorization: nonfinite MP2 correction");
    return e;
  }

  // von Burg et al. double factorization, spatial-orbital convention.
  // Scalar offsets including nuclear repulsion are handled classically.
  Resources resources(double phase_error = 1e-3, NumberShift shift = NumberShift::none) const {
    if (shift != NumberShift::none && shift != NumberShift::median)
      throw std::invalid_argument("factorization: unrecognized number shift");
    if (!(phase_error > 0 && std::isfinite(phase_error)))
      throw std::invalid_argument("factorization: expected positive finite phase-estimation target");
    auto t = detail::transpose(x_)*(model_.kinetic+model_.attraction)*x_;
    double two = 0;
    for (const auto& leaf : leaves_) {
      double trace = 0, norm = 0;
      for (auto w : leaf.weights) { trace += w; norm += std::abs(w); }
      const auto b = spectral_matrix(leaf);
      t = t+trace*b-0.5*(b*b);
      two += 0.25*norm*norm;
    }
    detail::largest(t);
    const auto spectrum = calx::linalg::symmetric_eigen(t).values;
    const auto n = spectrum.size();
    // H -> H - mu*N shifts each eigenvalue of T equally. Any median
    // minimizes sum_i |t_i - mu| in this scalar family of number shifts.
    const double mu = shift == NumberShift::none ? 0 :
        std::midpoint(spectrum[(n-1)/2],spectrum[n/2]);
    double one = 0;
    for (auto w : spectrum) one += std::abs(w-mu);
    const long double queries = std::ceil(std::numbers::pi_v<long double>*(one+two)/(2.L*phase_error));
    if (!(queries >= 0 && queries < std::ldexp(1.L,64)))
      throw std::overflow_error("factorization: phase-estimation query count exceeds uint64");
    const auto offset = mu*model_.electrons;
    if (!std::isfinite(offset)) throw std::overflow_error("factorization: nonfinite sector offset");
    return {2*x_.n,one,two,one+two,mu,offset,static_cast<std::uint64_t>(queries)};
  }

 private:
  using Columns = std::vector<std::vector<double>>;
  Integrals model_; // one-body data and metadata only, no four-index ERIs
  Matrix x_, inverse_transpose_;
  std::vector<Leaf> leaves_;
  Diagnostics info_;

  void check_matrix(const Matrix& m, bool symmetric = true) const {
    const auto n = model_.basis.size();
    if (m.n != n || m.a.size() != n*n) throw std::invalid_argument("factorization: matrix shape mismatch");
    const double scale = detail::largest(m);
    if (symmetric && detail::largest(m-detail::transpose(m)) > 1e-11*(1+scale))
      throw std::invalid_argument("factorization: expected symmetric matrix");
  }

  static double contract(const Columns& cols, std::size_t i, std::size_t j) {
    double value = 0;
    for (const auto& v : cols) value += v[i]*v[j];
    return value;
  }

  Columns cholesky(const std::vector<double>& packed, std::size_t n, const Options& opt) {
    Columns out;
    std::vector<double> diag(n);
    for (std::size_t i = 0; i < n; ++i) diag[i] = packed[detail::pair_index(i,i)];
    const double scale = *std::max_element(diag.begin(),diag.end());
    const double slack = 128*std::numeric_limits<double>::epsilon()*n*std::abs(scale);
    for (double d : diag) if (d < -slack) throw std::domain_error("factorization: negative pair self-energy");
    while (out.size() < std::min(n,opt.max_rank)) {
      const auto pivot = std::max_element(diag.begin(),diag.end());
      if (*pivot <= opt.cholesky_tolerance || *pivot <= slack) break;
      const auto p = static_cast<std::size_t>(pivot-diag.begin());
      const double root = std::sqrt(*pivot);
      std::vector<double> col(n);
      for (std::size_t j = 0; j < n; ++j) {
        col[j] = (packed[detail::pair_index(p,j)]-contract(out,p,j))/root;
        diag[j] -= col[j]*col[j];
        if (!(diag[j] >= -slack)) throw std::domain_error("factorization: indefinite Coulomb pair matrix");
        diag[j] = std::max(0.,diag[j]);
      }
      diag[p] = 0;
      out.push_back(std::move(col));
    }
    // A dropped residual of a PSD matrix still satisfies Cauchy-Schwarz.
    // Test the omitted off-diagonal entries even if a rank cap is active.
    for (std::size_t i = 0; i < n; ++i) for (std::size_t j = 0; j < i; ++j) {
      const auto remainder = packed[detail::pair_index(i,j)]-contract(out,i,j);
      if (!(std::abs(remainder) <= std::sqrt(diag[i]+slack)*std::sqrt(diag[j]+slack)+slack))
        throw std::domain_error("factorization: inconsistent Coulomb pair residual");
    }
    info_.residual_diagonal = std::max(0.,*std::max_element(diag.begin(),diag.end()));
    info_.cholesky_rank = out.size();
    info_.cholesky_converged = info_.residual_diagonal <= opt.cholesky_tolerance;
    return out;
  }

  Matrix spectral_matrix(const Leaf& leaf) const {
    Matrix b(x_.n);
    for (std::size_t a = 0; a < leaf.weights.size(); ++a) {
      const auto& u = leaf.orbitals[a];
      for (std::size_t i = 0; i < b.n; ++i) for (std::size_t j = 0; j < b.n; ++j)
        b(i,j) += leaf.weights[a]*u[i]*u[j];
    }
    return b;
  }

  std::vector<Matrix> ao_factors() const {
    std::vector<Matrix> ls;
    ls.reserve(leaves_.size());
    for (std::size_t r = 0; r < leaves_.size(); ++r) ls.push_back(ao_factor(r));
    return ls;
  }

  Columns packed_columns() const {
    Columns cols;
    for (std::size_t r = 0; r < leaves_.size(); ++r) {
      const auto l = ao_factor(r);
      auto& col = cols.emplace_back();
      for (std::size_t i = 0; i < x_.n; ++i) for (std::size_t j = 0; j <= i; ++j) col.push_back(l(i,j));
    }
    return cols;
  }

  static Matrix build_fock(Matrix core, const Matrix& d, const std::vector<Matrix>& factors) {
    for (const auto& l : factors) core = core+detail::inner(l,d)*l-0.5*(l*d*l);
    detail::largest(core);
    return core;
  }

  void measure(const Integrals& mol, double overlap_minimum) {
    const auto cols = packed_columns();
    std::vector<int> multiplicity;
    for (std::size_t i = 0; i < x_.n; ++i) for (std::size_t j = 0; j <= i; ++j)
      multiplicity.push_back(i == j ? 1 : 2);
    for (std::size_t i = 0; i < multiplicity.size(); ++i) for (std::size_t j = 0; j <= i; ++j) {
      const auto error = mol.packed[detail::pair_index(i,j)]-contract(cols,i,j);
      const int count = multiplicity[i]*multiplicity[j]*(i == j ? 1 : 2);
      info_.maximum_error = std::max(info_.maximum_error,std::abs(error));
      info_.frobenius_error = std::hypot(info_.frobenius_error,std::sqrt(double(count))*error);
    }
    const double electrons = static_cast<double>(mol.electrons);
    info_.energy_bound = 0.5*electrons*(electrons-1.)*info_.frobenius_error/overlap_minimum/overlap_minimum;
    if (!std::isfinite(info_.frobenius_error) || !std::isfinite(info_.energy_bound))
      throw std::range_error("factorization: unresolved tensor error bound");
  }
};

}  // namespace molecular_science::electronic::factorization
