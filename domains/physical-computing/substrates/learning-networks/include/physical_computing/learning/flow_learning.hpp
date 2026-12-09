// Coupled learning in a network of tubes: conductances learnt through the radii (substrates/learning-networks/README.md,
// simulator 2).
//
// A network of tubes carrying a slow, viscous flow is a Kirchhoff network: the flow through a tube of radius r and
// length L under a pressure drop Δp is Q = k Δp with k = π r⁴/(8μL) (Hagen–Poiseuille), and the free state minimises
// half the power dissipated, E = ½ Σ k (Δp)² (Thomson's principle). So coupled learning (Stern et al. 2021, Physical
// Review X 11, 021045, where flow networks are among its first examples) applies as in the resistor network, pressures
// for voltages. A tube's degree of freedom is its radius, and two readings of the rule are offered:
// - `conductance`: each tube changes its radius so that its conductance changes as the resistor rule says,
//   r ↦ (8μL (k + Δk)/π)^{1/4}; this is the resistor network under a change of variables, and its trajectory is the
//   resistor network's exactly (scaled by the Poiseuille factor), which the checks hold;
// - `radius`: each tube descends in its own radius, Δr = −α_r (∂k/∂r)·contrast with ∂k/∂r = 4k/r: the gradient of the
//   same contrast in the variable the tube has. To first order the conductance then changes by (4k/r)² α_r times the
//   resistor rule's change: a positive rescaling for each tube, so it still descends the cost, along another path.
// The states and the contrast are physis's (physis/discretisation/contrastive.hpp), on the network's conductances
// divided by a reference k_ref so that the numbers are of order one; pressures are in Pa.
//
// State and parameters (SI): radii in m, lengths in m, viscosity μ in Pa s (water at 20 °C, 1.0e−3 Pa s, declared),
// pressures in Pa, flows in m³/s, density 1000 kg/m³ for the Reynolds number. Bounds on the radii are declared by the
// caller (default 50 µm to 1 mm).
//
// Noise: none here (the resistor network's comparison noise applies alike and is checked there).
//
// Limits: Poiseuille flow in every tube (laminar and fully developed, which `free_regime` reports through the
// Reynolds number and the entrance length; no junction losses); rigid tubes between updates; no physical mechanism for a tube to set its radius from the comparison is modelled (the rule
// is applied by the simulator); equilibria only. Checks: tests/check_flow_learning.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

#include <physis/discretisation/contrastive.hpp>
#include <physical_computing/learning/coupled_learning.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::learning {

inline double poiseuille_conductance(double radius, double length, double viscosity) {
  return M_PI * radius * radius * radius * radius / (8 * viscosity * length);
}

class FlowLearningNetwork {
 public:
  enum class Rule { conductance, radius };

  FlowLearningNetwork(std::size_t vertices, std::vector<std::pair<std::size_t, std::size_t>> tubes, std::vector<double> lengths, std::vector<std::size_t> inputs,
                      std::vector<std::size_t> outputs, double radius0 = 2e-4, double viscosity = 1.0e-3, double r_min = 5e-5, double r_max = 1e-3)
      : net_(vertices, std::move(tubes), std::move(inputs), std::move(outputs)), lengths_(std::move(lengths)), mu_(viscosity), r_min_(r_min), r_max_(r_max),
        radii_(lengths_.size(), radius0) {
    if (lengths_.size() != net_.edges().size()) throw std::invalid_argument("FlowLearningNetwork: one length per tube");
    k_ref_ = poiseuille_conductance(radius0, lengths_[0], mu_);
    sync();
  }

  const std::vector<double>& radii() const { return radii_; }
  void set_radii(std::vector<double> r) {
    radii_ = std::move(r);
    for (double& x : radii_) x = std::clamp(x, r_min_, r_max_);
    sync();
  }
  double reference_conductance() const { return k_ref_; }  // m³ s⁻¹ Pa⁻¹
  // Conductances in m³ s⁻¹ Pa⁻¹.
  std::vector<double> conductances() const {
    std::vector<double> k(radii_.size());
    for (std::size_t e = 0; e < k.size(); e++) k[e] = poiseuille_conductance(radii_[e], lengths_[e], mu_);
    return k;
  }
  const physis::discretisation::ResistorLearningNetwork& network() const { return net_; }  // on k/k_ref, pressures in Pa

  // One step of coupled learning on one example (pressures in Pa), by either reading of the rule. α in Pa⁻² for the
  // conductance rule (changes of k/k_ref), and the radius rule's α_r in m² Pa⁻² (Δr = −α_r ∂(k/k_ref)/∂r · contrast).
  void step(const Example& ex, double eta, double alpha, Rule rule) {
    const auto c = net_.coupled_contrast(ex.input, ex.target, eta);  // (1/η)[∂E/∂k(C) − ∂E/∂k(F)], k in units of k_ref
    for (std::size_t e = 0; e < radii_.size(); e++) {
      const double k = poiseuille_conductance(radii_[e], lengths_[e], mu_) / k_ref_;
      if (rule == Rule::conductance) {
        const double kn = std::max(k - alpha * c[e], 1e-300);
        radii_[e] = std::pow(8 * mu_ * lengths_[e] * kn * k_ref_ / M_PI, 0.25);
      } else {
        radii_[e] -= alpha * (4 * k / radii_[e]) * c[e];
      }
      radii_[e] = std::clamp(radii_[e], r_min_, r_max_);
    }
    sync();
  }
  void train(const std::vector<Example>& examples, std::size_t epochs, double eta, double alpha, Rule rule) {
    for (std::size_t ep = 0; ep < epochs; ep++)
      for (const auto& ex : examples) step(ex, eta, alpha, rule);
  }
  double mean_cost(const std::vector<Example>& examples) const {
    double c = 0;
    for (const auto& ex : examples) c += net_.cost(ex.input, ex.target);
    return c / static_cast<double>(examples.size());
  }
  // The free state's regime: the power dissipated, W; the largest Reynolds number Re = 2ρ|Q|/(πμ r) among the tubes;
  // and the largest laminar entrance length, 0.06 Re (2r), as a fraction of its tube's length (the correlation
  // L_e/d ≈ 0.06 Re for laminar pipe flow, a textbook value), which must be small for Poiseuille's law to hold.
  struct Regime {
    double power, reynolds, entrance_fraction;
  };
  Regime free_regime(const std::vector<double>& input, double density = 1000) const {
    const auto F = net_.free_state(input);
    const auto k = conductances();
    Regime g{F.power * k_ref_, 0, 0};
    for (std::size_t e = 0; e < k.size(); e++) {
      const double re = 2 * density * std::fabs(k[e] * F.drop[e]) / (M_PI * mu_ * radii_[e]);
      g.reynolds = std::max(g.reynolds, re);
      g.entrance_fraction = std::max(g.entrance_fraction, 0.06 * re * 2 * radii_[e] / lengths_[e]);
    }
    return g;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "learning-networks", d.substrate = "network of tubes learning through their radii";
    d.accepts = {tasks::Kind::learning, tasks::Kind::function};
    for (std::size_t i = 0; i < net_.inputs().size(); i++) d.inputs.push_back({"input pressure " + std::to_string(i), "Pa"});
    for (std::size_t i = 0; i < net_.outputs().size(); i++) d.outputs.push_back({"output pressure " + std::to_string(i), "Pa"});
    d.time_scale = 1;  // the settling of a slow flow, declared
    d.power = 0;
    d.materials.materials = {{"silicone (PDMS)", "tubing or a moulded channel network"}, {"water", "the working fluid"}};
    d.materials.hazards = {"none"};
    d.materials.reuse = computer::Reuse::reusable;
    d.materials.end_of_life = computer::EndOfLife::neither;
    d.model = "Hagen–Poiseuille tubes on physis::discretisation::ResistorLearningNetwork; coupled learning read through the radii";
    d.limits = {"laminar, fully developed flow; no junction losses", "no mechanism for a tube to set its radius", "equilibria only"};
    return d;
  }

 private:
  void sync() {
    std::vector<double> k(radii_.size());
    for (std::size_t e = 0; e < k.size(); e++) k[e] = poiseuille_conductance(radii_[e], lengths_[e], mu_) / k_ref_;
    net_.set_conductances(std::move(k));
  }
  physis::discretisation::ResistorLearningNetwork net_;
  std::vector<double> lengths_;
  double mu_, r_min_, r_max_;
  std::vector<double> radii_;
  double k_ref_ = 1;
};

}  // namespace physical_computing::learning
