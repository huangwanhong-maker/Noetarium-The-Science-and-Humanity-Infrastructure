#include <chemistry/solutions/confinement.hpp>
#include <chemistry/solutions/transport.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <limits>
#include <numbers>
#include <sstream>
#include <string>

using namespace chemistry::solutions::transport;
namespace sf = chemistry::solutions::surface;
using calx::verification::Suite;
namespace {
template <class F> bool rejects(F f) {
  try { f(); } catch (const std::exception&) { return true; }
  return false;
}

constexpr double vt = gas_constant*298.15/faraday;
constexpr double eps = 78.37*sf::vacuum_permittivity;

Channel binary(std::size_t n=32) {
  return Channel(10e-9,{{1,1.3e-9},{-1,2.e-9}},Profiles(2,Vector(n+1,10.)));
}

Channel pore(std::size_t n) {
  Vector fixed(n+1);
  for (std::size_t j=0; j<=n; ++j)
    fixed[j] = -3*faraday*std::pow(std::sin(std::numbers::pi*j/n),2);
  return Channel(12e-9,{{1,1.2e-9},{-1,1.9e-9},{-2,.85e-9}},
                 {Vector(n+1,12.),Vector(n+1,8.),Vector(n+1,2.)},0.,0.,fixed);
}

void fluxes(Suite& s) {
  const Species ion{1,2e-9};
  const double dx = 4e-9;
  s.check("zero field is Fick diffusion",constant_field_flux(ion,3.,8.,0.,dx)+2.5,1e-14);
  s.check("neutral solute ignores field",constant_field_flux({0,2e-9},3.,8.,.8,dx)+2.5,1e-14);
  s.check("neutral solute avoids unneeded voltage scaling",constant_field_flux({0,2e-9},3.,8.,
          std::numeric_limits<double>::max(),dx)+2.5,1e-14);
  s.check("Nernst partition gives zero flux",constant_field_flux(ion,2.,7.,vt*std::log(2./7),dx),1e-14);
  s.check("strong positive drift argument",constant_field_flux(ion,2.,7.,1000*vt,dx)+3500,1e-11);
  s.check("strong negative drift argument",constant_field_flux(ion,2.,7.,-1000*vt,dx)-1000,1e-11);
  s.check("tiny voltage at equal concentrations",constant_field_flux(ion,2.,2.,vt*1e-18,dx)/1e-18+1,1e-14);
  // exp(-800) vanishes in double precision, while the product with
  // the concentration and its potential derivative remain representable.
  const double reference = 800*std::exp(std::log(1e100)-800);
  s.check("resolved barrier inflow",constant_field_flux(ion,1e100,0.,800*vt,dx)/reference-.5,1e-12);
  s.check("reversed barrier inflow",constant_field_flux(ion,0.,1e100,-800*vt,dx)/reference+.5,1e-12);
  s.check("resolved barrier derivative",detail::fitted(1e100,0.,800.).derivative/reference+799./800,1e-12);
  const double almost = std::nextafter(1.,2.), delta = almost-1;
  s.check("one-ulp Goldman imbalance",goldman_voltage({ion},{1.},{almost})/(vt*std::log1p(delta))+1,1e-13);
  s.check("positive mixing loss near equilibrium",double(detail::mixing_loss(1.,almost))/(delta*delta)-.5,1e-13);
  double reversal = 0, derivative = 0;
  for (double z : {-15.,-.02,-.008,0.,.005,.01,.3,15.}) {
    reversal = std::max(reversal,std::abs(constant_field_flux(ion,5.,3.,z*vt,dx)+
                                         constant_field_flux(ion,3.,5.,-z*vt,dx)));
    const auto f = detail::fitted(5.,3.,z);
    const double h = 1e-5;
    derivative = std::max(derivative,std::abs(f.derivative-
                    (detail::fitted(5.,3.,z+h).value-detail::fitted(5.,3.,z-h).value)/(2*h)));
  }
  s.check("flux reverses on interchanging nodes",reversal,1e-13);
  s.check("analytic flux derivative across zero",derivative,1e-8);
  const std::vector<Species> modes{{1,1.2e-9},{-1,2e-9},{1,.5e-9}};
  const Vector a{8.,10.,2.}, b{1.,5.,4.};
  const double drop = goldman_voltage(modes,a,b);
  double current = 0;
  for (std::size_t k=0; k<modes.size(); ++k)
    current += faraday*modes[k].charge*constant_field_flux(modes[k],a[k],b[k],drop,dx);
  s.check("Goldman monovalent reversal cancels all currents",current,1e-8);
  s.check("one-species Nernst limit",goldman_voltage({{-1,1e-9}},{1.},{4.})-vt*std::log(4.),1e-15);
}

void diffusion(Suite& s) {
  const double length = 25e-9, d = 1.7e-9, dt = 4e-9;
  const int n = 40;
  Vector c(n+1);
  for (int j=0; j<=n; ++j) c[j] = 4+2*std::cos(3*std::numbers::pi*j/n);
  Channel cell(length,{{0,d}},{c});
  const double amplitude = std::pow(1+4*dt*d*std::pow(std::sin(3*std::numbers::pi/(2*n))/cell.spacing(),2),-5);
  for (int i=0; i<5; ++i) cell.step(dt,{},{});
  double error = 0;
  for (int j=0; j<=n; ++j) error = std::max(error,std::abs(cell.state().concentrations[0][j]-4-(c[j]-4)*amplitude));
  s.check("exact discrete no-flux diffusion eigenmode",error,1e-12);
  s.check("half-volume endpoint inventory",cell.state().inventory[0]/length-4,1e-13);
  const double drop = .027;
  const auto r = cell.step(dt,{0},{drop});
  s.check("uniform dielectric displacement current",r.current*length*dt/(eps*drop)+1,1e-12);
  s.check("parallel plate charge",cell.state().charge[1]-eps*drop/length,1e-14);
  s.check("potential step energy balance",r.energy.value().residual,1e-16);
  s.check("initial polarization work at zero charge",r.energy.value().external_work,1e-18);
  s.check("dielectric field response spatially uniform",r.current_defect,2e-6);
}

void driven(Suite& s) {
  auto cell = binary();
  const double voltage = .035;
  const auto r = cell.steady({0,{10,10}},{voltage,{10,10}});
  const double conductivity = faraday*10*(1.3e-9+2e-9)/vt;
  s.check("Nernst-Einstein conductivity",r.current/(-conductivity*voltage/1e-8)-1,1e-12);
  s.check("steady reservoir work equals dissipation",r.reservoir_power-r.dissipation,1e-8);
  s.check("Ohmic power",r.reservoir_power+r.current*voltage,1e-8);
  s.require("steady state does not advance time",!r.energy && cell.state().time==0);
  const auto open = cell.step(2e-9,{.003,{11.,11.}},{.023,{7.,7.}});
  s.check("left reservoir endpoint",cell.state().concentrations[0].front()-11,0);
  s.check("right reservoir endpoint",cell.state().concentrations[1].back()-7,0);
  s.check("reservoir jump mass accounting",detail::norm(open.material_residual),1e-11);
  s.check("reservoir jump currents",open.current_defect,2e-6);
  s.check("reservoir work, electrode work and stored energy",open.energy.value().residual,1e-15);
  s.require("positive dissipation with through-flow",open.dissipation>0 && open.energy->numerical_loss>0);
  const auto gauge = cell;
  auto shifted = gauge;
  const auto shifted_run = shifted.step(1.e-9,{.2,{11.,11.}},{.22,{7.,7.}});
  const auto fixed_run = cell.step(1.e-9,{0,{11.,11.}},{.02,{7.,7.}});
  s.check("potential reference shift leaves currents invariant",shifted_run.current-fixed_run.current,1e-6);
  s.check("potential reference shift preserves work balance",shifted_run.energy->residual,1e-14);
  const auto previous = cell.state();
  const double reversal = cell.reversal({10.,10.},{5.,5.},-.04,.04);
  s.require("reversal leaves original channel untouched",previous.potential==cell.state().potential &&
            previous.concentrations==cell.state().concentrations);
  s.check("zero net current at PNP reversal",cell.steady({0,{10.,10.}},{reversal,{5.,5.}}).current,1e-5);
  s.require("self-consistency changes the constant-field result",
            std::abs(reversal-goldman_voltage(cell.species(),{10.,10.},{5.,5.})) > 2e-5);
}

void charging(Suite& s) {
  auto cell = binary(64);
  const double dt = 1e-9;
  const auto original = cell.state();
  double integrated = 0, mass = 0, free_error = 0, current = 0, charge = 0, terminal_flux = 0;
  bool monotone = true;
  for (int i=0; i<50; ++i) {
    const auto r = cell.step(dt,{0},{.04});
    const auto& end = cell.state();
    integrated += r.current*dt;
    monotone &= r.energy->free_energy_change<0 && r.dissipation>0 && r.energy->numerical_loss>=0;
    free_error = std::max(free_error,std::abs(r.energy->residual));
    current = std::max(current,r.current_defect);
    charge = std::max(charge,std::abs(end.charge_residual));
    for (int k=0; k<2; ++k) {
      mass = std::max(mass,std::abs(end.inventory[k]/original.inventory[k]-1));
      terminal_flux = std::max({terminal_flux,std::abs(r.flux[k].front()),std::abs(r.flux[k].back())});
    }
  }
  s.require("closed capacitor free energy and dissipation",monotone);
  s.check("closed species inventories",mass,1e-12);
  s.check("blocking species fluxes",terminal_flux,0);
  s.check("displacement plus ionic current conserved",current,1e-6);
  s.check("closed global charge",charge,1e-13);
  s.check("integrated current matches electrode charge",integrated-cell.state().charge[0],1e-14);
  s.check("numerical and physical dissipation ledger",free_error,1e-16);

  const sf::Electrolyte bulk(7.,{{.01,1},{.01,-1},{.004,2},{.008,-1}});
  auto pnp = Channel::from_bulk(bulk,{1e-9,1.4e-9,1.7e-9,1.3e-9},8e-9,64);
  Vector feed;
  for (const auto& row : pnp.state().concentrations) feed.push_back(row[0]);
  const auto no_flux = pnp.steady({0,feed},{.024});
  const auto pb = sf::slit(bulk,8e-9,{{},sf::Control::potential,0},{{},sf::Control::potential,.024},{64});
  double error = 0, concentration = 0;
  for (std::size_t j=0; j<=pnp.intervals(); ++j) {
    error = std::max(error,std::abs(pb.potential[j]-pnp.state().potential[j]));
    for (std::size_t k=0; k<feed.size(); ++k) {
      const double expected = feed[k]*std::exp(-bulk.ions()[k].charge*pb.potential[j]/vt);
      concentration = std::max(concentration,std::abs(pnp.state().concentrations[k][j]-expected));
    }
  }
  s.check("stationary PNP vs nonlinear Poisson-Boltzmann",error,1e-11);
  s.check("Boltzmann partition profiles",concentration,1e-9);
  s.check("zero-flux multivalent dissipation",no_flux.dissipation,1e-18);
  s.check("right electrode includes endpoint space charge",pnp.state().charge[1]-pb.plates[1].total_charge,1e-12);
}

void invalid(Suite& s) {
  auto sample = binary();
  const auto initial = sample.state();
  s.require("positive diffusion",rejects([]{ Channel bad(1,{{1,0}},{{1,1,1}}); }));
  s.require("strictly positive mobile concentrations",rejects([]{ Channel bad(1,{{1,1}},{{1,0,1}}); }));
  s.require("wrong charge grid",rejects([]{ Channel bad(1,{{1,1}},{{1,1,1}},0,0,{1,2}); }));
  s.require("invalid interval count",rejects([]{
    const sf::Electrolyte fluid(7.,{{.01,1},{.01,-1}});
    Channel::from_bulk(fluid,{1e-9,1e-9},2e-9,std::numeric_limits<std::size_t>::max());
  }));
  s.require("negative dt",rejects([&]{ sample.step(-1,{0},{0}); }));
  s.require("invalid reservoir count",rejects([&]{ sample.step(.1,{0,{3}},{0}); }));
  s.require("nonfinite voltage",rejects([&]{ sample.step(.1,{NAN},{0}); }));
  s.require("blocking steady state needs inventory constraints",rejects([&]{ sample.steady({0},{.1}); }));
  s.require("no Goldman shortcut for multivalent ions",rejects([]{ goldman_voltage({{2,1}},{1},{2}); }));
  s.require("unbracketed voltage",rejects([&]{ sample.reversal({10,10},{10,10},.01,.02); }));
  s.require("iteration failure",rejects([&]{ sample.step(1e-9,{0},{.08},{1e-13,1}); }));
  s.require("failed steps preserve original state",sample.state().time==initial.time &&
            sample.state().concentrations==initial.concentrations && sample.state().potential==initial.potential);
}

void scipy(Suite& s) {
#ifdef CHEMISTRY_CACHE
  const auto fallback = std::filesystem::path(CHEMISTRY_CACHE);
#else
  auto root = std::filesystem::absolute(__FILE__);
  for (int i=0; i<5; ++i) root = root.parent_path();
  const auto fallback = root/"data/cache";
#endif
  const char* override_cache = std::getenv("SCIENCE_CACHE");
  const auto cache = override_cache ? std::filesystem::path(override_cache) : fallback;
  const auto path = cache/"transport/reference.txt";
  if (!std::filesystem::exists(path)) {
    s.skip("optional SciPy comparison, run solutions/tests/fixtures/transport.py");
    return;
  }
  std::ifstream in(path);
  std::string line;
  if (!std::getline(in,line) || !line.starts_with("# SciPy ") || !line.ends_with(" PNP")) {
    s.require("readable PNP reference",false);
    return;
  }
  auto read = [&](Vector& v) {
    if (!std::getline(in,line)) return false;
    std::istringstream row(line);
    for (auto& value : v) if (!(row>>value) || !std::isfinite(value)) return false;
    return (row >> std::ws).eof();
  };
  const Vector left{12.,8.,2.}, right{8.,4.,2.};
  auto sample = pore(512), coarse = pore(256);
  double charge = 0, concentration = 0, flux = 0, current = 0, voltage = 0, extrapolated = 0;
  for (double v : {-.035,0.,.045}) {
    Vector values(27);
    if (!read(values) || v!=values[0]) { s.require("complete steady PNP row",false); return; }
    const auto r = sample.steady({0,left},{v,right});
    const auto r0 = coarse.steady({0,left},{v,right});
    current = std::max(current,std::abs(r.current-values[1]));
    extrapolated = std::max(extrapolated,std::abs((4*r.current-r0.current)/3-values[1]));
    for (int k=0; k<3; ++k) flux = std::max(flux,std::abs(r.flux[k].front()-values[k+2]));
    for (int j=0; j<2; ++j) charge = std::max(charge,std::abs(sample.state().charge[j]-values[j+5]));
    for (int j=0; j<5; ++j) {
      voltage = std::max(voltage,std::abs(sample.state().potential[j*128]-values[7+j]));
      for (int k=0; k<3; ++k)
        concentration = std::max(concentration,std::abs(sample.state().concentrations[k][j*128]-values[12+5*k+j]));
    }
  }
  s.check("SciPy steady current, A/m2",current,.08);
  s.check("SciPy grid-extrapolated current, A/m2",extrapolated,1e-4);
  s.check("SciPy steady mobile fluxes",flux,1e-6);
  s.check("SciPy electrode charges",charge,2e-8);
  s.check("SciPy steady potential",voltage,1e-8);
  s.check("SciPy steady concentrations",concentration,1e-5);
  Vector reversal(1), reference(17);
  if (!read(reversal) || !read(reference) || reference[0]!=8e-9) {
    s.require("complete reversal and transient references",false);
    return;
  }
  s.check("SciPy continuous current reversal in charged pore",sample.reversal(left,right,-.04,.04)-reversal[0],2e-9);
  const auto transient = [&](int n) {
    auto cell = binary(24);
    double integrated = 0;
    const double dt = reference[0]/n;
    for (int i=0; i<n; ++i) integrated += cell.step(dt,{0},{.04}).current*dt;
    Vector values{cell.state().time,integrated};
    for (int j=0; j<=24; j+=6) values.push_back(cell.state().potential[j]);
    for (const auto& ion : cell.state().concentrations) for (int j=0; j<=24; j+=6) values.push_back(ion[j]);
    return values;
  };
  const auto x = transient(200), y = transient(400);
  s.check("first-order time refinement vs DOP853",(x[1]-reference[1])/(y[1]-reference[1])-2,.02);
  s.check("time-extrapolated electrode charge",2*y[1]-x[1]-reference[1],2e-8);
  voltage = concentration = 0;
  for (std::size_t j=2; j<reference.size(); ++j) {
    auto& maximum = j<7 ? voltage : concentration;
    maximum = std::max(maximum,std::abs(2*y[j]-x[j]-reference[j]));
  }
  s.check("DOP853 extrapolated potential",voltage,1e-7);
  s.check("DOP853 extrapolated concentrations",concentration,1e-4);
  s.require("complete PNP comparison",(in >> std::ws).eof() && !in.bad());
}
} // namespace

int main() {
  Suite s;
  fluxes(s);
  diffusion(s);
  driven(s);
  charging(s);
  invalid(s);
  scipy(s);
  return s.done();
}
