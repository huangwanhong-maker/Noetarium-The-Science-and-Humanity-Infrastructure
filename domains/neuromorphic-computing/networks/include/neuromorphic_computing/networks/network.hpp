// A spiking network as the bridge carries it from its meaning to a machine: populations of leaky integrate-and-fire neurons with
// delta synapses, every synapse explicit, an external Poisson drive per population, and the time step of its discretisation.
//
// The network is the meaning of a deployment (the design's L0): what a machine must compute is fixed here, in SI units, before
// any format, core or route is chosen. Its synapses are written out one by one, never left to a rule of connection evaluated
// later, so that the reference simulator (neuroscience's snn, on `Connectivity::from_pairs`) and the machine are given the same
// graph. The discretisation is part of the network and is recorded with it (the survey's §4.7: NIR carries no time step, and
// platforms differ in the order of operations within a step): an external spike drawn at step k and a synaptic delay of d steps.
//
// BRUNEL'S NETWORK (Brunel 2000, J. Comput. Neurosci. 8, 183–208, model A): N_E excitatory and N_E/4 inhibitory neurons, each
// receiving C_E = N_E/10 excitatory and C_I = N_E/40 inhibitory synapses chosen uniformly without autapses (multapses allowed,
// as NEST's brunel_delta and snn's benchmark choose them), weights J and −gJ, one delay D; each neuron driven by Poisson spikes
// of weight J at η times the threshold rate ν_thr = θ/(J C_E τ) per external synapse, C_E of them. Scale s gives N_E = 10,000 s.
//
// A smaller network with Brunel's J is not Brunel's network made smaller: the mean input is θ(η − (gγ − 1) ν/ν_thr), and with
// ν_thr = θ/(J C_E τ) growing as C_E falls, the recurrent inhibition can no longer hold the mean below threshold at moderate
// rates, so the neurons fire regularly, driven by their mean (at scale 0.1, about 86 Hz with a CV near 0.13, as the mean-field
// theory says and snn finds). With `scale_weights`, J is multiplied by 1,000/C_E, which keeps C_E J, ν_thr and the balance of
// Brunel's full network, and its asynchronous irregular state, at any scale (the fluctuations grow as 1/√C_E).

#pragma once

#include <calx/random/stream.hpp>

#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace neuromorphic_computing::networks {

// A record of spikes: (step, neuron), sorted.
using Spikes = std::vector<std::pair<std::uint32_t, std::uint32_t>>;

struct Population {
  std::string name;
  std::size_t size = 0;
  double tau_m = 20e-3, t_ref = 2e-3;              // s
  double e_l = 0, theta = 20e-3, v_reset = 10e-3;  // V
  double drive_rate = 0;                           // external spikes per second into each neuron, all external synapses together
  double drive_weight = 0;                         // V
};

struct Synapse {
  std::uint32_t source = 0, target = 0;  // network neuron indices
  double weight = 0;                     // V, a jump of the membrane potential
  double delay = 1e-3;                   // s
};

struct Network {
  std::string name;
  double dt = 0.1e-3;  // s
  std::vector<Population> populations;
  std::vector<Synapse> synapses;
  std::vector<double> v0;  // V, per neuron

  std::size_t neurons() const {
    std::size_t n = 0;
    for (const auto& p : populations) n += p.size;
    return n;
  }
  std::size_t first(std::size_t population) const {
    std::size_t n = 0;
    for (std::size_t q = 0; q < population; q++) n += populations[q].size;
    return n;
  }
  std::size_t population_of(std::size_t neuron) const {
    std::size_t n = 0;
    for (std::size_t q = 0; q < populations.size(); q++) {
      n += populations[q].size;
      if (neuron < n) return q;
    }
    throw std::out_of_range("neuromorphic_computing::networks::Network: no such neuron");
  }
  // Each neuron's population, as a table.
  std::vector<std::uint16_t> populations_of() const {
    std::vector<std::uint16_t> out;
    for (std::size_t q = 0; q < populations.size(); q++) out.insert(out.end(), populations[q].size, static_cast<std::uint16_t>(q));
    return out;
  }
};

struct BrunelParams {
  double scale = 0.1;
  double g = 5, eta = 2;
  double J = 0.1e-3, delay = 1.5e-3;
  bool scale_weights = false;  // J × 1,000/C_E: Brunel's C_E J at any scale
  double tau_m = 20e-3, t_ref = 2e-3, theta = 20e-3, v_reset = 10e-3;
  double dt = 0.1e-3;
  std::uint64_t seed = 1;
};

inline Network brunel(const BrunelParams& b) {
  const auto NE = static_cast<std::size_t>(std::llround(10000 * b.scale)), NI = NE / 4, CE = NE / 10, CI = NI / 10;
  if (NE < 10 || CI < 1) throw std::invalid_argument("neuromorphic_computing::networks::brunel: a scale of at least 0.004");
  Network net;
  const double J = b.scale_weights ? b.J * 1000.0 / static_cast<double>(CE) : b.J;
  net.name = "Brunel 2000, model A, scale " + std::to_string(b.scale) + ", g = " + std::to_string(b.g) + ", eta = " + std::to_string(b.eta) + (b.scale_weights ? ", J scaled" : "");
  net.dt = b.dt;
  const double nu_thr = b.theta / (J * static_cast<double>(CE) * b.tau_m);
  for (const char* name : {"E", "I"}) {
    Population p;
    p.name = name;
    p.size = std::string(name) == "E" ? NE : NI;
    p.tau_m = b.tau_m, p.t_ref = b.t_ref, p.theta = b.theta, p.v_reset = b.v_reset, p.e_l = 0;
    p.drive_rate = b.eta * nu_thr * static_cast<double>(CE);
    p.drive_weight = J;
    net.populations.push_back(p);
  }
  const std::size_t N = NE + NI;
  net.synapses.reserve(N * (CE + CI));
  calx::random::Stream g(b.seed, 0x6272, 0, 0);
  for (std::size_t t = 0; t < N; t++) {
    for (std::size_t k = 0; k < CE; k++) {
      std::size_t s;
      do s = g.below(NE);
      while (s == t);
      net.synapses.push_back(Synapse{static_cast<std::uint32_t>(s), static_cast<std::uint32_t>(t), J, b.delay});
    }
    for (std::size_t k = 0; k < CI; k++) {
      std::size_t s;
      do s = NE + g.below(NI);
      while (s == t);
      net.synapses.push_back(Synapse{static_cast<std::uint32_t>(s), static_cast<std::uint32_t>(t), -b.g * J, b.delay});
    }
  }
  calx::random::Stream z(b.seed, 0x7630, 0, 0);
  net.v0.resize(N);
  for (auto& v : net.v0) v = z.uniform(0, b.theta);
  return net;
}

}  // namespace neuromorphic_computing::networks
