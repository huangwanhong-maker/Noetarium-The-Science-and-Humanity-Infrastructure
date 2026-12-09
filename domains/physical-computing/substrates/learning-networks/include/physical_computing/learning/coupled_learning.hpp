// Coupled learning in a network of variable resistors (substrates/learning-networks/README.md, simulator 1).
//
// A network of resistors learns a task with no processor: inputs are held at voltages, the network settles (the free
// state), the outputs are then nudged a fraction η towards their targets and the network settles again (the clamped
// state), and every resistor changes its own conductance by comparing the squared voltage across it in the two states,
//   Δk_e = −(α/2η) [(ΔV_e^C)² − (ΔV_e^F)²],
// the rule of Stern, Hexner, Rocks and Liu (2021, Physical Review X 11, 021045), built in hardware with transistors by
// Dillavou, Stern, Liu and Durian (2022, Physical Review Applied 18, 014040). The states and the rule are physis's
// (physis/discretisation/contrastive.hpp: Kirchhoff's laws by kirchhoff.hpp, the contrast, the adjoint gradient and the
// weighted cost C_H that coupled learning descends as η → 0); this header adds what a device has: conductances bounded
// and, if asked, quantised; an error in each measured squared voltage; the energy dissipated in the two phases; and
// tasks with their examples.
//
// Tasks: an allosteric response (a voltage across one pair of vertices producing chosen voltages at others), and a
// linear map from inputs to outputs set by a teacher network of the same graph (so that it is realisable), read also
// as a classifier (which output is the larger). A resistor network with voltage inputs computes convex combinations of
// its input voltages (every output lies between the least and the greatest input), so a map needing other weights is
// not realisable at any conductances; a rail and a ground among the inputs give the affine part.
//
// State and parameters: conductances k_e dimensionless, in units of a nominal k₀ (declared 1 mS, a resistor of
// 1 kΩ); voltages in V; the learning rate α in V⁻²; the nudge η dimensionless in (0, 1]. Bounds [k_min, k_max] and
// the number of levels are declared by the caller (defaults 0.05 to 20 k₀, continuous), as are the phases' duration
// (1 ms) for the energy, which is k₀ Σ_e k_e (ΔV_e)² over both states times that duration (Thomson's principle: the
// power the sources deliver).
//
// Noise: each element's measurement of (ΔV_e)² in each state errs by a Gaussian of standard deviation σ (V²) from a
// keyed stream (σ = 0 by default); the contrast's error is then σ/(√2 η), so small nudges amplify it.
//
// Limits: linear resistors (no diode or transistor non-linearity); the states are equilibria (each phase is assumed to
// settle; no transients, no parasitic capacitance); the rule's arithmetic (a subtraction and a scaling per element) is
// assumed exact apart from σ and the quantisation; no drift of conductances between steps. Checks:
// tests/check_coupled_learning.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <set>
#include <stdexcept>
#include <utility>
#include <vector>

#include <calx/random/stream.hpp>
#include <physis/discretisation/contrastive.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::learning {

struct Example {
  std::vector<double> input;   // V, one per input vertex
  std::vector<double> target;  // V, one per output vertex
};

// What a device allows of its conductances.
struct ElementLimits {
  double k_min = 0.05, k_max = 20;  // in units of k₀
  std::size_t levels = 0;           // 0: continuous; else that many levels, geometric between k_min and k_max
  double clip(double k) const {
    k = std::clamp(k, k_min, k_max);
    if (levels < 2) return k;
    const double step = std::log(k_max / k_min) / static_cast<double>(levels - 1);
    return k_min * std::exp(std::round(std::log(k / k_min) / step) * step);
  }
};

struct LearningSettings {
  double eta = 0.1;               // nudge amplitude
  double alpha = 1.0;             // learning rate, V⁻² (conductances in units of k₀)
  double comparison_noise = 0;    // σ, V²
  double phase_duration = 1e-3;   // s, each phase (declared)
  double unit_conductance = 1e-3; // k₀, S: the nominal conductance the dimensionless conductances multiply (declared, 1 kΩ)
};

// A connected graph: a random spanning tree and then random extra edges, all drawn from the keyed stream.
inline std::vector<std::pair<std::size_t, std::size_t>> random_graph(std::size_t vertices, std::size_t edges, calx::random::Stream& r) {
  if (edges + 1 < vertices || edges > vertices * (vertices - 1) / 2) throw std::invalid_argument("random_graph: edges between n − 1 and n(n − 1)/2");
  std::vector<std::pair<std::size_t, std::size_t>> out;
  std::set<std::pair<std::size_t, std::size_t>> used;
  for (std::size_t v = 1; v < vertices; v++) {
    const std::size_t u = r.below(v);
    out.push_back({u, v});
    used.insert({u, v});
  }
  while (out.size() < edges) {
    std::size_t a = r.below(vertices), b = r.below(vertices);
    if (a == b) continue;
    if (a > b) std::swap(a, b);
    if (!used.insert({a, b}).second) continue;
    out.push_back({a, b});
  }
  return out;
}

class CoupledLearningNetwork {
 public:
  CoupledLearningNetwork(std::size_t vertices, std::vector<std::pair<std::size_t, std::size_t>> edges, std::vector<std::size_t> inputs,
                         std::vector<std::size_t> outputs, ElementLimits limits = {}, std::uint64_t seed = 1)
      : net_(vertices, std::move(edges), std::move(inputs), std::move(outputs)), limits_(limits), noise_(seed, 0xC0, 0, 0) {
    auto k = net_.conductances();
    for (double& x : k) x = limits_.clip(x);
    net_.set_conductances(k);
  }

  physis::discretisation::ResistorLearningNetwork& network() { return net_; }
  const physis::discretisation::ResistorLearningNetwork& network() const { return net_; }
  const ElementLimits& limits() const { return limits_; }
  void set_conductances(std::vector<double> k) {
    for (double& x : k) x = limits_.clip(x);
    net_.set_conductances(std::move(k));
  }

  // One step on one example: the free and clamped states, each element's contrast as it measures it, the update,
  // clipped to the device. Returns the energy dissipated in the two phases, J.
  double step(const Example& ex, const LearningSettings& s) {
    const auto F = net_.free_state(ex.input);
    const auto C = net_.clamped_state(ex.input, ex.target, s.eta);
    auto k = net_.conductances();
    for (std::size_t e = 0; e < k.size(); e++) {
      double c2 = C.drop[e] * C.drop[e], f2 = F.drop[e] * F.drop[e];
      if (s.comparison_noise > 0) c2 += s.comparison_noise * noise_.normal(), f2 += s.comparison_noise * noise_.normal();
      k[e] = limits_.clip(k[e] - s.alpha * (c2 - f2) / (2 * s.eta));
    }
    net_.set_conductances(std::move(k));
    return (F.power + C.power) * s.unit_conductance * s.phase_duration;
  }
  // `epochs` passes over the examples in order; returns the energy dissipated, J.
  double train(const std::vector<Example>& examples, std::size_t epochs, const LearningSettings& s) {
    double energy = 0;
    for (std::size_t ep = 0; ep < epochs; ep++)
      for (const auto& ex : examples) energy += step(ex, s);
    return energy;
  }
  // The mean over examples of ½ Σ_o (v_o − y_o)², V².
  double mean_cost(const std::vector<Example>& examples) const {
    double c = 0;
    for (const auto& ex : examples) c += net_.cost(ex.input, ex.target);
    return c / static_cast<double>(examples.size());
  }
  // The share of examples on which the larger output is the one the target makes larger (two outputs).
  double accuracy(const std::vector<Example>& examples) const {
    std::size_t right = 0;
    for (const auto& ex : examples) {
      const auto v = net_.read(ex.input);
      right += ((v[0] > v[1]) == (ex.target[0] > ex.target[1])) ? 1 : 0;
    }
    return static_cast<double>(right) / static_cast<double>(examples.size());
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "learning-networks", d.substrate = "network of variable resistors (coupled learning)";
    d.accepts = {tasks::Kind::learning, tasks::Kind::function};
    for (std::size_t i = 0; i < net_.inputs().size(); i++) d.inputs.push_back({"input voltage " + std::to_string(i), "V"});
    for (std::size_t i = 0; i < net_.outputs().size(); i++) d.outputs.push_back({"output voltage " + std::to_string(i), "V"});
    d.time_scale = 1e-3;  // the declared phase duration
    d.power = 0;          // depends on the inputs; computed per step
    d.materials.materials = {{"copper", "wiring and boards"}, {"silicon metal", "transistors or digital potentiometers as variable resistors"}};
    d.materials.hazards = {"none beyond electronic waste"};
    d.materials.reuse = computer::Reuse::reusable;
    d.materials.end_of_life = computer::EndOfLife::recyclable;
    d.model = "Kirchhoff equilibria of a linear resistor network (physis::discretisation::ResistorLearningNetwork); coupled learning of Stern et al. (2021) "
              "with bounded, optionally quantised conductances and noisy comparisons";
    d.limits = {"linear resistors", "equilibria only, no transients or parasitics", "no drift of conductances", "exact rule arithmetic apart from declared noise"};
    return d;
  }

 private:
  physis::discretisation::ResistorLearningNetwork net_;
  ElementLimits limits_;
  calx::random::Stream noise_;
};

}  // namespace physical_computing::learning
