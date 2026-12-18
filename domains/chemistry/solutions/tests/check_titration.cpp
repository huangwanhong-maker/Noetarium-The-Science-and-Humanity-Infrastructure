#include <chemistry/solutions/titration.hpp>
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

using namespace chemistry::solutions;
using calx::verification::Suite;
namespace {
constexpr double ln10 = std::numbers::ln10;
template<class F> bool rejects(F f) {
  try { f(); } catch (const std::exception&) { return true; }
  return false;
}

void capacities(Suite& s) {
  const auto water = buffer_response({});
  s.check("pure-water buffer index",water.base_capacity/(ln10*2e-7)-1,1e-13);
  s.require("no closed acid or open reservoir",water.dph_dpka.empty() && !water.carbonate && !water.dph_dlog_co2);
  const auto mono = buffer_response({{{.1,0,{7.}}},{{.05,1}}});
  s.check("ideal half-neutralization",mono.solution.ph-7,1e-13);
  s.check("Van Slyke monoprotic maximum plus water",mono.base_capacity-ln10*(.025+2e-7),1e-14);
  s.check("ideal acid and base symmetry",mono.acid_capacity-mono.base_capacity,1e-14);
  s.check("buffer response to pKa",mono.dph_dpka[0][0]-.025/(.025+2e-7),1e-14);
  s.check("ideal indifferent salt",mono.dph_dsalt,1e-15);
  const auto trace = buffer_response({{{.1,0,{-18.}}},{{.1,1}}});
  s.check("trace undissociated species retained in sensitivity",trace.dph_dpka[0][0]/5e-20-1,1e-12);
  const auto poly = buffer_response({{{.024,1,{7.,7.,7.}}},{{.012,1}}});
  s.check("four equipopulous states",poly.solution.ph-7,1e-13);
  s.check("polyprotic charge variance",poly.fixed_strength_capacity-ln10*(1.25*.024+2e-7),1e-14);
  const auto& g = poly.dph_dpka[0];
  s.check("common pKa shift",g[0]+g[1]+g[2]-.03/(.03+2e-7),1e-13);
  s.check("reflection of successive constants",g[0]-g[2],1e-13);
}

void dilution(Suite& s) {
  const Titrant base{.08,Reagent::base}, acid{.08,Reagent::acid};
  const Mixture sample{{},{{.02,-1}}};
  const double x = .15;
  const auto p = titrate(sample,base,x);
  const double excess = (.02-.08*x)/(1+x);
  const double roots = std::hypot(excess,2e-7);
  s.check("strong acid with dilution and water",p.buffer.solution.ph+std::log10(.5*(excess+roots)),1e-13);
  s.check("analytic slope with dilution",p.dph_ddose-.10/((1+x)*(1+x)*ln10*roots),1e-12);
  s.check("dynamic and intrinsic capacities differ",p.dynamic_capacity.value()-.8*p.buffer.base_capacity,1e-13);
  const auto mirror = titrate({{},{{.02,1}}},acid,x);
  s.check("opposite titration pH",p.buffer.solution.ph+mirror.buffer.solution.ph-14,1e-13);
  s.check("opposite titration slope",p.dph_ddose+mirror.dph_ddose,1e-12);
  s.check("signed base equivalents",p.dynamic_capacity.value()-mirror.dynamic_capacity.value(),1e-13);
  const auto end = endpoint(sample,base,7,0,.4);
  s.check("stoichiometric endpoint",end.dose-.25,1e-14);
  s.check("equivalence pH",end.buffer.solution.ph-7,1e-9);
  s.check("diluted equivalence slope",end.dph_ddose*(1.25*1.25)*ln10*2e-7/.10-1,1e-10);
  s.check("recover prescribed descending endpoint",endpoint({{},{{.02,1}}},acid,mirror.buffer.solution.ph,0,.3).dose-x,1e-13);
  s.check("exact lower endpoint",endpoint(sample,base,p.buffer.solution.ph,x,.3).dose-x,0);
  const auto same = titrate(sample,{.02,Reagent::acid},1);
  s.require("identical feed has no inverse slope",same.dph_ddose == 0 && !same.dynamic_capacity);
  const auto weak = titrate(sample,{.01,Reagent::acid},.4);
  s.require("dilution can reverse the nominal sign",weak.dph_ddose > 0 && weak.dynamic_capacity.value() < 0);
}

// Manufacture a nonideal equilibrium by specifying a pH, ionic strength,
// neutral concentration and salt ions that satisfy both residuals.
void manufactured(Suite& s) {
  constexpr double ph = 7.2, strength = .12, co2 = 2e-4, k1 = 6.35, k2 = 10.33;
  const double u = std::sqrt(strength);
  const double gamma = std::pow(10.,-.509*(u/(1+u)-.3*strength));
  const double h = std::pow(10.,-ph)/gamma, oh = std::pow(10.,ph-14)/gamma;
  const double hco3 = co2*std::pow(10.,ph-k1)/gamma;
  const double co3 = co2*std::pow(10.,2*ph-k1-k2)/std::pow(gamma,4);
  const double other = h-oh-hco3-2*co3;
  const double salt = strength-.5*(h+oh+hco3+4*co3);
  Mixture mix{{},{{salt-.5*other,+1},{salt+.5*other,-1}}};
  const Conditions open{Model::davies,CarbonateReservoir{co2,k1,k2}};
  const auto r = buffer_response(mix,open);
  s.check("open Davies target pH",r.solution.ph-ph,1e-12);
  s.check("open Davies ionic strength",r.solution.strength-strength,1e-13);
  s.check("open charge residual",r.solution.charge_residual,1e-14);
  s.check("carbonate divalent coefficient",r.carbonate.value()[2]/co3-1,1e-12);
  mix.acids.push_back({co2+hco3+co3,0,{k1,k2}});
  const auto closed = buffer_response(mix,{Model::davies});
  s.check("same composition upon closing inventory",closed.solution.ph-ph,1e-12);
  s.check("same neutral species",closed.solution.populations[0][0]-co2,1e-14);
  s.require("gas exchange changes the response",r.base_capacity > 4*closed.base_capacity);
  const auto gas = buffer_response({},{Model::ideal,CarbonateReservoir{1e-4,6,80}});
  s.check("unbuffered gas and water quadratic",gas.solution.hydrogen/std::sqrt(1e-10+1e-14)-1,1e-13);
}

void sensitivities(Suite& s) {
  const Mixture mix{{{.021,0,{2.15,7.2,12.35}}, {.008,1,{6.8}}, {0,0,{5}}},
                    {{.028,1},{.004,-1},{.008,+1}}};
  const auto r = buffer_response(mix,{Model::davies});
  auto added = [&](double t,int z) {
    auto m = mix;
    if (z>=0) m.spectators.push_back({t,1});
    if (z<=0) m.spectators.push_back({t,-1});
    return speciate(m,Model::davies).ph;
  };
  auto forward = [&](int z) {
    const double step = 1e-6;
    return (-3*r.solution.ph+4*added(step,z)-added(2*step,z))/(2*step);
  };
  s.check("Davies acid tangent vs spectator additions",r.acid_capacity*forward(-1)+1,2e-7);
  s.check("Davies base tangent vs spectator additions",r.base_capacity*forward(+1)-1,2e-7);
  s.check("Davies neutral electrolyte sensitivity",r.dph_dsalt-forward(0),2e-7);
  s.require("nonideal directional capacities",std::abs(r.acid_capacity-r.base_capacity) > 1e-5);
  double error = 0;
  for (std::size_t i=0; i<mix.acids.size(); ++i) for (std::size_t k=0; k<mix.acids[i].pka.size(); ++k) {
    auto plus = mix, minus = mix;
    plus.acids[i].pka[k] += 1e-4;
    minus.acids[i].pka[k] -= 1e-4;
    const double slope = (speciate(plus,Model::davies).ph-speciate(minus,Model::davies).ph)/2e-4;
    error = std::max(error,std::abs(r.dph_dpka[i][k]-slope));
  }
  s.check("all closed family pKa sensitivities",error,1e-8);
  s.check("zero acid inventory",r.dph_dpka[2][0],0);

  const auto open = [](double log_change) {
    return Conditions{Model::davies,CarbonateReservoir{1.2e-5*std::pow(10.,log_change),6.35,10.33}};
  };
  const Titrant acid{.06,Reagent::acid};
  const double x = .056;
  const auto p = titrate(mix,acid,x,open(0));
  auto at = [&](double t) { return titrate(mix,acid,x+t,open(0)).buffer.solution; };
  const auto plus = at(1e-5), minus = at(-1e-5);
  s.check("open Davies dose slope",p.dph_ddose-(plus.ph-minus.ph)/2e-5,1e-7);
  s.check("open ionic strength slope",p.dstrength_ddose-(plus.strength-minus.strength)/2e-5,1e-8);
  s.check("material closes under dilution",
          std::accumulate(plus.populations[0].begin(),plus.populations[0].end(),0.)-.021/(1+x+1e-5),1e-14);
  const double gas_plus = titrate(mix,acid,x,open(1e-4)).buffer.solution.ph;
  const double gas_minus = titrate(mix,acid,x,open(-1e-4)).buffer.solution.ph;
  s.check("fixed CO2 log sensitivity",p.buffer.dph_dlog_co2.value()-(gas_plus-gas_minus)/2e-4,1e-8);
  s.check("nonideal endpoint inversion",endpoint(mix,acid,p.buffer.solution.ph,0,.2,open(0)).dose-x,1e-12);
}

void invalid(Suite& s) {
  const Titrant base{.01,Reagent::base};
  s.require("nonphysical stock",rejects([&]{ titrate({},{0,Reagent::base},1); }));
  s.require("unknown direction",rejects([&]{ titrate({},{.1,static_cast<Reagent>(0)},0); }));
  s.require("negative dose",rejects([&]{ titrate({},base,-.1); }));
  s.require("nonfinite dose",rejects([&]{ titrate({},base,INFINITY); }));
  s.require("unreachable pH",rejects([&]{ endpoint({},base,3,0,1); }));
  s.require("reversed bracket",rejects([&]{ endpoint({},base,7,1,0); }));
  s.require("unresolved crossing at extreme pKw",rejects([&]{
    endpoint({{},{{.01,-1}},39},base,18.9,.9,1.1);
  }));
  s.require("invalid reservoir",rejects([&]{ buffer_response({},{Model::ideal,CarbonateReservoir{0,6,10}}); }));
  s.require("unknown activity law",rejects([&]{ buffer_response({},{static_cast<Model>(5)}); }));
  s.require("excessive salinity in reservoir",rejects([&]{
    buffer_response({{},{{.55,1},{.55,-1}}},{Model::davies,CarbonateReservoir{1e-5,6,10}});
  }));
  s.require("invalid family before dilution",rejects([&]{ titrate({{{-.1,1,{4}}},{}},base,1); }));
}

void pyco2sys(Suite& s) {
#ifdef CHEMISTRY_CACHE
  const auto fallback = std::filesystem::path(CHEMISTRY_CACHE);
#else
  auto root = std::filesystem::absolute(__FILE__);
  for (int i=0; i<5; ++i) root = root.parent_path();
  const auto fallback = root/"data/cache";
#endif
  const char* override_cache = std::getenv("SCIENCE_CACHE");
  const auto cache = override_cache ? std::filesystem::path(override_cache) : fallback;
  const auto path = cache/"titration/reference.txt";
  if (!std::filesystem::exists(path)) {
    s.skip("optional PyCO2SYS comparison, run solutions/tests/fixtures/titration.py");
    return;
  }
  std::ifstream in(path);
  std::string line;
  if (!std::getline(in,line) || !line.starts_with("# PyCO2SYS ") || !line.ends_with(" freshwater")) {
    s.require("readable freshwater carbonate cache",false);
    return;
  }
  double ph_error = 0, species_error = 0, capacity_error = 0, slope_error = 0;
  for (int kind : {2,8}) for (double dose : {0.,.025,.04,.12,.2,.239,.241,.32}) for (int temp : {10,25,35}) {
    if (!std::getline(in,line)) { s.require("complete carbonate references",false); return; }
    std::istringstream row(line);
    std::array<double,13> v{};
    for (auto& value : v) if (!(row >> value) || !std::isfinite(value)) {
      s.require("finite carbonate fields",false);
      return;
    }
    const auto [tag,x,temperature,k1,k2,kw,ph,co2,hco3,co3,oh,capacity,slope] = v;
    if (!(row >> std::ws).eof() || tag != kind || x != dose || temperature != temp ||
        !(k1>0 && k1<k2 && k2<kw && kw<20 && capacity>0 && slope<0 && co2>0 && hco3>0 && co3>0 && oh>0)) {
      s.require("valid carbonate cache row",false);
      return;
    }
    Mixture mix{{},{{.0024,+1}},kw};
    Conditions conditions;
    if (kind == 2) mix.acids.push_back({.002,0,{k1,k2}});
    else conditions.reservoir = CarbonateReservoir{12e-6,k1,k2};
    const auto point = titrate(mix,{.01,Reagent::acid},dose,conditions);
    const auto& b = point.buffer;
    const auto& state = b.solution;
    const std::array<double,3> expected{co2,hco3,co3};
    ph_error = std::max(ph_error,std::abs(state.ph-ph));
    species_error = std::max(species_error,std::abs(state.hydroxide-oh));
    for (std::size_t j=0; j<3; ++j) {
      const auto found = kind == 2 ? state.populations[0][j] : b.carbonate.value()[j];
      species_error = std::max(species_error,std::abs(found-expected[j]));
    }
    capacity_error = std::max(capacity_error,std::abs(b.base_capacity/capacity-1));
    slope_error = std::max(slope_error,std::abs(point.dph_ddose/slope-1));
  }
  s.require("all 48 freshwater states",(in >> std::ws).eof() && !in.bad());
  s.check("PyCO2SYS free pH",ph_error,2e-10);
  s.check("PyCO2SYS four species",species_error,1e-12);
  s.check("PyCO2SYS buffer capacity relative",capacity_error,1e-8);
  s.check("PyCO2SYS finite-stock derivative relative",slope_error,1e-7);
}

} // namespace

int main() {
  Suite s;
  capacities(s);
  dilution(s);
  manufactured(s);
  sensitivities(s);
  invalid(s);
  pyco2sys(s);
  return s.done();
}
