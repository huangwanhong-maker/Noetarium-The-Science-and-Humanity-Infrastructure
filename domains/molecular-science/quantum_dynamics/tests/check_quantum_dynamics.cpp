#include <molecular_science/quantum_dynamics/born_oppenheimer.hpp>
#include <molecular_science/geometry/stationary.hpp>
#include <molecular_science/dynamics/integrate.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

namespace geo = molecular_science::geometry;
namespace md = molecular_science::dynamics;
using namespace molecular_science::quantum_dynamics;

std::ifstream reference(const char* path) {
  std::ifstream file(std::filesystem::path(MOLECULAR_SCIENCE_FIXTURES)/path);
  std::string line;
  if (!std::getline(file,line)) throw std::runtime_error("missing quantum dynamics fixture");
  return file;
}

void gradients(calx::verification::Suite& s) {
  auto in = reference("gradients.txt");
  std::string name, theory;
  int charge, count, cases = 0;
  // 2022 CODATA and exact Avogadro constant, independent of the C++ conversion.
  constexpr double kj = 4.3597447222060e-18 * 6.02214076e23 / 1000;
  constexpr double nm = 5.29177210544e-11 * 1e9;
  while (in >> name >> theory >> charge >> count) {
    const auto method = theory == "ci" ? Method::ci : theory == "rks" ? Method::rks :
                        theory == "mp2" ? Method::mp2 : Method::rhf;
    std::vector<int> elements(count);
    geo::Positions x(count), gradient(count);
    for (int i = 0; i < count; ++i) {
      in >> elements[i] >> x[i].x >> x[i].y >> x[i].z;
      x[i] *= nm;
    }
    double energy;
    in >> energy;
    for (auto& p : gradient) in >> p.x >> p.y >> p.z;
    if (!in) throw std::runtime_error("incomplete gradient fixture");
    const BornOppenheimer field(elements,method,charge);
    const auto value = field(x);
    const auto label = name+" "+theory;
    s.check(label+" energy and conversion",value.energy-kj*energy,method == Method::rks ? 0.001 : 1e-6,"kJ/mol");
    double worst = 0;
    geo::Vec3 net, torque;
    for (int i = 0; i < count; ++i) {
      worst = std::max(worst,norm(value.forces[i]+(kj/nm)*gradient[i]));
      net += value.forces[i];
      torque += cross(x[i]-x[0],value.forces[i]);
    }
    const double tol = method == Method::rks ? 0.02 : method == Method::mp2 ? 0.001 : 1e-4;
    s.check(label+" force vs analytic gradient",worst,tol,"kJ/mol/nm");
    s.check(label+" net force",norm(net),tol);
    s.check(label+" net torque",norm(torque),tol);
    if (method == Method::rhf && name == "H2") {
      for (int order : {2,4}) {
        const auto error = [&](double step) {
          const BornOppenheimer potential(elements,method,charge,{step,order});
          return norm(potential(x).forces[1]+(kj/nm)*gradient[1]);
        };
        const auto observed = calx::verification::order(error(0.001),error(0.0005));
        s.check("central-difference convergence order",observed-order,0.02);
      }
      auto scaled = [&](double delta) { auto r = x; for (auto& p : r) p *= std::exp(delta); return field.energy(r); };
      const double h = 1e-5;
      s.check("virial vs uniform scaling",value.virial+(scaled(h)-scaled(-h))/(2*h),1e-5);
      s.check("energy-only in hartree",field.hartree(x)-energy,1e-11);
    }
    ++cases;
  }
  s.require("complete analytic gradient reference",cases == 5 && in.eof());
}

template<class F> bool rejects(F operation) {
  try { operation(); } catch (const std::exception&) { return true; }
  return false;
}

int main() {
  calx::verification::Suite s;
  gradients(s);
  auto in = reference("h2.txt");
  double distance, energy, frequency, final_distance, final_velocity;
  if (!(in >> distance >> energy >> frequency >> final_distance >> final_velocity)) throw std::runtime_error("incomplete H2 reference");
  const geo::Structure h2{{1,1},{{0,0,0},{0.085,0,0}}};
  const BornOppenheimer field(h2.elements);
  const auto minimum = geo::minimise(field,h2.positions,1e-4,100,0.0005);
  const double r = norm(minimum.positions[1]-minimum.positions[0]);
  s.require("BFGS converged with small residual forces",minimum.converged && minimum.max_force < 1e-4);
  s.check("RHF stationary distance vs analytic gradient root",r-geo::bohr_nm*distance,2e-9,"nm");
  s.check("energy at the stationary point",minimum.energy/geo::hartree_kj_mol-energy,1e-10);
  const auto vibration = geo::vibrations(field,minimum.positions,h2.masses(),1e-5);
  const auto coarse = geo::vibrations(field,minimum.positions,h2.masses(),4e-5);
  s.require("five rigid motions removed",vibration.modes.size() == 1);
  s.check("stretch vs PySCF analytic Hessian",vibration.modes.at(0).wavenumber-frequency,0.002,"cm^-1");
  s.require("Hessian step refinement improves the frequency",
            std::abs(vibration.modes[0].wavenumber-frequency) < std::abs(coarse.modes[0].wavenumber-frequency));

  // A displaced bond oscillates at fixed total energy. Compare the same
  // physical interval with two step sizes and reverse both velocities.
  auto propagate = [&](double dt, std::size_t count) {
    md::State state{minimum.positions,geo::Positions(2),h2.masses()};
    state.x[1].x += 0.003;
    const auto start = state.x;
    const double initial = field.energy(start);
    double drift = 0;
    md::verlet(state,field,{dt},count,[&](auto, const auto&, const md::Energy& e) {
      drift = std::max(drift,std::abs(e.total()-initial));
    });
    s.check("isolated Born-Oppenheimer momentum",norm(md::momentum(state)),1e-8);
    const auto bond = state.x[1]-state.x[0];
    const double length_error = std::abs(norm(bond)-final_distance);
    const double speed_error = std::abs(dot(unit(bond),state.v[1]-state.v[0])-final_velocity);
    for (auto& v : state.v) v *= -1;
    md::verlet(state,field,{dt},count);
    s.check("reversed trajectory returns to initial positions",norm(start[1]-state.x[1]),1e-9,"nm");
    return std::array{drift,length_error,speed_error};
  };
  const auto large = propagate(0.0001,80), small = propagate(0.00005,160);
  s.check("Verlet total energy excursion",small[0],0.002,"kJ/mol");
  s.check("second order time integration",calx::verification::order(large[0],small[0])-2,0.05);
  s.check("8 fs bond length vs analytic-gradient DOP853",small[1],5e-6,"nm");
  s.check("8 fs radial velocity vs analytic-gradient DOP853",small[2],0.005,"nm/ps");
  s.require("step refinement improves the state",small[1] < large[1] && small[2] < large[2]);

  s.require("failed SCF cannot supply a force",rejects([&] {
    Options options;
    options.scf.maximum_iterations = 1;
    (void)BornOppenheimer(h2.elements,Method::rhf,0,options)(h2.positions);
  }));
  s.require("collision at a displaced sample aborts the entire stencil",rejects([&] {
    (void)BornOppenheimer(h2.elements,Method::rhf,0,{0.085,2})(h2.positions);
  }));
  s.require("invalid stencil rejected",rejects([&] { (void)BornOppenheimer(h2.elements,Method::rhf,0,{0,4}); }));
  s.require("atom count checked",rejects([&] { (void)field(geo::Positions(1)); }));
  s.require("open shell rejected",rejects([] { (void)BornOppenheimer({1}); }));
  s.require("CI restricted to electron pairs",rejects([] { (void)BornOppenheimer({8,1,1},Method::ci); }));
  return s.done();
}
