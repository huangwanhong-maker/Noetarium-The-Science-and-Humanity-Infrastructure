#include <molecular_science/dft/kohn_sham.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace molecular_science::dft;
namespace me = molecular_science::electronic;

std::ifstream fixture(const char* name) {
  std::ifstream in(std::filesystem::path(MOLECULAR_SCIENCE_FIXTURES)/name);
  std::string heading;
  if (!std::getline(in,heading)) throw std::runtime_error("missing DFT reference");
  return in;
}

int main() {
  calx::verification::Suite s;
  int index;
  {
    auto in = fixture("lda.txt");
    double rho, e, v, energy_error = 0, potential_error = 0, derivative_error = 0;
    int rows = 0;
    while (in >> index >> rho >> e >> v) {
      const auto f = static_cast<Correlation>(index);
      const auto actual = lda(rho,f);
      energy_error = std::max(energy_error,std::abs(actual.energy-e));
      potential_error = std::max(potential_error,std::abs(actual.potential-v));
      const auto density_energy = [&](double x){ return x*lda(x,f).energy; };
      const double h = rho*1e-5;
      derivative_error = std::max(derivative_error,std::abs((density_energy(rho+h)-density_energy(rho-h))/(2*h)-v));
      ++rows;
    }
    s.require("three Libxc choices over thirteen density decades",in.eof() && rows == 30);
    s.check("Libxc energy per particle",energy_error,1e-12);
    s.check("Libxc potential",potential_error,1e-12);
    s.check("potential as derivative of density times energy",derivative_error,1e-8);
    s.check("vacuum potential",lda(0).potential,0);
  }
  auto in = fixture("rks.txt");
  std::string name;
  int charge,count,rows = 0;
  while (in >> name >> index >> charge >> count) {
    const auto f = static_cast<Correlation>(index);
    std::vector<me::Nucleus> atoms(count);
    for (auto& [z,r] : atoms) in >> z >> r[0] >> r[1] >> r[2];
    double energy, exc, homo;
    Point dipole;
    if (!(in >> energy >> exc >> dipole[0] >> dipole[1] >> dipole[2] >> homo))
      throw std::runtime_error("incomplete RKS reference");
    const auto mol = me::sto3g(atoms,charge);
    const auto result = rks(mol,{},f);
    const auto label = name+" functional "+std::to_string(index);
    s.check(label+" total energy",result.energy-energy,5e-6,"Eh");
    s.check(label+" E_xc",result.xc_energy-exc,5e-6,"Eh");
    s.check(label+" HOMO",result.orbital_energies[result.occupied-1]-homo,5e-6,"Eh");
    s.check(label+" dipole",calx::verification::max_difference(result.dipole,dipole),5e-6);
    s.check(label+" electron count",result.grid_electrons-mol.electrons,5e-6);
    if (name == "H2O" && index == 0) {
      const auto coarse = rks(mol,{20,8,16});
      const auto fine = rks(mol,{76,30,60});
      std::printf("  water errors %.8g %.8g %.8g\n",coarse.energy-energy,result.energy-energy,fine.energy-energy);
      s.require("refining the molecular quadrature improves water energy",
                std::abs(fine.energy-energy) < std::abs(result.energy-energy) &&
                std::abs(result.energy-energy) < std::abs(coarse.energy-energy));
      s.check("refined water energy against PySCF",fine.energy-energy,2e-7);
      for (auto& atom : atoms) {
        const auto [x,y,z] = atom.position;
        atom.position = {0.6*y+0.8*z, 0.8*y-0.6*z, -x};
      }
      const auto rotated = rks(me::sto3g(atoms,charge));
      s.check("rotation sensitivity on the default grid",rotated.energy-result.energy,5e-6);
      const MolecularGrid grid(mol,{24,10,20});
      const auto xc = grid.integrate(result.density);
      const double h = 1e-5;
      const double derivative = (grid.integrate((1+h)*result.density).energy -
                                 grid.integrate((1-h)*result.density).energy)/(2*h);
      s.check("integrated matrix is the discrete functional derivative",
              derivative-me::detail::inner(xc.potential,result.density),1e-7);
      s.check("energy double-counting correction",result.energy - mol.nuclear_repulsion -
              me::detail::inner(result.density,mol.kinetic+mol.attraction) -
              result.hartree_energy - result.xc_energy,1e-10);
    }
    ++rows;
  }
  s.require("complete PySCF comparison",rows == 8 && in.eof());
  bool refused = false;
  try { (void)lda(-1); } catch (const std::invalid_argument&) { refused = true; }
  s.require("negative density refused",refused);
  refused = false;
  try { (void)rks(me::sto3g({{2,{}}}),{0,0,0}); } catch (const std::invalid_argument&) { refused = true; }
  s.require("empty grid refused",refused);
  return s.done();
}
