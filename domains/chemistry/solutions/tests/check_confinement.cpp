#include <chemistry/solutions/confinement.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using namespace chemistry::solutions::surface;
using calx::verification::Suite;
namespace {
template <class F> bool rejects(F f) {
  try { f(); } catch (const std::exception&) { return true; }
  return false;
}

Electrolyte salt(double m = .01) { return {7.,{{m,+1},{m,-1}}}; }
Electrolyte mixed() { return {7.4,{{.006,1},{.009,-1},{.0025,2},{.001,-2}}}; }
const Surface wall{{{1.1e-6,1,{5.5,9.1}},{.4e-6,0,{7.7}}},-.0042,.65};
const Boundary a{wall}, b{wall,Control::potential,.020}, c{{},Control::potential,-.035};

void linear(Suite& s) {
  const auto fluid = salt();
  const double lambda = fluid.debye_length(), c0 = fluid.permittivity()/lambda;
  const double length = 2.1, width = length*lambda;
  const Boundary neutral{{},Control::potential,0};
  const auto zero = slit(fluid,width,neutral,neutral,{1024});
  s.check("uncharged slit pressure",zero.disjoining_pressure,0);
  s.check("uncharged field",zero.field[0],0);
  s.check("zero-field Stern-free diagonal response",zero.capacitance.value()[0][0]/c0-1/std::tanh(length),1e-6);
  s.check("zero-field cross capacitance",zero.capacitance.value()[1][0]/c0+1/std::sinh(length),1e-6);
  const double v = 1e-6;
  const Boundary plus{{},Control::potential,v}, minus{{},Control::potential,-v};
  const auto even = slit(fluid,width,plus,plus,{1024});
  const auto odd = slit(fluid,width,plus,minus,{1024});
  s.check("symmetric Debye-Huckel midpoint",even.potential[512]/v-1/std::cosh(.5*length),3e-7);
  s.check("antisymmetric midpoint field",odd.field[512]*lambda/v-1/std::sinh(.5*length),1e-6);
  const double pressure = .5*c0/lambda*v*v;
  s.check("weak equal-potential repulsion",even.disjoining_pressure/pressure-1/std::pow(std::cosh(.5*length),2),2e-6);
  s.check("weak opposite-potential attraction",odd.disjoining_pressure/pressure+1/std::pow(std::sinh(.5*length),2),2e-6);
  s.require("opposite signs mirror exactly at midpoint",std::abs(odd.potential[512]) < 1e-18);
  const Boundary stern{{{},0,.32},Control::potential,0};
  const auto cap = slit(fluid,width,stern,stern,{1024}).capacitance.value();
  const double sym = 1/(1/.32+1/(c0*std::tanh(.5*length)));
  const double anti = 1/(1/.32+std::tanh(.5*length)/c0);
  s.check("Stern common mode",cap[0][0]+cap[0][1]-sym,1e-7);
  s.check("Stern differential mode",cap[0][0]-cap[0][1]-anti,1e-7);
  const Boundary large{{{},0,1e18},Control::potential,.02}, pinned{{},Control::potential,.02};
  const auto finite = slit(fluid,width,large,large), infinite = slit(fluid,width,pinned,pinned);
  s.check("stiff compact limit charge",finite.plates[0].total_charge-infinite.plates[0].total_charge,1e-12);
  s.check("stiff compact limit derivative",finite.capacitance.value()[0][0]-infinite.capacitance.value()[0][0],1e-10);
  s.check("stiff compact balance",finite.charge_residual,1e-11);
  s.check("stiff compact voltage condition",finite.compact_residual,1e-13);
  s.check("uniform stiff compact balance",donnan(fluid,width,large,large).charge_residual,1e-13);
}

void overlap(Suite& s) {
  const double m = 1e-6;
  const auto fluid = salt(m);
  const double c_bulk = fluid.medium().solvent_density*m;
  const double width = 2e-9, q = -1e-6;
  const Boundary negative{{},Control::charge,q};
  const auto uniform = donnan(fluid,width,negative,negative);
  const double y = std::asinh(q/(faraday*width*c_bulk));
  s.check("Donnan 1:1 voltage",uniform.potential/fluid.thermal_voltage()-y,1e-14);
  s.check("Donnan osmotic pressure",uniform.disjoining_pressure/(2*faraday*fluid.thermal_voltage()*c_bulk)
          -(std::cosh(y)-1),1e-13);
  s.check("Donnan mobile salt product",uniform.concentrations[0]*uniform.concentrations[1]/(c_bulk*c_bulk)-1,1e-14);
  s.check("uniform partition neutrality",uniform.charge_residual,1e-17);
  const auto full = slit(fluid,width,negative,negative);
  s.check("strong overlap voltage",full.potential[128]/uniform.potential-1,2e-5);
  s.check("strong overlap pressure",full.disjoining_pressure/uniform.disjoining_pressure-1,3e-5);
  s.check("overlap charge balance",full.charge_residual,1e-14);
  const Boundary positive{{},Control::charge,-q};
  const auto balanced = donnan(fluid,width,negative,positive);
  const auto opposite = slit(fluid,width,negative,positive);
  s.check("opposite fixed charges give zero uniform pressure",balanced.disjoining_pressure,0);
  s.require("nonuniform calculation retains electrostatic attraction",opposite.disjoining_pressure < 0);

  // Formal low-salt scaling of the uniform model. At pH = pKa, wall
  // dissociation is proportional to exp(y) for large negative y.
  const auto dilute = salt(1e-7);
  const Boundary acid{{{{1e-7,0,{7.}}}}};
  const auto narrow = donnan(dilute,width,acid,acid);
  const auto wide = donnan(dilute,4*width,acid,acid);
  s.check("regulated low-salt inverse square-root pressure",narrow.disjoining_pressure/wide.disjoining_pressure-2,.01);
  s.check("regulated charge decreases with overlap",wide.plates[0].total_charge/narrow.plates[0].total_charge-2,.01);
  const auto exact = slit(dilute,width,acid,acid);
  s.check("regulated Donnan approximation vs finite gap",exact.disjoining_pressure/narrow.disjoining_pressure-1,.005);
  s.require("open-circuit walls lack a potential response matrix",!exact.capacitance);
  const auto compact = donnan(fluid,width,b,b);
  s.check("finite Stern at imposed potential",compact.plates[0].total_charge-
          wall.stern_capacitance*(b.value-compact.potential),1e-13);
}

void discretization(Suite& s) {
  const auto fluid = mixed();
  const auto coarse = slit(fluid,3e-9,a,b,{32}), medium = slit(fluid,3e-9,a,b,{64}),
             fine = slit(fluid,3e-9,a,b,{128}), reflected = slit(fluid,3e-9,b,a,{128});
  s.check("second-order disjoining pressure",
          (coarse.disjoining_pressure-medium.disjoining_pressure)/(medium.disjoining_pressure-fine.disjoining_pressure)-4,.02);
  s.check("stress defect converges quadratically",medium.pressure_deviation/fine.pressure_deviation-4,.02);
  s.check("integrated mobile and plate charge",fine.charge_residual,2e-12);
  s.check("maximum nodal flux residual",fine.maximum_residual,1e-12);
  double voltage = 0, field = 0, stress = 0;
  for (std::size_t j=0; j<=128; ++j) {
    voltage = std::max(voltage,std::abs(fine.potential[j]-reflected.potential[128-j]));
    field = std::max(field,std::abs(fine.field[j]+reflected.field[128-j]));
    stress = std::max(stress,std::abs(fine.pressure[j]-reflected.pressure[128-j]));
  }
  s.check("wall interchange preserves potential",voltage,1e-13);
  s.check("wall interchange reverses global field",field,1e-5);
  s.check("wall interchange preserves stress",stress,1e-6);
  const auto far = slit(fluid,20*fluid.debye_length(),a,a,{2048});
  const auto isolated = fluid.at_charge(wall);
  s.check("large separation isolated-wall limit",far.plates[0].potential-isolated.potential,5e-7);
  s.check("large separation pressure vanishes",far.disjoining_pressure,.01);
  const auto regulated = slit(fluid,2e-9,a,a);
  s.require("identical walls shift their protonation under overlap",
            std::abs(regulated.plates[0].sites.charge-isolated.sites.charge) > 1e-4);
}

void response(Suite& s) {
  const auto fluid = mixed();
  double error = 0, cross = 0;
  for (const auto& left : {b,c}) for (const auto& right : {b,c}) {
    const auto matrix = slit(fluid,3e-9,left,right).capacitance.value();
    cross = std::max(cross,std::abs(matrix[0][1]-matrix[1][0]));
    s.require("stable two-electrode susceptibility",matrix[0][1] < 0 && matrix[0][0] > 0 &&
              matrix[0][0]*matrix[1][1]-matrix[0][1]*matrix[1][0] > 0);
    for (int j=0; j<2; ++j) {
      const double step = 1e-6;
      auto shift = [&](double h) {
        auto x=left,y=right;
        (j ? y : x).value += h;
        return slit(fluid,3e-9,x,y).plates;
      };
      const auto plus = shift(step), minus = shift(-step);
      for (int i=0; i<2; ++i) {
        const double numerical = (plus[i].electronic_charge-minus[i].electronic_charge)/(2*step);
        error = std::max(error,std::abs(matrix[i][j]-numerical));
      }
    }
  }
  s.check("electrostatic reciprocity",cross,1e-12);
  s.check("full nonlinear capacitance matrix via voltage perturbations",error,2e-8);
}

void invalid(Suite& s) {
  const auto fluid = mixed();
  s.require("reject zero separation",rejects([&]{ slit(fluid,0,a,b); }));
  s.require("reject unbounded separation",rejects([&]{ donnan(fluid,INFINITY,a,b); }));
  s.require("need a midpoint",rejects([&]{ slit(fluid,2e-9,a,b,{7}); }));
  s.require("Donnan excludes pinned diffuse potential",rejects([&]{ donnan(fluid,3e-9,c,c); }));
  s.require("unphysical compact layer",rejects([&]{ slit(fluid,2e-9,{{{},0,-1}},b); }));
  s.require("ill-defined controls",rejects([&]{ slit(fluid,2e-9,{{},static_cast<Control>(999),0},b); }));
  s.require("nonfinite boundary",rejects([&]{ slit(fluid,2e-9,{{},Control::charge,NAN},b); }));
  s.require("Boltzmann range",rejects([&]{ slit(fluid,2e-9,{{},Control::potential,1e3},b); }));
  s.require("Newton iteration budget",rejects([&]{ slit(fluid,2e-9,a,a,{64,1,1e-13}); }));
  s.require("invalid correction tolerance",rejects([&]{ slit(fluid,2e-9,a,a,{64,80,0}); }));
}

void collocation(Suite& s) {
#ifdef CHEMISTRY_CACHE
  const auto fallback = std::filesystem::path(CHEMISTRY_CACHE);
#else
  auto root = std::filesystem::absolute(__FILE__);
  for (int i=0; i<5; ++i) root = root.parent_path();
  const auto fallback = root/"data/cache";
#endif
  const char* override_cache = std::getenv("SCIENCE_CACHE");
  const auto cache = override_cache ? std::filesystem::path(override_cache) : fallback;
  const auto path = cache/"confinement/reference.txt";
  if (!std::filesystem::exists(path)) {
    s.skip("optional SciPy comparison, run solutions/tests/fixtures/confinement.py");
    return;
  }
  std::ifstream in(path);
  std::string line;
  if (!std::getline(in,line) || !line.starts_with("# SciPy ") || !line.ends_with(" confined BVP")) {
    s.require("readable confined reference",false);
    return;
  }
  const std::vector<std::pair<Boundary,Boundary>> cases{{a,a},{a,b},{a,c},{b,c},{b,b},{c,c}};
  const auto fluid = mixed();
  double pressure = 0, extrapolated = 0, voltage = 0, charge = 0, excess = 0, cap = 0;
  for (std::size_t kind=0; kind<cases.size(); ++kind) for (double width : {2e-9,8e-9}) {
    if (!std::getline(in,line)) { s.require("complete confined references",false); return; }
    std::istringstream row(line);
    std::vector<double> v(kind<3 ? 18 : 22);
    for (auto& value : v) if (!(row >> value) || !std::isfinite(value)) {
      s.require("finite confinement fields",false);
      return;
    }
    if (!(row >> std::ws).eof() || v[0] != kind || v[1] != width) {
      s.require("valid confinement row",false);
      return;
    }
    const auto& [left,right] = cases[kind];
    const auto coarse = slit(fluid,width,left,right,{1024,80,1e-13});
    const auto fine = slit(fluid,width,left,right,{2048,80,1e-13});
    pressure = std::max(pressure,std::abs(fine.disjoining_pressure-v[2]));
    extrapolated = std::max(extrapolated,std::abs((4*fine.disjoining_pressure-coarse.disjoining_pressure)/3-v[2]));
    for (int i=0; i<2; ++i) {
      const auto& plate = fine.plates[i];
      voltage = std::max(voltage,std::abs(plate.potential-v[3+3*i]));
      charge = std::max({charge,std::abs(plate.total_charge-v[4+3*i]),std::abs(plate.electronic_charge-v[5+3*i])});
    }
    for (int i=0; i<5; ++i) voltage = std::max(voltage,std::abs(fine.potential[i*512]-v[9+i]));
    for (int i=0; i<4; ++i) excess = std::max(excess,std::abs(fine.excess[i]-v[14+i]));
    if (kind>=3) for (int i=0; i<4; ++i)
      cap = std::max(cap,std::abs(fine.capacitance.value()[i%2][i/2]-v[18+i]));
  }
  s.require("all twelve collocation cases",(in >> std::ws).eof() && !in.bad());
  s.check("SciPy pressure in Pa",pressure,.15);
  s.check("SciPy pressure in Pa after grid extrapolation",extrapolated,1e-4);
  s.check("SciPy voltages in V",voltage,1e-7);
  s.check("SciPy plate and electronic charges in C/m2",charge,2e-7);
  s.check("SciPy confined species excess in mol/m2",excess,2e-12);
  s.check("SciPy capacitance matrix in F/m2",cap,1e-5);
}

} // namespace

int main() {
  Suite s;
  linear(s);
  overlap(s);
  discretization(s);
  response(s);
  invalid(s);
  collocation(s);
  return s.done();
}
