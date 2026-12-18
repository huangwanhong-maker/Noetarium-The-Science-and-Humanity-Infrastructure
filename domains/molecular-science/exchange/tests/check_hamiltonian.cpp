#include <molecular_science/exchange/hamiltonian.hpp>
#include <molecular_science/exchange/replicas.hpp>
#include <molecular_science/exchange/switching.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>
#include <random>
#include <stdexcept>

namespace {

namespace geo = molecular_science::geometry;
namespace md = molecular_science::dynamics;
using namespace molecular_science::exchange::hamiltonian;
using molecular_science::exchange::Values;
using calx::verification::Suite;

template<class F> bool rejects(F fn) {
  try { fn(); } catch (const std::exception&) { return true; }
  return false;
}

void assignment(Suite& s) {
  constexpr std::size_t k = 5;
  Matrix u(k,Values(k)), shifted = u, exact = u, observed = u;
  Permutation p(k);
  std::iota(p.begin(),p.end(),std::size_t{0});
  for (std::size_t i = 0; i < k; ++i) {
    for (std::size_t j = 0; j < k; ++j) {
      u[i][j] = ((19*i+7*j+17*i*j)%23)/8.;
      shifted[i][j] = u[i][j]+1e9*i-2e9*j;
    }
  }
  const Assignments model(u), other(shifted);
  const auto weight = [&] {
    double exponent = 0;
    for (std::size_t i = 0; i < k; ++i) exponent -= u[i][p[i]];
    return std::exp(exponent);
  };
  double z = 0;
  do {
    const auto w = weight();
    z += w;
    for (std::size_t i = 0; i < k; ++i) exact[i][p[i]] += w;
  } while (std::next_permutation(p.begin(),p.end()));
  double normalization = 0, error = 0, gauge = 0;
  do {
    const double logp = model.log_probability(p);
    error = std::max(error,std::abs(logp-std::log(weight()/z)));
    gauge = std::max(gauge,std::abs(logp-other.log_probability(p)));
    normalization += std::exp(logp);
  } while (std::next_permutation(p.begin(),p.end()));
  s.check("all 120 log probabilities by enumeration",error,1e-13);
  s.check("probability normalization",normalization-1,1e-13);
  s.check("independent row and column gauges",gauge,1e-13);
  std::mt19937_64 rng(700);
  constexpr int draws = 24000;
  for (int n = 0; n < draws; ++n) {
    auto sample = model.draw(rng);
    for (std::size_t i = 0; i < k; ++i) observed[i][sample[i]] += 1./draws;
  }
  const Values y{.1,2,-3,7,1.5};
  const auto marginal = model.marginals();
  const auto mean = model.conditional_means(y);
  double draw_error = 0, marginal_error = 0, avg_error = 0;
  for (std::size_t i = 0; i < k; ++i) {
    double target = 0;
    for (std::size_t j = 0; j < k; ++j) {
      const auto probability = exact[i][j]/z;
      marginal_error = std::max(marginal_error,std::abs(probability-marginal[i][j]));
      draw_error = std::max(draw_error,std::abs(probability-observed[i][j]));
      target += probability*y[j];
    }
    avg_error = std::max(avg_error,std::abs(target-mean[i]));
  }
  s.check("exact slot marginals",marginal_error,1e-14);
  s.check("conditional observable",avg_error,1e-14);
  s.check("independent categorical draws",draw_error,.018);
  const Assignments uniform(Matrix(12,Values(12,-1e5)));
  Permutation twelve(12);
  std::iota(twelve.begin(),twelve.end(),std::size_t{0});
  s.check("uniform 12! assignments",uniform.log_probability(twelve)+std::lgamma(13.),1e-13);
  const Assignments rare({{0,1e5,1e5},{0,1e5,1e5},{1e5,0,0}});
  s.check("degenerate high-cost optimum",rare.log_probability({0,1,2})+std::log(4.),1e-13);
  s.check("finite log of tiny probability",rare.log_probability({1,2,0})+2e5+std::log(4.),1e-10);
}

double spring(double l) { return 30+50*l; }
geo::Vec3 center(double l) { return {.19*l,0,0}; }
geo::Evaluation trap(const geo::Positions& x, double l) {
  const auto d = x.front()-center(l);
  return {.5*spring(l)*norm2(d)+1.2*l,{-spring(l)*d}};
}

void pair(Suite& s) {
  const std::vector<Slot> slots{{0,250},{1,425}};
  const std::vector<md::State> start{
    {{{-.09,.1,.04}},{{.6,-.9,.4}},{2}},
    {{{.26,-.03,.18}},{{-.1,.3,.2}},{2}}
  };
  Matrix u(2,Values(2));
  for (int i : {0,1})
    for (int j : {0,1}) u[i][j] = trap(start[j].x,slots[i].lambda).energy/slots[i].thermal_energy();
  const double log_ratio = swap_log_ratio(u,0,1);
  const double swapped = std::exp(-u[0][1]-u[1][0]), same = std::exp(-u[0][0]-u[1][1]);
  const double target = swapped/(same+swapped);
  s.check("two-state swap odds",log_ratio-std::log(swapped/same),1e-14);
  std::mt19937_64 rng(99);
  for (auto kernel : {Kernel::neighbors,Kernel::conditional}) {
    Ladder ladder(slots,start);
    double error = 0, kinetic = 0, mean = 0;
    bool correct = true;
    constexpr int samples = 14000;
    for (int n = 0; n < samples; ++n) {
      const auto before = ladder.labels();
      auto f = ladder.exchange_only(trap,kernel,rng);
      correct &= f.evaluations == 4 && f.local.empty() && f.walker == ladder.labels();
      if (kernel == Kernel::neighbors)
        correct &= f.swaps.size() == 1 && std::abs(f.swaps[0].decision.log_ratio-(before[0] ? -log_ratio : log_ratio)) < 1e-13;
      else correct &= f.swaps.empty();
      for (int i : {0,1}) {
        const auto id = f.walker[i];
        correct &= id == before[f.origin[i]] && ladder.at(i).x == start[id].x;
        kinetic = std::max(kinetic,std::abs(md::kinetic(ladder.at(i))/slots[i].thermal_energy()-
                                           md::kinetic(start[id])/slots[id].thermal_energy()));
        for (int j : {0,1}) error = std::max(error,std::abs(f.reduced[j][i]-u[j][id]));
      }
      mean += f.walker[0];
    }
    const std::string tag = kernel == Kernel::neighbors ? "pair Metropolis " : "conditional Gibbs ";
    s.require(tag+"walker identities and decisions",correct);
    s.check(tag+"reduced kinetic invariant",kinetic,1e-11);
    s.check(tag+"reindexed energy matrix",error,1e-13);
    s.check(tag+"occupancy against partition ratio",mean/samples-target,.02);
  }
}

void local(Suite& s) {
  const std::vector<Slot> slots{{0,300},{.5,300},{1,400}};
  const md::State start{{{.28,-.09,.05}},{{0,0,0}},{1.5},1.8};
  for (const double dt : {.095,.8}) {
    std::mt19937_64 rng(23), reference(23);
    Ladder ladder(slots,{start,start,start});
    const auto f = ladder.sweep(trap,{dt,1},Kernel::neighbors,rng);
    double error = 0;
    bool match = true;
    for (std::size_t i = 0; i < slots.size(); ++i) {
      const auto [l,t] = slots[i];
      const auto x = start.x.front(), v = md::maxwell(start.masses,t,reference,false).front();
      const double h = spring(l)*dt/(2*start.masses[0]);
      const auto d = x-center(l);
      const auto trial = x+dt*(v-h*d);
      const auto vf = v-h*(d+trial-center(l));
      const double log_ratio = (.5*spring(l)*(norm2(d)-norm2(trial-center(l)))+
                                .5*start.masses[0]*(norm2(v)-norm2(vf)))/slots[i].thermal_energy();
      const bool accepted = log_ratio >= 0 || std::log1p(-std::uniform_real_distribution<double>{}(reference)) <= log_ratio;
      const auto j = std::find(f.origin.begin(),f.origin.end(),i)-f.origin.begin();
      const auto& state = ladder.at(j);
      match &= f.local[i].accepted == accepted && state.time == start.time;
      error = std::max({error,std::abs(log_ratio-f.local[i].log_ratio)/(1+std::abs(log_ratio)),
                norm(state.x[0]-(accepted ? trial : x)),
                norm(state.v[0]-std::sqrt(slots[j].kelvin/t)*(accepted ? -vf : v))});
    }
    s.require("HMC accepts or retains refreshed momenta",match && f.evaluations == 12);
    s.check("direct one-step oscillator and Hamiltonian error",error,1e-12);
    const auto odd = ladder.exchange_only(trap,Kernel::neighbors,rng);
    s.require("alternating edges",odd.swaps.size() == 1 && odd.swaps.front().left == 1);
  }
}

void equilibrium(Suite& s) {
  const std::vector<Slot> slots{{0,260},{.5,335},{1,305}};
  const Slot target{.75,300};
  const md::State start{{{}},{{}},{1}};
  Ladder ladder(slots,{start,start,start});
  std::mt19937_64 rng(157);
  Samples samples;
  Values potential(3), momentum(3);
  double cross_error = 0;
  int accepted = 0;
  constexpr int count = 12000;
  for (int step = -100; step < count; ++step) {
    auto f = ladder.sweep(trap,{.125,1},Kernel::conditional,rng);
    if (step < 0) continue;
    Values u,y;
    for (int i : {0,1,2}) {
      const auto& state = ladder.at(i);
      const auto& x = state.x;
      accepted += f.local[i].accepted;
      potential[i] += spring(slots[i].lambda)*norm2(x[0]-center(slots[i].lambda))/slots[i].thermal_energy();
      momentum[i] += 2*md::kinetic(state)/slots[i].thermal_energy();
      for (int j : {0,1,2})
        cross_error = std::max(cross_error,std::abs(f.reduced[j][i]-trap(x,slots[j].lambda).energy/slots[j].thermal_energy()));
      u.push_back(trap(x,target.lambda).energy/target.thermal_energy());
      y.push_back(x[0].x);
    }
    if (step%4 == 0) samples.append(f,u,y);
  }
  s.require("stationary chain includes rejected trajectories",accepted > 2*count && accepted < 3*count);
  s.check("all cross energies after propagation and permutation",cross_error,1e-12);
  for (int i : {0,1,2}) {
    s.check("canonical potential energy",potential[i]/(3*count)-1,.05);
    s.check("canonical kinetic energy",momentum[i]/(3*count)-1,.05);
  }
  const auto fit = samples.estimate(300);
  const auto free_energy = [](Slot h) {
    return 1.5*std::log(spring(h.lambda)/h.thermal_energy())+1.2*h.lambda/h.thermal_energy();
  };
  s.require("synchronized MBAR overlap and block counts",samples.sweeps() == 3000 && fit.blocks == 10 &&
            fit.weakest_gap > .25 && fit.weight_effective_count > 3000 && fit.mean.standard_error > 0);
  s.check("unsampled oscillator free energy",fit.free_energy.value-free_energy(target)+free_energy(slots.front()),.07);
  s.check("unsampled oscillator mean",fit.mean.value-center(target.lambda).x,.01);
  s.check("unsampled oscillator variance",fit.variance.value-target.thermal_energy()/spring(target.lambda),.003);
}

void discrete(Suite& s) {
  // Exact equilibrium histograms with Z_0 = 4, Z_1 = 8 and Z_target = 5.
  Samples samples;
  Frame frame{};
  for (int t = 0; t < 16; ++t) {
    frame.sweep = t+1;
    frame.reduced = Matrix(2);
    Values u,y;
    for (bool high : {t%4 == 3,t%4 != 0}) {
      frame.reduced[0].push_back(-std::log(high ? 1. : 3.));
      frame.reduced[1].push_back(-std::log(high ? 6. : 2.));
      u.push_back(-std::log(high ? 3. : 2.));
      y.push_back(high);
    }
    samples.append(frame,u,y);
  }
  auto fit = samples.estimate(4);
  s.check("two-level partition functions",fit.states[1].value+std::log(2.),1e-9);
  s.check("exact reweighted normalization",fit.free_energy.value+std::log(1.25),1e-9);
  s.check("exact reweighted mean",fit.mean.value-.6,1e-9);
  s.check("exact reweighted variance",fit.variance.value-.24,1e-9);
  s.check("complete blocks have identical composition",fit.mean.standard_error,1e-13);
  frame.sweep += 2;
  s.require("irregular time blocks rejected",rejects([&]{samples.append(frame,Values{1,2},Values{1,2});}));
  s.require("incomplete blocks rejected",rejects([&]{samples.estimate(3);}));
}

void invalid(Suite& s) {
  const Assignments model(Matrix(2,Values(2)));
  s.require("permutation validation",rejects([&]{model.log_probability({1,1});}) && rejects([&]{model.log_probability({1,2});}));
  s.require("missing or nonfinite costs",rejects([&]{Assignments a({{0,2},{1}});}) &&
            rejects([&]{Assignments a({{0,NAN},{1,0}});}));
  s.require("bounded assignment storage",rejects([&]{Assignments a(Matrix(21,Values(21)));}));
  s.require("invalid exchange pair",rejects([&]{swap_log_ratio({{1,2},{2,1}},0,0);}));
  std::mt19937_64 rng(321);
  const std::vector<Slot> slots{{0,320},{1,320}};
  const md::State initial{{{.1,.2,.3}},{{0,0,1}},{2}};
  auto bad = initial;
  bad.masses[0] = 5;
  s.require("mass mismatch",rejects([&]{Ladder t(slots,{initial,bad});}));
  s.require("invalid temperature",rejects([&]{Ladder t({{0,0},{1,300}},{initial,initial});}));
  Ladder ladder(slots,{initial,initial});
  int calls = 0;
  auto broken = [&](const geo::Positions& x, double l) {
    if (++calls == 8) return geo::Evaluation{};
    return trap(x,l);
  };
  s.require("late cross-evaluation failure is atomic",rejects([&]{ladder.sweep(broken,{.08,2},Kernel::neighbors,rng);}) &&
            calls == 8 && !ladder.sweeps() && ladder.at(0).x == initial.x && ladder.at(1).v == initial.v);
  s.require("invalid dt",rejects([&]{ladder.sweep(trap,{0,1},Kernel::neighbors,rng);}));
  s.require("step count overflow",rejects([&]{ladder.sweep(trap,{.1,std::numeric_limits<std::size_t>::max()},
                                                    Kernel::conditional,rng);}));
}

} // namespace

int main() {
  Suite s;
  assignment(s);
  pair(s);
  local(s);
  equilibrium(s);
  discrete(s);
  invalid(s);
  return s.done();
}
