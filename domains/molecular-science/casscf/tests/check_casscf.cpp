#include <molecular_science/casscf/orbitals.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <numbers>
#include <numeric>
#include <sstream>
#include <string>
#include <vector>

using namespace molecular_science::casscf;
namespace mr = molecular_science::multireference;
namespace el = molecular_science::electronic;
using calx::verification::Suite;

namespace {
template<class F> bool rejects(F f) {
  try { f(); } catch (const std::exception&) { return true; }
  return false;
}

el::Integrals split_hydrogen() {
  std::vector<el::Gaussian> basis;
  for (std::size_t i=0; i<2; ++i) {
    basis.push_back({i,el::Orbital::s,{{18.731137,.0334946},{2.8253937,.23472695},{.6401217,.81375733}}});
    basis.push_back({i,el::Orbital::s,{{.1612778,1}}});
  }
  return el::build_integrals({{1,{}},{1,{1.4,0,0}}},basis);
}

struct Case {
  el::Integrals mol;
  std::size_t core, active, roots;
};

const auto& systems() {
  static const auto h2 = split_hydrogen();
  static const auto h4 = el::sto3g({{1,{}},{1,{1.41,.12,.18}},{1,{3.07,.65,-.03}},{1,{4.57,-.13,.22}}});
  static const std::vector<Case> all{
    {h2,0,2,1}, {h4,1,2,1}, {el::sto3g({{3,{}},{1,{3.01,0,0}}}),1,2,1},
    {el::sto3g({{8,{}},{1,{.26,1.38,1.1}},{1,{.27,-1.25,1.4}}}),3,4,1},
    {h4,1,2,2}, {h2,0,2,2}
  };
  return all;
}

el::OrbitalBasis symmetric_frame() {
  const auto& m = systems()[1].mol;
  const auto u = calx::linalg::symmetric_eigen(m.overlap).vectors;
  const auto x = el::detail::orthogonalizer(m.overlap,1e-9)*el::detail::transpose(u);
  return {m,x};
}

void local_checks(Suite& s) {
  const Space space{{},{0,1},1,1};
  const auto w = 1/std::numbers::sqrt2;
  Solution psi{{9,6},{{0,0,{w,w},{},{},{}}}};
  const auto pair = orbital_density(space,psi,{0,1});
  const auto ent = entanglement(space,psi);
  s.check("subsystem permutation fermion sign",pair(9,6)+.5,1e-15);
  s.check("single-mode entropy",ent.single[0]-std::log(2.),1e-14);
  s.check("joint pure state",ent.pair(0,1),1e-13);
  s.check("full mutual information",ent.mutual(1,0)-2*std::log(2.),1e-13);
  psi = {{5,6,9,10},{{0,0,{.5,.5,.5,.5},{},{},{}}}};
  s.check("maximally mixed spatial orbital",entanglement(space,psi).single[1]-std::log(4.),1e-13);
  s.require("repeated orbital",rejects([&]{ (void)orbital_density(space,psi,{1,1}); }));
  s.require("absent orbital",rejects([&]{ (void)orbital_density(space,psi,{2}); }));
  psi.states.front().coefficients.front() = .4;
  s.require("nonnormalized CI",rejects([&]{ (void)density_matrices(space,psi); }));
  psi.states.front().coefficients = {1,0,0,0};
  s.check("occupation product state",entanglement(space,psi).mutual(1,0),0);
  psi.determinants[1] = 5;
  s.require("duplicate state",rejects([&]{ (void)entanglement(space,psi); }));
}

void particle_checks(Suite& s) {
  const auto mo = symmetric_frame();
  const mr::Hamiltonian h(mo);
  const auto& space = h.space();
  const auto full = h.full(4);
  const auto selected = h.selected({.max_determinants=9}).solution;
  for (const auto* solution : {&full,&selected}) {
    for (std::size_t root=0; root<solution->states.size(); ++root) {
      const auto r = density_matrices(space,*solution,root);
      const auto& psi = solution->states[root];
      const auto n = mo.size();
      double contraction = 0, symmetric = 0, pair_trace = 0;
      double energy = mo.nuclear_repulsion()+el::detail::inner(mo.core(),r.one);
      for (std::size_t p=0; p<n; ++p) for (std::size_t q=0; q<n; ++q) {
        double one = 0;
        for (std::size_t i=0; i<n; ++i) {
          one += r.gamma(p,q,i,i);
          for (std::size_t j=0; j<n; ++j) {
            const double g = r.gamma(p,q,i,j);
            energy += .5*mo.eri(p,q,i,j)*g;
            symmetric = std::max({symmetric,std::abs(g-r.gamma(i,j,p,q)),std::abs(g-r.gamma(q,p,j,i))});
          }
        }
        contraction = std::max(contraction,std::abs(one-3*r.one(p,q)));
        pair_trace += r.gamma(p,p,q,q);
      }
      s.check("particle contraction from Gamma to gamma",contraction,1e-11);
      s.check("two-particle trace N(N-1)",pair_trace-12,1e-11);
      s.check("pair exchange and Hermiticity",symmetric,1e-11);
      s.check("RDM energy vs projected spectral energy",energy-psi.energy,1e-11);
      s.check("RDM one-body check",el::detail::largest(r.one-psi.density),1e-11);
      const auto entropy = entanglement(space,*solution,root);
      s.check("complementary bipartition entropies",entropy.pair(0,2)-entropy.pair(1,3),1e-11);
      s.check("orbital double occupation matches particle reduction",
              orbital_density(space,*solution,{2},root)(3,3)-.5*r.gamma(2,2,2,2),1e-12);
      s.require("mutual information bounds",entropy.mutual(1,2) >= 0 &&
                entropy.mutual(1,2) <= 2*std::min(entropy.single[1],entropy.single[2])+1e-10);
    }
  }
}

std::vector<Result> optimize(Suite& s) {
  std::vector<Result> output;
  for (const auto& sample : systems()) {
    const auto& mol = sample.mol;
    const auto start = el::rhf(mol).coefficients;
    const auto space = mr::contiguous(el::OrbitalBasis(mol,start),sample.core,sample.active);
    const Optimizer opt(mol,space,{.weights=std::vector<double>(sample.roots,1)});
    const auto count = opt.rotations().size();
    const auto ext = start.n-sample.core-sample.active;
    s.require("only nonredundant rotations",count == sample.core*sample.active+(sample.active+sample.core)*ext);
    std::vector<double> tilt(count);
    for (std::size_t i=0; i<count; ++i) tilt[i] = .04*std::cos(5.*i);
    const auto c = opt.rotate(start,tilt);
    const auto state = opt.evaluate(c);
    double error = 0;
    for (std::size_t i=0; i<count; ++i) {
      auto f = [&](double t) {
        std::vector<double> p(count);
        p[i] = t;
        return opt.evaluate(opt.rotate(c,p)).energy;
      };
      const double step = .0002;
      const double finite = (8*(f(step)-f(-step))-(f(2*step)-f(-2*step)))/(12*step);
      error = std::max(error,std::abs(finite-state.gradient[i]));
    }
    s.check("all analytic orbital gradients vs energy differences",error,1e-7);
    auto result = opt.optimize(start);
    const auto& hist = result.history;
    const auto& last = hist.back();
    s.require("stationary and locally stable",last.gradient_norm <= 1e-7 && last.minimum_curvature >= -1e-5);
    bool descent = last.energy < hist.front().energy-1e-5;
    for (std::size_t i=1; i<hist.size(); ++i) descent &= hist[i].energy <= hist[i-1].energy+1e-11;
    s.require("accepted steps lower the weighted energy",descent);
    const auto& x = result.coefficients;
    s.check("optimized metric",el::detail::largest(el::detail::transpose(x)*mol.overlap*x-Matrix::identity(x.n)),1e-10);
    double energy = 0;
    for (const auto& st : result.optimized.ci.states) energy += st.energy/sample.roots;
    s.check("state-average objective",energy-result.optimized.energy,1e-11);
    if (sample.roots == 2) {
      const auto& roots = result.optimized.ci.states;
      s.check("mixed-spin average singlet",roots[0].spin_squared,1e-10);
      s.check("mixed-spin average triplet",roots[1].spin_squared-2,1e-10);
    }
    output.push_back(std::move(result));
  }
  return output;
}

void limits(Suite& s) {
  auto mol = el::sto3g({{1,{}},{1,{1.4,0,0}}});
  const auto hf = el::rhf(mol);
  const el::OrbitalBasis mo(mol,hf.coefficients);
  const auto full = mr::contiguous(mo,0,2);
  const auto no_rotations = Optimizer(mol,full).optimize(hf.coefficients);
  s.require("full active space skips redundant rotation work",no_rotations.evaluations == 1);
  s.check("full active space equals FCI",no_rotations.optimized.energy-el::two_electron_ci(mol),1e-11);
  const auto only = mr::contiguous(mo,0,1);
  const Optimizer one(mol,only);
  auto excited = hf.coefficients;
  for (std::size_t i=0; i<2; ++i) std::swap(excited(i,0),excited(i,1));
  const auto escaped = one.optimize(excited);
  const auto& first = escaped.history.front();
  s.require("negative curvature escape from stationary antibonding determinant",
            first.gradient_norm < 1e-10 && first.minimum_curvature < 0 && escaped.history.size() > 1);
  s.check("single determinant returns to RHF minimum",escaped.optimized.energy-hf.energy,1e-11);
  s.require("iteration exhaustion",rejects([&]{ (void)Optimizer(mol,only,{.max_iterations=1}).optimize(excited); }));
  s.require("zero weights",rejects([&]{ Optimizer bad(mol,full,{.weights={0}}); }));
  s.require("increasing weights",rejects([&]{ Optimizer bad(mol,full,{.weights={1,2}}); }));
  s.require("invalid Hessian step",rejects([&]{ Optimizer bad(mol,full,{.difference_step=0}); }));
  s.require("duplicate orbitals",rejects([&]{ Optimizer bad(mol,Space{{},{0,0},1,1}); }));
  s.require("bad frame dimension",rejects([&]{ (void)one.rotate(Matrix(1),{.2}); }));
  s.require("bad step dimension",rejects([&]{ (void)one.rotate(hf.coefficients,{}); }));
  s.require("NaN step",rejects([&]{ (void)one.rotate(hf.coefficients,{NAN}); }));
}

void external(Suite& s, const std::vector<Result>& calculations) {
#ifdef MOLECULAR_SCIENCE_CACHE
  const auto fallback = std::filesystem::path(MOLECULAR_SCIENCE_CACHE);
#else
  auto root = std::filesystem::absolute(__FILE__);
  for (int i=0;i<5;++i) root = root.parent_path();
  const auto fallback = root/"data/cache";
#endif
  const char* override_cache = std::getenv("SCIENCE_CACHE");
  const auto cache = override_cache ? std::filesystem::path(override_cache) : fallback;
  const auto path = cache/"casscf/reference.txt";
  if (!std::filesystem::exists(path)) {
    s.skip("optional PySCF CASSCF and direct density comparison, run casscf/tests/fixtures/reference.py");
    return;
  }
  std::ifstream in(path);
  std::string line;
  if (!std::getline(in,line) || !line.starts_with("# PySCF ")) {
    s.require("readable CASSCF cache",false);
    return;
  }
  for (std::size_t i=0; i<calculations.size(); ++i) {
    if (!std::getline(in,line)) { s.require("missing orbital-optimization case",false); return; }
    std::istringstream row(line);
    std::size_t id;
    double avg;
    if (!(row >> id >> avg) || id != i) { s.require("invalid CASSCF row",false); return; }
    const auto& opt = calculations[i].optimized;
    double e = 0, o = 0;
    for (const auto& state : opt.ci.states) {
      double energy;
      if (!(row >> energy)) { s.require("missing state energy",false); return; }
      e = std::max(e,std::abs(energy-state.energy));
      for (auto n : state.occupations) {
        double occ;
        if (!(row >> occ)) { s.require("missing natural occupation",false); return; }
        o = std::max(o,std::abs(occ-n));
      }
    }
    if (!(row >> std::ws).eof()) { s.require("extra CASSCF field",false); return; }
    auto tag = "PySCF case "+std::to_string(i)+" ";
    s.check(tag+"weighted energy",avg-opt.energy,1e-9);
    s.check(tag+"individual energies",e,1e-7);
    s.check(tag+"natural occupations",o,1e-6);
  }
  const mr::Hamiltonian h(symmetric_frame());
  const auto sol = h.full();
  const auto rdm = density_matrices(h.space(),sol);
  const auto entropy = entanglement(h.space(),sol);
  bool valid = true;
  auto read = [&] {
    double x = 0;
    if (!(in >> x)) valid = false;
    return x;
  };
  double one = 0, two = 0, pairs = 0;
  for (auto v : rdm.one.a) one = std::max(one,std::abs(v-read()));
  for (auto v : rdm.two) two = std::max(two,std::abs(v-read()));
  for (std::size_t i=0; i<4; ++i) for (std::size_t j=0; j<=i; ++j)
    pairs = std::max(pairs,std::abs(entropy.pair(i,j)-read()));
  s.require("complete RDM cache",valid && (in >> std::ws).eof() && !in.bad());
  s.check("all Lowdin 1-RDM entries vs PySCF",one,1e-10);
  s.check("all Lowdin 2-RDM entries vs PySCF",two,1e-10);
  s.check("all one- and two-orbital entropies vs Schmidt decompositions",pairs,1e-10);
}
} // namespace

int main() {
  Suite s;
  local_checks(s);
  particle_checks(s);
  auto runs = optimize(s);
  limits(s);
  external(s,runs);
  return s.done();
}
