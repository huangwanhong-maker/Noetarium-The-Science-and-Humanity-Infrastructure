#include <molecular_science/dynamics/respa.hpp>
#include <calx/verification/check.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <limits>
#include <random>
#include <sstream>
#include <string>
#include <vector>

using namespace molecular_science::dynamics;
using calx::verification::Suite;
namespace {

template<class F> bool rejects(F f) {
  try { f(); } catch (const std::exception&) { return true; }
  return false;
}

auto spring(double k) {
  return [k](const Positions& x) {
    Evaluation e{0, Positions(x.size())};
    for (std::size_t i = 0; i < x.size(); ++i) {
      e.energy += .5*k*norm2(x[i]);
      e.forces[i] = -k*x[i];
    }
    e.virial = -2*e.energy;
    return e;
  };
}

State trimer() {
  return {{{.120,.020,.080}, {-.015,.010,.040}, {-.146,.056,.021}},
          {{.45,-.2,.1}, {-.34,.04,-.09}, {.17,-.06,.15}}, {1.25,12.,2.}};
}

Evaluation quartic(const Positions& x) {
  Evaluation e{0,Positions(x.size())};
  for (std::size_t i = 0; i < x.size(); ++i) {
    const auto r2 = norm2(x[i]);
    e.energy += 1200*r2*r2;
    e.forces[i] = -4800*r2*x[i];
  }
  e.virial = -4*e.energy;
  return e;
}

void add_bond(Evaluation& e, const Positions& x, int i, int j, double length, double k) {
  const Vec3 d = x[i]-x[j];
  const double r = norm(d);
  e.energy += .5*k*(r-length)*(r-length);
  const Vec3 f = (-k*(r-length)/r)*d;
  e.forces[i] += f;
  e.forces[j] -= f;
  e.virial += dot(d,f);
}

Evaluation middle(const Positions& x) {
  Evaluation e{0, Positions(x.size())};
  add_bond(e,x,0,2,.24,3400);
  return e;
}

Evaluation fast(const Positions& x) {
  Evaluation e{0, Positions(x.size())};
  add_bond(e,x,0,1,.133,120000);
  add_bond(e,x,1,2,.146,97000);
  return e;
}

double worst(const Positions& a, const Positions& b) {
  double d = 0;
  for (std::size_t i = 0; i < a.size(); ++i) d = std::max(d, norm(a[i]-b[i]));
  return d;
}

void dynamics_checks(Suite& s) {
  auto a = trimer(), b = a;
  const auto one = respa(a,{{1,fast}},.0007,30);
  const auto e = verlet(b, fast, {.0007}, 30);
  s.require("single group matches Verlet", a.x == b.x && a.v == b.v && one.energy.total() == e.total());
  a = b = trimer();
  respa(a,{{1,spring(0)},{6,fast}},.003,20);
  verlet(b,fast,{.003/6},120);
  s.check("zero outer force matches six substeps",worst(a.x,b.x)+worst(a.v,b.v),1e-12);

  std::vector<std::size_t> calls(3);
  const std::vector<ForceGroup> schedule{
    {1,[&](const auto& x) { ++calls[0]; return quartic(x); }},
    {3,[&](const auto& x) { ++calls[1]; return middle(x); }},
    {12,[&](const auto& x) { ++calls[2]; return fast(x); }}};
  a = trimer();
  std::size_t frames = 0;
  bool synced = true;
  double error = 0, drift = 0;
  const auto start = kinetic(a)+quartic(a.x).energy+middle(a.x).energy+fast(a.x).energy;
  const auto report = respa(a,schedule,.004,157,[&](std::size_t i, const State& state, const RespaReport& r) {
    const auto u = quartic(state.x), v = middle(state.x), w = fast(state.x);
    synced &= frames++ == i && r.calls == calls && r.calls == std::vector<std::size_t>{i+1,3*i+1,12*i+1};
    error = std::max({error,std::abs(r.energy.potential-(u.energy+v.energy+w.energy)),
                      std::abs(r.energy.virial-(u.virial+v.virial+w.virial)),std::abs(r.energy.kinetic-kinetic(state)),
                      std::abs(r.potential[2]-w.energy),std::abs(i*.004-state.time)});
    drift = std::max(drift,std::abs(r.effective_energy()-start));
  });
  s.require("only synchronized boundaries observed",synced && frames == 158 && report.heat == 0);
  s.require("one evaluation per interval plus initial cache",calls == std::vector<std::size_t>{158,472,1885});
  s.check("fresh energies, virial and outer clock",error,1e-12);
  s.check("bounded energy in nonlinear three-rate run",drift,.3);
  for (auto& v : a.v) v *= -1;
  respa(a,schedule,.004,157);
  for (auto& v : a.v) v *= -1;
  s.check("velocity reversal restores positions",worst(a.x,trimer().x),1e-10);
  s.check("velocity reversal restores velocities",worst(a.v,trimer().v),1e-9);

  // Two telescoping corrections. The middle contribution is negative.
  a = b = trimer();
  const auto corrected = respa(a,{{1,spring(55),true},{2,spring(49),true},{8,spring(59)}},.025,123);
  const auto split = respa(b,{{1,spring(6)},{2,spring(-10)},{8,spring(59)}},.025,123);
  s.check("two residual fields equal explicit signed split",worst(a.x,b.x)+worst(a.v,b.v),1e-11);
  s.check("correction virial restores target",corrected.energy.virial-spring(55)(a.x).virial,1e-13);
  s.check("correction energy restores target",corrected.energy.potential-spring(55)(a.x).energy,1e-13);
  s.check("effective middle contribution",corrected.potential[1]-split.potential[1],1e-12);
  s.require("no duplicate evaluation of baselines",corrected.calls == split.calls);
}

void resonances(Suite& s) {
  auto error = [](int n) {
    State p{{{1,0,0}},{{.7,0,0}},{1}};
    respa(p,{{1,spring(4)},{3,spring(15)},{6,spring(81)}},1./n,n);
    return p.x[0].x-std::cos(10.)-.07*std::sin(10.);
  };
  s.check("second-order position convergence",error(60)/error(120)-4,.03);
  const auto map = harmonic_map({{1,4},{3,15},{6,81}},.2);
  s.check("symplectic determinant",map.xx*map.vv-map.xv*map.vx-1,1e-14);
  s.check("symmetric nested impulses",map.xx-map.vv,1e-14);
  State p{{{1,0,0}},{{0,1,0}},{1}};
  respa(p,{{1,spring(4)},{3,spring(15)},{6,spring(81)}},.2,1);
  s.check("three-level matrix vs propagated basis",
          norm(p.x.front()-Vec3{map.xx,map.xv,0}) + norm(p.v.front()-Vec3{map.vx,map.vv,0}),1e-13);
  for (double h : {.20,.30}) {
    const double delta = h/10, phi = std::acos(1-50*delta*delta);
    const auto m = harmonic_map({{1,9},{10,100}},h);
    // Fast segment is a rotation in scaled coordinates.
    const double trace = std::cos(10*phi)-.5*h*9*delta*std::sin(10*phi)/std::sin(phi);
    s.check("impulse stability vs analytic rotation",m.half_trace()-trace,2e-14);
    s.require("stable fast integrator",harmonic_map({{1,100}},delta).spectral_radius() == 1);
    State q{{{1,0,0}},{{}},{1}};
    respa(q,{{1,spring(9)},{10,spring(100)}},h,100);
    if (h == .20) s.require("stable nonresonant outer step",m.spectral_radius()==1 && norm(q.x[0]) < 1.001);
    else s.require("resonant outer step grows",m.spectral_radius() > 1.1 && norm(q.x[0]) > 1e4);
  }
}

struct Moments {
  double sum = 0, sum2 = 0;
  std::size_t n = 0;
  void add(double x) { sum += x; sum2 += x*x; ++n; }
  double mean() const { return sum/n; }
  double variance() const { return sum2/n-mean()*mean(); }
};

void thermostat(Suite& s) {
  std::mt19937_64 rng(459498);
  const double rt = 300*gas_constant;
  const State atom{{{}},{{.75,-.1,.2}},{1}};
  const double k = kinetic(atom), c = std::exp(-.5), variance = .5*(1-c)*rt;
  const double expected_mean = c*k+3*variance;
  const double expected_variance = 6*variance*variance+4*c*k*variance;
  const double flip = .5*std::erfc(std::sqrt(c*k/(2*variance)));
  Moments energy, flips;
  double heat_error = 0;
  for (int i = 0; i < 40000; ++i) {
    auto a = atom;
    const double heat = velocity_rescale(a,.1,{300,.2},rng);
    const double e = kinetic(a);
    energy.add(e);
    flips.add(a.v[0].x < 0);
    heat_error = std::max(heat_error,std::abs(e-k-heat));
  }
  s.check("conditional noncentral chi-square mean",energy.mean()/expected_mean-1,.03);
  s.check("conditional noncentral chi-square variance",energy.variance()/expected_variance-1,.065);
  s.check("negative rescaling probability",flips.mean()-flip,.014);
  s.check("single transition heat",heat_error,1e-15);

  State pair{{{},{}},{{.8,.1,-.2},{.8,.1,-.2}},{1.3,5.7}};
  Moments cold, xcomponent;
  double drift = 0;
  for (int i = 0; i < 30000; ++i) {
    auto a = pair;
    velocity_rescale(a,.1,{300,.2,true},rng);
    cold.add(kinetic(a));
    drift = std::max(drift,norm(momentum(a)));
    xcomponent.add(a.v[0].x);
  }
  s.check("cold relative motion creates Maxwell direction",xcomponent.mean(),.03);
  s.check("cold start projected variance",xcomponent.variance()/(2*variance*(1/1.3-1/7.))-1,.05);
  s.check("three internal degrees of freedom",cold.mean()/(3*variance)-1,.035);
  s.check("zero centre-of-mass momentum",drift,1e-13);

  double effective = 0, centre = 0;
  Moments canonical;
  const auto r = thermal_respa(pair,{{1,spring(0)},{2,spring(0)}},.01,40000,{300,.003,true},rng,
    [&](std::size_t i,const State& a,const RespaReport& report) {
      if (i) canonical.add(report.energy.kinetic);
      effective = std::max(effective,std::abs(report.effective_energy()));
      centre = std::max(centre,norm(1.3*a.x[0]+5.7*a.x[1]));
    });
  s.check("free gas heat balances energy after initial projection",effective,1e-11);
  s.check("fixed centre of mass",centre,1e-9);
  s.check("canonical kinetic energy mean",canonical.mean()/(1.5*rt)-1,.03);
  s.check("canonical kinetic energy variance",canonical.variance()/(1.5*rt*rt)-1,.07);
  s.require("thermostat reuses force cache",r.calls==std::vector<std::size_t>{40001,80001});

  auto a = trimer(), b = a;
  auto duplicate = rng;
  const auto schedule = std::vector<ForceGroup>{{1,middle},{4,fast}};
  const auto run = thermal_respa(a,schedule,.003,1,{300,.1},rng);
  double heat = velocity_rescale(b,.0015,{300,.1},duplicate);
  respa(b,schedule,.003,1);
  heat += velocity_rescale(b,.0015,{300,.1},duplicate);
  s.require("two independent half baths sandwich the deterministic step",a.v==b.v && a.x==b.x && rng==duplicate);
  s.check("heat includes both half steps",run.heat-heat,1e-15);
  thermal_respa(a,schedule,.003,300,{300,.05,true},rng);
  s.check("zero momentum with internal forces",norm(momentum(a)),1e-11);
}

// For a stable scalar time-symmetric symplectic update A = [a b; c a],
// v^2 - (c/b) x^2 is exactly invariant. Both the deterministic update
// and the bath should preserve the corresponding joint Gaussian law.
void shadow_distribution(Suite& s) {
  std::mt19937_64 rng(76105);
  const double h = .11, rt = 300 * gas_constant;
  const auto map = harmonic_map({{1,4},{4,96}}, h);
  const double stiffness = -map.vx/map.xv;
  s.require("positive shadow curvature with finite step bias",stiffness > 0 && std::abs(stiffness-100) > 1);
  const std::vector<ForceGroup> groups{{1,spring(4)},{4,spring(96)}};
  Moments x, v, cross;
  std::normal_distribution<double> normal;
  const double sx = std::sqrt(rt/stiffness), sv = std::sqrt(rt);
  for (int i = 0; i < 18000; ++i) {
    State p{{{}},{{}},{1}};
    for (int j = 0; j < 3; ++j) {
      p.x[0][j] = sx*normal(rng);
      p.v[0][j] = sv*normal(rng);
    }
    thermal_respa(p,groups,h,2,{300,.09},rng);
    for (int j = 0; j < 3; ++j) {
      x.add(p.x[0][j]/sx);
      v.add(p.v[0][j]/sv);
      cross.add(p.x[0][j]*p.v[0][j]/(sx*sv));
    }
  }
  s.check("thermal map preserves shadow configurational variance",x.variance()-1,.04);
  s.check("thermal map preserves Maxwell variance",v.variance()-1,.04);
  s.check("shadow position-velocity cross moment",cross.mean(),.03);
}

void invalid(Suite& s) {
  auto a = trimer();
  s.require("empty schedule", rejects([&] { respa(a,{},.01,1); }));
  s.require("first frequency", rejects([&] { respa(a,{{2,middle}},.01,1); }));
  s.require("missing callback", rejects([&] { respa(a,{{1,{}}},.01,1); }));
  s.require("nonintegral nesting", rejects([&] { respa(a,{{1,quartic},{2,middle},{3,fast}},.01,1); }));
  s.require("repeated frequency", rejects([&] { respa(a,{{1,middle},{1,fast}},.01,1); }));
  s.require("missing baseline", rejects([&] { respa(a,{{1,fast,true}},.01,1); }));
  s.require("nonpositive step", rejects([&] { respa(a,{{1,fast}},0,1); }));
  s.require("substep underflow", rejects([&] {
    respa(a,{{1,fast}},std::numeric_limits<double>::denorm_min(),1);
  }));
  s.require("force counter overflow", rejects([&] {
    respa(a,{{1,middle},{2,fast}},.01,std::numeric_limits<std::size_t>::max()/2+1);
  }));
  s.require("nonfinite curvature", rejects([&] { harmonic_map({{1,INFINITY}},1); }));
  s.require("count overflow rejected before advancing", a.x==trimer().x && a.v==trimer().v && a.time==0);
  std::mt19937_64 rng(1);
  s.require("zero relaxation time", rejects([&] { velocity_rescale(a,.01,{300,0},rng); }));
  s.require("negative temperature", rejects([&] { thermal_respa(a,{{1,middle}},.01,0,{-1,.1},rng); }));
  s.require("external trap at fixed momentum", rejects([&] {
    thermal_respa(a,{{1,quartic},{3,fast}},.01,1,{300,.1,true},rng);
  }));
  s.require("rejected projection leaves input unchanged", a.v==trimer().v);
  State lone{{{}},{{}},{1}};
  s.require("no internal degrees of freedom",rejects([&] { velocity_rescale(lone,.01,{300,.1,true},rng); }));
  std::size_t calls = 0;
  auto invalid_force = [&](const Positions& x) {
    if (++calls == 6) return Evaluation{};
    return fast(x);
  };
  auto expected = a;
  respa(expected,{{1,middle},{3,fast}},.002,1);
  s.require("invalid force at second inner step",rejects([&] {
    respa(a,{{1,middle},{3,invalid_force}},.002,2);
  }));
  s.require("failure preserves last complete boundary",a.x==expected.x && a.v==expected.v && a.time==expected.time);
  a.time = 1e30;
  s.require("clock resolution",rejects([&] { respa(a,{{1,middle}},.01,1); }));
  s.require("finite total potential required",rejects([&] {
    auto huge = [](const Positions& x) { return Evaluation{1e308,Positions(x.size())}; };
    respa(a,{{1,huge},{2,huge}},1,0);
  }));
}

void openmm(Suite& s) {
#ifdef MOLECULAR_SCIENCE_CACHE
  const auto fallback = std::filesystem::path(MOLECULAR_SCIENCE_CACHE);
#else
  auto root = std::filesystem::absolute(__FILE__);
  for (int i=0; i<5; ++i) root = root.parent_path();
  const auto fallback = root/"data/cache";
#endif
  const char* override_cache = std::getenv("SCIENCE_CACHE");
  const auto cache = override_cache ? std::filesystem::path(override_cache) : fallback;
  const auto path = cache/"respa/reference.txt";
  if (!std::filesystem::exists(path)) {
    s.skip("optional OpenMM comparison, run dynamics/tests/fixtures/respa.py");
    return;
  }
  std::ifstream in(path);
  std::string line;
  if (!std::getline(in,line) || !line.starts_with("# OpenMM ") || !line.ends_with(" Reference MTSIntegrator")) {
    s.require("valid OpenMM cache header",false);
    return;
  }
  auto a = trimer();
  int previous = 0;
  double positions = 0, velocities = 0, energies = 0, clock = 0;
  for (int step : {0,1,7,31,83,157}) {
    const auto r = respa(a,{{1,quartic},{3,middle},{12,fast}},.004,step-previous);
    previous = step;
    if (!std::getline(in,line)) { s.require("complete OpenMM cache",false); return; }
    std::istringstream row(line);
    int tag;
    std::array<double,24> values{};
    if (!(row >> tag) || tag!=step) { s.require("correct OpenMM step",false); return; }
    for (auto& v : values) {
      if (!(row >> v) || !std::isfinite(v)) { s.require("finite OpenMM fields",false); return; }
    }
    if (!(row >> std::ws).eof()) { s.require("unexpected OpenMM field",false); return; }
    clock = std::max(clock,std::abs(a.time-values[0]));
    for (int i = 0; i < 9; ++i) {
      positions = std::max(positions,std::abs(a.x[i/3][i%3]-values[1+i]));
      velocities = std::max(velocities,std::abs(a.v[i/3][i%3]-values[10+i]));
    }
    energies = std::max({energies,std::abs(r.energy.potential-values[19]),std::abs(r.energy.kinetic-values[20])});
    for (int j=0; j<3; ++j) energies = std::max(energies,std::abs(r.potential[j]-values[21+j]));
  }
  s.require("six OpenMM frames",(in >> std::ws).eof() && !in.bad());
  s.check("OpenMM clock",clock,1e-13);
  s.check("OpenMM unwrapped positions",positions,1e-11);
  s.check("OpenMM full-step velocities",velocities,1e-10);
  s.check("OpenMM group and total energies",energies,1e-9);
}

} // namespace

int main() {
  Suite s;
  dynamics_checks(s);
  resonances(s);
  thermostat(s);
  shadow_distribution(s);
  invalid(s);
  openmm(s);
  return s.done();
}
