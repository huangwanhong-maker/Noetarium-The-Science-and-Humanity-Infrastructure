// Routers and links at the level of transactions (L2), as components of calx's discrete-event kernel.
//
// A PACKET carries a kind (what its endpoints make of it), a length in flits, a routing key, an optional destination node (routed
// by XY when given), the step it belongs to and a payload. A ROUTER takes each packet arriving on any of its five ports, finds the
// ports it leaves by (from its multicast table by key, or toward its destination by XY), and sends a copy on each: a copy starts
// when the router's pipeline has passed and the output link is free, holds the link for flits × the flit time, and arrives at the
// neighbour the wire's latency after its last flit (store and forward at the level of packets; flit-level wormhole switching,
// virtual channels and credits are L3's). Buffers are unbounded at this level: congestion shows as waiting, never as loss.
//
// The router counts its actions in an energy ledger: each flit through it (buffer, crossbar, allocation) and each bit carried a
// millimetre on a link. A packet whose key the table does not hold is counted as unroutable and dropped, so that a deployment's
// faults are found, not hidden.
//
// A single output link fed by Poisson packets of one length is an M/D/1 queue: its mean wait is ρ/(2μ(1 − ρ)) (Pollaczek and
// Khinchine; checked).

#pragma once

#include <calx/simulation/simulation.hpp>
#include <computer_engineering/energy/energy.hpp>
#include <computer_engineering/interconnect/mesh.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <deque>
#include <memory>
#include <unordered_map>
#include <vector>

namespace computer_engineering::interconnect {

namespace sim = calx::simulation;

struct Packet {
  std::uint8_t kind = 0;
  std::uint8_t flits = 1;
  std::uint32_t key = 0;
  std::int32_t dest = -1;  // a node, routed by XY; −1: by the table, by key
  std::uint32_t step = 0;
  std::uint64_t data = 0;
};

struct RouterParams {
  sim::Time pipeline = 2000;  // ticks from arrival to the earliest start on an output (2 cycles at 1 GHz, in picoseconds)
  sim::Time flit = 1000;      // ticks a flit holds a link
  sim::Time wire = 500;       // ticks from a copy's last flit leaving to its arrival at the neighbour (≥ 1)
  int flit_bits = 32;
  double link_mm = 1.0;       // the length of a link between neighbours
};

// A router's multicast table: key → the ports a packet with that key leaves by.
struct RoutingTable {
  std::unordered_map<std::uint32_t, std::uint8_t> entries;
  void add(std::uint32_t key, std::uint8_t mask) { entries[key] |= mask; }
};

// Where a router counts its actions.
struct Accounting {
  energy::Ledger* ledger = nullptr;
  std::size_t component = 0;
  std::size_t flit_action = 0, link_action = 0;  // "router flit", "link bit-mm"
};

class Router : public sim::Component<Packet> {
 public:
  Router(const Mesh& mesh, int node, RouterParams params, const RoutingTable* table, Accounting accounting)
      : mesh_(mesh), node_(node), p_(params), table_(table), acc_(accounting) {}

  struct Statistics {
    std::uint64_t packets = 0, copies = 0, unroutable = 0;
    std::array<std::uint64_t, ports> flits{};
    std::array<sim::Time, ports> busy{};  // ticks each output was held
    std::size_t most_waiting = 0;
  };
  const Statistics& statistics() const { return stats_; }

  void step(sim::Context<Packet>& ctx, std::span<const sim::Input<Packet>> inputs, bool internal) override {
    const sim::Time now = ctx.now();
    if (internal) {
      for (int port = 0; port < ports; port++) {
        auto& q = out_[port];
        while (!q.empty() && q.front().first == now) {
          ctx.send(static_cast<sim::Port>(port), q.front().second);
          q.pop_front();
        }
      }
    }
    for (const auto& in : inputs) {
      const Packet& pk = in.payload;
      stats_.packets++;
      std::uint8_t mask = 0;
      if (pk.dest >= 0) {
        mask = static_cast<std::uint8_t>(1u << xy(mesh_, node_, pk.dest));
      } else if (table_) {
        const auto it = table_->entries.find(pk.key);
        if (it != table_->entries.end()) mask = it->second;
      }
      if (mask == 0) {
        stats_.unroutable++;
        continue;
      }
      for (int port = 0; port < ports; port++) {
        if (!((mask >> port) & 1)) continue;
        const sim::Time start = std::max(now + p_.pipeline, free_[port]);
        const sim::Time done = start + static_cast<sim::Time>(pk.flits) * p_.flit;
        free_[port] = done;
        stats_.busy[port] += done - start;
        stats_.flits[port] += pk.flits;
        stats_.copies++;
        out_[port].emplace_back(done, pk);
        stats_.most_waiting = std::max(stats_.most_waiting, out_[port].size());
        if (acc_.ledger) {
          acc_.ledger->add(acc_.component, acc_.flit_action, pk.flits);
          if (port != local) acc_.ledger->add(acc_.component, acc_.link_action, static_cast<double>(pk.flits) * p_.flit_bits * p_.link_mm);
        }
      }
    }
    sim::Time next = sim::never;
    for (const auto& q : out_)
      if (!q.empty()) next = std::min(next, q.front().first);
    if (next == sim::never)
      ctx.passivate();
    else if (next != ctx.scheduled())
      ctx.wake_at(next);
  }

 private:
  const Mesh& mesh_;
  int node_;
  RouterParams p_;
  const RoutingTable* table_;
  Accounting acc_;
  std::array<sim::Time, ports> free_{};
  std::array<std::deque<std::pair<sim::Time, Packet>>, ports> out_;
  Statistics stats_;
};

// A mesh of routers added to a model, neighbours joined port to port with the wire's latency. The endpoints are the caller's:
// join an endpoint's output to router n's input port `local` and router n's output port `local` to the endpoint.
struct Fabric {
  std::vector<sim::Id> routers;
  std::vector<Router*> router;
};

inline Fabric build_fabric(sim::Model<Packet>& model, const Mesh& mesh, const RouterParams& params, const std::vector<RoutingTable>* tables,
                           energy::Ledger* ledger, const std::vector<std::size_t>& components, std::size_t flit_action, std::size_t link_action) {
  Fabric f;
  for (int n = 0; n < mesh.nodes(); n++) {
    Accounting acc{ledger, components.empty() ? 0 : components[static_cast<std::size_t>(n)], flit_action, link_action};
    auto r = std::make_unique<Router>(mesh, n, params, tables ? &(*tables)[static_cast<std::size_t>(n)] : nullptr, acc);
    f.router.push_back(r.get());
    f.routers.push_back(model.add(std::move(r), "router " + std::to_string(mesh.x(n)) + "," + std::to_string(mesh.y(n))));
  }
  for (int n = 0; n < mesh.nodes(); n++)
    for (Port p : {east, west, north, south}) {
      const int m = mesh.neighbour(n, p);
      if (m >= 0) model.connect(f.routers[static_cast<std::size_t>(n)], p, f.routers[static_cast<std::size_t>(m)], opposite(p), params.wire);
    }
  return f;
}

}  // namespace computer_engineering::interconnect
