// Checks of coupled learning in a network of variable resistors (coupled_learning.hpp).
//
// - Kirchhoff: two resistors in series divide the voltage as k₁/(k₁ + k₂), and two in parallel add (1e−14).
// - Realisability: on a 16-vertex, 40-edge network with inputs between 0 and 1 V, every output of 100 random networks
//   lies between 0 and 1 V; a target of 1.2 V is therefore not learnt (the cost stays above ½ (0.2)² = 0.02 V²).
// - The allosteric task: 1 V across one pair of vertices, four chosen voltages at four others, learnt from the
//   untrained network's cost to below 1e−12 V² in 1000 steps (η = 0.1, α = 1).
// - A linear map set by a teacher network of the same graph (two inputs, a ground and a 1 V rail; two outputs): after
//   200 passes over 20 examples the held-out cost falls by more than 300 times and the held-out accuracy of the
//   classifier it implies (which output is larger) is at least 0.98.
// - The nudge: without noise, the held-out costs at η = 0.01 and η = 1 differ by less than 20%; with an error of
//   σ = 1e−3 V² in each measured squared voltage, η = 1 ends more than ten times lower than η = 0.01 (the contrast's
//   error is σ/(√2 η)).
// - The device: conductances bounded to [0.5, 2] k₀ (the teacher's span is 0.2 to 5 k₀) end within 20% of the unbounded
//   network, the 40 conductances being more than the map needs; bounded to [0.95, 1.05] k₀ they end more than ten
//   times higher. At 16 geometric levels between 0.05 and 20 k₀ no step moves a conductance by half a level, so every
//   update rounds away and the network never learns (its cost stays that of its start); at 4096 levels it ends within
//   four times the continuous network.
// - Energy: the power of a state equals what the input sources deliver, Σ_i V_i I_i (Tellegen; relative 1e−12); the
//   energy of training is reported.
// - Materials: copper and silicon metal, both critical raw materials, are named.

#include <physical_computing/learning/coupled_learning.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <string>

using namespace physical_computing;
using namespace physical_computing::learning;
namespace pd = physis::discretisation;

int main() {
  calx::verification::Suite s;

  // Kirchhoff.
  {
    pd::ResistorLearningNetwork series(3, {{0, 1}, {1, 2}}, {0, 2}, {1});
    series.set_conductances({2.0, 3.0});
    pd::ResistorLearningNetwork parallel(3, {{0, 1}, {0, 1}, {1, 2}}, {0, 2}, {1});
    parallel.set_conductances({0.5, 1.5, 3.0});
    s.check("Kirchhoff: series and parallel resistors",
            std::max(std::fabs(series.read({1.0, 0.0})[0] - 0.4), std::fabs(parallel.read({1.0, 0.0})[0] - 0.4)), 1e-14);
  }

  calx::random::Stream gs(3, 1, 0, 0);
  const std::size_t n = 16;
  const auto edges = random_graph(n, 40, gs);
  const std::vector<std::size_t> in{0, 1, 2, 3}, out{14, 15};

  // Realisability.
  {
    calx::random::Stream r(3, 4, 0, 0);
    bool inside = true;
    for (int t = 0; t < 100; t++) {
      CoupledLearningNetwork net(n, edges, in, out);
      std::vector<double> k(edges.size());
      for (auto& x : k) x = std::exp(r.uniform(std::log(0.05), std::log(20.0)));
      net.set_conductances(k);
      for (double v : net.network().read({r.uniform(), r.uniform(), 0.0, 1.0})) inside = inside && v >= -1e-12 && v <= 1 + 1e-12;
    }
    CoupledLearningNetwork net(n, edges, in, out);
    const std::vector<Example> beyond{{{0.3, 0.7, 0.0, 1.0}, {1.2, 0.5}}};
    LearningSettings st;
    st.eta = 0.1;
    net.train(beyond, 2000, st);
    s.require("realisability: outputs lie between the inputs, so 1.2 V is not learnt", inside && net.mean_cost(beyond) > 0.02, "cost " + std::to_string(net.mean_cost(beyond)));
  }

  // The allosteric task.
  {
    CoupledLearningNetwork net(n, edges, {0, 1}, {10, 11, 12, 13});
    const std::vector<Example> task{{{1.0, 0.0}, {0.2, 0.8, 0.5, 0.35}}};
    const double c0 = net.mean_cost(task);
    LearningSettings st;
    st.eta = 0.1;
    net.train(task, 1000, st);
    s.check("allosteric: four chosen voltages learnt", net.mean_cost(task), 1e-12, "from " + std::to_string(c0) + " V^2");
  }

  // A linear map set by a teacher.
  CoupledLearningNetwork teacher(n, edges, in, out);
  {
    calx::random::Stream rk(3, 2, 0, 0);
    std::vector<double> kt(edges.size());
    for (auto& x : kt) x = std::exp(rk.uniform(std::log(0.2), std::log(5.0)));
    teacher.set_conductances(kt);
  }
  calx::random::Stream rx(3, 3, 0, 0);
  auto make = [&](std::size_t m) {
    std::vector<Example> ex;
    for (std::size_t i = 0; i < m; i++) {
      Example e;
      e.input = {rx.uniform(), rx.uniform(), 0.0, 1.0};
      e.target = teacher.network().read(e.input);
      ex.push_back(e);
    }
    return ex;
  };
  const auto train = make(20), test = make(200);
  auto learnt = [&](double eta, double sigma, ElementLimits limits, double* energy = nullptr) {
    CoupledLearningNetwork net(n, edges, in, out, limits);
    LearningSettings st;
    st.eta = eta, st.comparison_noise = sigma;
    const double e = net.train(train, 200, st);
    if (energy) *energy = e;
    return net;
  };
  double energy = 0;
  const auto base = learnt(0.1, 0, {}, &energy);
  const double c_untrained = CoupledLearningNetwork(n, edges, in, out).mean_cost(test), c_base = base.mean_cost(test);
  s.require("regression: the held-out cost falls more than 300 times", c_untrained / c_base > 300,
            std::to_string(c_untrained) + " → " + std::to_string(c_base) + " V^2; training energy " + std::to_string(energy * 1e3) + " mJ over 4000 steps");
  s.require("regression: the implied classifier's held-out accuracy is at least 0.98", base.accuracy(test) >= 0.98,
            std::to_string(base.accuracy(test)) + " (untrained " + std::to_string(CoupledLearningNetwork(n, edges, in, out).accuracy(test)) + ")");

  // The nudge, with and without noise.
  {
    const double small = learnt(0.01, 0, {}).mean_cost(test), full = learnt(1.0, 0, {}).mean_cost(test);
    s.require("nudge: without noise η barely matters (within 20%)", std::fabs(full / small - 1.0) < 0.2, std::to_string(small) + " at η = 0.01, " + std::to_string(full) + " at η = 1");
    const double ns = learnt(0.01, 1e-3, {}).mean_cost(test), nf = learnt(1.0, 1e-3, {}).mean_cost(test);
    s.require("nudge: with noisy comparisons a large η is better (ten times)", ns / nf > 10, std::to_string(ns) + " at η = 0.01, " + std::to_string(nf) + " at η = 1");
  }

  // The device's bounds and levels.
  {
    ElementLimits wide, narrow;
    wide.k_min = 0.5, wide.k_max = 2.0;
    narrow.k_min = 0.95, narrow.k_max = 1.05;
    const double cw = learnt(0.1, 0, wide).mean_cost(test), cn = learnt(0.1, 0, narrow).mean_cost(test);
    s.require("device: bounds of [0.5, 2] k₀ cost nothing, [0.95, 1.05] k₀ raise the floor tenfold", cw / c_base < 1.2 && cn / c_base > 10,
              std::to_string(cw) + " and " + std::to_string(cn));
    ElementLimits coarse, fine;
    coarse.levels = 16, fine.levels = 4096;
    const double cc = learnt(0.1, 0, coarse).mean_cost(test), cf = learnt(0.1, 0, fine).mean_cost(test);
    const double cc0 = CoupledLearningNetwork(n, edges, in, out, coarse).mean_cost(test);  // its start, the levels nearest 1
    s.require("device: at 16 levels every step rounds away and nothing is learnt; 4096 levels end within four times", cc == cc0 && cf / c_base < 4,
              std::to_string(cc) + " (start " + std::to_string(cc0) + ") and " + std::to_string(cf));
  }

  // Energy.
  {
    const auto F = base.network().free_state(test[0].input);
    const auto net = base.network().network();
    double delivered = 0;
    for (std::size_t i = 0; i < in.size(); i++) {
      double current = 0;  // out of the input vertex into the network
      for (const auto& e : net.edges) {
        if (e.a == in[i]) current += e.conductance * (F.potential[e.a] - F.potential[e.b]);
        if (e.b == in[i]) current += e.conductance * (F.potential[e.b] - F.potential[e.a]);
      }
      delivered += test[0].input[i] * current;
    }
    s.check("energy: a state's power is what the sources deliver (Tellegen)", delivered / F.power - 1.0, 1e-12);
  }

  {
    const auto d = base.describe();
    const auto crit = d.materials.critical();
    s.require("materials: copper and silicon metal are critical", crit.size() == 2);
  }
  return s.done();
}
