// The deployment image: everything a neuromorphic machine holds when a network has been deployed on it, and its admission.
//
// A machine of w × h cores on a mesh of routers runs one neuron program on every core. Each core holds:
//
//   - its neurons: a profile each (an index into the image's table of parameter values, in the program's order of params), the
//     initial values of their state registers, a routing KEY each (unique in the machine) under which their spikes are sent, and
//     the number of cores each spike reaches (its deliveries, which the barrier counts);
//   - an optional DRIVE per neuron: a Poisson number of external spikes each step, drawn by the machine's own counter-based
//     generator against a table of thresholds (P(K ≤ j) in units of 2⁻³²), each adding a declared weight;
//   - its AXON TABLE: for each key it receives, a row of its synapse memory;
//   - its SYNAPSES: (target neuron, delay in steps, weight) one word each; delays lie in [1, D − 1] for a ring of D slots.
//
// and each router a multicast table (key → ports). The accumulator ring holds D slots per neuron in the accumulator's format and
// adds by its overflow rule (wrap, so that accumulation is order-free; or saturate, counted); the program's one input is the slot
// of the current step, in the same format.
//
// ADMISSION decides what can be decided before a run, and names each fault: the program reads and has one input of the
// accumulator's format; every parameter, state value, weight, delay and target lies in its range; keys are unique; and, for
// every neuron, the walk of its key through the routers' tables from its core is a tree that reaches exactly the cores whose axon
// tables hold the key, each once, as many as its deliveries say (so that no spike is lost, duplicated or sent where nothing
// receives it, and the barrier's counts are right).

#pragma once

#include <computer_engineering/arithmetic/fixed.hpp>
#include <computer_engineering/interconnect/mesh.hpp>
#include <computer_engineering/interconnect/router.hpp>
#include <computer_engineering/neuromorphic/program.hpp>

#include <cmath>
#include <cstdint>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

namespace computer_engineering::neuromorphic {

struct Synapse {
  std::uint16_t target = 0;
  std::uint8_t delay = 1;
  std::int32_t weight = 0;  // raw, in the image's weight format
};

struct Row {
  std::uint32_t start = 0, length = 0;
};

struct Drive {
  double rate = 0;                       // the mean number of external spikes per step (λ), for the record
  std::vector<std::uint64_t> thresholds;  // ⌊2³² P(K ≤ j)⌋, j = 0, 1, …, increasing
  std::int64_t weight = 0;               // raw, in the accumulator's format
};

// The thresholds of a Poisson law of mean λ per step, until the tail is below 2⁻³².
inline std::vector<std::uint64_t> poisson_thresholds(double lambda) {
  if (!(lambda >= 0) || lambda > 500) throw std::invalid_argument("computer_engineering::neuromorphic::poisson_thresholds: a mean in [0, 500]");
  std::vector<std::uint64_t> t;
  const double scale = 4294967296.0;
  double p = std::exp(-lambda), cdf = p;
  for (int j = 0; j < 2000; j++) {
    const double v = std::floor(cdf * scale);
    t.push_back(static_cast<std::uint64_t>(std::min(v, scale)));
    if (cdf * scale >= scale - 1) break;
    p *= lambda / (j + 1);
    cdf += p;
  }
  return t;
}

struct CoreImage {
  std::uint32_t neurons = 0;
  std::vector<std::uint16_t> profile;     // per neuron
  std::vector<std::int64_t> state;        // neurons × state registers, the program's order
  std::vector<std::uint32_t> key;         // per neuron
  std::vector<std::uint16_t> deliveries;  // per neuron
  std::vector<std::int32_t> drive;        // per neuron: an index into Image::drives, or −1
  std::unordered_map<std::uint32_t, Row> axons;
  std::vector<Synapse> synapses;
};

struct Image {
  std::string name;
  int width = 1, height = 1;
  std::string program;                              // the neuron program's text
  std::vector<std::vector<std::int64_t>> profiles;  // raw parameter values, the program's order of params
  ar::Format accumulator = ar::Format(true, 15, 12), weight = ar::Format(true, 3, 12);
  ar::Overflow accumulate = ar::Overflow::wrap;
  int delays = 16;
  std::uint64_t seed = 1;
  std::vector<Drive> drives;
  std::vector<CoreImage> cores;                     // node order
  std::vector<interconnect::RoutingTable> tables;   // node order

  interconnect::Mesh mesh() const { return interconnect::Mesh(width, height); }
};

// The cores a key reaches from its source core by the routers' tables, in order of first delivery; a fault when the walk leaves
// the mesh, finds no entry, or passes a router twice.
struct Walk {
  std::vector<int> delivered;
  std::string fault;
};

inline Walk walk(const Image& im, int source, std::uint32_t key) {
  const auto m = im.mesh();
  Walk w;
  std::vector<char> seen(static_cast<std::size_t>(m.nodes()), 0);
  std::vector<int> frontier{source};
  while (!frontier.empty()) {
    std::vector<int> next;
    for (int n : frontier) {
      if (seen[static_cast<std::size_t>(n)]) {
        w.fault = "the key " + std::to_string(key) + " passes router " + std::to_string(n) + " twice";
        return w;
      }
      seen[static_cast<std::size_t>(n)] = 1;
      const auto& tab = im.tables[static_cast<std::size_t>(n)].entries;
      const auto it = tab.find(key);
      if (it == tab.end()) {
        w.fault = "router " + std::to_string(n) + " has no entry for the key " + std::to_string(key);
        return w;
      }
      for (int p = 0; p < interconnect::ports; p++) {
        if (!((it->second >> p) & 1)) continue;
        if (p == interconnect::local) {
          w.delivered.push_back(n);
          continue;
        }
        const int to = m.neighbour(n, static_cast<interconnect::Port>(p));
        if (to < 0) {
          w.fault = "router " + std::to_string(n) + " sends the key " + std::to_string(key) + " " + interconnect::port_name(p) + ", off the mesh";
          return w;
        }
        next.push_back(to);
      }
    }
    frontier = std::move(next);
  }
  return w;
}

// Every fault of an image, in words; empty when it is admitted.
inline std::vector<std::string> faults(const Image& im) {
  std::vector<std::string> out;
  auto fault = [&](std::string s) {
    if (out.size() < 50) out.push_back(std::move(s));
  };
  if (im.width < 1 || im.height < 1) return {"the mesh needs at least one core"};
  const auto nodes = static_cast<std::size_t>(im.width * im.height);
  if (im.cores.size() != nodes) fault("the image has " + std::to_string(im.cores.size()) + " cores for a mesh of " + std::to_string(nodes));
  if (im.tables.size() != nodes) fault("the image has " + std::to_string(im.tables.size()) + " routing tables for a mesh of " + std::to_string(nodes));
  if (!out.empty()) return out;
  if (im.delays < 2) fault("a ring of at least 2 slots (delays of at least one step)");
  if (im.weight.fraction > im.accumulator.fraction) fault("the weights' format " + im.weight.str() + " has more fraction bits than the accumulator's " + im.accumulator.str());
  Program p;
  try {
    p = Program::read(im.program);
  } catch (const std::exception& e) {
    return {e.what()};
  }
  const auto params = p.of(Role::param), state = p.of(Role::state), inputs = p.of(Role::input);
  if (inputs.size() != 1) fault("the program has " + std::to_string(inputs.size()) + " inputs; a core gives it one, the accumulated input");
  else if (p.registers()[static_cast<std::size_t>(inputs[0])].boolean || !(p.registers()[static_cast<std::size_t>(inputs[0])].format == im.accumulator))
    fault("the program's input is not of the accumulator's format " + im.accumulator.str());
  if (!p.assigns_spike()) fault("the program never assigns spike");
  for (std::size_t k = 0; k < im.profiles.size(); k++) {
    if (im.profiles[k].size() != params.size()) {
      fault("profile " + std::to_string(k) + " gives " + std::to_string(im.profiles[k].size()) + " values for " + std::to_string(params.size()) + " params");
      continue;
    }
    for (std::size_t j = 0; j < params.size(); j++) {
      const auto& r = p.registers()[static_cast<std::size_t>(params[j])];
      const std::int64_t v = im.profiles[k][j];
      const bool ok = r.boolean ? (v == 0 || v == 1) : (v >= r.format.min_raw() && v <= r.format.max_raw());
      if (!ok) fault("profile " + std::to_string(k) + ": the param " + r.name + " = " + std::to_string(v) + " lies outside its format");
    }
  }
  for (std::size_t d = 0; d < im.drives.size(); d++) {
    const auto& t = im.drives[d].thresholds;
    for (std::size_t j = 1; j < t.size(); j++)
      if (t[j] < t[j - 1]) fault("drive " + std::to_string(d) + ": its thresholds decrease");
    if (im.drives[d].weight < im.accumulator.min_raw() || im.drives[d].weight > im.accumulator.max_raw()) fault("drive " + std::to_string(d) + ": its weight lies outside the accumulator's format");
  }
  std::map<std::uint32_t, std::pair<int, std::uint32_t>> owner;  // key → (core, neuron)
  std::map<std::uint32_t, std::set<int>> receivers;               // key → cores holding a row
  for (std::size_t c = 0; c < nodes; c++) {
    const auto& core = im.cores[c];
    const std::string at = "core " + std::to_string(c) + ": ";
    const std::size_t n = core.neurons;
    if (core.profile.size() != n || core.key.size() != n || core.deliveries.size() != n || core.drive.size() != n || core.state.size() != n * state.size()) {
      fault(at + "its tables of neurons are not all of " + std::to_string(n) + " neurons");
      continue;
    }
    for (std::size_t i = 0; i < n; i++) {
      if (core.profile[i] >= im.profiles.size()) fault(at + "neuron " + std::to_string(i) + " has no profile " + std::to_string(core.profile[i]));
      if (core.drive[i] >= static_cast<std::int32_t>(im.drives.size())) fault(at + "neuron " + std::to_string(i) + " has no drive " + std::to_string(core.drive[i]));
      for (std::size_t j = 0; j < state.size(); j++) {
        const auto& r = p.registers()[static_cast<std::size_t>(state[j])];
        const std::int64_t v = core.state[i * state.size() + j];
        if (r.boolean ? !(v == 0 || v == 1) : (v < r.format.min_raw() || v > r.format.max_raw())) fault(at + "neuron " + std::to_string(i) + ": the state " + r.name + " starts outside its format");
      }
      const auto [it, fresh] = owner.emplace(core.key[i], std::make_pair(static_cast<int>(c), static_cast<std::uint32_t>(i)));
      if (!fresh) fault(at + "neuron " + std::to_string(i) + " shares the key " + std::to_string(core.key[i]) + " with core " + std::to_string(it->second.first));
    }
    for (const auto& [key, row] : core.axons) {
      receivers[key].insert(static_cast<int>(c));
      if (static_cast<std::size_t>(row.start) + row.length > core.synapses.size()) fault(at + "the row of key " + std::to_string(key) + " runs past its synapse memory");
    }
    for (std::size_t s = 0; s < core.synapses.size(); s++) {
      const auto& y = core.synapses[s];
      if (y.target >= n) fault(at + "synapse " + std::to_string(s) + " targets neuron " + std::to_string(y.target) + " of " + std::to_string(n));
      if (y.delay < 1 || y.delay >= im.delays) fault(at + "synapse " + std::to_string(s) + " has a delay of " + std::to_string(y.delay) + " steps, outside [1, " + std::to_string(im.delays - 1) + "]");
      if (y.weight < im.weight.min_raw() || y.weight > im.weight.max_raw()) fault(at + "synapse " + std::to_string(s) + " has a weight outside " + im.weight.str());
    }
  }
  for (const auto& [key, rec] : receivers)
    if (!owner.count(key)) fault("cores hold rows for the key " + std::to_string(key) + ", which no neuron sends");
  for (const auto& [key, who] : owner) {
    const auto w = walk(im, who.first, key);
    if (!w.fault.empty()) {
      const auto r = receivers.find(key);
      if (r != receivers.end() || !w.delivered.empty()) fault(w.fault);
      else if (im.cores[static_cast<std::size_t>(who.first)].deliveries[who.second] != 0) fault(w.fault);
      continue;
    }
    std::set<int> got(w.delivered.begin(), w.delivered.end());
    const auto r = receivers.find(key);
    const std::set<int> want = r == receivers.end() ? std::set<int>{} : r->second;
    if (got.size() != w.delivered.size()) fault("the key " + std::to_string(key) + " is delivered twice to a core");
    if (got != want) fault("the key " + std::to_string(key) + " is delivered to " + std::to_string(got.size()) + " cores, and " + std::to_string(want.size()) + " hold rows for it");
    if (im.cores[static_cast<std::size_t>(who.first)].deliveries[who.second] != w.delivered.size())
      fault("the key " + std::to_string(key) + " declares " + std::to_string(im.cores[static_cast<std::size_t>(who.first)].deliveries[who.second]) + " deliveries and reaches " + std::to_string(w.delivered.size()));
  }
  return out;
}

inline void admit(const Image& im) {
  const auto f = faults(im);
  if (f.empty()) return;
  std::string all;
  for (const auto& x : f) all += "\n  " + x;
  throw std::invalid_argument("computer_engineering::neuromorphic: the image \"" + im.name + "\" is not admitted:" + all);
}

}  // namespace computer_engineering::neuromorphic
