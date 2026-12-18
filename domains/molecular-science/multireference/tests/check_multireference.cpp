#include <molecular_science/multireference/determinants.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <numeric>
#include <sstream>
#include <string>

using namespace molecular_science::multireference;
namespace el = molecular_science::electronic;
using calx::verification::Suite;

namespace {
template<class F> bool rejects(F f) {
  try { f(); } catch (const std::exception&) { return true; }
  return false;
}

struct Case {
  el::Integrals mol;
  int spin;
  std::size_t core, active, roots;
};

const auto& systems() {
  const std::vector<el::Nucleus> chain{{1,{}},{1,{1.41,.12,.18}},{1,{3.07,.65,-.03}},{1,{4.57,-.13,.22}}};
  static const std::vector<Case> all{
    {el::sto3g({{1,{}},{1,{1.4,0,0}}}),0,0,2,4},
    {el::sto3g({{1,{}},{1,{6.,0,0}}}),0,0,2,4},
    {el::sto3g(chain),0,0,4,4},
    {el::sto3g(chain),2,0,4,3},
    {el::sto3g({{3,{}},{1,{3.01,0,0}}}),0,1,5,2},
    {el::sto3g({{8,{}},{1,{.26,1.38,1.1}},{1,{.27,-1.25,1.4}}}),0,3,4,3},
    {el::sto3g({chain[0],chain[1],chain[2]}),1,0,3,3}
  };
  return all;
}

Hamiltonian model(const Case& sample) {
  const auto& mol = sample.mol;
  const auto c = sample.spin ? el::detail::orthogonalizer(mol.overlap,1e-9) : el::rhf(mol).coefficients;
  const OrbitalBasis mo(mol,c);
  return Hamiltonian(mo,contiguous(mo,sample.core,sample.active,sample.spin));
}

// Independent Slater-space operator application. Count signs from the
// opposite end of the bit string and apply every one- and two-body term,
// without single/double excitation rules.
Matrix direct_operator(const OrbitalBasis& mo, const Solution& solution) {
  const std::size_t n = mo.size();
  Matrix h(solution.determinants.size());
  for (std::size_t j=0; j<h.n; ++j) {
    auto add = [&](double weight, std::initializer_list<std::pair<std::size_t,bool>> operators) {
      auto d = solution.determinants[j];
      for (auto [p,create] : operators) {
        if (bool((d>>p)&1) == create) return;
        if (std::popcount(d>>(p+1))%2) weight = -weight;
        d ^= Determinant{1}<<p;
      }
      const auto& b = solution.determinants;
      const auto i = std::find(b.begin(),b.end(),d);
      if (i == b.end()) throw std::runtime_error("operator left full determinant space");
      h(i-b.begin(),j) += weight;
    };
    h(j,j) = mo.nuclear_repulsion();
    for (std::size_t p=0; p<2*n; ++p) for (std::size_t q=0; q<2*n; ++q) if (p/n == q/n) {
      add(mo.core()(p%n,q%n),{{q,false},{p,true}});
      for (std::size_t r=0; r<2*n; ++r) for (std::size_t t=0; t<2*n; ++t) if (r/n == t/n)
        add(.5*mo.eri(p%n,q%n,r%n,t%n),{{q,false},{t,false},{r,true},{p,true}});
    }
  }
  return h;
}

void hydrogen(Suite& s) {
  for (std::size_t i : {0,1}) {
    const auto& sample = systems()[i];
    const auto h = model(sample);
    const auto sol = h.full(4);
    const auto& ground = sol.states[0];
    s.check("two-electron CI vs independent spatial singlet",ground.energy-el::two_electron_ci(sample.mol),1e-11);
    s.check("reference is restricted ground determinant",h.diagonal(h.reference())-el::rhf(sample.mol).energy,1e-11);
    s.check("triplet spin",sol.states[1].spin_squared-2,1e-12);
    s.check("spin-forbidden transition",h.transition(sol,0,1).oscillator_strength,1e-16);
    s.require("bright singlet transition",h.transition(sol,0,2).oscillator_strength > .001);
    if (i == 1) s.require("static correlation in stretched H2",ground.occupations[1] > .94);
    const auto selected = h.selected({.max_determinants=2,.batch=1});
    s.require("two configurations resolve H2",selected.converged && selected.history.size() == 2);
    s.check("selected H2 reproduces full space",selected.solution.states[0].energy-ground.energy,1e-11);
    const auto excited_seed = h.selected({.max_determinants=2,.batch=1},{10});
    s.require("intruder promoted without unsafe division",excited_seed.history[0].intruders &&
              !excited_seed.history[0].correction && excited_seed.converged);
    s.check("recovered after intruder promotion",excited_seed.solution.states[0].energy-ground.energy,1e-11);
  }
}

void four_orbitals(Suite& s) {
  const auto& mol = systems()[2].mol;
  const auto hf = el::rhf(mol);
  const OrbitalBasis mo(mol,hf.coefficients);
  const Hamiltonian ci(mo);
  const auto sol = ci.full(6);
  s.require("four electrons, four orbitals in projection zero",ci.dimension() == 36 && sol.determinants.size() == 36);
  const auto h = direct_operator(mo,sol);
  double residual = 0, eigen_error = 0;
  for (const auto& state : sol.states) {
    const auto& v = state.coefficients;
    for (std::size_t j=0; j<h.n; ++j) {
      double r = -state.energy*v[j];
      for (std::size_t i=0; i<h.n; ++i) r += h(j,i)*v[i];
      residual = std::max(residual,std::abs(r));
    }
    const auto& occ = state.occupations;
    s.require("active electron count and occupation bounds",occ.front() <= 2+1e-10 && occ.back() >= -1e-10 &&
              std::abs(std::accumulate(occ.begin(),occ.end(),0.)-4) < 1e-10);
    const auto& u = state.natural_orbitals;
    auto gamma = el::detail::transpose(u)*state.density*u;
    for (std::size_t i=0; i<gamma.n; ++i) gamma(i,i) -= occ[i];
    eigen_error = std::max(eigen_error,el::detail::largest(gamma));
  }
  s.check("Slater-Condon vs full second-quantized operator",residual,1e-10);
  s.check("natural orbital reconstruction",eigen_error,1e-11);
  const auto selected = ci.selected({.max_determinants=36,.batch=3,.residual_tolerance=1e-11});
  s.require("selected CI convergence",selected.converged && selected.history.size() > 2);
  bool variational = true;
  double last = hf.energy+1e-10;
  for (const auto& step : selected.history) {
    variational &= step.energy <= last+1e-12 && step.energy >= sol.states[0].energy-1e-12;
    last = step.energy;
  }
  s.require("nested determinant spaces lower the variational energy",variational);
  s.check("complete selection vs FCI",last-sol.states[0].energy,1e-10);
  const auto first = selected.history.front();
  const auto ref = std::find(sol.determinants.begin(),sol.determinants.end(),ci.reference())-sol.determinants.begin();
  double en = 0, norm = 0;
  for (std::size_t i=0; i<h.n; ++i) if (i != static_cast<std::size_t>(ref)) {
    en += h(i,ref)*h(i,ref)/(h(ref,ref)-h(i,i));
    norm += h(i,ref)*h(i,ref);
  }
  s.check("Epstein-Nesbet correction vs explicit determinants",first.correction.value()-en,1e-11);
  s.check("external coupling norm",first.residual-std::sqrt(norm),1e-11);
  const auto short_run = ci.selected({.max_determinants=3,.batch=15});
  s.require("determinant budget honored",!short_run.converged && short_run.history.back().determinants == 3);
  auto rotated = hf.coefficients;
  for (std::size_t i=0; i<rotated.n; ++i) {
    rotated(i,0) = .6*hf.coefficients(i,0)+.8*hf.coefficients(i,3);
    rotated(i,3) = .6*hf.coefficients(i,3)-.8*hf.coefficients(i,0);
  }
  const auto changed = Hamiltonian(OrbitalBasis(mol,rotated)).full(6);
  for (std::size_t i=0; i<sol.states.size(); ++i)
    s.check("FCI invariant under occupied-virtual rotations",changed.states[i].energy-sol.states[i].energy,1e-11);
  const auto reversed = Hamiltonian(mo,Space{{},{3,1,0,2},2,2}).full();
  s.check("active ordering invariant",reversed.states[0].energy-sol.states[0].energy,1e-11);
  auto perturb = [&](double t) {
    auto shifted = mol;
    shifted.kinetic = shifted.kinetic+t*mol.position[0];
    return Hamiltonian(OrbitalBasis(shifted,hf.coefficients)).full().states[0].energy;
  };
  const double d = 1e-4;
  const auto slope = (8*(perturb(d)-perturb(-d))-(perturb(2*d)-perturb(-2*d)))/(12*d);
  s.check("one-particle density vs energy derivative",
          slope-el::detail::inner(sol.states[0].density,mo.position()[0]),1e-8);
}

void sparse_selection(Suite& s) {
  std::vector<el::Nucleus> atoms;
  for (int i=0; i<10; ++i) atoms.push_back({1,{1.8*i,.17*(i%2),.06*(i%3)}});
  const auto mol = el::sto3g(atoms);
  const auto hf = el::rhf(mol);
  const Hamiltonian h(OrbitalBasis(mol,hf.coefficients));
  s.require("ten-orbital sector requires 63504 determinants",h.dimension() == 63504);
  s.require("full expansion exceeds default dense budget",rejects([&]{ (void)h.full(); }));
  const Selection options{.max_determinants=16,.batch=5};
  const auto run = h.selected(options);
  const auto& last = run.history.back();
  s.require("selection stays within variational budget",run.history.size() == 4 &&
            last.determinants == 16 && last.external > 100 && !run.converged);
  s.require("larger-sector variational energy lower than reference",last.energy < hf.energy-1e-4);
  s.require("finite perturbative estimate",last.correction && *last.correction < 0 && std::isfinite(*last.correction));
  const auto same = h.selected(options);
  s.require("deterministic ordering",run.solution.determinants == same.solution.determinants);
}

void sectors(Suite& s) {
  const auto& mol = systems()[5].mol;
  const auto hf = el::rhf(mol);
  const OrbitalBasis mo(mol,hf.coefficients);
  const Hamiltonian active(mo,contiguous(mo,3,4));
  const auto sector = active.full();
  s.check("frozen core preserves RHF determinant",active.diagonal(active.reference())-hf.energy,1e-9);
  s.require("water CASCI lowers mean-field energy",sector.states[0].energy < hf.energy-.001);
  const Hamiltonian core(mo,contiguous(mo,5,2));
  s.check("zero active electron sector",core.full().states[0].energy-hf.energy,1e-9);
  const auto& odd = systems()[6].mol;
  const OrbitalBasis m(odd,el::detail::orthogonalizer(odd.overlap,1e-9));
  const auto up = Hamiltonian(m,1).full().states[0];
  const auto down = Hamiltonian(m,-1).full().states[0];
  s.check("doublet spin raising",up.spin_squared-.75,1e-10);
  s.check("doublet negative projection",down.spin_squared-.75,1e-10);
  s.check("spin reversal energy",up.energy-down.energy,1e-11);
  const auto quartet = Hamiltonian(m,3).full();
  s.check("all alpha quartet",quartet.states[0].spin_squared-3.75,1e-11);
  s.require("wrong spin parity",rejects([&]{ Hamiltonian bad(m,0); }));
  s.require("oversized sector",rejects([&]{ (void)active.full(1,20); }));
  s.require("invalid roots",rejects([&]{ (void)active.full(37); }));
  s.require("overlapping inactive and active sets",rejects([&]{ Hamiltonian bad(mo,Space{{0,1,2},{2,3,4,5},2,2}); }));
  s.require("inconsistent electron counts",rejects([&]{ Hamiltonian bad(mo,Space{{0},{1,2,3,4},2,2}); }));
  s.require("duplicate determinant",rejects([&]{ (void)active.project({active.reference(),active.reference()}); }));
  s.require("out-of-sector determinant",rejects([&]{ (void)active.diagonal(1); }));
  s.require("empty projection",rejects([&]{ (void)active.project({}); }));
  s.require("reject zero batch",rejects([&]{ (void)active.selected({.batch=0}); }));
  s.require("bound external growth",rejects([&]{ (void)active.selected({.max_external=1}); }));
  s.require("repeated transition root",rejects([&]{ (void)active.transition(sector,0,0); }));
}

void external(Suite& s) {
#ifdef MOLECULAR_SCIENCE_CACHE
  const auto fallback = std::filesystem::path(MOLECULAR_SCIENCE_CACHE);
#else
  auto root = std::filesystem::absolute(__FILE__);
  for (int i=0;i<5;++i) root = root.parent_path();
  const auto fallback = root/"data/cache";
#endif
  const char* override_cache = std::getenv("SCIENCE_CACHE");
  const auto cache = override_cache ? std::filesystem::path(override_cache) : fallback;
  const auto path = cache/"multireference/reference.txt";
  if (!std::filesystem::exists(path)) {
    s.skip("optional PySCF comparison, run multireference/tests/fixtures/reference.py");
    return;
  }
  std::ifstream in(path);
  std::string line;
  if (!std::getline(in,line) || !line.starts_with("# PySCF ")) {
    s.require("readable active-space cache",false);
    return;
  }
  for (std::size_t c=0; c<systems().size(); ++c) {
    const auto& sample = systems()[c];
    const auto h = model(sample);
    const auto sol = h.full(sample.roots);
    double de = 0, ds = 0, df = 0, dn = 0;
    for (std::size_t j=0; j<sample.roots; ++j) {
      if (!std::getline(in,line)) { s.require("missing CASCI row",false); return; }
      std::istringstream row(line);
      std::size_t id, root;
      double e, spin, f;
      if (!(row >> id >> root >> e >> spin >> f) || c != id || j != root) {
        s.require("invalid CASCI record",false);
        return;
      }
      const auto& state = sol.states[j];
      de = std::max(de,std::abs(e-state.energy));
      ds = std::max(ds,std::abs(spin-state.spin_squared));
      df = std::max(df,std::abs(f-(j ? h.transition(sol,0,j).oscillator_strength : 0)));
      for (double n : state.occupations) {
        double expected;
        if (!(row >> expected)) { s.require("missing occupation",false); return; }
        dn = std::max(dn,std::abs(expected-n));
      }
      if (!(row >> std::ws).eof()) { s.require("unexpected CASCI column",false); return; }
    }
    const auto tag = "PySCF CASCI "+std::to_string(c)+" ";
    s.check(tag+"total energies",de,1e-8,"hartree");
    s.check(tag+"spin squared",ds,1e-8);
    s.check(tag+"transition strength",df,1e-8);
    s.check(tag+"natural occupations",dn,1e-8);
  }
  s.require("all active-space rows parsed",(in >> std::ws).eof() && !in.bad());
}
} // namespace

int main() {
  Suite s;
  hydrogen(s);
  four_orbitals(s);
  sectors(s);
  sparse_selection(s);
  external(s);
  return s.done();
}
