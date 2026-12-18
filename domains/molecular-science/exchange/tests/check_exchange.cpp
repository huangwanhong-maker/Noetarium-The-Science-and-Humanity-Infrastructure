#include <molecular_science/exchange/replicas.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>
#include <random>
#include <stdexcept>

namespace geo = molecular_science::geometry;
namespace md = molecular_science::dynamics;
using namespace molecular_science::exchange;
using calx::verification::Suite;

template<class F> bool rejects(F operation) {
  try { operation(); } catch (const std::exception&) { return true; }
  return false;
}

geo::Evaluation flat(const geo::Positions& p) { return {0,geo::Positions(p.size())}; }

void permutation(Suite& s) {
  std::mt19937_64 rng(239);
  const Values t{100,200,300,400};
  std::vector<md::State> states;
  for (std::size_t i = 0; i < t.size(); ++i)
    states.push_back({{{static_cast<double>(i),0,0}},{{1.+i,-2,0.5}},{2.}});
  Ladder ladder(t,states);
  double mismatch = 0, energy = 0;
  bool labels = true;
  for (int step = 1; step <= 15; ++step) {
    const auto f = ladder.exchange_only(flat,rng);
    for (std::size_t slot = 0; slot < t.size(); ++slot) {
      const auto id = f.walker[slot];
      const auto& state = ladder.at(slot);
      labels &= state.x == states[id].x && f.walker == ladder.labels();
      const auto scaled = std::sqrt(t[slot]/t[id])*states[id].v.front();
      mismatch = std::max(mismatch,norm(state.v.front()-scaled));
      energy = std::max(energy,std::abs(f.kinetic[slot]/t[slot]-md::kinetic(states[id])/t[id]));
    }
    if (step == 1) s.require("first even pairs",f.walker == std::vector<std::size_t>{1,0,3,2});
    if (step == 2) s.require("second odd pair",f.walker == std::vector<std::size_t>{1,3,0,2});
  }
  s.require("walker coordinates follow the permutation",labels);
  s.check("velocity scaling in both directions",mismatch,1e-13);
  s.check("reduced kinetic energy of each walker",energy,1e-14);
  s.require("alternating attempts",ladder.edges()[0].attempts == 8 && ladder.edges()[1].attempts == 7 &&
            ladder.edges()[2].accepted == 8);
  const auto walker = ladder.walkers()[0];
  s.require("cold-hot-cold with initial endpoint",walker.round_trips == 2 && walker.completed_sweeps == 15 &&
            walker.cold_samples == 4 && walker.hot_samples == 4);
  s.check("mean completed trip interval",walker.mean_trip_sweeps()-7.5,0);
  auto expected = ladder;
  ladder.reset_statistics();
  s.require("reset clears counters",ladder.sweeps() == 0 && ladder.walkers()[0].round_trips == 0 &&
            ladder.edges()[0].attempts == 0);
  s.require("reset retains the alternating schedule",
            ladder.exchange_only(flat,rng).walker == expected.exchange_only(flat,rng).walker);
}

void exact_two_state(Suite& s) {
  // The only two states are assignments of configurations A and B to a pair
  // of temperatures. Their probability ratio is exactly exp(-delta_beta*dU).
  std::mt19937_64 rng(368);
  const Values t{250,500};
  Ladder ladder(t,{{{{0,0,0}},{{}},{1}},{{{1,0,0}},{{}},{1}}});
  const auto field = [](const geo::Positions& x) { return geo::Evaluation{6*x[0].x,{{-6,0,0}}}; };
  const double ratio = std::exp(-6*(1/t[0]-1/t[1])/geo::gas_constant);
  constexpr int n = 40000;
  int upper_at_cold = 0;
  bool aligned = true;
  for (int i = 0; i < n; ++i) {
    const auto f = ladder.exchange_only(field,rng);
    upper_at_cold += f.walker[0] == 1;
    aligned &= f.potential[0] == 6*f.walker[0] && f.potential[1] == 6*f.walker[1];
  }
  s.require("post-swap energies correspond to walker identities",aligned);
  s.require("two replicas propose every sweep",ladder.edges()[0].attempts == n);
  s.check("two-state stationary probability",static_cast<double>(upper_at_cold)/n-ratio/(1+ratio),0.01);
  s.check("two-state exact acceptance",ladder.edges()[0].acceptance()-2*ratio/(1+ratio),0.02);
}

void canonical(Suite& s) {
  std::mt19937_64 rng(10027);
  const Values t{200,300,450,675};
  auto ladder = Ladder::from_positions(t,{{}},{1},rng);
  const auto harmonic = [](const geo::Positions& x) { return geo::Evaluation{312.5*norm2(x[0]),{-625*x[0]}}; };
  constexpr double dt = 0.003;
  for (int i = 0; i < 500; ++i) ladder.sweep(harmonic,dt,10,18,rng);
  ladder.reset_statistics();
  constexpr int n = 5000;
  Values potential, u(4), v(4);
  for (int i = 0; i < n; ++i) {
    auto f = ladder.sweep(harmonic,dt,10,18,rng);
    for (std::size_t k = 0; k < t.size(); ++k) {
      u[k] += f.potential[k]/(t[k]*geo::gas_constant);
      v[k] += f.kinetic[k]/(t[k]*geo::gas_constant);
      potential.push_back(f.potential[k]);
    }
  }
  const auto m = temperature_mbar(t,potential,potential,360,500);
  for (std::size_t k = 0; k < t.size(); ++k) {
    s.check("configurational equipartition at each slot",u[k]/n-1.5,0.10);
    s.check("kinetic equipartition at each slot",v[k]/n-1.5,0.10);
    s.check("same MD clock at each temperature",ladder.at(k).time-55000*dt,1e-8,"ps");
    s.require("every walker covers both endpoints",ladder.walkers()[k].round_trips > 100);
    s.check("exact configurational log partition ratio",m.states[k].value+1.5*std::log(t[k]/t[0]),0.09);
  }
  for (std::size_t k = 0; k+1 < t.size(); ++k) {
    // For three harmonic coordinates, U_i/(RT_i) and U_j/(RT_j) are
    // independent Gamma(3/2) variables. The acceptance is twice P(U_i>U_j).
    const double x = (t[k]-t[k+1])/(t[k]+t[k+1]);
    const double exact = 1+2*(std::asin(x)+x*std::sqrt(1-x*x))/std::numbers::pi;
    s.check("harmonic exchange acceptance vs beta integral",ladder.edges()[k].acceptance()-exact,0.05);
  }
  const double rt = 360*geo::gas_constant;
  s.check("unsampled target log normalizer",m.free_energy.value+1.5*std::log(360/200.),0.05);
  s.check("target mean energy",m.mean.value/rt-1.5,0.075);
  s.check("target configurational heat capacity divided by R",m.variance.value/(rt*rt)-1.5,0.14);
  s.require("joint uncertainty and overlap diagnostics",m.blocks == 10 && m.mean.standard_error > 0 &&
            m.free_energy.standard_error > 0 && m.weakest_gap > 0.5 && m.weakest_gap <= m.overlap_gap &&
            m.weight_effective_count > 15000 && m.weight_effective_count < 20000);

  // Translation-invariant two-particle spring with different masses.
  auto fixed = Ladder::from_positions(t,{{},{0.2,0,0}},{1,4},rng,true);
  auto bond = [](const geo::Positions& x) {
    const auto d = x[0]-x[1];
    return geo::Evaluation{50*norm2(d),{-100*d,100*d}};
  };
  for (int step = 0; step < 100; ++step) fixed.sweep(bond,dt,4,15,rng);
  for (std::size_t i = 0; i < t.size(); ++i)
    s.check("zero total momentum survives exchange",norm(md::momentum(fixed.at(i))),1e-12);
}

void double_well(Suite& s) {
  // Tilted metastable coordinate and two independent harmonic coordinates.
  // Integrating y and z gives a common factor in each basin probability.
  std::mt19937_64 rng(78578);
  const Values t{200,320,500,800,1250};
  auto ladder = Ladder::from_positions(t,{{-0.2,0,0}},{1},rng);
  const auto well = [](const geo::Positions& x) {
    const double q = x[0].x/0.2, f = q*q-1;
    const double u = 14*f*f+1.6*q+300*(x[0].y*x[0].y+x[0].z*x[0].z);
    return geo::Evaluation{u,{{-(56*f*q+1.6)/0.2,-600*x[0].y,-600*x[0].z}}};
  };
  Values u, basin;
  int cold = 0;
  for (int i = -1000; i < 10000; ++i) {
    const auto f = ladder.sweep(well,0.0015,20,25,rng);
    if (i < 0) continue;
    cold += ladder.at(0).x[0].x > 0;
    if (i%5) continue;
    for (std::size_t j = 0; j < t.size(); ++j) {
      u.push_back(f.potential[j]);
      basin.push_back(ladder.at(j).x[0].x > 0);
    }
  }
  const auto exact = [](double temperature) {
    double z = 0, right = 0;
    for (int i = -10000; i < 10000; ++i) {
      const double q = (i+0.5)*0.0003;
      const double w = std::exp(-(14*std::pow(q*q-1,2)+1.6*q)/(geo::gas_constant*temperature));
      z += w;
      if (q > 0) right += w;
    }
    return right/z;
  };
  const auto m = temperature_mbar(t,u,basin,300,200);
  s.check("cold right-well population vs quadrature",cold/10000.-exact(200),0.065);
  s.check("reweighted right-well population vs quadrature",m.mean.value-exact(300),0.05);
  s.require("resolvable basin uncertainty",m.mean.standard_error > 0 && m.mean.standard_error < 0.045);
}

void two_windows(Suite& s) {
  // Two binary ensembles with P(X=1) of 1/4 and 3/4. The complete data
  // contain exactly these proportions. Deleting one of four whole blocks
  // leaves 12 points with either five or seven ones.
  const Values x{0,1,0,0, 0,1,0,0, 0,1,1,1, 0,1,1,1};
  Values a, b, target;
  for (double point : x) {
    a.push_back(-std::log(point ? 0.25 : 0.75));
    b.push_back(-std::log(point ? 0.75 : 0.25));
    target.push_back(-std::log(point ? 1./3 : 2./3));
  }
  const auto m = block_mbar({a,b},target,x,2);
  s.check("enumerated binary ensemble target",m.mean.value-1./3,1e-12);
  s.check("normalized binary free energy",m.free_energy.value,1e-12);
  // With m ones and n=12 the MBAR normalization for t=exp(f1-f0)
  // reduces to 3n*t^2 - (8n-16m)*t - 3n = 0. Take the positive root.
  const auto closed = [](int ones) {
    const double d = (8*12-16*ones)/36.;
    const double t = 0.5*(d+std::sqrt(d*d+4));
    const double z0 = (12-ones)*(2./3)/(6*(3+t)/4);
    const double z1 = ones*(1./3)/(6*(1+3*t)/4);
    return std::pair{z1/(z0+z1),-std::log(z0+z1)};
  };
  const auto [y5,f5] = closed(5);
  const auto [y7,f7] = closed(7);
  s.check("nonlinear mean uncertainty vs explicit refits",
          m.mean.standard_error-std::sqrt(0.75)*std::abs(y5-y7),1e-9);
  s.check("nonlinear free energy uncertainty vs explicit refits",
          m.free_energy.standard_error-std::sqrt(0.75)*std::abs(f5-f7),1e-9);
}

void correlations(Suite& s) {
  // Perfectly repeated values within 20-sweep blocks and across all slots.
  // Equal normalized ensembles make the exact jackknife algebra elementary.
  Values y(400), zero(400), shift(400,2);
  for (std::size_t i = 0; i < y.size(); ++i) y[i] = (i/40)%2 ? 1. : -1.;
  const auto result = block_mbar({zero,shift},zero,y,20);
  s.check("correlated sample mean",result.mean.value,1e-14);
  s.check("synchronized jackknife analytic error",result.mean.standard_error-1./3,1e-13);
  s.check("coincident normalized states",result.states[1].value-2,1e-13);
  s.check("weight count ignores time correlation",result.weight_effective_count-400,1e-10);
  s.require("correlated error differs from independent-column error",
            result.mean.standard_error > 6*blocked_mean(y,1).standard_error);

  // A stationary AR(1) has Cov(x_t,x_{t+k})=rho^k. Compute the exact
  // finite-length variance of its sample mean by summing that covariance.
  std::mt19937_64 rng(4556);
  std::normal_distribution<double> normal;
  constexpr double rho = 0.95;
  Values x(100000);
  x.front() = normal(rng);
  double var = 1, correlation = 1;
  for (std::size_t i = 1; i < x.size(); ++i) {
    x[i] = rho*x[i-1]+std::sqrt(1-rho*rho)*normal(rng);
    correlation *= rho;
    var += 2*(1.-double(i)/x.size())*correlation;
  }
  const auto blocked = blocked_mean(x,500), naive = blocked_mean(x,1);
  s.check("block averaging vs AR(1) covariance sum",blocked.standard_error/std::sqrt(var/x.size())-1,0.22);
  s.require("autocorrelation inflates the uncertainty",blocked.standard_error > 4*naive.standard_error);
}

void large_offsets(Suite& s) {
  const Values a{0.,.5,1.,0.,.25,1.,1.,0.}, b{.5,0.,0.,1.,.75,0.,0.,1.};
  const Values y{0.,2.,1.,.5,0.,0.,1.,1.};
  const MbarOptions precise{.tolerance=1e-14};
  const auto original = block_mbar({a,b},y,b,1,precise);
  auto u = a, v = b, t = y, observable = b;
  constexpr double offset = 1e12;
  for (std::size_t i = 0; i < a.size(); ++i) {
    const double common = i%2 ? -offset : offset;
    u[i] += common-offset;
    v[i] += common;
    t[i] += common+offset;
    observable[i] -= offset;
  }
  const auto shifted = block_mbar({u,v},t,observable,1,precise);
  s.check("restore sampled-state offset",shifted.states[1].value-offset-original.states[1].value,1e-4);
  s.check("restore unsampled offset",shifted.free_energy.value-2*offset-original.free_energy.value,2e-4);
  s.check("restore observable offset",shifted.mean.value+offset-original.mean.value,1e-4);
  s.check("offset independent target uncertainty",shifted.free_energy.standard_error-
           original.free_energy.standard_error,1e-13);
  s.check("offset independent observable uncertainty",shifted.mean.standard_error-original.mean.standard_error,1e-13);
  s.check("offset independent variance",shifted.variance.value-original.variance.value,1e-13);
  s.check("offset independent overlap",shifted.weakest_gap-original.weakest_gap,1e-13);
  const Values kelvin{250,400};
  auto tail = a;
  tail.back() = 5000;
  const auto finite_tail = block_mbar({a,b},tail,y,1);
  tail.back() = 1e20;
  const auto extreme_tail = block_mbar({a,b},tail,y,1);
  s.check("large repulsive energy leaves target normalization resolved",
          extreme_tail.free_energy.value-finite_tail.free_energy.value,1e-13);
  s.check("large repulsive energy leaves observable resolved",extreme_tail.mean.value-finite_tail.mean.value,1e-13);
  const auto base = temperature_mbar(kelvin,a,y,300,1);
  auto displaced = a;
  for (auto& e : displaced) e += offset;
  const auto trial = temperature_mbar(kelvin,displaced,y,300,1);
  const long double change = (offset/250.L-offset/300.L)/geo::gas_constant;
  s.check("temperature-dependent change in energy origin",double(trial.free_energy.value+change)-
          base.free_energy.value,2e-5);
  s.check("temperature reweighting origin independence",trial.mean.value-base.mean.value,1e-13);
  s.check("temperature reweighting offset uncertainty",trial.free_energy.standard_error-
          base.free_energy.standard_error,1e-13);
  s.require("mismatched energy row rejected before centering",rejects([&] { block_mbar({a,{0}},y,b,1); }));
}

void failures(Suite& s) {
  std::mt19937_64 rng(23);
  s.require("reject duplicate temperatures",rejects([&] { Ladder::from_positions({300,300},{{}},{1},rng); }));
  s.require("reject nonpositive temperature",rejects([&] { Ladder::from_positions({0,300},{{}},{1},rng); }));
  s.require("reject unequal masses",rejects([] { Ladder({200,300},{{{{}},{{}},{1}},{{{}},{{}},{2}}}); }));
  s.require("reject inconsistent times",rejects([] { Ladder({200,300},{{{{}},{{}},{1}},{{{}},{{}},{1},1}}); }));
  s.require("reject one-particle fixed momentum",rejects([&] { Ladder::from_positions({200,300},{{}},{1},rng,true); }));
  auto ladder = Ladder::from_positions({300,450},{{}},{1},rng);
  s.require("reject missing propagation",rejects([&] { ladder.sweep(flat,0.001,0,1,rng); }));
  int calls = 0;
  const auto fail = [&](const geo::Positions& x) {
    auto e = flat(x);
    if (++calls == 4) e.energy = std::numeric_limits<double>::quiet_NaN();
    return e;
  };
  s.require("failed propagation leaves synchronized state",rejects([&] { ladder.sweep(fail,0.001,2,1,rng); }) &&
            ladder.at(0).time == 0 && ladder.at(1).time == 0 && ladder.sweeps() == 0 && ladder.edges()[0].attempts == 0);
  s.require("incomplete block",rejects([] { blocked_mean(Values{1,2,3,4,5},2); }));
  s.require("one block",rejects([] { blocked_mean(Values{1,2},2); }));
  const Values z(6);
  s.require("disconnected states",rejects([&] {
    block_mbar({{0,5000,0,5000,0,5000},{5000,0,5000,0,5000,0}},z,z,1);
  }));
  s.require("removing sole bridging block breaks overlap",rejects([&] {
    block_mbar({{0,5000,0,5000,0,0},{5000,0,5000,0,0,0}},z,z,1);
  }));
  s.require("weak overlap below caller limit",rejects([&] {
    block_mbar({{0,5,0,5,0,5},{5,0,5,0,5,0}},z,z,1,{.minimum_gap=0.3});
  }));
  s.require("incomplete sweep",rejects([&] { temperature_mbar(Values{100,200,300,400},z,z,1,1); }));
  s.require("nonfinite observable",rejects([&] {
    auto y = z;
    y[2] = std::numeric_limits<double>::quiet_NaN();
    block_mbar({z,z},z,y,1);
  }));
}

int main() {
  Suite s;
  permutation(s);
  exact_two_state(s);
  canonical(s);
  double_well(s);
  two_windows(s);
  correlations(s);
  large_offsets(s);
  failures(s);
  return s.done();
}
