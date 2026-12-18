#include <molecular_science/exchange/switching.hpp>
#include <molecular_science/exchange/replicas.hpp>
#include <calx/linalg/cholesky.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <limits>
#include <random>
#include <sstream>
#include <string>

namespace {

namespace geo = molecular_science::geometry;
namespace md = molecular_science::dynamics;
using molecular_science::sampling::Values;
using namespace molecular_science::exchange::switching;
using calx::verification::Suite;

template<class F> bool rejects(F fn) {
  try { fn(); } catch (const std::exception&) { return true; }
  return false;
}

const Protocol schedule{{{0,2},{.8,1},{.3,0},{.55,4},{1,3}},300,.037,4.6};
const md::State start{{{-.18,.14,.09},{.22,-.11,-.04}},{{.8,.4,-.7},{.6,-.3,.2}},{1.25,3.5}};

geo::Evaluation trap(const geo::Positions& x, double l) {
  const double k = 33+85*l;
  geo::Evaluation e;
  for (auto r : x) {
    const auto d = r-geo::Vec3{.17*l};
    e.energy += .5*k*norm2(d)+.73*l;
    e.forces.push_back(-k*d);
  }
  const auto d = x[1]-x[0];
  const double stretch = norm(d)-.24;
  e.energy += .5*65*stretch*stretch;
  e.forces[0] += (65*stretch)*unit(d);
  e.forces[1] -= (65*stretch)*unit(d);
  return e;
}

void reversibility(Suite& s) {
  std::mt19937_64 rng(43);
  for (double friction : {4.6,0.,1e6}) {
    auto protocol = schedule;
    protocol.friction = friction;
    auto state = start;
    Trace trace;
    const auto path = run(state,trap,protocol,rng,&trace);
    const auto tag = std::string(friction == 0 ? "Verlet " : friction == 4.6 ? "BAOAB " : "full refresh ");
    s.check(tag+"first law",path.balance_error(),1e-13);
    s.require(tag+"dwell and call counts",path.steps == 10 && path.evaluations == 15 &&
              trace.cumulative.size() == 5 && trace.cumulative[2].steps == 3 &&
              trace.forward.size() == (friction ? 10 : 0));
    s.check(tag+"elapsed time",state.time-.37,1e-14);
    auto copy = start;
    const auto repeated = replay(copy,trap,protocol,trace.forward);
    s.require(tag+"exact replay",copy.x == state.x && copy.v == state.v && path.total_work() == repeated.total_work());
    double log_ratio = 0;
    for (std::size_t i = 0; i < trace.forward.size(); ++i) {
      copy.v = trace.reverse[i];
      log_ratio += md::kinetic(copy);
      copy.v = trace.forward[i];
      log_ratio -= md::kinetic(copy);
    }
    s.check(tag+"thermal path log ratio times RT",log_ratio+path.heat,1e-12);
    reverse_momenta(state);
    const auto reversed = replay(state,trap,protocol.reversed(),trace.reverse);
    double error = 0;
    for (std::size_t i = 0; i < state.x.size(); ++i)
      error = std::max({error,norm(state.x[i]-start.x[i]),norm(state.v[i]+start.v[i])});
    s.check(tag+"conjugate phase point",error,1e-13);
    s.check(tag+"work and heat antisymmetry",std::max({std::abs(path.heat+reversed.heat),
            std::abs(path.protocol_work+reversed.protocol_work),std::abs(path.shadow_work+reversed.shadow_work)}),1e-12);
  }
  auto state = start;
  const auto jump = run(state,trap,{{{0,0},{1,0}},300,.1,2},rng);
  s.check("pure perturbation",jump.total_work()-trap(state.x,1).energy+trap(state.x,0).energy,1e-13);
  s.require("no propagation",!jump.steps && jump.evaluations == 2 && !jump.heat &&
            !jump.shadow_work && state.x == start.x && state.v == start.v);
}

geo::Evaluation harmonic(const geo::Positions& x, double l) {
  const double k = 33+85*l;
  return {.5*k*norm2(x[0]),{-k*x[0]}};
}

// Work on one Cartesian component is a quadratic form in independent standard
// normals (equilibrium coordinate, momentum and each stochastic impulse).
// Contract its exponential exactly by integrating the full Gaussian density.
double gaussian_integral(const Protocol& protocol, bool shadow) {
  const double rt = geo::gas_constant*protocol.kelvin;
  const double k = 33+85*protocol.schedule.front().lambda;
  const std::size_t n = 2+(protocol.friction ? protocol.steps() : 0);
  const auto work = [&](const Values& z) {
    md::State state{{{std::sqrt(rt/k)*z[0]}},{{std::sqrt(rt)*z[1]}},{1}};
    ThermalDraws draws;
    for (std::size_t j = 2; j < n; ++j) draws.push_back({{std::sqrt(rt)*z[j]}});
    const auto path = replay(state,harmonic,protocol,draws);
    return shadow ? path.reduced_work() : path.protocol_work/rt;
  };
  auto m = calx::linalg::Matrix::identity(n);
  Values diag;
  for (std::size_t i = 0; i < n; ++i) {
    Values z(n);
    z[i] = 1;
    diag.push_back(work(z));
    m(i,i) += 2*diag[i];
    for (std::size_t j = 0; j < i; ++j) {
      z[j] = 1;
      m(i,j) = m(j,i) = work(z)-diag[i]-diag[j];
      z[j] = 0;
    }
  }
  const auto root = calx::linalg::cholesky(m);
  if (!root.positive_definite) throw std::domain_error("Gaussian integral did not converge");
  double logz = 0;
  for (std::size_t i = 0; i < n; ++i) logz += std::log(root.l(i,i));
  return logz;
}

void exact(Suite& s) {
  const double df = .5*std::log(118./33);
  Protocol p{{{0,1},{.4,2},{1,1}},298,.105,10};
  s.check("Gaussian path integral forward",gaussian_integral(p,true)-df,1e-13);
  s.check("Gaussian path integral reverse",gaussian_integral(p.reversed(),true)+df,1e-13);
  s.require("coarse path needs shadow work",std::abs(gaussian_integral(p,false)-df) > 1e-3);
  p.friction = 0;
  s.check("symplectic deterministic path integral",gaussian_integral(p,true)-df,1e-13);
}

void ncmc(Suite& s) {
  const Protocol p{{{0,1},{.4,2},{1,1}},298,.105,10};
  const double rt = geo::gas_constant*p.kelvin, bias = 1.5*std::log(118./33);
  std::mt19937_64 rng(17);
  auto label = Endpoint::a;
  md::State state{{{}},{{}},{1},3.7};
  bool correct = true;
  double x2a = 0, x2b = 0, v2 = 0;
  int b = 0, accepted = 0;
  constexpr int count = 40000;
  for (int i = -100; i < count; ++i) {
    const auto initial = state;
    const bool from_a = label == Endpoint::a;
    const auto trial = attempt(state,label,harmonic,p,rng,bias);
    correct &= (trial.accepted == (from_a != (label == Endpoint::a))) && state.time == initial.time;
    if (!trial.accepted) correct &= initial.x == state.x && initial.v == state.v;
    correct &= std::abs(trial.log_ratio+trial.path.reduced_work()-(from_a ? bias : -bias)) < 1e-12;
    if (i < 0) continue;
    accepted += trial.accepted;
    b += label == Endpoint::b;
    (label == Endpoint::b ? x2b : x2a) += norm2(state.x.front());
    v2 += norm2(state.v.front());
  }
  s.require("two-way NCMC proposals, rejections and MC clock",correct && accepted > count/3 && accepted < count);
  s.check("partition bias flattens endpoint weights",double(b)/count-.5,.015);
  s.check("canonical state A",x2a*33/(3*rt*(count-b))-1,.045);
  s.check("canonical state B",x2b*118/(3*rt*b)-1,.045);
  s.check("canonical momenta",v2/(3*rt*count)-1,.045);
  auto old = state;
  label = Endpoint::a;
  const auto jump = attempt(state,label,harmonic,{{{0,0},{1,0}},298,.1,0},rng,1e4);
  s.require("accepted proposal flips momenta",jump.accepted && old.v[0] == -state.v[0]);
}

void estimators(Suite& s) {
  const auto flat = path_bar(Values(24,650),Values(16,-650),{4});
  s.check("unequal populations, large offset",flat.bennett.value-650,1e-12);
  s.check("constant work uncertainty",flat.bennett.standard_error,1e-12);
  s.check("reversible population overlap",flat.overlap-1,1e-14);
  s.check("uniform path weights",flat.reverse.bennett_effective-16,1e-12);
  s.check("reverse free energy convention",flat.reverse.jarzynski.value-650,1e-12);

  // A sudden displacement of a harmonic trap gives a Gaussian work law
  // with variance twice the dissipated work, and a known free energy shift.
  std::mt19937_64 rng(486);
  std::normal_distribution<double> z;
  Values f(8000), r(4000);
  for (double& w : f) w = 1.25+.75+std::sqrt(1.5)*z(rng);
  for (double& w : r) w = -1.25+.75+std::sqrt(1.5)*z(rng);
  const auto stats = path_bar(f,r,{16});
  s.check("Crooks Gaussian BAR",stats.bennett.value-1.25,.05);
  s.check("one-sided forward",stats.forward.jarzynski.value-1.25,.10);
  s.check("one-sided reverse",stats.reverse.jarzynski.value-1.25,.13);
  s.check("Gaussian dissipation",stats.reverse.dissipation-.75,.065);
  s.require("physical overlap and nonzero block error",stats.bennett.standard_error > .003 &&
            stats.bennett.standard_error < .04 && stats.weakest_overlap > .4 && stats.weakest_overlap < 1);
  s.require("one-sided tail concentration",stats.forward.exponential_effective < stats.forward.bennett_effective &&
            stats.forward.bennett_effective < f.size());
  const auto flip = path_bar(r,f,{16});
  s.check("swap BAR direction",stats.bennett.value+flip.bennett.value,1e-14);
  s.check("swap uncertainty",stats.bennett.standard_error-flip.bennett.standard_error,1e-13);

  // A change in the energy zero of B should only translate free energy.
  Values shifted_f{1.,.5,2.,.25,-1.,1.,1.,4.}, shifted_r{.25,.5,-1.,4.};
  const auto base = path_bar(shifted_f,shifted_r,{2});
  for (auto& w : shifted_f) w += 1e12;
  for (auto& w : shifted_r) w -= 1e12;
  const auto translated = path_bar(shifted_f,shifted_r,{2});
  s.check("BAR root with a large constant shift",translated.bennett.value-1e12-base.bennett.value,1e-4);
  s.check("offset-independent BAR uncertainty",translated.bennett.standard_error-base.bennett.standard_error,1e-13);
  s.check("offset-independent dissipation",translated.reverse.dissipation-base.reverse.dissipation,1e-13);
  s.check("offset-independent EXP uncertainty",translated.forward.jarzynski.standard_error-
           base.forward.jarzynski.standard_error,1e-13);
  s.check("offset-independent overlap",translated.weakest_overlap-base.weakest_overlap,1e-13);

  shifted_f.back() = 1e20;
  const auto large_tail = path_bar(shifted_f,shifted_r,{2});
  shifted_f.back() = 1e12+5000.;
  const auto finite_tail = path_bar(shifted_f,shifted_r,{2});
  s.check("BAR resolves displaced samples with a high-work outlier",large_tail.bennett.value-
           finite_tail.bennett.value,1e-12);
  s.check("outlier does not hide block variability",large_tail.bennett.standard_error-
           finite_tail.bennett.standard_error,1e-12);

  const Values same{-1,.25,.7,1.8};
  const auto paired = path_bar(same,same,{4,Pairing::paired});
  const auto independent = path_bar(same,same,{4});
  s.check("synchronized cancellation",paired.bennett.standard_error,1e-14);
  s.require("independent jackknife lacks cancellation",independent.bennett.standard_error > .1);
}

void errors(Suite& s) {
  auto state = start;
  std::mt19937_64 rng(87);
  auto bad = [](const geo::Positions& x, double l) {
    if (l == 1) return geo::Evaluation{};
    return trap(x,l);
  };
  Trace trace;
  s.require("invalid late field rolls back state and trace",
            rejects([&]{run(state,bad,schedule,rng,&trace);}) &&
            state.x == start.x && state.v == start.v && !state.time && trace.cumulative.empty());
  s.require("wrong thermal path length",rejects([&]{replay(state,trap,schedule,{});}));
  ThermalDraws noise(10,start.v);
  noise.back()[1].y = std::numeric_limits<double>::quiet_NaN();
  s.require("nonfinite thermal draw",rejects([&]{replay(state,trap,schedule,noise);}));
  auto late = start;
  late.time = 1e25;
  s.require("unresolvable clock",rejects([&]{run(late,trap,schedule,rng);}));
  auto invalid = schedule;
  invalid.friction = -1;
  s.require("negative friction",rejects([&]{run(state,trap,invalid,rng);}));
  invalid = schedule;
  invalid.schedule[1].steps = std::numeric_limits<std::size_t>::max();
  s.require("step count overflow",rejects([&]{run(state,trap,invalid,rng);}));
  const Values far(4,100.), bridge{-100,100,100,100}, low(4,4.);
  s.require("no overlap",rejects([&]{path_bar(far,far,{4});}));
  s.require("overlap carried by one block",molecular_science::sampling::bar(bridge,far).overlap > .01 &&
            rejects([&]{path_bar(bridge,far,{4});}));
  s.require("user overlap threshold",rejects([&]{path_bar(low,low,{4,Pairing::paired,.05});}));
  s.require("incomplete blocks",rejects([&]{path_bar(low,low,{3});}));
  s.require("nonfinite data",rejects([&]{path_bar(Values{1,NAN},low,{2});}));
}

void references(Suite& s) {
#ifdef MOLECULAR_SCIENCE_CACHE
  const auto fallback = std::filesystem::path(MOLECULAR_SCIENCE_CACHE);
#else
  auto root = std::filesystem::absolute(__FILE__);
  for (int i = 0; i < 5; ++i) root = root.parent_path();
  const auto fallback = root/"data/cache";
#endif
  const char* override_cache = std::getenv("SCIENCE_CACHE");
  const auto cache = override_cache ? std::filesystem::path(override_cache) : fallback;
  const auto path = cache/"switching/reference.txt";
  if (!std::filesystem::exists(path)) {
    s.skip("optional OpenMM and PyMBAR comparison, run exchange/tests/fixtures/switching.py");
    return;
  }
  std::ifstream in(path);
  std::string line;
  if (!std::getline(in,line) || !line.starts_with("# switching v1 OpenMM ") || line.find(" PyMBAR ") == line.npos) {
    s.require("readable switching cache",false);
    return;
  }
  const auto compare = [&](const std::string& label, const Values& actual) {
    if (!std::getline(in,line)) { s.require("complete switching cache",false); return; }
    std::istringstream row(line);
    double error = 0;
    for (double a : actual) {
      double target;
      if (!(row >> target) || !std::isfinite(a-target)) { s.require("finite reference row",false); return; }
      error = std::max(error,std::abs(a-target));
    }
    s.require(label+" field count",(row >> std::ws).eof());
    s.check(label,error,1e-11);
  };
  ThermalDraws noise(10,start.v);
  std::size_t j = 0;
  for (auto& draw : noise)
    for (auto& velocity : draw)
      for (int d = 0; d < 3; ++d) velocity[d] = std::sin(.4*++j);
  for (bool reverse : {false,true}) {
    auto state = start;
    const auto result = replay(state,trap,reverse ? schedule.reversed() : schedule,noise);
    Values actual{result.initial_energy,result.final_energy,result.protocol_work,result.shadow_work,result.heat};
    for (const auto* vectors : {&state.x,&state.v})
      for (auto v : *vectors) actual.insert(actual.end(),{v.x,v.y,v.z});
    compare(reverse ? "OpenMM reverse path" : "OpenMM forward path",actual);
  }
  Values a,b;
  for (int i = 1; i <= 24; ++i) a.push_back(1.9+2.1*std::sin(1.17*i));
  for (int i = 1; i <= 16; ++i) b.push_back(.3+1.7*std::cos(.72*i));
  const auto p = path_bar(a,b,{8,Pairing::paired}), q = path_bar(a,b,{8});
  compare("PyMBAR values and block refits",{q.bennett.value,q.bennett.standard_error,p.bennett.standard_error,
          q.forward.jarzynski.value,q.reverse.jarzynski.value,
          q.forward.jarzynski.standard_error,q.reverse.jarzynski.standard_error});
  s.require("no trailing switching data",(in >> std::ws).eof() && !in.bad());
}

} // namespace

int main() {
  Suite s;
  reversibility(s);
  exact(s);
  ncmc(s);
  estimators(s);
  errors(s);
  references(s);
  return s.done();
}
