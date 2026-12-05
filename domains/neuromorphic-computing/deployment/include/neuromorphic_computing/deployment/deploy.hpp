// A network deployed on a machine: lowered to the machine's arithmetic, partitioned among its cores, placed on its mesh, routed,
// and written as the image the machine holds (the design's §10).
//
// LOWERING (L0 → L1). Voltages are carried in millivolts relative to the resting potential (E_L = 0 after the shift), so that the
// membrane potential fits s8.12 (±256 mV in steps of 1/4096 mV) and Brunel's J = 0.1 mV is 409.6 units of 2⁻¹² mV, written 410.
// The neuron program is the machine's LIF (decay, then input; threshold; reset; a refractory count), its formats chosen by the
// lowering: the decay α = exp(−dt/τ) in u0.16, the refractory count in as few bits as hold t_ref/dt. Delays become whole steps in
// [1, D − 1]; a drive becomes the machine's Poisson table at λ = rate × dt. Every rounding is reported: the relative error of α,
// of each weight and of each delay, and whether any value had to be clamped.
//
// MAPPING. Neurons are partitioned among k cores by calx's multilevel partitioner on a hypergraph whose vertices weigh
// (1 neuron, the neuron's in-degree in synapse words) against each core's capacity (neurons, synapse words), and whose nets are
// {source} ∪ targets: the connectivity cost Σ (λ − 1) is the number of cores beyond its own that each spike reaches, which is
// what multicast routing pays for. The parts are placed on the mesh by calx's quadratic assignment, the flow between two parts the
// number of source neurons of one with a target in the other: that is the cost of sending one packet to each destination core,
// an upper bound on the cost of the XY trees actually written, both reported (the survey's §4.7: for tree multicast the
// quadratic assignment is a proxy, and its Gilmore–Lawler bound is no bound on the trees).
//
// The image is then written by computer_engineering's build_image (rows at the target, tables from XY trees) and checked by the
// machine's claims: it must be admitted and fit.

#pragma once

#include <neuromorphic_computing/networks/network.hpp>

#include <computer_engineering/description/machine.hpp>
#include <computer_engineering/neuromorphic/build.hpp>
#include <computer_engineering/neuromorphic/image.hpp>

#include <calx/linalg/rectangular.hpp>
#include <calx/optimisation/partition.hpp>
#include <calx/optimisation/qap.hpp>

#include <algorithm>
#include <cmath>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace neuromorphic_computing::deployment {

namespace nm = computer_engineering::neuromorphic;
namespace ds = computer_engineering::description;
namespace ar = computer_engineering::arithmetic;
namespace ic = computer_engineering::interconnect;
using networks::Network;

struct Lowering {
  std::string program;
  std::vector<std::vector<std::int64_t>> profiles;  // per population
  std::vector<nm::Drive> drives;                    // per population with a drive
  std::vector<std::int32_t> drive_of;               // per population: its drive, or −1
  std::vector<std::int64_t> v0;                     // per neuron, raw s8.12
  std::vector<std::int32_t> weight;                 // per synapse, raw in the machine's weight format
  std::vector<std::uint8_t> delay;                  // per synapse, steps
  double alpha_error = 0, weight_error = 0, delay_error = 0, drive_weight_error = 0;  // worst relative errors
  std::size_t clamped = 0;                          // values that had to be clamped into their formats
  int refractory_bits = 0;
};

inline constexpr double millivolt = 1e-3;

inline Lowering lower(const Network& net, const ds::Description& d) {
  Lowering L;
  const ar::Format V(true, 8, 12), A(false, 0, 16);
  // The refractory count's bits.
  int steps_max = 1;
  for (const auto& p : net.populations) steps_max = std::max<int>(steps_max, static_cast<int>(std::llround(p.t_ref / net.dt)));
  int bits = 1;
  while ((1 << bits) - 1 < steps_max) bits++;
  L.refractory_bits = bits;
  std::ostringstream prog;
  prog << "# Leaky integrate-and-fire with delta synapses, lowered from " << net.name << "; voltages in mV above E_L.\n"
       << "program lif_delta_q {\n"
       << "  state v : " << V.str() << ", r : u" << bits << ";\n"
       << "  param alpha : " << A.str() << ", theta : " << V.str() << ", v_reset : " << V.str() << ", t_ref : u" << bits << ";\n"
       << "  input a : " << d.core.accumulator.str() << ";\n"
       << "  v <- r > 0 ? v_reset : v * alpha + a [nearest_even, saturate];\n"
       << "  spike <- v >= theta;\n"
       << "  v <- spike ? v_reset : v;\n"
       << "  r <- spike ? t_ref : max(r - 1, 0);\n"
       << "}\n";
  L.program = prog.str();
  ar::Flags flags;
  auto quantise = [&](double x, const ar::Format& f) {
    const std::uint64_t before = flags.total();
    const auto r = ar::from_double(x, f, ar::Rounding::nearest_even, ar::Overflow::saturate, flags);
    L.clamped += flags.total() - before;
    return r;
  };
  for (const auto& p : net.populations) {
    const double alpha = std::exp(-net.dt / p.tau_m);
    const auto a = quantise(alpha, A);
    L.alpha_error = std::max(L.alpha_error, std::fabs(ar::to_double(a, A) / alpha - 1));
    const auto steps = static_cast<std::int64_t>(std::llround(p.t_ref / net.dt));
    L.profiles.push_back({a, quantise((p.theta - p.e_l) / millivolt, V), quantise((p.v_reset - p.e_l) / millivolt, V), steps});
    if (p.drive_rate > 0) {
      nm::Drive dr;
      dr.rate = p.drive_rate * net.dt;
      dr.thresholds = nm::poisson_thresholds(dr.rate);
      dr.weight = quantise(p.drive_weight / millivolt, d.core.accumulator);
      L.drive_weight_error = std::max(L.drive_weight_error, std::fabs(ar::to_double(dr.weight, d.core.accumulator) * millivolt / p.drive_weight - 1));
      L.drive_of.push_back(static_cast<std::int32_t>(L.drives.size()));
      L.drives.push_back(dr);
    } else {
      L.drive_of.push_back(-1);
    }
  }
  for (std::size_t i = 0; i < net.neurons(); i++) L.v0.push_back(quantise((net.v0[i] - net.populations[net.population_of(i)].e_l) / millivolt, V));
  L.weight.reserve(net.synapses.size());
  L.delay.reserve(net.synapses.size());
  for (const auto& s : net.synapses) {
    const auto w = quantise(s.weight / millivolt, d.core.weight);
    L.weight.push_back(static_cast<std::int32_t>(w));
    if (s.weight != 0) L.weight_error = std::max(L.weight_error, std::fabs(ar::to_double(w, d.core.weight) * millivolt / s.weight - 1));
    const long long k = std::llround(s.delay / net.dt);
    const long long kk = std::clamp<long long>(k, 1, d.core.delays - 1);
    if (kk != k) L.clamped++;
    L.delay.push_back(static_cast<std::uint8_t>(kk));
    L.delay_error = std::max(L.delay_error, std::fabs(static_cast<double>(kk) * net.dt / s.delay - 1));
  }
  return L;
}

struct MapOptions {
  std::size_t cores = 0;  // parts; 0: every core of the machine
  // What the partition may use of each core, per dimension (neurons, synapse words), each at most the core's own; empty: the core's
  // own. The connectivity cost alone packs a network into as few cores as hold it; a smaller share spreads it, buying parallelism
  // in each step with traffic between cores.
  std::vector<double> capacity;
  calx::optimisation::PartitionOptions partition;
  calx::optimisation::PlaceOptions place;
};

struct Mapping {
  std::vector<std::uint32_t> part;      // per neuron
  std::vector<int> location;            // per part: its node on the mesh
  double connectivity = 0;              // Σ (λ − 1)
  std::size_t cut = 0;
  std::vector<std::vector<double>> load;  // per part: neurons, synapse words
  bool feasible = false;
  double unicast_links = 0, tree_links = 0;  // per spike of every neuron once: Σ over sources
  double qap_cost = 0, qap_bound = 0;
};

inline Mapping map(const Network& net, const ds::Description& d, const MapOptions& o = {}) {
  const std::size_t N = net.neurons();
  const std::size_t k = o.cores ? o.cores : static_cast<std::size_t>(d.width * d.height);
  calx::optimisation::Hypergraph h(N, 2);
  std::vector<double> indegree(N, 0.0);
  std::vector<std::vector<std::uint32_t>> targets(N);
  for (const auto& s : net.synapses) indegree[s.target] += 1, targets[s.source].push_back(s.target);
  for (std::size_t i = 0; i < N; i++) {
    const double w[2] = {1.0, indegree[i]};
    h.set_weight(i, w);
  }
  for (std::size_t i = 0; i < N; i++) {
    if (targets[i].empty()) continue;
    std::set<std::uint32_t> pins(targets[i].begin(), targets[i].end());
    pins.insert(static_cast<std::uint32_t>(i));
    const std::vector<std::uint32_t> net_pins(pins.begin(), pins.end());
    h.add_net(net_pins, 1.0);
  }
  std::vector<double> capacity{static_cast<double>(d.core.neurons), static_cast<double>(d.core.synapse_words)};
  if (!o.capacity.empty()) {
    if (o.capacity.size() != 2 || o.capacity[0] > capacity[0] || o.capacity[1] > capacity[1] || o.capacity[0] <= 0 || o.capacity[1] <= 0)
      throw std::invalid_argument("neuromorphic_computing::deployment::map: a share of a core is two positive capacities (neurons, synapse words), each at most the core's");
    capacity = o.capacity;
  }
  const auto P = calx::optimisation::partition(h, k, capacity, o.partition);
  Mapping m;
  m.part.assign(P.part.begin(), P.part.end());
  m.connectivity = P.cost;
  m.cut = P.cut;
  m.feasible = P.feasible;
  m.load.resize(k);
  for (std::size_t p = 0; p < k; p++) m.load[p] = {P.load[p * 2], P.load[p * 2 + 1]};
  // Placement: flows between parts, distances on the mesh.
  const ic::Mesh mesh(d.width, d.height);
  calx::linalg::Rectangular F(k, k), D(static_cast<std::size_t>(mesh.nodes()), static_cast<std::size_t>(mesh.nodes()));
  std::vector<std::vector<int>> dest_parts(N);
  for (std::size_t i = 0; i < N; i++) {
    std::set<int> ps;
    for (auto t : targets[i]) ps.insert(static_cast<int>(m.part[t]));
    dest_parts[i].assign(ps.begin(), ps.end());
    for (int q : ps)
      if (q != static_cast<int>(m.part[i])) F(m.part[i], static_cast<std::size_t>(q)) += 1;
  }
  for (int a = 0; a < mesh.nodes(); a++)
    for (int b = 0; b < mesh.nodes(); b++) D(static_cast<std::size_t>(a), static_cast<std::size_t>(b)) = mesh.distance(a, b);
  const auto pl = calx::optimisation::place(F, D, o.place);
  m.location.assign(pl.location.begin(), pl.location.end());
  m.qap_cost = pl.cost, m.qap_bound = pl.bound;
  for (std::size_t i = 0; i < N; i++) {
    if (dest_parts[i].empty()) continue;
    const int src = m.location[m.part[i]];
    std::vector<int> dests;
    for (int q : dest_parts[i]) {
      dests.push_back(m.location[static_cast<std::size_t>(q)]);
      m.unicast_links += mesh.distance(src, m.location[static_cast<std::size_t>(q)]);
    }
    m.tree_links += ic::tree_links(ic::multicast(mesh, src, dests, ds::routing(d)));
  }
  return m;
}

struct Deployment {
  nm::Image image;
  Lowering lowering;
  Mapping mapping;
  std::vector<std::uint32_t> key_of;  // per network neuron: its key in the image (its index)
};

inline Deployment deploy(const Network& net, const ds::Description& d, const MapOptions& o = {}, std::uint64_t machine_seed = 1) {
  if (const auto f = ds::faults(d); !f.empty()) throw std::invalid_argument("neuromorphic_computing::deployment: the machine is not admitted: " + f[0]);
  Deployment out;
  out.lowering = lower(net, d);
  out.mapping = map(net, d, o);
  if (!out.mapping.feasible) throw std::invalid_argument("neuromorphic_computing::deployment: the network does not fit the machine's cores (no feasible partition)");
  nm::Image base;
  base.name = net.name + " on " + d.name;
  base.width = d.width, base.height = d.height;
  base.program = out.lowering.program;
  base.profiles = out.lowering.profiles;
  base.accumulator = d.core.accumulator, base.weight = d.core.weight, base.accumulate = d.core.accumulate;
  base.delays = d.core.delays;
  base.seed = machine_seed;
  base.drives = out.lowering.drives;
  const auto pop = net.populations_of();
  std::vector<nm::Placed> placed(net.neurons());
  for (std::size_t i = 0; i < net.neurons(); i++) {
    placed[i].core = out.mapping.location[out.mapping.part[i]];
    placed[i].profile = pop[i];
    placed[i].state = {out.lowering.v0[i], 0};
    placed[i].drive = out.lowering.drive_of[pop[i]];
  }
  std::vector<nm::Connection> cs(net.synapses.size());
  for (std::size_t s = 0; s < net.synapses.size(); s++) cs[s] = nm::Connection{net.synapses[s].source, net.synapses[s].target, out.lowering.delay[s], out.lowering.weight[s]};
  out.image = nm::build_image(base, placed, cs, ds::routing(d));
  out.key_of.resize(net.neurons());
  for (std::size_t i = 0; i < net.neurons(); i++) out.key_of[i] = static_cast<std::uint32_t>(i);
  if (const auto f = nm::faults(out.image); !f.empty()) throw std::logic_error("neuromorphic_computing::deployment: the image written is not admitted: " + f[0]);
  if (const auto f = ds::misfits(d, out.image); !f.empty()) throw std::invalid_argument("neuromorphic_computing::deployment: the deployment does not fit: " + f[0]);
  return out;
}

// A machine's record of spikes (step, key) read as the network's (step, neuron).
inline networks::Spikes as_network(const std::vector<std::pair<std::uint32_t, std::uint32_t>>& machine) { return machine; }

}  // namespace neuromorphic_computing::deployment
