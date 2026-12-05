// An image built from neurons placed on cores and the connections among them: rows written at the target, multicast tables
// written from XY trees, and every neuron's deliveries counted. It decides nothing (which neuron goes where is a mapper's
// question, the neuromorphic-computing bridge's); it writes down what has been decided, in the form the machine holds.
//
// A neuron's key is its index in the list of placed neurons; its local index is its rank among the neurons on its core. A core's
// rows are written source by source in increasing key, each row's synapses in the order the connections were given. A neuron's
// tree joins the XY routes from its core to every core that holds a row for it (so a router carries a spike once however many
// cores lie beyond it); a neuron no core receives has no tree and sends nothing.

#pragma once

#include <computer_engineering/interconnect/mesh.hpp>
#include <computer_engineering/neuromorphic/image.hpp>

#include <algorithm>
#include <map>
#include <set>
#include <stdexcept>
#include <vector>

namespace computer_engineering::neuromorphic {

struct Placed {
  int core = 0;
  std::uint16_t profile = 0;
  std::vector<std::int64_t> state;  // raw, the program's state registers in order
  std::int32_t drive = -1;
};

struct Connection {
  std::uint32_t source = 0, target = 0;  // indices into the placed neurons
  std::uint8_t delay = 1;
  std::int32_t weight = 0;               // raw, in the image's weight format
};

// `base` gives the mesh, the program, profiles, formats, delays, seed and drives; its cores and tables are written here.
inline Image build_image(Image base, const std::vector<Placed>& neurons, const std::vector<Connection>& connections, const interconnect::Routing& routing = interconnect::xy) {
  const auto mesh = base.mesh();
  const auto nodes = static_cast<std::size_t>(mesh.nodes());
  base.cores.assign(nodes, CoreImage{});
  base.tables.assign(nodes, interconnect::RoutingTable{});
  std::vector<std::uint32_t> local(neurons.size());
  for (std::size_t i = 0; i < neurons.size(); i++) {
    const auto& p = neurons[i];
    if (p.core < 0 || static_cast<std::size_t>(p.core) >= nodes) throw std::invalid_argument("computer_engineering::neuromorphic::build_image: neuron " + std::to_string(i) + " on no core of the mesh");
    auto& c = base.cores[static_cast<std::size_t>(p.core)];
    local[i] = c.neurons++;
    c.profile.push_back(p.profile);
    c.state.insert(c.state.end(), p.state.begin(), p.state.end());
    c.key.push_back(static_cast<std::uint32_t>(i));
    c.deliveries.push_back(0);
    c.drive.push_back(p.drive);
  }
  // Rows at the target: core → source key → synapses.
  std::vector<std::map<std::uint32_t, std::vector<Synapse>>> rows(nodes);
  for (const auto& x : connections) {
    if (x.source >= neurons.size() || x.target >= neurons.size()) throw std::invalid_argument("computer_engineering::neuromorphic::build_image: a connection between neurons that are not placed");
    const auto core = static_cast<std::size_t>(neurons[x.target].core);
    if (local[x.target] > 0xffff) throw std::invalid_argument("computer_engineering::neuromorphic::build_image: more than 65,536 neurons on a core");
    rows[core][x.source].push_back(Synapse{static_cast<std::uint16_t>(local[x.target]), x.delay, x.weight});
  }
  std::vector<std::set<int>> receivers(neurons.size());
  for (std::size_t c = 0; c < nodes; c++) {
    auto& core = base.cores[c];
    for (auto& [key, syn] : rows[c]) {
      core.axons[key] = Row{static_cast<std::uint32_t>(core.synapses.size()), static_cast<std::uint32_t>(syn.size())};
      core.synapses.insert(core.synapses.end(), syn.begin(), syn.end());
      receivers[key].insert(static_cast<int>(c));
    }
  }
  for (std::size_t i = 0; i < neurons.size(); i++) {
    if (receivers[i].empty()) continue;
    const std::vector<int> dests(receivers[i].begin(), receivers[i].end());
    const auto tree = interconnect::multicast(mesh, neurons[i].core, dests, routing);
    for (const auto& [n, mask] : tree) base.tables[static_cast<std::size_t>(n)].add(static_cast<std::uint32_t>(i), mask);
    base.cores[static_cast<std::size_t>(neurons[i].core)].deliveries[local[i]] = static_cast<std::uint16_t>(dests.size());
  }
  return base;
}

}  // namespace computer_engineering::neuromorphic
