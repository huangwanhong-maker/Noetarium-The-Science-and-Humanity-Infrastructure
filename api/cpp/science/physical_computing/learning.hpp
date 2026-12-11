// The learning family's experiments (substrates/learning-networks/; ADR 0223), after the photonics adapter.
//
//   learning.coupled  a network of variable resistors learns a linear map set by a teacher network of the same graph,
//                     by coupled learning with bounded, optionally quantised conductances and noisy comparisons; one
//                     training run, its held-out cost and the classifier it implies.
//   learning.flow     a network of tubes learns an allosteric task of four pressures through its radii, by either
//                     reading of the rule; one training run, its regime (Reynolds number, entrance length) after it.
//   learning.spring   an elastic network of springs learns to invert its response by equilibrium propagation or
//                     coupled learning; one training run.
//
// The adapter computes nothing of its own: the networks, their equilibria and the rules are the domain's (on physis's
// contrastive learning). It draws the graphs, the teacher and the examples as the family's checks do. The monograph
// does not treat learning networks (the family's README says so), so the claims tested here are the domain's own
// findings, each named as such.
#pragma once

#include "experiment.hpp"

#include <physical_computing/learning/coupled_learning.hpp>
#include <physical_computing/learning/flow_learning.hpp>
#include <physical_computing/learning/spring_learning.hpp>

#include <calx/random/stream.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace science::physical_computing {

namespace learning_detail {

inline std::string fixed(double x, int digits = 4) {
  const double s = std::pow(10.0, digits);
  return Json::number_text(std::round(x * s) / s);
}

// x to `digits` significant figures, for the words of a summary or a claim.
inline std::string sig(double x, int digits = 4) {
  char b[32];
  std::snprintf(b, sizeof b, "%.*g", digits, x);
  return b;
}

// The operations of a dense Cholesky factorisation and solve of order m: m³/3 + 2m².
inline double cholesky_operations(double m) { return m * m * m / 3 + 2 * m * m; }

inline const char* domain_finding = "the monograph does not treat learning networks; this is the domain's own finding";

}  // namespace learning_detail

inline void add_learning(Catalogue& c) {
  namespace pl = ::physical_computing::learning;
  using learning_detail::fixed;
  using learning_detail::sig;

  // ---- coupled learning in a resistor network -------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "learning.coupled";
    e.family = "learning", e.substrate = "network of variable resistors", e.title = "A resistor network learns a linear map";
    e.header = "substrates/learning-networks/include/physical_computing/learning/coupled_learning.hpp";
    e.model = "Kirchhoff equilibria of a linear resistor network (physis's ResistorLearningNetwork) trained by the coupled learning of Stern, Hexner, Rocks and Liu (2021), "
              "with conductances bounded and optionally quantised, and an error in each element's measured squared voltage";
    e.about = "Sixteen vertices and forty variable resistors learn the map a teacher network of the same graph computes from two inputs, a ground and a 1 V rail, "
              "so that the map is realisable. Every resistor changes itself from the squared voltage across it in a free and a clamped state; no processor "
              "trains it. The held-out cost and the classifier the map implies (which output is larger) are followed over the epochs.";
    e.sources = {"Stern, Hexner, Rocks and Liu 2021, Physical Review X 11, 021045", "Dillavou, Stern, Liu and Durian 2022, Physical Review Applied 18, 014040",
                 "substrates/learning-networks/README.md §2.1"};
    e.task = "a linear map learnt from examples";
    e.profile = "learning.coupled";
    e.rule = "none";
    e.params = {
        {"epochs", "epochs (passes over the examples)", "", 200, 10, 1000, true, true, "the check's 200"},
        {"examples", "training examples", "", 20, 5, 100, true, false, "the check's 20; 200 more are held out"},
        {"eta", "nudge η", "", 0.1, 0.01, 1, false, true, "the clamp's fraction of the way to the target"},
        {"alpha", "learning rate α", "V⁻²", 1, 0.05, 3, false, true, "conductances in units of k₀"},
        {"noise", "error σ of a measured squared voltage", "V²", 0, 0, 0.01, false, false, "the contrast then errs by σ/(√2η)"},
        {"k_min", "least conductance", "k₀", 0.05, 0.01, 1, false, true, "k₀ = 1 mS, declared"},
        {"k_max", "greatest conductance", "k₀", 20, 1.05, 100, false, true, ""},
        {"levels", "levels of a conductance (0 or 1: continuous)", "", 0, 0, 65536, true, false, "geometric between the bounds; the README finds 16 stall and 4096 learn"},
        {"phase", "duration of a phase", "s", 1e-3, 1e-6, 1, false, true, "declared, as the header's; scales the energy and the time"},
        {"seed", "seed of the graph, the teacher and the examples", "", 3, 1, 1000, true, false, "the check's 3"},
    };
    e.run = [](const Args& a) {
      const std::size_t n = 16, seed = a.count("seed");
      calx::random::Stream gs(seed, 1, 0, 0);
      const auto edges = pl::random_graph(n, 40, gs);
      const std::vector<std::size_t> in{0, 1, 2, 3}, out{14, 15};
      pl::ElementLimits lim;
      lim.k_min = a("k_min"), lim.k_max = a("k_max"), lim.levels = a.count("levels");

      pl::CoupledLearningNetwork teacher(n, edges, in, out);
      std::vector<double> kt(edges.size());
      {
        calx::random::Stream rk(seed, 2, 0, 0);
        for (auto& x : kt) x = std::exp(rk.uniform(std::log(0.2), std::log(5.0)));
        teacher.set_conductances(kt);
      }
      calx::random::Stream rx(seed, 3, 0, 0);
      auto make = [&](std::size_t m) {
        std::vector<pl::Example> ex;
        for (std::size_t i = 0; i < m; i++) {
          pl::Example x;
          x.input = {rx.uniform(), rx.uniform(), 0.0, 1.0};
          x.target = teacher.network().read(x.input);
          ex.push_back(x);
        }
        return ex;
      };
      const auto train = make(a.count("examples")), test = make(200);

      pl::LearningSettings st;
      st.eta = a("eta"), st.alpha = a("alpha"), st.comparison_noise = a("noise"), st.phase_duration = a("phase");
      pl::CoupledLearningNetwork net(n, edges, in, out, lim, 1);  // the comparison noise from the header's default stream
      const double c0 = net.mean_cost(test), acc0 = net.accuracy(test);
      const std::size_t epochs = a.count("epochs"), every = std::max<std::size_t>(1, (epochs + 299) / 300);
      std::vector<double> xs{0}, held{c0}, seen{net.mean_cost(train)};
      double energy = 0;
      for (std::size_t ep = 0; ep < epochs; ep++) {
        energy += net.train(train, 1, st);
        if ((ep + 1) % every == 0 || ep + 1 == epochs)
          xs.push_back(static_cast<double>(ep + 1)), held.push_back(net.mean_cost(test)), seen.push_back(net.mean_cost(train));
      }
      const double c1 = held.back(), acc1 = net.accuracy(test);
      const auto& k = net.network().conductances();
      std::size_t at_bound = 0;
      for (double x : k) at_bound += (x <= lim.k_min * (1 + 1e-12) || x >= lim.k_max * (1 - 1e-12)) ? 1 : 0;
      const double steps = static_cast<double>(epochs * train.size());

      // the realisability of a target: 1.2 V from inputs between 0 and 1 V, under the same device and rule (the check's)
      pl::CoupledLearningNetwork side(n, edges, in, out, lim, 1);
      const std::vector<pl::Example> beyond{{{0.3, 0.7, 0.0, 1.0}, {1.2, 0.5}}};
      side.train(beyond, 2000, st);
      const double c_beyond = side.mean_cost(beyond);
      const auto v_beyond = side.network().read(beyond[0].input);

      Result r;
      r.summary = "Over " + std::to_string(epochs) + " epochs the network's held-out cost " + (c1 < c0 ? "falls from " + sig(c0, 3) + " to " + sig(c1, 3) : "stays at " + sig(c0, 3) + " (now " + sig(c1, 3) + ")") +
                  " V² and the classifier it implies goes from " + fixed(acc0, 3) + " to " + fixed(acc1, 3) + " correct, dissipating " + sig(energy, 3) + " J.";
      r.values = {value("cost_start", "held-out cost at the start", c0, "V²"),
                  value("cost_end", "held-out cost at the end", c1, "V²"),
                  value("accuracy_start", "held-out accuracy at the start", acc0, "", "the share of the 200 held-out examples whose larger output is the target's"),
                  value("accuracy_end", "held-out accuracy at the end", acc1),
                  value("energy", "energy of training", energy, "J", "k₀ Σ k ΔV² over both phases of every step, times the phase"),
                  value("steps", "steps of learning", steps),
                  value("at_bound", "conductances at a bound", static_cast<double>(at_bound), "", "of " + std::to_string(k.size()))};
      Series s1 = series("cost", "the cost over the epochs", "epoch", "", xs, "mean cost ½Σ(v − y)²", "V²", {"held out", "training"}, {held, seen});
      s1.log_y = true;
      std::vector<double> learnt(k.begin(), k.end());
      Series s2 = series("conductances", "each resistor's learnt conductance against the teacher's", "teacher's conductance", "k₀", kt, "learnt conductance", "k₀", {"resistors"}, {learnt});
      s2.kind = "points", s2.log_x = true, s2.log_y = true;
      s2.note = "a realisable map is computed by many sets of conductances, so the learnt need not equal the teacher's";
      r.series = {s1, s2};
      r.claims.push_back(claim("coupled.regression",
                               "Coupled learning learns a realisable linear map: the held-out cost falls more than 300 times and the classifier it implies is right on at least 0.98 of the held-out examples",
                               std::string("substrates/learning-networks/README.md §2.1 (") + learning_detail::domain_finding + ")", c0 / c1 > 300 && acc1 >= 0.98,
                               "the cost changes by a factor " + sig(c1 / c0, 3) + " (" + sig(c0, 3) + " to " + sig(c1, 3) + " V²), against 1/300; accuracy " + fixed(acc1, 3)));
      r.claims.push_back(claim("coupled.convex",
                               "A linear resistor network with voltage inputs computes only convex combinations of them: a 1.2 V target from inputs between 0 and 1 V is not learnt, its cost staying above ½(0.2)² = 0.02 V²",
                               std::string("substrates/learning-networks/README.md §5 (") + learning_detail::domain_finding + ")", c_beyond >= 0.02 - 1e-12 && v_beyond[0] <= 1 + 1e-12,
                               "after 2000 steps the output asked for 1.2 V stands at " + sig(v_beyond[0], 4) + " V, the cost at " + sig(c_beyond, 4) + " V²"));

      oh::Workload& w = r.workload;
      w.duration = steps * 2 * a("phase");
      w.core_energy = energy;
      w.operations = steps * static_cast<double>(k.size());  // each element's update, once a step
      // per step: the four input vertices held in both phases and the two outputs clamped; per held-out example the inputs
      w.samples_in = steps * static_cast<double>(2 * in.size() + out.size()) + 200.0 * static_cast<double>(in.size());
      w.bits_in = 12 * w.samples_in;
      // per step: the outputs read in the free state to set the clamp; then the held-out outputs
      w.samples_out = steps * static_cast<double>(out.size()) + 200.0 * static_cast<double>(out.size());
      w.bits_out = 12 * w.samples_out;
      w.memory_bits = (steps + 200.0) * static_cast<double>(in.size() + out.size()) * 12;  // the examples streamed in at 12 bits
      // the same training in software, per step: the free state (m = 12 free vertices) and the clamped state (10) each
      // by a dense Cholesky solve, m³/3 + 2m², after a Laplacian assembled at 4 operations an edge; then a subtraction,
      // two squares and a scaling with its clip, 6 operations an edge
      const double E = static_cast<double>(k.size());
      w.digital_operations = steps * (learning_detail::cholesky_operations(12) + learning_detail::cholesky_operations(10) + 2 * 4 * E + 6 * E);
      w.digital_memory_bits = steps * (2 * E + static_cast<double>(in.size() + out.size())) * 32;
      w.source = "learning.coupled, seed " + std::to_string(seed) + ", noise stream 1";
      r.limits = {"linear resistors; each phase taken to settle (no transients, no parasitic capacitance)", "no drift of a conductance between steps",
                  "the digital baseline trains the same network by the same rule; a direct least-squares fit of the map would cost less still",
                  "the energy of the elements' own comparison and update is not modelled"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- coupled learning in a network of tubes -------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "learning.flow";
    e.family = "learning", e.substrate = "network of tubes", e.title = "A network of tubes learns through its radii";
    e.header = "substrates/learning-networks/include/physical_computing/learning/flow_learning.hpp";
    e.model = "Hagen–Poiseuille tubes, k = πr⁴/(8μL), as a Kirchhoff network (physis's ResistorLearningNetwork), trained by coupled learning (Stern et al. 2021) "
              "read through the radii: each tube set to the conductance the rule asks, or descending the same contrast in its own radius";
    e.about = "Forty tubes joining sixteen junctions learn to answer a pressure across one pair with four chosen pressures at four others. "
              "The flow's regime after learning is reported, since Poiseuille's law holds only for a laminar, fully developed flow.";
    e.sources = {"Stern, Hexner, Rocks and Liu 2021, Physical Review X 11, 021045", "substrates/learning-networks/README.md §2.2"};
    e.task = "an allosteric response of pressures learnt";
    e.profile = "learning.flow";
    e.rule = "none";
    e.params = {
        {"rule", "reading of the rule (0 conductance, 1 radius)", "", 1, 0, 1, true, false, "the check learns by the radius reading"},
        {"steps", "steps of learning", "", 2000, 100, 10000, true, true, "the check's 2000"},
        {"eta", "nudge η", "", 0.1, 0.01, 1, false, true, ""},
        {"rate", "rate α p², the rule's rate times the drive's square", "", 1, 0.01, 10, false, true,
         "α = rate/p² on k/k_ref, and the radius reading's α_r = α r₀²/16, so the learning does not depend on the drive or the starting radius; the check's 1"},
        {"pressure", "pressure across the input pair", "Pa", 100, 1, 10000, false, true, "the targets are 0.2, 0.8, 0.5 and 0.35 of it, as the check's"},
        {"radius0", "starting radius", "m", 2e-4, 5e-5, 1e-3, false, true, "the header's 200 µm; the radii are bounded to [50 µm, 1 mm]"},
        {"length", "length of a tube", "m", 0.01, 1e-3, 0.1, false, true, "the check's 1 cm"},
        {"viscosity", "viscosity", "Pa s", 1.0e-3, 1e-4, 1, false, true, "water at 20 °C, declared"},
        {"phase", "duration of a phase (the flow's settling)", "s", 1, 1e-3, 100, false, true, "declared, as the header's time scale"},
        {"seed", "seed of the graph", "", 3, 1, 1000, true, false, "the check's 3"},
    };
    e.run = [](const Args& a) {
      const std::size_t n = 16, seed = a.count("seed");
      calx::random::Stream g(seed, 1, 0, 0);
      const auto tubes = pl::random_graph(n, 40, g);
      const std::vector<double> lengths(tubes.size(), a("length"));
      const double p = a("pressure"), r0 = a("radius0"), eta = a("eta");
      const std::vector<pl::Example> task{{{p, 0.0}, {0.2 * p, 0.8 * p, 0.5 * p, 0.35 * p}}};
      const bool radius = a.count("rule") == 1;
      const auto rule = radius ? pl::FlowLearningNetwork::Rule::radius : pl::FlowLearningNetwork::Rule::conductance;
      const double alpha = a("rate") / (p * p), rate = radius ? alpha * r0 * r0 / 16 : alpha;
      pl::FlowLearningNetwork flow(n, tubes, lengths, {0, 1}, {10, 11, 12, 13}, r0, a("viscosity"), 5e-5, 1e-3);
      const double k_ref = flow.reference_conductance(), phase = a("phase");

      const double c0 = flow.mean_cost(task);
      const std::size_t steps = a.count("steps"), every = std::max<std::size_t>(1, (steps + 299) / 300);
      std::vector<double> xs{0}, ys{1};
      double energy = 0;
      for (std::size_t k = 0; k < steps; k++) {
        const auto F = flow.network().free_state(task[0].input);
        const auto C = flow.network().clamped_state(task[0].input, task[0].target, eta);
        energy += (F.power + C.power) * k_ref * phase;
        flow.step(task[0], eta, rate, rule);
        if ((k + 1) % every == 0 || k + 1 == steps) xs.push_back(static_cast<double>(k + 1)), ys.push_back(c0 > 0 ? flow.mean_cost(task) / c0 : 0.0);
      }
      const double ratio = ys.back();
      const auto regime = flow.free_regime(task[0].input);
      std::vector<double> radii = flow.radii();
      std::size_t at_bound = 0;
      for (double x : radii) at_bound += (x <= 5e-5 * (1 + 1e-12) || x >= 1e-3 * (1 - 1e-12)) ? 1 : 0;
      std::vector<double> rank, um;
      std::sort(radii.begin(), radii.end());
      for (std::size_t i = 0; i < radii.size(); i++) rank.push_back(static_cast<double>(i + 1)), um.push_back(radii[i] * 1e6);

      Result r;
      r.summary = "By the " + std::string(radius ? "radius" : "conductance") + " reading the tubes learn the four pressures to " + sig(ratio, 3) +
                  " of the starting cost of " + sig(c0, 4) + " Pa² in " + std::to_string(steps) + " steps; afterwards Re = " + sig(regime.reynolds, 3) +
                  " and the flow dissipates " + sig(regime.power, 3) + " W.";
      r.values = {value("cost_start", "cost at the start", c0, "Pa²"),
                  value("cost_ratio", "cost at the end over the start", ratio),
                  value("reynolds", "largest Reynolds number after learning", regime.reynolds, "", "Re = 2ρ|Q|/(πμr), ρ = 1000 kg/m³"),
                  value("entrance", "largest entrance length over its tube", regime.entrance_fraction, "", "0.06 Re d, the laminar correlation"),
                  value("power", "power of the free flow after learning", regime.power, "W"),
                  value("energy", "energy of training", energy, "J", "the power dissipated in the free and clamped states of every step, times the phase"),
                  value("at_bound", "radii at a bound", static_cast<double>(at_bound), "", "of " + std::to_string(radii.size()) + ", bounded to [50 µm, 1 mm]")};
      Series s1 = series("cost", "the cost over the steps, over its start", "step", "", xs, "cost ratio", "", {"cost"}, {ys});
      s1.log_y = true;
      Series s2 = series("radii", "the learnt radii, in order", "tube (by radius)", "", rank, "radius", "µm", {"radius"}, {um});
      s2.kind = "bars";
      s2.note = "every tube starts at " + sig(r0 * 1e6, 3) + " µm";
      r.series = {s1, s2};
      const std::string src = std::string("substrates/learning-networks/README.md §2.2 (") + learning_detail::domain_finding + ")";
      r.claims.push_back(claim("flow.learns", "A network of tubes that changes its radii learns an allosteric task of four pressures by coupled learning, to below 10⁻⁸ of its starting cost", src,
                               ratio < 1e-8, "the cost ends at " + sig(ratio, 3) + " of its start (" + sig(c0, 4) + " Pa²)"));
      r.claims.push_back(claim("flow.laminar", "After learning the flow is laminar and fully developed, as Poiseuille's law needs: Re below 100 and the entrance length under a tenth of a tube",
                               src, regime.reynolds < 100 && regime.entrance_fraction < 0.1,
                               "Re " + sig(regime.reynolds, 3) + ", entrance length " + sig(regime.entrance_fraction, 3) + " of a tube"));

      oh::Workload& w = r.workload;
      const double E = static_cast<double>(tubes.size()), st = static_cast<double>(steps);
      w.duration = st * 2 * phase;
      w.core_energy = energy;
      w.operations = st * E;  // each tube's change of radius, once a step
      w.samples_in = st * (2 * 2 + 4), w.bits_in = 12 * w.samples_in;  // the two input pressures in both phases and the four outputs clamped
      w.samples_out = st * 4, w.bits_out = 12 * w.samples_out;          // the outputs read in the free state to set the clamp
      w.memory_bits = st * 6 * 12;                                      // the example, at 12 bits
      // the same training in software, per step: the free state (14 free junctions) and the clamped state (10) by dense
      // Cholesky solves, m³/3 + 2m², after assembly at 4 operations a tube; then each tube's update, 10 operations by
      // the radius reading, 25 by the conductance reading (a fourth root counted as 20)
      w.digital_operations = st * (learning_detail::cholesky_operations(14) + learning_detail::cholesky_operations(10) + 2 * 4 * E + (radius ? 10 : 25) * E);
      w.digital_memory_bits = st * (2 * E + 6) * 32;
      w.source = "learning.flow, seed " + std::to_string(seed);
      r.limits = {"Poiseuille flow in every tube, no junction losses; rigid tubes between updates", "no mechanism by which a tube sets its own radius, and so no energy for it",
                  "equilibria only: each phase taken to settle in the declared time"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---- learning in an elastic network -------------------------------------------------------------------------------
  {
    Experiment e;
    e.id = "learning.spring";
    e.family = "learning", e.substrate = "elastic network of springs", e.title = "An elastic network learns to invert its response";
    e.header = "substrates/learning-networks/include/physical_computing/learning/spring_learning.hpp";
    e.model = "Central-force springs in the plane at the minimum of their elastic energy (physis's minimise_energy), their stiffnesses learnt by symmetric equilibrium propagation "
              "(Scellier and Bengio 2017) or by coupled learning (Stern et al. 2021)";
    e.about = "A triangular lattice held along its bottom row is pulled up at one node of its top row, which draws two side nodes inward. They are asked to move outward "
              "instead, an inversion of the network's own response after the allosteric tasks of Rocks et al. (2017). Each spring changes its stiffness from what "
              "it alone sees in two or three equilibria.";
    e.sources = {"Rocks et al. 2017, PNAS 114, 2520", "Scellier and Bengio 2017, Frontiers in Computational Neuroscience 11, 24", "Stern, Hexner, Rocks and Liu 2021, Physical Review X 11, 021045",
                 "substrates/learning-networks/README.md §2.3"};
    e.task = "an allosteric response of displacements learnt";
    e.profile = "learning.spring";
    e.rule = "none";
    e.params = {
        {"rule", "rule (0 equilibrium propagation, 1 coupled learning)", "", 0, 0, 1, true, false, ""},
        {"epochs", "steps of learning", "", 1000, 50, 2500, true, true, "the check's 1000"},
        {"rate_ep", "rate of equilibrium propagation", "", 1000, 10, 1e5, false, true, "the check's 1000"},
        {"beta", "nudge β of equilibrium propagation", "", 0.01, 1e-4, 0.1, false, true, "symmetric; the check's 0.01"},
        {"rate_cl", "rate of coupled learning", "", 1e4, 100, 1e6, false, true, "the check's 10⁴"},
        {"eta", "clamp η of coupled learning", "", 0.1, 0.01, 1, false, true, "the check's 0.1"},
        {"delta", "the source's pull", "spacing", 0.05, 0.005, 0.15, false, false, "the check's 0.05 lattice spacings"},
        {"ratio", "each side node asked to move out by ratio × pull", "", 0.3, -0.5, 1, false, false, "the check's 0.3; the network's own answer is about −0.12 (inward)"},
        {"k_min", "least stiffness", "k₀", 0.05, 0.001, 0.5, false, true, "the greatest is 20 k₀"},
        {"size", "lattice rows and columns", "", 6, 4, 8, true, false, "the check's 6 × 6"},
    };
    e.run = [](const Args& a) {
      using SN = pl::SpringLearningNetwork;
      const std::size_t L = a.count("size");
      auto lat = pl::triangular_lattice(L, L);
      const std::size_t springs = lat.springs.size(), nodes = lat.positions.size();
      std::vector<std::size_t> held(L);
      for (std::size_t i = 0; i < L; i++) held[i] = i;
      const std::size_t source = (L - 1) * L + (L / 2 - 1);                    // the check's node 32 on a 6 × 6 lattice
      const std::vector<SN::Output> outs{{2 * L, 0}, {3 * L - 1, 0}};          // the check's nodes 12 and 17
      const double kmin = a("k_min");
      SN net(std::move(lat), held, {source}, outs, kmin, 20);
      const double d = a("delta"), ratio = a("ratio");
      const std::vector<pl::Example> task{{{0.0, d}, {-ratio * d, ratio * d}}};
      const bool ep_rule = a.count("rule") == 0;
      const auto rule = ep_rule ? SN::Rule::equilibrium_propagation : SN::Rule::coupled_learning;
      const double rate = ep_rule ? a("rate_ep") : a("rate_cl"), nudge = ep_rule ? a("beta") : a("eta");
      const double phases = ep_rule ? 3 : 2;  // free and two nudged states, or free and clamped

      const auto before = net.response(task[0].input);
      const double c0 = net.mean_cost(task);
      const std::size_t epochs = a.count("epochs"), every = std::max<std::size_t>(1, (epochs + 199) / 200);
      std::vector<double> xs{0}, ys{1};
      double booked = 0, iterations = 0, samples = 0;
      for (std::size_t ep = 0; ep < epochs; ep += every) {
        const auto fs = net.free_state(task[0].input);
        const std::size_t span = std::min(every, epochs - ep);
        booked += fs.energy * static_cast<double>(span);  // the stored energy at the span's start, for each step of it
        iterations += static_cast<double>(fs.iterations), samples += 1;
        net.train(task, span, rate, nudge, rule);
        xs.push_back(static_cast<double>(ep + span)), ys.push_back(c0 > 0 ? net.mean_cost(task) / c0 : 0.0);
      }
      const double end_ratio = ys.back();
      const auto after = net.response(task[0].input);
      std::vector<double> k = net.stiffnesses();
      std::size_t pruned = 0;
      bool inside = true;
      for (double x : k) pruned += x <= kmin * (1 + 1e-12) ? 1 : 0, inside = inside && x >= kmin && x <= 20;
      std::sort(k.begin(), k.end());
      std::vector<double> rank;
      for (std::size_t i = 0; i < k.size(); i++) rank.push_back(static_cast<double>(i + 1));
      const double unit = 100.0 * 0.01 * 0.01;  // k₀ a² for the header's declared illustration, k₀ = 100 N/m at a = 1 cm: 10 mJ
      const double core = booked * phases * unit;

      Result r;
      r.summary = "By " + std::string(ep_rule ? "equilibrium propagation" : "coupled learning") + " the side nodes go from " + sig(before[0], 3) + " and " + sig(before[1], 3) +
                  " to " + sig(after[0], 3) + " and " + sig(after[1], 3) + " spacings (asked " + sig(task[0].target[0], 3) + " and " + sig(task[0].target[1], 3) +
                  "), the cost falling to " + sig(end_ratio, 3) + " of its start, with " + std::to_string(pruned) + " of " + std::to_string(springs) + " springs at the lower bound.";
      r.values = {value("before", "left side node's displacement at the start", before[0], "spacing", "positive is outward to the right; the left node moves out by moving left"),
                  value("after", "left side node's displacement at the end", after[0], "spacing"),
                  value("target", "left side node's displacement asked", task[0].target[0], "spacing"),
                  value("cost_start", "cost at the start", c0, "spacing²"),
                  value("cost_ratio", "cost at the end over the start", end_ratio),
                  value("pruned", "springs at the lower bound", static_cast<double>(pruned), "", "of " + std::to_string(springs)),
                  value("energy", "elastic energy of training", core, "J",
                        "the free state's stored energy in every phase of every step, at k₀ = 100 N/m and a = 1 cm (the header's illustration); all of it lost when released, an upper bound")};
      Series s1 = series("cost", "the cost over the steps, over its start", "step", "", xs, "cost ratio", "", {"cost"}, {ys});
      s1.log_y = true;
      Series s2 = series("stiffnesses", "the learnt stiffnesses, in order", "spring (by stiffness)", "", rank, "stiffness", "k₀", {"stiffness"}, {k});
      s2.kind = "bars", s2.log_y = true;
      s2.note = "every spring starts at 1 k₀; those at the lower bound are pruned in effect";
      r.series = {s1, s2};
      const double bar = ep_rule ? 1e-12 : 1e-8;
      r.claims.push_back(claim("spring.inversion",
                               "An elastic network learns to invert its response by local rules: equilibrium propagation to below 10⁻¹² of its starting cost, coupled learning to below 10⁻⁸, its stiffnesses within their bounds",
                               std::string("substrates/learning-networks/README.md §2.3 and §5 (") + learning_detail::domain_finding + ")", end_ratio < bar && inside,
                               std::string(ep_rule ? "equilibrium propagation" : "coupled learning") + " ends at " + sig(end_ratio, 3) + " of the start, against " + sig(bar, 1) + "; " +
                                   std::to_string(pruned) + " springs at the lower bound" + (ratio < 0 ? "; the task asked is inward, not an inversion" : "")));

      oh::Workload& w = r.workload;
      const double st = static_cast<double>(epochs), S = static_cast<double>(springs);
      const double m = 2.0 * static_cast<double>(nodes - L - 1);  // free coordinates
      w.duration = st * phases * 1.0;  // the header's declared time scale of 1 s a state
      w.core_energy = core;
      w.operations = st * S;  // each spring's change of stiffness, once a step
      w.samples_in = st * (2 * phases + 2 * (phases - 1)), w.bits_in = 12 * w.samples_in;  // the source's two components in each state, the outputs nudged or clamped
      w.samples_out = st * 2, w.bits_out = 12 * w.samples_out;  // the outputs read in the free state
      w.memory_bits = st * 4 * 12;                                // the example, at 12 bits
      // the exact gradient in software, per step (the header's exact_gradient): the free state by Newton, each iteration a
      // Hessian assembled at about 60 operations a spring and factored, m³/3 + 2m², for as many iterations as the run's
      // free states took; one more factorisation and solve for the adjoint; then 30 operations a spring for the gradient
      // and the update
      const double iters = samples > 0 ? iterations / samples : 1;
      w.digital_operations = st * (iters * (learning_detail::cholesky_operations(m) + 60 * S) + learning_detail::cholesky_operations(m) + 30 * S);
      w.digital_memory_bits = st * (2 * S + m) * 32;
      w.source = "learning.spring, " + std::to_string(L) + " × " + std::to_string(L) + " lattice";
      r.limits = {"central-force springs only: no bending, contact or buckling; static equilibria, no inertia or damping",
                  "the nudged and clamped states' stored energy taken as the free state's, which differs by O(β) or O(η)",
                  "no mechanism by which a bond sets its own stiffness, and so no energy for it"};
      return r;
    };
    c.add(std::move(e));
  }
}

}  // namespace science::physical_computing
