#include <molecular_science/electronic/hartree_fock.hpp>
#include <molecular_science/electronic/huckel.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <numbers>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace molecular_science::electronic;
using calx::verification::Suite;

std::ifstream fixture(const char* name) {
  std::ifstream in(std::filesystem::path(MOLECULAR_SCIENCE_FIXTURES) / name);
  std::string heading;
  if (!std::getline(in,heading)) throw std::runtime_error("missing electronic fixture");
  return in;
}
double read_number(std::istream& in) {
  double x;
  if (!(in >> x)) throw std::runtime_error("incomplete electronic fixture");
  return x;
}

void compare_integrals(Suite& s, const Integrals& mol) {
  auto in = fixture("co_integrals.txt");
  const auto compare = [&](const Matrix& m) {
    double error = 0;
    for (std::size_t i = 0; i < m.n; ++i)
      for (std::size_t j = 0; j <= i; ++j)
        error = std::max(error,std::abs(m(i,j)-read_number(in)));
    return error;
  };
  s.check("CO overlaps",compare(mol.overlap),1e-12);
  s.check("CO kinetic integrals",compare(mol.kinetic),1e-11);
  s.check("CO attraction integrals",compare(mol.attraction),1e-11);
  for (const auto& a : mol.position) s.check("CO position integrals",compare(a),1e-12);
  double error = 0;
  for (double v : mol.packed) error = std::max(error,std::abs(v-read_number(in)));
  s.check("all 1540 distinct CO electron repulsion integrals",error,1e-11);
  s.require("complete integral reference",mol.packed.size() == 1540 && (in >> std::ws).eof());
}

// 6-31G for hydrogen, two s functions on each centre.
Integrals split_hydrogen(const std::vector<Nucleus>& atoms) {
  std::vector<Gaussian> basis;
  for (std::size_t i = 0; i < atoms.size(); ++i) {
    basis.push_back({i,Orbital::s,{{18.731137,0.0334946},{2.8253937,0.23472695},{0.6401217,0.81375733}}});
    basis.push_back({i,Orbital::s,{{0.1612778,1}}});
  }
  return build_integrals(atoms,basis);
}

void references(Suite& s) {
  auto file = fixture("molecules.txt");
  std::string line;
  int systems = 0;
  double e = 0, corr = 0, frozen = 0, ci = 0, moment = 0, rho = 0, charge_error = 0, eps = 0;
  double orthogonality = 0, idempotence = 0, residual = 0, charge_sum = 0;
  while (std::getline(file,line)) {
    std::istringstream row(line);
    std::string name,basis;
    int charge, count;
    if (!(row >> name >> basis >> charge >> count)) throw std::runtime_error("bad reference header");
    std::vector<Nucleus> atoms(count);
    for (auto& [z,r] : atoms) row >> z >> r[0] >> r[1] >> r[2];
    const auto mol = basis == "sto-3g" ? sto3g(atoms,charge) : split_hydrogen(atoms);
    const auto hf = rhf(mol);
    if (name == "CO") compare_integrals(s,mol);
    const auto take = [&](double& worst, double value) {
      if (!std::isfinite(value)) throw std::runtime_error("nonfinite result for "+name);
      worst = std::max(worst,std::abs(value-read_number(row)));
    };
    take(e,mol.nuclear_repulsion);
    take(e,hf.energy);
    take(corr,mp2(mol,hf));
    take(frozen,mp2(mol,hf,1));
    if (mol.electrons == 2) take(ci,two_electron_ci(mol));
    for (double v : hf.dipole) take(moment,v);
    take(rho,electron_density(mol,hf,{0.33,-0.51,0.72}));
    for (double q : hf.charges) take(charge_error,q);
    for (double v : hf.orbital_energies) take(eps,v);
    if (!(row >> std::ws).eof()) throw std::runtime_error("unexpected reference column");
    const auto& c = hf.coefficients;
    const auto& d = hf.density;
    const auto& overlap = mol.overlap;
    const auto identity = Matrix::identity(c.n);
    orthogonality = std::max(orthogonality,detail::largest(detail::transpose(c)*overlap*c-identity));
    idempotence = std::max(idempotence,detail::largest(d*overlap*d - 2*d));
    charge_sum = std::max(charge_sum,std::abs(std::accumulate(hf.charges.begin(),hf.charges.end(),0.0)-charge));
    auto eigen = hf.fock*c;
    const auto sc = overlap*c;
    for (std::size_t i = 0; i < c.n; ++i)
      for (std::size_t j = 0; j < c.n; ++j) eigen(i,j) -= sc(i,j)*hf.orbital_energies[j];
    residual = std::max(residual,detail::largest(eigen));
    ++systems;
  }
  s.require("15 closed-shell PySCF cases",systems == 15);
  s.check("nuclear and RHF total energies",e,1e-9,"Eh");
  s.check("all-electron MP2 correlation energies",corr,1e-8,"Eh");
  s.check("MP2 with one frozen occupied orbital",frozen,1e-8,"Eh");
  s.check("two-electron singlet full CI",ci,1e-9,"Eh");
  s.check("spin-summed density away from the nuclei",rho,1e-8);
  s.check("Mulliken atomic charges",charge_error,1e-8);
  s.check("molecular dipoles",moment,1e-8);
  s.check("canonical orbital energies",eps,1e-8);
  s.check("charges sum to total charge",charge_sum,1e-11);
  s.check("C^T S C = I",orthogonality,1e-11);
  s.check("closed-shell D S D = 2 D",idempotence,1e-11);
  s.check("F C = S C epsilon after rebuilding F",residual,1e-8);
}

template<class F> bool refused(F f) {
  try { f(); } catch (const std::logic_error&) { return true; }
  return false;
}

int main() {
  Suite s;
  const double a = 1.2;
  const Gaussian gs{0,Orbital::s,{{a,7}}}, gp{0,Orbital::px,{{a,1}}};
  const auto h = build_integrals({{2,{}}},{gs,gp});
  s.check("normalized primitive overlap",h.overlap(0,0)-1,1e-14);
  s.check("orthogonal s and p",h.overlap(0,1),0);
  s.check("primitive kinetic s",h.kinetic(0,0)-1.5*a,1e-14);
  s.check("primitive kinetic p",h.kinetic(1,1)-2.5*a,1e-14);
  s.check("primitive nuclear attraction",h.attraction(0,0)+4*std::sqrt(2*a/std::numbers::pi),1e-14);
  s.check("primitive Coulomb self energy",h.eri(0,0,0,0)-2*std::sqrt(a/std::numbers::pi),1e-14);
  s.check("odd parity repulsion",h.eri(1,1,0,1),0);
  s.check("s-p transition position",h.position[0](1,0)-0.5/std::sqrt(a),1e-14);
  references(s);

  const auto ion = sto3g({{2,{}},{1,{1.5,0,0}}},1);
  const auto transformed = sto3g({{1,{1.9,-0.8,0.5}},{2,{1,-2,0.5}}},1);
  const auto f = rhf(ion), moved = rhf(transformed);
  s.check("rigid motion and atom reordering",moved.energy-f.energy,1e-11);
  s.check("charge-dependent dipole translation",moved.dipole[0]-1-0.6*f.dipole[0],1e-9);
  s.check("nanometres to bohr",nucleus_nm(1,{bohr_nm,0,0}).position[0]-1,1e-15);
  const auto restart = rhf(ion,{},f.density);
  s.require("restart from converged density",restart.iterations == 2);
  const auto stretched = sto3g({{1,{}},{1,{8,0,0}}});
  const auto mean = rhf(stretched);
  const auto exact = two_electron_ci(stretched);
  s.require("stretched H2 has nonvariational MP2 energy",mean.energy+mp2(stretched,mean) < exact && exact < mean.energy);
  bool timeout = false;
  try { (void)rhf(ion,{1}); } catch (const std::runtime_error&) { timeout = true; }
  s.require("unconverged energy refused",timeout);
  s.require("odd electron count refused",refused([] { (void)rhf(sto3g({{1,{}}})); }));
  s.require("dependent basis refused",refused([&] { (void)rhf(build_integrals({{2,{}}},{gs,gs})); }));
  s.require("coincident nuclei refused",refused([] { (void)sto3g({{1,{}},{1,{}}}); }));
  s.require("invalid primitive refused",refused([] { (void)build_integrals({{2,{}}},{{0,Orbital::s,{{-1,1}}}}); }));
  s.require("unsupported element refused",refused([] { (void)sto3g({{11,{}}}); }));
  s.require("non-pair CI refused",refused([] { (void)two_electron_ci(sto3g({{4,{}}})); }));

  molecular_science::graphs::Molecule ring;
  ring.atoms.resize(6);
  for (std::size_t i = 0; i < 6; ++i) ring.bonds.push_back({i,(i+1)%6,int(1+i%2)});
  const auto benzene = huckel(ring,6);
  s.check("benzene spectrum",calx::verification::max_difference(benzene.orbital_energies,
                                                               std::array<double,6>{-2,-1,-1,1,1,2}),1e-14);
  s.check("benzene pi energy",benzene.energy+8,1e-14);
  s.check("benzene pi bond order",benzene.density(0,1)-2.0/3,1e-14);
  s.check("symmetric populations of the cation",huckel(ring,5).density(4,4)-5.0/6,1e-14);
  return s.done();
}
