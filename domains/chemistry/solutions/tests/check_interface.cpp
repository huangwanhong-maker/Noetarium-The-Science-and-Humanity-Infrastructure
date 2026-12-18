#include <chemistry/solutions/interface.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <limits>
#include <numeric>
#include <sstream>
#include <string>

using namespace chemistry::solutions;
using namespace chemistry::solutions::surface;
using calx::verification::Suite;
namespace {
template <class F> bool rejects(F f) {
  try { f(); } catch (const std::exception&) { return true; }
  return false;
}

Electrolyte mixed(double ph) {
  return {ph,{{.006,1},{.009,-1},{.0025,2},{.001,-2}}};
}

Surface sites() {
  return {{{1.1e-6,1,{5.5,9.1}},{.4e-6,0,{7.7}}},-.0042,.65};
}

void gouy_chapman(Suite& s) {
  const Electrolyte salt(7,{{.01,1},{.01,-1},{.02,0}});
  const auto vt = salt.thermal_voltage(), lambda = salt.debye_length();
  const auto c0 = salt.permittivity()/lambda;
  s.check("Debye length in 10 mM water, nm",lambda*1e9-3.044,.01);
  s.check("uncharged differential capacitance",salt.diffuse(0).capacitance/c0-1,1e-14);
  s.check("infinitesimal linear screening",salt.diffuse(1e-20).charge/1e-20/c0-1,1e-14);
  double potential = 0, charge = 0, cap = 0, excess = 0, inversion = 0;
  for (double u : {-9.,-1.,-1e-12,0.,1e-10,.01,1.,7.}) {
    const double v = vt*u;
    const auto layer = salt.diffuse(v);
    charge = std::max(charge,std::abs(layer.charge-2*c0*vt*std::sinh(u/2)));
    cap = std::max(cap,std::abs(layer.capacitance-c0*std::cosh(u/2)));
    const auto plane = salt.at_charge({},layer.charge);
    inversion = std::max(inversion,std::abs(plane.potential-v));
    for (double r : {0.,1e-4,.1,1.,2.,8.,33.99,40.,1000.}) {
      const auto p = salt.profile(v,lambda*r);
      const double expected = 4*std::atanh(std::tanh(u/4)*std::exp(-r));
      potential = std::max(potential,std::abs(p.potential/vt-expected));
    }
    const auto g = salt.excess(v);
    for (int i = 0; i<3; ++i) {
      const auto [m,z] = salt.ions()[i];
      const double expected = 2*salt.medium().solvent_density*m*lambda*std::expm1(-z*u/2);
      excess = std::max(excess,std::abs(g[i]-expected));
    }
  }
  s.check("symmetric electrolyte profiles, thermal units",potential,2e-11);
  s.check("Grahame charge",charge,1e-13);
  s.check("Gouy-Chapman differential capacitance",cap,1e-11);
  s.check("inverse Grahame relation",inversion,1e-14);
  s.check("individual coion and counterion excess, mol/m2",excess,1e-17);
  const double v = .09;
  s.check("bare electrocapillary integral",salt.tension_change({},0,v)+4*c0*vt*vt*(std::cosh(v/(2*vt))-1),1e-14);
  s.check("reversed electrocapillary interval",salt.tension_change({},v,0)+salt.tension_change({},0,v),1e-14);
}

void general_electrolyte(Suite& s) {
  const auto bulk = mixed(6.8);
  const double lambda = bulk.debye_length(), eps = bulk.permittivity();
  const double vt = bulk.thermal_voltage(), solvent = bulk.medium().solvent_density;
  double pressure = 0, gauss = 0, rho_error = 0, gradient = 0, balance = 0, contact = 0;
  for (double v : {-.075,-.025,.025,.075}) {
    const auto excess = bulk.excess(v);
    double q = bulk.diffuse(v).charge;
    for (std::size_t i = 0; i < excess.size(); ++i) q += faraday*bulk.ions()[i].charge*excess[i];
    balance = std::max(balance,std::abs(q));
    contact = std::max(contact,std::abs(eps*bulk.profile(v,0).field-bulk.diffuse(v).charge));
    for (double r : {.02,.1,.5,1.,2.,4.}) {
      const auto p = bulk.profile(v,r*lambda);
      double rho = 0, osmotic = 0;
      for (std::size_t i = 0; i < p.concentrations.size(); ++i) {
        rho += faraday*p.concentrations[i]*bulk.ions()[i].charge;
        osmotic += vt*faraday*(p.concentrations[i]-solvent*bulk.ions()[i].amount);
      }
      const double dx = 1e-5*lambda;
      const auto left = bulk.profile(v,r*lambda-dx), right = bulk.profile(v,r*lambda+dx);
      pressure = std::max(pressure,std::abs(osmotic-.5*eps*p.field*p.field));
      rho_error = std::max(rho_error,std::abs(rho-p.charge_density));
      gauss = std::max(gauss,std::abs(eps*(right.field-left.field)/(2*dx)-rho));
      gradient = std::max(gradient,std::abs((right.potential-left.potential)/(2*dx)+p.field));
    }
  }
  s.check("total diffuse excess charge neutralizes wall",balance,1e-13);
  s.check("contact field equals supported charge",contact,1e-14);
  s.check("osmotic minus Maxwell pressure, Pa",pressure,1e-6);
  s.check("charge from all species, C/m3",rho_error,1e-5);
  s.check("Gauss law finite differences, C/m3",gauss,30.);
  s.check("gradient of potential finite differences, V/m",gradient,10.);
  const Electrolyte asymmetric(7,{{.001,2},{.002,-1}});
  s.require("valence asymmetry changes polarity response",
            asymmetric.diffuse(-.04).capacitance > asymmetric.diffuse(.04).capacitance);
}

void regulation(Suite& s) {
  const auto wall = sites();
  const auto bulk = mixed(7.4);
  const auto p = bulk.at_charge(wall);
  s.check("open-circuit charge balance",p.charge_residual,1e-13);
  s.check("surface charge components",p.diffuse.charge-p.sites.charge-wall.fixed_charge,1e-13);
  s.check("compact potential drop",p.potential-p.diffuse_potential-p.diffuse.charge/wall.stern_capacitance,1e-15);
  s.check("compact and diffuse in series",1/p.electrostatic_capacitance-1/p.diffuse.capacitance-1/wall.stern_capacitance,1e-13);
  s.check("site response in parallel",p.differential_capacitance-p.electrostatic_capacitance-p.sites.capacitance,1e-13);
  const auto& f = p.sites.fractions[0];
  s.check("amphoteric site material balance",f[0]+f[1]+f[2]-1,1e-14);
  s.check("first intrinsic dissociation",std::log10(f[1]/f[0])+5.5-p.ph,1e-13);
  s.check("second intrinsic dissociation",std::log10(f[2]/f[1])+9.1-p.ph,1e-13);
  s.check("electrochemical proton balance",p.ph-bulk.ph()-p.potential/(bulk.thermal_voltage()*std::numbers::ln10),1e-14);
  const auto changed = bulk.at_potential(wall,.03);
  s.check("charge and potential boundary inversion",bulk.at_charge(wall,changed.electronic_charge).potential-.03,1e-14);
  const double h = 1e-6;
  const auto plus = bulk.at_potential(wall,.03+h), minus = bulk.at_potential(wall,.03-h);
  s.check("partial electronic differential capacitance",
          (plus.electronic_charge-minus.electronic_charge)/(2*h)-changed.differential_capacitance,1e-8);
  s.check("surface state capacitance derivative",
          (plus.sites.charge-minus.sites.charge)/(2*h)+changed.sites.capacitance,1e-8);
  s.check("Lippmann derivative",
          bulk.tension_change(wall,.03-h,.03+h)/(2*h)+changed.electronic_charge,1e-10);
  const double dp = 1e-4;
  const double slope = (mixed(7.4+dp).at_charge(wall).potential-mixed(7.4-dp).at_charge(wall).potential)/(2*dp);
  s.check("fixed screening pH derivative",slope-p.dpotential_dph,1e-9);
  s.require("sensitivity between zero and Nernst limit",slope < 0 && -slope < bulk.thermal_voltage()*std::numbers::ln10);

  const Surface symmetric{{{1e-6,1,{4,10}}},0,.2};
  const auto pzc = mixed(7.).at_charge(symmetric);
  s.check("symmetric amphoteric point of zero charge",pzc.potential,1e-15);
  s.check("fluctuation capacitance at zero charge",
          pzc.sites.capacitance-faraday*1e-6*(2./1002)/bulk.thermal_voltage(),1e-14);
  const auto positive = mixed(4.).at_charge(symmetric), negative = mixed(10.).at_charge(symmetric);
  s.require("protonation and deprotonation reverse polarity",positive.potential > 0 && negative.potential < 0);
  const Surface acid{{{2e-6,0,{7.}}},0,.3};
  const auto regulated = mixed(7.).at_charge(acid);
  s.require("self-potential suppresses release",regulated.ph < 7 && regulated.sites.fractions[0][1] < .5);
}

void coupled(Suite& s) {
  const Mixture mix{{{.02,0,{4.76}}},{{.01,1},{.002,2},{.004,-1}}};
  const Conditions c{Model::davies,CarbonateReservoir{12e-6,6.35,10.33}};
  const Titrant base{.05,Reagent::base};
  const auto bulk = Electrolyte::from_solution(mix,c);
  const auto sample = buffer_response(mix,c);
  s.check("closed and open ionic strength transfer",bulk.ionic_strength()-sample.solution.strength,1e-14);
  s.check("activity pH transfers to wall",bulk.ph()-sample.solution.ph,1e-13);
  const auto point = titrate(mix,base,.19,c);
  const auto after = Electrolyte::from_titration(mix,base,.19,c);
  s.check("dose spectator and inventory dilution",after.ionic_strength()-point.buffer.solution.strength,1e-14);
  s.check("titration pH transfer",after.ph()-point.buffer.solution.ph,1e-13);
  s.require("all protonation states retained",after.ions().size()==11);
  s.require("reaction potential responds to titration",after.at_charge(sites()).potential < bulk.at_charge(sites()).potential);
  const auto water = Electrolyte::from_solution({});
  s.check("self-ionization determines water screening",water.ionic_strength()-1e-7,1e-20);
}

void invalid(Suite& s) {
  const auto water = mixed(7.);
  s.require("reject net mobile charge",rejects([]{ Electrolyte(7,{{.1,1},{.099,-1}}); }));
  s.require("reject negative amounts",rejects([]{ Electrolyte(7,{{-.1,1},{-.1,-1}}); }));
  s.require("empty electrolyte",rejects([]{ Electrolyte(7,{}); }));
  s.require("zero permittivity",rejects([]{ Electrolyte(7,{{.1,1},{.1,-1}},{298.,0.,997.}); }));
  s.require("nonpositive Stern capacitance",rejects([&]{ water.at_charge({{},0,-1}); }));
  s.require("unknown intrinsic pKa",rejects([&]{ water.at_charge({{{1e-6,0,{NAN}}}}); }));
  s.require("nonpositive site inventory",rejects([&]{ water.at_charge({{{0,0,{7.}}}}); }));
  s.require("Boltzmann range guarded",rejects([&]{ water.diffuse(100); }));
  s.require("negative distance",rejects([&]{ water.profile(.03,-1e-10); }));
  s.require("nonfinite boundary",rejects([&]{ water.at_potential({},INFINITY); }));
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
  const auto path = cache/"interface/reference.txt";
  if (!std::filesystem::exists(path)) {
    s.skip("optional SciPy comparison, run solutions/tests/fixtures/interface.py");
    return;
  }
  std::ifstream in(path);
  std::string line;
  if (!std::getline(in,line) || !line.starts_with("# SciPy ") || !line.ends_with(" planar BVP")) {
    s.require("readable planar reference",false);
    return;
  }
  double voltage = 0, charge = 0, cap = 0, profile = 0, excess = 0, screening = 0;
  constexpr std::array<double,6> distances{0.,.1,1.,3.,8.,18.};
  for (double ph : {4.,7.4,10.}) for (double electronic : {-.03,0.,.03}) {
    if (!std::getline(in,line)) { s.require("complete planar references",false); return; }
    std::istringstream row(line);
    std::array<double,18> v{};
    for (auto& value : v) if (!(row >> value) || !std::isfinite(value)) {
      s.require("finite planar reference fields",false);
      return;
    }
    if (!(row >> std::ws).eof() || ph!=v[0] || electronic!=v[1] || v[2]<=0 || v[6]<=0 || v[7]<=0) {
      s.require("valid planar cache row",false);
      return;
    }
    const auto bulk = mixed(ph);
    const auto plane = bulk.at_charge(sites(),electronic);
    screening = std::max(screening,std::abs(bulk.debye_length()/v[2]-1));
    voltage = std::max({voltage,std::abs(plane.potential-v[3]),std::abs(plane.diffuse_potential-v[4])});
    charge = std::max(charge,std::abs(plane.diffuse.charge-v[5]));
    cap = std::max({cap,std::abs(plane.differential_capacitance-v[6]),std::abs(plane.diffuse.capacitance-v[7])});
    for (std::size_t i=0; i<distances.size(); ++i) {
      const auto p = bulk.profile(plane.diffuse_potential,v[2]*distances[i]);
      profile = std::max(profile,std::abs(p.potential-v[8+i]));
    }
    const auto g = bulk.excess(plane.diffuse_potential);
    for (std::size_t i=0; i<g.size(); ++i) excess = std::max(excess,std::abs(g[i]-v[14+i]));
  }
  s.require("all nine SciPy boundary-value problems",(in >> std::ws).eof() && !in.bad());
  s.check("SciPy constants Debye length",screening,1e-12);
  s.check("collocation plane voltages",voltage,1e-10);
  s.check("collocation supported charge",charge,1e-10);
  s.check("collocation differential capacitances",cap,1e-7);
  s.check("collocation diffuse potential profiles",profile,1e-10);
  s.check("collocation individual species excess",excess,1e-14);
}

} // namespace

int main() {
  Suite s;
  gouy_chapman(s);
  general_electrolyte(s);
  regulation(s);
  coupled(s);
  invalid(s);
  collocation(s);
  return s.done();
}
