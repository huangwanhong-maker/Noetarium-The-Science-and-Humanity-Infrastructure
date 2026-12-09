// A district-heating network as a delay-line computer: the "advective district thermal loops" of *Emerging
// Computing for Climate Changes* (ch. 69, its equations for the thermal pipe, the advective delay and the mixing at
// junctions, and its proposition on fading memory).
//
// The model. Each pipe e (length L, cross-section A, steady flow Q > 0, ground-loss conductance U per metre) carries
// water whose temperature obeys ρ c_p A T_t + ρ c_p Q T_x = κ A T_xx − U (T − T_soil). Where axial dispersion is
// negligible (the chapter's Péclet number above 10⁴) the pipe is a delay line with loss, exactly:
//
//   T_out(t) − T_soil = e^{−μ} (T_in(t − τ) − T_soil),   τ = A L / Q,   μ = U L / (ρ c_p Q),
//
// the plug-flow solution along characteristics (the "node method" of district-heating simulation; Benonysson 1991,
// Dynamic modelling and operational optimization of district heating systems, DTU, written from memory, to be
// checked). At a junction the outlets of the incoming pipes mix by enthalpy, with an injected power P (W, negative
// for a consumer's extraction): T_i = (Σ Q_e T_out,e + P/(ρ c_p)) / Σ Q_e; at a node whose temperature is imposed
// (a plant's supply set point) the imposed value holds. Flows are inputs: a hydraulic solution belongs to physis's
// networks of conduits (decision 0029) and the civil-engineering domain, and the chapter's thermal claims need only
// the flows, so none is solved here.
//
// State and parameters in SI: temperatures (K), lengths (m), areas (m²), flows (m³/s), U (W m⁻¹ K⁻¹), powers (W).
// Water near 60 °C: ρ = 983.2 kg/m³, c_p = 4185 J kg⁻¹ K⁻¹ (declared, written from memory, to be checked). Noise:
// none in the network; a caller's inputs carry any.
//
// The integrator: a step of dt; each pipe keeps its inlet's history at the steps and reads it at t − τ by linear
// interpolation, exact when τ is a whole number of steps and otherwise in error by at most (dt²/8) max|T_in''| (the
// interpolation's remainder); every τ must be at least dt, so that a step reads only the past and the junctions are
// computed in any order.
//
// Limits: steady flows (a flow that changes in time changes τ); no axial dispersion (its effect is checked against
// the dispersive pipe's closed form); no heat capacity of the pipe wall; consumers as declared powers, not as
// buildings with their own dynamics; the chapter's phase-change buffers are not modelled. Checks:
// tests/check_urban_fabric.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::infrastructure {

struct Pipe {
  std::size_t from = 0, to = 0;
  double length = 0, area = 0, flow = 0, loss = 0;  // m, m², m³/s, W m⁻¹ K⁻¹
};

class DistrictHeating {
 public:
  DistrictHeating(std::size_t nodes, std::vector<Pipe> pipes, std::vector<bool> imposed, double dt, double soil = 283.15, double density = 983.2,
                  double heat_capacity = 4185.0)
      : n_(nodes), pipes_(std::move(pipes)), imposed_(std::move(imposed)), dt_(dt), soil_(soil), rho_(density), cp_(heat_capacity) {
    if (imposed_.size() != n_ || !(dt > 0) || !(density > 0) || !(heat_capacity > 0)) throw std::invalid_argument("DistrictHeating: one kind per node, positive step and water properties");
    inflow_.assign(n_, 0.0);
    for (const auto& p : pipes_) {
      if (p.from >= n_ || p.to >= n_ || !(p.length > 0) || !(p.area > 0) || !(p.flow > 0) || p.loss < 0) throw std::invalid_argument("DistrictHeating: pipes between nodes with positive length, area and flow");
      if (transit(p) < dt_) throw std::invalid_argument("DistrictHeating: every transit time at least one step");
      inflow_[p.to] += p.flow;
    }
    for (std::size_t i = 0; i < n_; i++)
      if (!imposed_[i] && !(inflow_[i] > 0)) throw std::invalid_argument("DistrictHeating: a node with no inflow must have its temperature imposed");
    reset(soil_);
  }

  std::size_t nodes() const { return n_; }
  const std::vector<Pipe>& pipes() const { return pipes_; }
  double step_size() const { return dt_; }
  double soil() const { return soil_; }
  double transit(const Pipe& p) const { return p.area * p.length / p.flow; }
  double decay_exponent(const Pipe& p) const { return p.loss * p.length / (rho_ * cp_ * p.flow); }
  double time() const { return double(k_) * dt_; }

  // Every pipe full of water at temperature T, every node at T.
  void reset(double T) {
    k_ = 0;
    temperature_.assign(n_, T);
    history_.clear();
    for (const auto& p : pipes_) {
      const std::size_t len = static_cast<std::size_t>(std::ceil(transit(p) / dt_)) + 2;
      history_.push_back(std::vector<double>(len, T));
    }
    head_.assign(pipes_.size(), 0);
  }
  // Pipe e's contents set to the inlet history `values` (values[0] the most recent), for a chosen initial state.
  void set_history(std::size_t e, const std::vector<double>& values) {
    auto& h = history_.at(e);
    for (std::size_t j = 0; j < h.size(); j++) h[(head_[e] + h.size() - j) % h.size()] = j < values.size() ? values[j] : values.back();
  }
  std::size_t history_length(std::size_t e) const { return history_.at(e).size(); }

  // The inlet temperature of pipe e a time s ≥ 0 before the current time.
  double inlet_before(std::size_t e, double s) const {
    const auto& h = history_[e];
    const double steps = s / dt_;
    const std::size_t j = static_cast<std::size_t>(std::floor(steps));
    const double w = steps - double(j);
    auto at = [&](std::size_t back) { return h[(head_[e] + h.size() - std::min(back, h.size() - 1)) % h.size()]; };
    return (1 - w) * at(j) + w * at(j + 1);
  }
  // The outlet temperature of pipe e at the current time.
  double outlet(std::size_t e) const {
    const auto& p = pipes_[e];
    return soil_ + std::exp(-decay_exponent(p)) * (inlet_before(e, transit(p)) - soil_);
  }

  // One step. inputs[i] is the imposed temperature (K) at an imposed node and the injected power (W) at the others.
  void step(const std::vector<double>& inputs) {
    if (inputs.size() != n_) throw std::invalid_argument("DistrictHeating::step: one input per node");
    k_++;
    // The outlets at the new time read inlets at least one step back, all known.
    std::vector<double> mix(n_, 0.0);
    for (std::size_t e = 0; e < pipes_.size(); e++) {
      const auto& p = pipes_[e];
      const double tau_steps = transit(p) / dt_ - 1.0;  // relative to the history before this step
      const auto& h = history_[e];
      const std::size_t j = static_cast<std::size_t>(std::floor(tau_steps));
      const double w = tau_steps - double(j);
      auto at = [&](std::size_t back) { return h[(head_[e] + h.size() - std::min(back, h.size() - 1)) % h.size()]; };
      const double in = (1 - w) * at(j) + w * at(j + 1);
      mix[p.to] += p.flow * (soil_ + std::exp(-decay_exponent(p)) * (in - soil_));
    }
    for (std::size_t i = 0; i < n_; i++) temperature_[i] = imposed_[i] ? inputs[i] : (mix[i] + inputs[i] / (rho_ * cp_)) / inflow_[i];
    for (std::size_t e = 0; e < pipes_.size(); e++) {
      head_[e] = (head_[e] + 1) % history_[e].size();
      history_[e][head_[e]] = temperature_[pipes_[e].from];
    }
  }

  const std::vector<double>& temperatures() const { return temperature_; }

  // Heat lost to the ground by pipe e at the current time (W): what the water entering a transit ago has lost.
  double ground_loss(std::size_t e) const {
    const auto& p = pipes_[e];
    return rho_ * cp_ * p.flow * (inlet_before(e, transit(p)) - outlet(e));
  }
  // Heat a plant at an imposed node supplies at the current time (W): out minus in.
  double plant_supply(std::size_t i) const {
    double s = 0;
    for (std::size_t e = 0; e < pipes_.size(); e++) {
      if (pipes_[e].from == i) s += rho_ * cp_ * pipes_[e].flow * temperature_[i];
      if (pipes_[e].to == i) s -= rho_ * cp_ * pipes_[e].flow * outlet(e);
    }
    return s;
  }

  // The chapter's bound on the decay of a discrepancy between two runs: e^{μ_min} e^{−(μ_min/τ_max) t}.
  double contraction_bound(double t) const {
    double mu = 1e300, tau = 0;
    for (const auto& p : pipes_) mu = std::min(mu, decay_exponent(p)), tau = std::max(tau, transit(p));
    return std::exp(mu) * std::exp(-mu / tau * t);
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "infrastructure", d.substrate = "district-heating network (advective delay lines with loss)";
    d.accepts = {tasks::Kind::filter, tasks::Kind::learning};
    d.inputs = {{"plant supply temperature or injected heat", "K or W"}};
    d.outputs = {{"junction temperatures", "K"}};
    double tau = 0;
    for (const auto& p : pipes_) tau = std::max(tau, transit(p));
    d.time_scale = tau;
    d.materials.materials = {{"steel", "carrier pipes"}, {"polyurethane foam", "insulation"}, {"copper", "substation heat exchangers"}};
    d.materials.hazards = {"hot pressurised water"};
    d.materials.reuse = computer::Reuse::reusable;
    d.materials.operating_temperature = 353.15;
    d.model = "plug flow with ground loss along each pipe, enthalpy mixing at junctions (ch. 69)";
    d.limits = {"steady flows", "no axial dispersion", "no pipe-wall heat capacity", "consumers as declared powers"};
    return d;
  }

 private:
  std::size_t n_;
  std::vector<Pipe> pipes_;
  std::vector<bool> imposed_;
  double dt_, soil_, rho_, cp_;
  std::vector<double> inflow_, temperature_;
  std::vector<std::vector<double>> history_;
  std::vector<std::size_t> head_;
  std::size_t k_ = 0;
};

}  // namespace physical_computing::infrastructure
