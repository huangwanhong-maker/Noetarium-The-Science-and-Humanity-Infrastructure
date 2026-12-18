#include <molecular_science/polarization/induced.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

using namespace molecular_science::polarization;
using calx::verification::Suite;
constexpr double coulomb = molecular_science::mechanics::coulomb_constant;
namespace {

template<class F> bool rejects(F f) {
  try { f(); } catch (const std::exception&) { return true; }
  return false;
}

void references(Suite& s) {
#ifdef MOLECULAR_SCIENCE_CACHE
  const char* override_cache = std::getenv("SCIENCE_CACHE");
  const auto cache = std::filesystem::path(override_cache ? override_cache : MOLECULAR_SCIENCE_CACHE);
#else
  auto root = std::filesystem::absolute(__FILE__);
  for (int i = 0; i < 5; ++i) root = root.parent_path();
  const auto cache = root/"data/cache";
#endif
  const auto path = cache/"polarization/amoeba.txt";
  if (!std::filesystem::exists(path)) {
    s.skip("optional OpenMM comparison, run polarization/tests/fixtures/reference.py to generate the cache");
    return;
  }
  std::ifstream file(path);
  std::string line;
  if (!std::getline(file,line) || !line.starts_with("# OpenMM ")) {
    s.require("readable OpenMM header",false);
    return;
  }
  int cases = 0;
  while (std::getline(file,line)) {
    std::istringstream in(line);
    int mutual, n;
    if (!(in >> mutual >> n) || cases >= 6 || mutual != cases%2 || n != 2+cases/2) {
      s.require("expected direct and mutual OpenMM cases of size 2 to 4",false);
      return;
    }
    std::vector<Site> sites(n);
    Positions x(n), forces(n), dipoles(n);
    for (int i = 0; i < n; ++i)
      in >> sites[i].charge >> sites[i].polarizability >> sites[i].thole >> x[i].x >> x[i].y >> x[i].z;
    double energy;
    in >> energy;
    for (auto& f : forces) in >> f.x >> f.y >> f.z;
    for (auto& p : dipoles) in >> p.x >> p.y >> p.z;
    if (!in || !(in >> std::ws).eof()) {
      s.require("complete OpenMM data row",false);
      return;
    }
    const auto r = InducedDipoles(sites,{mutual ? Coupling::mutual : Coupling::direct}).solve(x);
    const auto label = std::string(mutual ? "mutual" : "direct")+" "+std::to_string(n);
    double force_error = 0, moment_error = 0;
    Vec3 sum{}, torque{};
    for (int i = 0; i < n; ++i) {
      force_error = std::max(force_error,norm(r.state.forces[i]-forces[i]));
      moment_error = std::max(moment_error,norm(r.induced[i]-dipoles[i]));
      sum += r.state.forces[i];
      torque += cross(x[i],r.state.forces[i]);
    }
    s.check(label+" OpenMM energy",r.state.energy-energy,2e-8,"kJ/mol");
    s.check(label+" OpenMM force",force_error,5e-7,"kJ/mol/nm");
    s.check(label+" OpenMM dipoles",moment_error,1e-10,"e nm");
    s.require(label+" stable stationary response",r.minimum_eigenvalue > 0 && r.induction < 0 && r.condition >= 1);
    s.check(label+" relative solve residual",r.relative_residual,1e-12);
    s.check(label+" net force",norm(sum),1e-10);
    s.check(label+" net torque",norm(torque),1e-10);
    ++cases;
  }
  s.require("six OpenMM direct and mutual cases",file.eof() && !file.bad() && cases == 6);
}

void analytic(Suite& s) {
  // One fixed ion with one polarizable neutral site. Exact -C4/r^4 tail.
  const double r = 0.32, alpha = 0.001, q = 0.8;
  const Positions x{{},{r,0,0}};
  const auto ion = InducedDipoles({{q,0},{0,alpha}}).solve(x);
  const double e = -0.5*coulomb*q*q*alpha/std::pow(r,4);
  s.check("ion-induced dipole energy",ion.induction-e,1e-13);
  s.check("ion-induced dipole force",ion.state.forces[1].x-4*e/r,1e-11);
  s.check("ion-induced dipole virial",ion.state.virial-4*e,1e-12);
  s.check("spectator charge is not polarizable",norm(ion.induced[0]),0);
  const std::vector<Site> pair{{0,alpha},{0,alpha}};
  const Vec3 field{0.1,0.3,-0.2};
  const auto dimer = InducedDipoles(pair,{.damping=false,.external=field}).solve(x);
  const double coupling = alpha/std::pow(r,3);
  const double longitudinal = 2*alpha/(1-2*coupling), transverse = 2*alpha/(1+coupling);
  s.check("analytic longitudinal response",dimer.polarizability(0,0)-longitudinal,1e-15);
  s.check("analytic transverse response",dimer.polarizability(2,2)-transverse,1e-15);
  s.check("analytic stability eigenvalue",dimer.minimum_eigenvalue-(1-2*coupling),1e-13);
  s.check("analytic susceptibility predicts dipole",
          norm(dimer.dipole-Vec3{field.x*longitudinal,field.y*transverse,field.z*transverse}),1e-15);
  const auto tight = Positions{{},{0.1,0,0}};
  s.require("reject point-dipole polarization catastrophe",
            rejects([&] { (void)InducedDipoles(pair,{.damping=false}).solve(tight); }));
  const auto regular = InducedDipoles(pair,{.external=field}).solve(tight);
  s.require("Thole damping regularizes short dimer",regular.minimum_eigenvalue > 0.6 && regular.induction < 0);
  const auto near = InducedDipoles(pair,{.external=field}).solve(Positions{{},{1e-5,0,0}});
  s.check("finite short-range transverse limit",near.polarizability(1,1)-2*alpha/(1+0.39),1e-14);
  s.check("finite short-range longitudinal limit",near.polarizability(0,0)-near.polarizability(1,1),1e-14);
  const auto direct = InducedDipoles(pair,{.coupling=Coupling::direct,.external=field}).solve(x);
  s.check("no mutual field in direct mode",direct.polarizability(0,0)-2*alpha,1e-15);
}

void derivatives(Suite& s) {
  const std::vector<Site> sites{{0.4,0.0015},{-0.2,0.0021},{0.1,0.0008}};
  const Positions x{{0.01,0.1,0.02},{-0.1,0.01,-0.05},{0.11,-0.03,0.16}};
  const auto whole = InducedDipoles(sites).solve(x);
  double pair_induction = 0;
  for (std::size_t i = 0; i < x.size(); ++i) for (std::size_t j = 0; j < i; ++j)
    pair_induction += InducedDipoles({sites[i],sites[j]}).solve(Positions{x[i],x[j]}).induction;
  s.require("nonadditive three-site polarization",std::abs(whole.induction-pair_induction) > 1e-4);
  const auto delta = InducedDipoles(sites,{.include_charge_pairs=false}).solve(x);
  s.check("charge pair switch keeps induction",whole.induction-delta.state.energy,1e-12);
  const Vec3 external{0.3,-0.7,0.15};
  for (auto kind : {Coupling::direct,Coupling::mutual}) {
    const Options opt{kind,false,true,external};
    const InducedDipoles field(sites,opt);
    const auto r = field.solve(x);
    auto derivative = [](auto fun, double h) {
      return (8*(fun(h)-fun(-h))-(fun(2*h)-fun(-2*h)))/(12*h);
    };
    double worst = 0;
    for (std::size_t i = 0; i < x.size(); ++i) for (int k = 0; k < 3; ++k) {
      auto energy = [&](double h) { auto y = x; y[i][k] += h; return field(y).energy; };
      worst = std::max(worst,std::abs(derivative(energy,1e-5)+r.state.forces[i][k]));
    }
    s.check("force from reoptimized energy",worst,1e-7);
    const auto scale = [&](double h) { auto y = x; for (auto& q : y) q *= std::exp(h); return field(y).energy; };
    s.check("uniform dilation virial",derivative(scale,1e-5)+r.state.virial,2e-8);
    Vec3 total{}, torque{};
    for (std::size_t i = 0; i < x.size(); ++i) {
      total += r.state.forces[i];
      torque += cross(x[i],r.state.forces[i]);
    }
    s.check("external force on net charge",norm(total-(0.3*coulomb)*external),1e-10);
    s.check("external field torque on total dipole",norm(torque-coulomb*cross(r.dipole,external)),1e-10);
    for (int j = 0; j < 3; ++j) {
      const auto reopt = [&](double delta) {
        auto shifted = opt;
        shifted.external[j] += delta;
        return InducedDipoles(sites,shifted).solve(x);
      };
      s.check("energy derivative is total dipole",derivative([&](double h) { return reopt(h).state.energy; },1e-3)
              +coulomb*r.dipole[j],1e-9);
      for (int i = 0; i < 3; ++i) {
        s.check("symmetric response",r.polarizability(i,j)-r.polarizability(j,i),1e-14);
        s.check("susceptibility vs field perturbation",derivative([&](double h) { return reopt(h).dipole[i]; },1e-3)
                -r.polarizability(i,j),1e-11);
      }
    }
  }
}
} // namespace

int main() {
  Suite s;
  references(s);
  analytic(s);
  derivatives(s);
  s.require("reject negative alpha",rejects([] { InducedDipoles bad({{0,-1}}); }));
  s.require("reject nonfinite field",rejects([] { InducedDipoles bad({{0,1}},{.external={NAN,0,0}}); }));
  s.require("reject coincident sites",rejects([] { (void)InducedDipoles({{0,1},{1,0}}).solve(Positions(2)); }));
  s.require("reject site count mismatch",rejects([] { (void)InducedDipoles({{0,1}}).solve(Positions(2)); }));
  return s.done();
}
