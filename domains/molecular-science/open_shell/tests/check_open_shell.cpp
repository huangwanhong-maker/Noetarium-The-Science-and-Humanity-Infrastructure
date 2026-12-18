#include <molecular_science/open_shell/surface.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <limits>
#include <numbers>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace el = molecular_science::electronic;
namespace geo = molecular_science::geometry;
using namespace molecular_science::open_shell;
using calx::verification::Suite;

std::ifstream reference(const char* name) {
  std::ifstream in(std::filesystem::path(MOLECULAR_SCIENCE_FIXTURES)/name);
  std::string comment;
  if (!std::getline(in,comment)) throw std::runtime_error("missing UHF fixture");
  return in;
}

void electronic_invariants(Suite& s, const std::string& label, const Integrals& mol, const Unrestricted& hf,
                           int charge, int spin) {
  const auto& a = hf.alpha;
  const auto& b = hf.beta;
  s.require(label+" occupations",a.occupied+b.occupied == mol.electrons &&
            static_cast<int>(a.occupied)-static_cast<int>(b.occupied) == spin);
  s.require(label+" physical fixed point",hf.iterations >= 2 && hf.residual < 2e-9 &&
            hf.energy_change <= 1e-12 && hf.density_change <= 1e-10);
  s.check(label+" charge sum",std::accumulate(hf.charges.begin(),hf.charges.end(),0.)-charge,2e-10);
  s.check(label+" spin sum",std::accumulate(hf.spin_populations.begin(),hf.spin_populations.end(),0.)-spin,2e-10);
  const double m = std::abs(spin)/2.;
  s.check(label+" spin excess",hf.spin_squared-m*(m+1)-hf.spin_contamination,1e-14);
  s.require(label+" spin bounds",hf.spin_contamination >= -1e-10 &&
            hf.spin_contamination <= std::min(a.occupied,b.occupied)+1e-10);
  double ortho = 0, idempotence = 0, stationary = 0;
  for (const auto* c : {&a,&b}) {
    const auto sc = mol.overlap*c->coefficients;
    const auto fc = c->fock*c->coefficients;
    const auto pp = c->density*mol.overlap*c->density;
    for (std::size_t i = 0; i < sc.n; ++i) for (std::size_t j = 0; j < sc.n; ++j) {
      double dot = 0;
      for (std::size_t k = 0; k < sc.n; ++k) dot += c->coefficients(k,i)*sc(k,j);
      ortho = std::max(ortho,std::abs(dot-(i == j)));
      idempotence = std::max(idempotence,std::abs(pp(i,j)-c->density(i,j)));
      stationary = std::max(stationary,std::abs(fc(i,j)-sc(i,j)*c->orbital_energies[j]));
    }
  }
  s.check(label+" orbital metric",ortho,1e-11);
  s.check(label+" idempotent spin densities",idempotence,1e-11);
  s.check(label+" canonical Fock eigenvectors",stationary,2e-9);
}

void benchmarks(Suite& s) {
  auto in = reference("uhf.txt");
  std::string line;
  int cases = 0;
  // CODATA 2022 in kJ/mol and nm.
  constexpr double kj = 4.3597447222060e-18 * 6.02214076e23 / 1000;
  constexpr double nm = 5.29177210544e-11 * 1e9;
  while (std::getline(in,line)) {
    std::istringstream row(line);
    std::string name;
    int charge, spin, mixed, n;
    if (!(row >> name >> charge >> spin >> mixed >> n) || n < 1) throw std::runtime_error("invalid UHF case");
    std::vector<el::Nucleus> atoms(n);
    geo::Positions x;
    std::vector<int> elements;
    for (auto& [z,p] : atoms) {
      row >> z >> p[0] >> p[1] >> p[2];
      elements.push_back(z);
      x.push_back({p[0]*nm,p[1]*nm,p[2]*nm});
    }
    double energy, s2, ss, os;
    Point mu{};
    row >> energy >> s2 >> ss >> os >> mu[0] >> mu[1] >> mu[2];
    std::vector<double> charges(n), populations(n);
    for (double& a : charges) row >> a;
    for (double& a : populations) row >> a;
    std::vector<Point> grad(n), mp2_grad(n);
    for (auto& g : grad) row >> g[0] >> g[1] >> g[2];
    if (mixed || name == "O2")
      for (auto& g : mp2_grad) row >> g[0] >> g[1] >> g[2];
    double fci = 0;
    if (mixed) row >> fci;
    if (!row) throw std::runtime_error("incomplete UHF reference");

    Options options;
    if (mixed) options.mixing_angle = std::numbers::pi/4;
    const auto mol = el::sto3g(atoms,charge);
    const auto hf = uhf(mol,spin,options);
    const auto corr = ump2_components(mol,hf);
    const std::string label = name+(mixed ? " "+std::to_string(atoms[1].position[0]) : "");
    electronic_invariants(s,label,mol,hf,charge,spin);
    s.check(label+" UHF vs PySCF",hf.energy-energy,1e-10,"Eh");
    s.check(label+" <S^2> vs PySCF",hf.spin_squared-s2,2e-9);
    s.check(label+" same-spin MP2",corr.same_spin()-ss,2e-10,"Eh");
    s.check(label+" opposite-spin MP2",corr.alpha_beta-os,2e-10,"Eh");
    s.require(label+" nonpositive second order terms",corr.alpha_alpha <= 0 && corr.beta_beta <= 0 && corr.alpha_beta <= 0);
    double q = 0, polarisation = 0, dipole = 0, worst = 0;
    const auto g = gradient(mol,hf);
    // Interchanging all alpha and beta labels is arbitrary for localized H2.
    const double sign = mixed && populations[0]*hf.spin_populations[0] < 0 ? -1. : 1.;
    for (int i = 0; i < n; ++i) {
      q = std::max(q,std::abs(hf.charges[i]-charges[i]));
      polarisation = std::max(polarisation,std::abs(hf.spin_populations[i]-sign*populations[i]));
      for (int k = 0; k < 3; ++k) worst = std::max(worst,std::abs(g[i][k]-grad[i][k]));
    }
    for (int k = 0; k < 3; ++k) dipole = std::max(dipole,std::abs(hf.dipole[k]-mu[k]));
    s.check(label+" charge populations",q,2e-9);
    s.check(label+" spin populations",polarisation,3e-8);
    s.check(label+" dipole",dipole,2e-9,"e bohr");
    s.check(label+" analytic UHF gradient",worst,5e-9,"Eh/bohr");

    if (name == "H2+") {
      s.check("one-electron self-interaction cancellation",hf.energy-mol.nuclear_repulsion-hf.alpha.orbital_energies[0],1e-12);
      const Surface cation(elements,spin,charge);
      for (auto& p : x) p.y += 0.04;
      s.check("charged dipole translation",cation.solve(x).dipole[1]-0.04/nm,1e-11);
    }
    if (name == "water") {
      const auto rhf = el::rhf(mol,options.scf);
      s.check("closed-shell limit of UHF",hf.energy-rhf.energy,1e-11);
      for (std::size_t frozen = 0; frozen <= 2; ++frozen)
        s.check("closed-shell frozen-core UMP2 vs RMP2",ump2(mol,hf,frozen)-el::mp2(mol,rhf,frozen),1e-10);
    }
    if (mixed) {
      const auto ref = el::rhf(mol);
      const auto curve = frontier_rotation(mol,ref);
      s.check(label+" minimized frontier curve",curve.at(curve.minimum_angle())-hf.energy,2e-11);
      s.check(label+" two-electron CI vs PySCF",el::two_electron_ci(mol)-fci,1e-10);
      s.require(label+" variational bracket",fci <= hf.energy+1e-11 && hf.energy <= ref.energy+1e-11);
      const double r = atoms[1].position[0];
      s.require(label+" stability and solution agree",(r <= 2) == (curve.curvature() > 0) &&
                (r <= 2) == (hf.spin_squared < 1e-6));
      if (r == 9) {
        const auto atom = uhf(el::sto3g({{1,{}}}),1);
        s.check("separated fragment energies",hf.energy-2*atom.energy,2e-7);
        s.require("asymptotic spin contamination",hf.spin_squared > 0.99999);
      }
    }
    if (mixed || name == "O2") {
      const Surface potential(elements,spin,charge,true,options);
      const auto value = potential(x);
      s.check(label+" UMP2 total energy",value.energy/kj-(energy+ss+os),1e-10);
      s.check(label+" uncorrected reference",potential.solve(x).energy-energy,1e-10);
      double error = 0;
      for (int i = 0; i < n; ++i) for (int k = 0; k < 3; ++k)
        error = std::max(error,std::abs(value.forces[i][k]*nm/kj+mp2_grad[i][k]));
      s.check(label+" UMP2 force vs analytic response",error,2e-8,"Eh/bohr");
    }
    ++cases;
  }
  s.require("all fixture cases checked",cases == 18 && in.eof());
}

void stability(Suite& s) {
  auto in = reference("critical.txt");
  double expected;
  if (!(in >> expected)) throw std::runtime_error("missing critical separation");
  double lo = 2, hi = 2.5;
  for (int i = 0; i < 36; ++i) {
    const double r = (lo+hi)/2;
    const auto mol = el::sto3g({{1,{}},{1,{r,0,0}}});
    if (frontier_rotation(mol,el::rhf(mol)).curvature() > 0) lo = r;
    else hi = r;
  }
  s.check("Coulson-Fischer point vs numerical PySCF curvature",0.5*(lo+hi)-expected,2e-8,"bohr");

  const auto mol = el::sto3g({{1,{}},{1,{4,0,0}}});
  const auto symmetric = uhf(mol,0);
  Options opt;
  opt.mixing_angle = 0.6;
  const auto left = uhf(mol,0,opt);
  opt.mixing_angle = -0.6;
  const auto right = uhf(mol,0,opt);
  s.require("distinct stationary branches",symmetric.energy-left.energy > 0.17 && std::abs(symmetric.spin_squared) < 1e-10);
  s.check("two localized branches are degenerate",left.energy-right.energy,1e-12);
  s.require("localization exchanges the spin on each atom",std::abs(left.spin_populations[0]) > 0.95 &&
            std::abs(left.spin_populations[0]+right.spin_populations[0]) < 1e-10);
  const auto continued = uhf(mol,0,{},SpinDensity{left.alpha.density,left.beta.density});
  s.check("restart preserves spin density",continued.spin_populations[0]-left.spin_populations[0],2e-10);
}

void surface_checks(Suite& s) {
  const auto mol = el::sto3g({{8,{}},{1,{0,0,1.84}}});
  const auto up = uhf(mol,1), down = uhf(mol,-1);
  s.check("spin inversion",up.energy-down.energy,1e-11);
  s.check("spin-inverted UMP2",ump2(mol,up)-ump2(mol,down),1e-11);
  const Point at{0.45,-0.1,0.2};
  s.check("spin inversion at a point",spin_density(mol,up,at)+spin_density(mol,down,at),1e-10);

  const Surface field({8,1,1},1,1);
  geo::Positions x{{0.003,-0.02,0.01},{0.02,0.06,0.07},{0.04,-0.09,0.07}};
  const auto value = field(x);
  s.check("UHF energy-only API",value.energy-field.hartree(x)*geo::hartree_kj_mol,1e-8);
  geo::Vec3 net{}, torque{};
  for (std::size_t i = 0; i < x.size(); ++i) {
    net += value.forces[i];
    torque += cross(x[i]-x.front(),value.forces[i]);
  }
  s.check("UHF translation invariance",norm(net),2e-6,"kJ/mol/nm");
  s.check("UHF rotation invariance",norm(torque),2e-6,"kJ/mol");
  auto dilate = [&](double h) { auto q = x; for (auto& r : q) r *= std::exp(h); return field.energy(q); };
  constexpr double delta = 2e-5;
  s.check("virial vs energy derivative",value.virial+(dilate(delta)-dilate(-delta))/(2*delta),5e-5,"kJ/mol");
  auto shift = [&](double h) { auto q = x; q[1].y += h; return field.energy(q); };
  auto err = [&](double h) { return std::abs(value.forces[1].y+(shift(h)-shift(-h))/(2*h)); };
  s.check("central differences converge to analytic force",calx::verification::order(err(5e-4),err(2.5e-4))-2,0.01);
}

template<class F> bool rejects(F operation) {
  try { operation(); } catch (const std::exception&) { return true; }
  return false;
}

void errors(Suite& s) {
  const auto mol = el::sto3g({{1,{}},{1,{1.4,0,0}}});
  const auto hf = uhf(mol,0);
  s.require("odd spin parity",rejects([&] { (void)uhf(mol,1); }));
  s.require("spin exceeds electron count",rejects([&] { (void)uhf(mol,4); }));
  s.require("incompatible charge",rejects([] { (void)Surface({1},1,-2); }));
  s.require("empty molecule",rejects([] { (void)Surface({},0); }));
  s.require("unsupported atom",rejects([] { (void)Surface({11},1); }));
  s.require("rotation outside M_s=0",rejects([&] { Options o; o.mixing_angle = 0.4; (void)uhf(mol,2,o); }));
  s.require("incompatible guess",rejects([&] { (void)uhf(mol,0,{},SpinDensity{Matrix(1),Matrix(2)}); }));
  s.require("nonfinite guess",rejects([&] {
    auto d = hf.alpha.density;
    d(0,0) = std::numeric_limits<double>::quiet_NaN();
    (void)uhf(mol,0,{},SpinDensity{d,d});
  }));
  s.require("SCF failure prevents forces",rejects([&] {
    Options o;
    o.scf.maximum_iterations = 1;
    (void)Surface({1,1},0,0,false,o)(geo::Positions{{},{0.1,0,0}});
  }));
  s.require("frozen orbitals exceed pairs",rejects([&] { (void)ump2(mol,hf,2); }));
  s.require("vanishing MP2 gap",rejects([&] {
    auto flat = hf;
    flat.alpha.orbital_energies = flat.beta.orbital_energies = {0,0};
    (void)ump2(mol,flat);
  }));
  s.require("failed displaced UMP2 geometry aborts force",rejects([&] {
    Options o;
    o.step_nm = 0.08;
    (void)Surface({1,1},0,0,true,o)(geo::Positions{{},{0.08,0,0}});
  }));
}

int main() {
  Suite s;
  benchmarks(s);
  stability(s);
  surface_checks(s);
  errors(s);
  return s.done();
}
