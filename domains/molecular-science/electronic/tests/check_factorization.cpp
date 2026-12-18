#include <molecular_science/electronic/factorization.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <exception>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <limits>
#include <numbers>
#include <sstream>
#include <string>
#include <vector>

using namespace molecular_science::electronic;
using factorization::DoubleFactorization;
using factorization::Options;
using factorization::NumberShift;
using calx::verification::Suite;

namespace {

template<class F> bool rejects(F f) {
  try { f(); } catch (const std::exception&) { return true; }
  return false;
}

const std::vector<Integrals>& systems() {
  static const std::vector<Integrals> mol{
    sto3g({{2,{}},{1,{1.5,0,0}}},1),
    sto3g({{1,{}},{1,{1.41,.12,.18}},{1,{3.07,.65,-.03}},{1,{4.57,-.13,.22}}}),
    sto3g({{8,{}},{1,{.26,1.38,1.1}},{1,{.27,-1.25,1.4}}})
  };
  return mol;
}

void analytic(Suite& s) {
  auto he = sto3g({{2,{}}});
  const DoubleFactorization d(he);
  const double h = he.kinetic(0,0)+he.attraction(0,0);
  const double j = he.eri(0,0,0,0);
  const auto hf = d.rhf();
  const auto cost = d.resources(.002);
  s.check("one orbital RHF",hf.energy-(2*h+j),1e-12,"hartree");
  s.check("one orbital MP2",d.mp2(hf),0);
  s.check("single spatial orbital lambda_1",cost.lambda_one-std::abs(h+j/2),1e-13);
  s.check("single spatial orbital lambda_2",cost.lambda_two-j/4,1e-13);
  s.require("two spin orbitals",cost.spin_orbitals == 2);
  const auto shifted = d.resources(.002,NumberShift::median);
  s.check("single-orbital median removes the one-body normalization",shifted.lambda_one,0);
  s.check("single-orbital sector correction",shifted.sector_offset-(2*h+j),1e-13);
  s.require("median saves queries",shifted.queries < cost.queries);
  s.require("walk queries",cost.queries == std::ceil(std::numbers::pi*cost.lambda/.004));
  s.require("finer QPE target costs more queries",d.resources(.001).queries > cost.queries);
  s.require("one pivot, one eigenvector",d.diagnostics().cholesky_rank == 1 &&
            d.diagnostics().total_secondary_rank == 1 && d.diagnostics().cholesky_converged);
  // Algebraic model with identity metric and signed factor diag(2,-1).
  // The off-diagonal pair row is zero, allowing exact rank-one recovery.
  auto toy = systems()[0];
  toy.overlap = Matrix::identity(2);
  toy.kinetic = toy.attraction = Matrix(2);
  toy.packed = {4,0,0,-2,0,1};
  const DoubleFactorization signed_model(toy);
  const auto q = signed_model.resources();
  s.require("rank-one pair matrix, rank-two factor",signed_model.diagnostics().cholesky_rank == 1 &&
            signed_model.diagnostics().maximum_secondary_rank == 2);
  s.check("exact signed model",signed_model.diagnostics().maximum_error,1e-14);
  s.check("signed factor has nuclear norm three",q.lambda_two-2.25,1e-14);
  s.check("trace correction in one-body term",q.lambda_one-1.5,1e-14);
  const DoubleFactorization keep_one(toy,{0,1});
  s.require("spectral cutoff acts on absolute weights",keep_one.diagnostics().total_secondary_rank == 1);
  s.check("secondary error independent of Cholesky error",keep_one.diagnostics().maximum_error-2,1e-14);
  s.check("ordered tensor Frobenius multiplicity",keep_one.diagnostics().frobenius_error-3,1e-14);
  s.check("particle-sector bound",keep_one.diagnostics().energy_bound-3,1e-14);
  const DoubleFactorization empty(toy,{0,2});
  s.require("all modes discarded",empty.leaves().empty() && empty.resources().queries == 0);
  s.check("discarded interactions",empty.reconstruct().packed[0],0);
}

void compare(Suite& s, const Integrals& mol, const std::string& label, Options options, bool tight) {
  const DoubleFactorization d(mol,options);
  const auto& r = d.diagnostics();
  const auto n = mol.basis.size();
  const auto reconstructed = d.reconstruct();
  double maximum = 0, frobenius = 0, orthogonal = 0;
  for (std::size_t i = 0; i < n; ++i) for (std::size_t j = 0; j < n; ++j)
    for (std::size_t k = 0; k < n; ++k) for (std::size_t l = 0; l < n; ++l) {
      const double error = mol.eri(i,j,k,l)-reconstructed.eri(i,j,k,l);
      maximum = std::max(maximum,std::abs(error));
      frobenius += error*error;
    }
  for (const auto& leaf : d.leaves()) for (std::size_t i = 0; i < leaf.orbitals.size(); ++i)
    for (std::size_t j = 0; j <= i; ++j) {
      double overlap = 0;
      for (std::size_t k = 0; k < n; ++k) overlap += leaf.orbitals[i][k]*leaf.orbitals[j][k];
      orthogonal = std::max(orthogonal,std::abs(overlap-(i == j)));
    }
  s.check(label+" measured maximum residual",maximum-r.maximum_error,1e-14);
  s.check(label+" measured Frobenius residual",std::sqrt(frobenius)-r.frobenius_error,1e-13);
  s.check(label+" leaf orthogonality",orthogonal,1e-12);
  const auto& x = d.orthogonalizer();
  s.check(label+" orbital metric",detail::largest(detail::transpose(x)*mol.overlap*x-Matrix::identity(n)),1e-12);
  const auto hf = d.rhf();
  const auto dense = rhf(reconstructed);
  const auto shifted = d.resources(.001,NumberShift::median), plain = d.resources();
  s.require(label+" median shift minimizes L1 over scalar number shifts",
            shifted.lambda <= plain.lambda+1e-12 && shifted.lambda_two == plain.lambda_two);
  auto reduced = reconstructed;
  reduced.kinetic = reduced.kinetic-shifted.number_shift*reduced.overlap;
  s.check(label+" number shift preserves RHF sector energy",
          rhf(reduced).energy+shifted.sector_offset-dense.energy,1e-9);
  if (mol.electrons == 2)
    s.check(label+" number shift preserves two-electron CI",
            two_electron_ci(reduced)+shifted.sector_offset-two_electron_ci(reconstructed),1e-11);
  s.check(label+" factorized RHF vs explicit materialization",hf.energy-dense.energy,3e-10);
  s.check(label+" factorized MP2 vs explicit materialization",d.mp2(hf)-mp2(reconstructed,dense),3e-9);
  s.check(label+" frozen-core correlation",d.mp2(hf,1)-mp2(reconstructed,dense,1),3e-9);
  // Test exchange and Coulomb contractions away from a fixed point.
  auto density = Matrix::identity(n);
  density(0,1) = density(1,0) = -.21;
  const auto independent = detail::fock_matrix(reconstructed,mol.kinetic+mol.attraction,density);
  s.check(label+" arbitrary-density Fock operator",detail::largest(d.fock(density)-independent),1e-11);
  if (tight) {
    s.require(label+" Cholesky convergence",r.cholesky_converged && r.maximum_error < 1e-10);
    const auto full = rhf(mol);
    s.check(label+" uncompressed RHF",hf.energy-full.energy,1e-9);
    s.check(label+" uncompressed MP2",d.mp2(hf)-mp2(mol,full),3e-9);
  }
}

void external(Suite& s) {
#ifdef MOLECULAR_SCIENCE_CACHE
  const char* override_cache = std::getenv("SCIENCE_CACHE");
  const auto cache = std::filesystem::path(override_cache ? override_cache : MOLECULAR_SCIENCE_CACHE);
#else
  auto root = std::filesystem::absolute(__FILE__);
  for (int i = 0; i < 5; ++i) root = root.parent_path();
  const auto cache = root/"data/cache";
#endif
  const auto path = cache/"factorization/reference.txt";
  if (!std::filesystem::exists(path)) {
    s.skip("optional PySCF and LAPACK comparison, generate electronic/tests/fixtures/factorization.py cache");
    return;
  }
  std::ifstream in(path);
  std::string line;
  if (!std::getline(in,line) || !line.starts_with("# PySCF ")) {
    s.require("readable PySCF header",false);
    return;
  }
  const double chol[] = {1e-10,1e-5,.001}, eigen[] = {1e-8,.001,.03};
  int rows = 0;
  while (std::getline(in,line)) {
    std::istringstream row(line);
    int index;
    std::size_t rank, modes;
    double tau, cutoff, maximum, frobenius, energy, correlation, one, two;
    if (!(row >> index >> tau >> cutoff >> rank >> modes >> maximum >> frobenius >>
          energy >> correlation >> one >> two) || !(row >> std::ws).eof() ||
        rows >= 9 || index != rows/3 || tau != chol[rows%3] || cutoff != eigen[rows%3]) {
      s.require("valid LAPACK and PySCF row",false);
      return;
    }
    const DoubleFactorization d(systems()[index],{tau,cutoff});
    const auto hf = d.rhf();
    const auto q = d.resources();
    const auto& r = d.diagnostics();
    const auto id = "reference "+std::to_string(++rows)+" ";
    s.require(id+"LAPACK pivot rank",r.cholesky_rank == rank);
    s.require(id+"retained eigenmodes",r.total_secondary_rank == modes);
    s.check(id+"ERI max",r.maximum_error-maximum,1e-10);
    s.check(id+"ERI Frobenius",r.frobenius_error-frobenius,3e-10);
    s.check(id+"PySCF RHF",hf.energy-energy,1e-9);
    s.check(id+"PySCF MP2",d.mp2(hf)-correlation,3e-9);
    s.check(id+"independent Lowdin lambda one",q.lambda_one-one,5e-9);
    s.check(id+"independent Lowdin lambda two",q.lambda_two-two,5e-9);
  }
  s.require("all nine optional calculations",rows == 9 && in.eof() && !in.bad());
}

void edge_cases(Suite& s) {
  const auto& mol = systems()[0];
  const DoubleFactorization d(mol);
  const DoubleFactorization limited(mol,{.cholesky_tolerance=1e-12,.max_rank=1});
  const auto r = limited.diagnostics();
  s.require("unmet pivot criterion reported",!r.cholesky_converged && r.cholesky_rank == 1);
  s.check("PSD residual largest on diagonal",r.maximum_error-r.residual_diagonal,1e-12);
  const auto diff = std::abs(two_electron_ci(limited.reconstruct())-two_electron_ci(mol));
  s.require("two-electron CI spectral error bounded",diff > 1e-6 && diff <= r.energy_bound+1e-12);
  const DoubleFactorization zero(mol,{.max_rank=0});
  s.require("zero rank cap",zero.leaves().empty() && !zero.diagnostics().cholesky_converged);
  s.require("bad negative tolerance",rejects([&]{ DoubleFactorization bad(mol,{-1}); }));
  s.require("bad spectral tolerance",rejects([&]{ DoubleFactorization bad(mol,{0,NAN}); }));
  auto invalid = mol;
  invalid.packed.push_back(0);
  s.require("bad packed dimension",rejects([&]{ DoubleFactorization bad(invalid); }));
  invalid = mol;
  invalid.packed[1] = 50;
  s.require("inconsistent Coulomb residual at zero rank",
            rejects([&]{ DoubleFactorization bad(invalid,{.max_rank=0}); }));
  s.require("indefinite ERIs",rejects([&]{ DoubleFactorization bad(invalid); }));
  invalid = mol;
  invalid.packed[0] = NAN;
  s.require("nonfinite integrals",rejects([&]{ DoubleFactorization bad(invalid); }));
  invalid = mol;
  invalid.overlap = Matrix(2);
  s.require("singular metric",rejects([&]{ DoubleFactorization bad(invalid); }));
  s.require("bad target",rejects([&]{ (void)d.resources(0); }));
  s.require("overflow query count",rejects([&]{ (void)d.resources(1e-30); }));
  s.require("invalid factor index",rejects([&]{ (void)d.ao_factor(d.leaves().size()); }));
  s.require("wrong density shape",rejects([&]{ (void)d.fock(Matrix(1)); }));
  s.require("nonconverged SCF",rejects([&]{ (void)d.rhf({.maximum_iterations=1}); }));
  const auto hf = d.rhf();
  s.require("invalid frozen count",rejects([&]{ (void)d.mp2(hf,2); }));
  s.require("cross-model MP2 reference",rejects([&]{ (void)limited.mp2(hf); }));
}

}  // namespace

int main() {
  Suite s;
  analytic(s);
  int id = 0;
  for (const auto& mol : systems()) {
    const auto label = std::to_string(++id);
    compare(s,mol,label+" tight",{},true);
    compare(s,mol,label+" truncated",{.001,.03},false);
  }
  edge_cases(s);
  external(s);
  return s.done();
}
