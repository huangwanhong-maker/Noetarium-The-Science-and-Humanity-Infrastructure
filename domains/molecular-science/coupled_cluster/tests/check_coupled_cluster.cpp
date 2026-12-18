#include <molecular_science/coupled_cluster/exponential.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using namespace molecular_science::coupled_cluster;
namespace el = molecular_science::electronic;
namespace mr = molecular_science::multireference;
using calx::verification::Suite;

namespace {

template<class F> bool rejects(F f) {
  try { f(); } catch (const std::exception&) { return true; }
  return false;
}

struct Case { el::Integrals mol; std::size_t frozen; };
const auto& systems() {
  static const auto water = el::sto3g({{8,{}},{1,{.26,1.38,1.1}},{1,{.27,-1.25,1.4}}});
  static const std::vector<Case> all{
    {el::sto3g({{1,{}},{1,{1.4,0,0}}}),0},
    {el::sto3g({{1,{}},{1,{1.41,.12,.18}},{1,{3.07,.65,-.03}},{1,{4.57,-.13,.22}}}),0},
    {el::sto3g({{3,{}},{1,{3.01,0,0}}}),0},
    {water,1},{water,0}
  };
  return all;
}

void two_electrons(Suite& s) {
  const auto& mol = systems()[0].mol;
  const auto hf = el::rhf(mol);
  const el::OrbitalBasis mo(mol,hf.coefficients);
  const CCSD h(mo);
  const auto result = h.solve();
  const auto ci = mr::Hamiltonian(mo).full(4);
  s.check("two-electron exponential vs singlet FCI",result.energy-el::two_electron_ci(mol),1e-11);
  s.check("two-electron triples vanish",result.triples,0);
  const auto roots = h.eom(result.amplitudes);
  s.require("three neutral roots",roots.size() == 3);
  for (std::size_t i=0; i<roots.size(); ++i)
    s.check("EOM minus FCI gap",std::abs(roots[i]-(ci.states[i+1].energy-ci.states[0].energy)),1e-11);
  const auto& ground = ci.states[0];
  const auto wf = h.wavefunction(result.amplitudes);
  for (std::size_t j=0; j<wf.size(); ++j)
    s.check("intermediate-normalized FCI coefficients",wf[j]-ground.coefficients[j]/ground.coefficients[0],1e-11);
  const auto left = h.left(result.amplitudes);
  s.check("two-electron adjoint density vs FCI",el::detail::largest(left.density-ground.density),1e-11);
  const CCSD frozen(mo,1);
  const auto no_active = frozen.solve();
  s.require("empty excitation space",no_active.amplitudes.empty() && frozen.eom({}).empty());
  s.check("all orbitals frozen",no_active.energy-hf.energy,1e-11);
  s.check("frozen density includes closed shells",frozen.left({}).density(0,0)-2,0);
}

// Direct sum of independent copies of the two-orbital molecule.
// Orbitals are ordered A_occ B_occ A_virt B_virt. Every interfragment
// matrix element vanishes identically, without a large-distance limit.
el::OrbitalBasis separated() {
  const auto& m = systems()[0].mol;
  const el::OrbitalBasis monomer(m,el::rhf(m).coefficients);
  auto pair = systems()[1].mol;
  pair.nuclear_repulsion = 2*monomer.nuclear_repulsion();
  pair.overlap = Matrix::identity(4);
  pair.kinetic = pair.attraction = Matrix(4);
  std::fill(pair.packed.begin(),pair.packed.end(),0);
  for (std::size_t p=0; p<4; ++p) for (std::size_t q=0; q<4; ++q) if (p%2 == q%2) {
    pair.kinetic(p,q) = monomer.core()(p/2,q/2);
    for (std::size_t r=p%2; r<4; r+=2) for (std::size_t t=p%2; t<4; t+=2) {
      using el::detail::pair_index;
      pair.packed[pair_index(pair_index(p,q),pair_index(r,t))] = monomer.eri(p/2,q/2,r/2,t/2);
    }
  }
  return {pair,Matrix::identity(4)};
}

void size_consistency(Suite& s) {
  const auto& m = systems()[0].mol;
  const CCSD monomer(m,el::rhf(m));
  const auto single = monomer.solve();
  const auto mo = separated();
  const CCSD h(mo);
  const auto both = h.solve();
  const auto psi = h.wavefunction(both.amplitudes);
  const auto one = monomer.wavefunction(single.amplitudes);
  s.check("energy of independent fragments",both.energy-2*single.energy,1e-11);
  s.check("additive correlation",both.correlation-2*single.correlation,1e-11);
  s.check("no connected triples for isolated pairs",both.triples,1e-14);
  double quad = 0;
  std::vector<Determinant> cisd;
  for (std::size_t i=0; i<psi.size(); ++i) {
    const auto rank = std::popcount(h.determinants()[0]&~h.determinants()[i]);
    if (rank == 4) quad = std::abs(psi[i]);
    if (rank <= 2) cisd.push_back(h.determinants()[i]);
  }
  s.check("disconnected quadruple from half T2 squared",quad-one.back()*one.back(),1e-12);
  const mr::Hamiltonian ci(mo);
  s.require("CISD lacks the disconnected quadruple",ci.project(cisd).states[0].energy > both.energy+1e-6);
  s.check("separable model reproduces FCI",both.energy-ci.full().states[0].energy,1e-11);
}

void derivatives(Suite& s) {
  const auto& m = systems()[1].mol;
  const auto hf = el::rhf(m);
  const CCSD h(m,hf);
  auto t = h.mp2_guess();
  for (std::size_t j=0; j<t.size(); ++j) t[j] += .01*std::sin(j+1.);
  const auto analytic = h.jacobian(t);
  double worst = 0;
  const double step = 2e-5;
  for (std::size_t j=0; j<t.size(); ++j) {
    auto plus = t, minus = t;
    plus[j] += step;
    minus[j] -= step;
    const auto a = h.evaluate(plus), b = h.evaluate(minus);
    for (std::size_t i=0; i<t.size(); ++i)
      worst = std::max(worst,std::abs(analytic(i,j)-(a.residual[i]-b.residual[i])/(2*step)));
  }
  s.check("all off-solution Jacobian entries vs central differences",worst,2e-9);
  const auto r = h.solve();
  const auto left = h.left(r.amplitudes);
  s.check("restart from displaced amplitudes",h.solve({},t).energy-r.energy,1e-10);
  const auto change = m.overlap*hf.coefficients;
  double max_derivative = 0;
  for (std::size_t i=0; i<change.n; ++i) {
    // Diagonal perturbation in the fixed MO basis preserves canonicality.
    auto energy = [&](double strength) {
      auto shifted = m;
      for (std::size_t p=0; p<change.n; ++p) for (std::size_t q=0; q<change.n; ++q)
        shifted.kinetic(p,q) += strength*change(p,i)*change(q,i);
      return CCSD(shifted,hf).solve().energy;
    };
    const double d = .0002;
    const double finite = (8*(energy(d)-energy(-d))-(energy(2*d)-energy(-2*d)))/(12*d);
    max_derivative = std::max(max_derivative,std::abs(finite-left.density(i,i)));
  }
  s.check("unrelaxed Lambda response vs re-solved CC energies",max_derivative,1e-8);
  s.require("Newton convergence budget",rejects([&]{ (void)h.solve({.max_iterations=1}); }));
  s.require("invalid tolerances",rejects([&]{ (void)h.solve({.residual_tolerance=NAN}); }));
  s.require("stationarity required for EOM",rejects([&]{ (void)h.eom(t); }));
  s.require("stationarity required for adjoint",rejects([&]{ (void)h.left(t); }));
  s.require("wrong amplitude shape",rejects([&]{ (void)h.evaluate({1.}); }));
  t.front() = NAN;
  s.require("nonfinite start",rejects([&]{ (void)h.solve({},t); }));
  s.require("determinant budget",rejects([&]{ CCSD bad(m,hf,0,35); }));
  s.require("excessive freezing",rejects([&]{ CCSD bad(m,hf,3); }));
  auto bad = hf;
  std::swap(bad.coefficients(0,0),bad.coefficients(0,1));
  s.require("invalid orbital basis",rejects([&]{ CCSD invalid(m,bad); }));
}

void comparisons(Suite& s) {
#ifdef MOLECULAR_SCIENCE_CACHE
  const auto fallback = std::filesystem::path(MOLECULAR_SCIENCE_CACHE);
#else
  auto root = std::filesystem::absolute(__FILE__);
  for (int i=0;i<5;++i) root = root.parent_path();
  const auto fallback = root/"data/cache";
#endif
  const char* override_cache = std::getenv("SCIENCE_CACHE");
  const auto cache = override_cache ? std::filesystem::path(override_cache) : fallback;
  const auto path = cache/"coupled_cluster/reference.txt";
  const bool external = std::filesystem::exists(path);
  std::ifstream in;
  std::string line;
  if (external) {
    in.open(path);
    if (!std::getline(in,line) || !line.starts_with("# PySCF ")) {
      s.require("readable PySCF cache",false);
      return;
    }
  } else s.skip("optional PySCF comparison, run coupled_cluster/tests/fixtures/reference.py");
  for (std::size_t id=0; id<systems().size(); ++id) {
    const auto& [mol,frozen] = systems()[id];
    const auto hf = el::rhf(mol);
    const CCSD h(mol,hf,frozen);
    const auto result = h.solve();
    const auto left = h.left(result.amplitudes);
    const auto roots = h.eom(result.amplitudes);
    const auto label = "case "+std::to_string(id)+" ";
    s.check(label+"RHF diagonal",result.reference-hf.energy,1e-10);
    s.check(label+"MP2 spin sum",result.mp2-el::mp2(mol,hf,frozen),1e-9);
    s.check(label+"right residual",h.evaluate(result.amplitudes).norm,1e-10);
    s.check(label+"adjoint residual",left.residual,1e-11);
    s.check(label+"left-right overlap",left.overlap-1,1e-11);
    double trace = 0;
    for (std::size_t i=0; i<left.density.n; ++i) trace += left.density(i,i);
    s.check(label+"electron count",trace-mol.electrons,1e-10);
    bool decrease = true;
    for (std::size_t i=1; i<result.history.size(); ++i)
      decrease &= result.history[i].residual < result.history[i-1].residual;
    s.require(label+"residual descent",decrease);
    const auto jac = h.jacobian(result.amplitudes);
    std::complex<double> root_sum{};
    for (std::size_t i=0; i<roots.size(); ++i) root_sum += roots[i]-jac(i,i);
    s.check(label+"EOM trace",std::abs(root_sum),1e-9);
    if (!external) continue;
    if (!std::getline(in,line)) { s.require("complete references",false); return; }
    std::istringstream row(line);
    std::size_t tag;
    double mp2, residual, corr, triples, single_norm, double_norm;
    if (!(row >> tag >> mp2 >> residual >> corr >> triples >> single_norm >> double_norm) || tag != id) {
      s.require("valid CCSD cache header",false);
      return;
    }
    double n1 = 0, n2 = 0;
    for (std::size_t i=0; i<result.amplitudes.size(); ++i) {
      auto& target = h.excitations()[i].rank == 1 ? n1 : n2;
      target += result.amplitudes[i]*result.amplitudes[i];
    }
    s.check(label+"PySCF second order",result.mp2-mp2,1e-9);
    s.check(label+"PySCF MP2-start residual",result.history.front().residual-residual,1e-9);
    s.check(label+"PySCF CCSD correlation",result.correlation-corr,1e-9);
    s.check(label+"PySCF triples",result.triples-triples,1e-10);
    s.check(label+"PySCF T1 norm",std::sqrt(n1)-single_norm,1e-8);
    s.check(label+"PySCF T2 norm",std::sqrt(n2)-double_norm,1e-8);
    const auto density = hf.coefficients*left.density*el::detail::transpose(hf.coefficients);
    double error = 0;
    for (double p : density.a) {
      double value;
      if (!(row >> value)) { s.require("complete AO density",false); return; }
      error = std::max(error,std::abs(p-value));
    }
    s.check(label+"PySCF full AO density",error,1e-8);
    std::size_t count;
    if (!(row >> count) || count != roots.size()) { s.require("correct EOM root count",false); return; }
    error = 0;
    for (auto e : roots) {
      double real, imag;
      if (!(row >> real >> imag)) { s.require("complete EOM roots",false); return; }
      error = std::max(error,std::abs(e-std::complex<double>(real,imag)));
    }
    if (!(row >> std::ws).eof()) { s.require("unexpected CCSD field",false); return; }
    s.check(label+"PySCF all projected EOM-EE eigenvalues",error,1e-8);
  }
  if (external) s.require("complete five-system comparison",(in >> std::ws).eof() && !in.bad());
}

} // namespace

int main() {
  Suite s;
  two_electrons(s);
  size_consistency(s);
  derivatives(s);
  comparisons(s);
  return s.done();
}
