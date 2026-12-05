// Checks of computer_engineering::interconnect: meshes, routing, multicast trees, deadlock freedom, and routers at L2.
//
// - The mean hops under uniform traffic, by enumeration on every mesh from 1 × 1 to 8 × 8, against (w² − 1)/(3w) + (h² − 1)/(3h).
// - XY routes: the number of hops of every route on a 6 × 5 mesh is the Manhattan distance, and the route ends at its destination.
// - Multicast trees: on 300 random sets of destinations on an 8 × 8 mesh, the local port is taken exactly at the destinations, the
//   tree has one link fewer than it has nodes, and no more links than the unicast routes together.
// - Deadlock: XY and YX are each free of deadlock on 4 × 4 and 8 × 8 meshes (acyclic channel dependency graphs); a routing that
//   may take either has a cycle, named.
// - Zero-load latency: one packet of two flits across five links arrives exactly when the sum of its pipeline, serialisation and
//   wire delays says.
// - M/D/1: Poisson packets of one flit through one link at load 0.5 wait on average ρ/(2μ(1 − ρ)) = half a flit time, within four
//   standard errors.
// - Multicast at L2: tables written from a tree deliver one copy to each destination and none elsewhere; the link energy counted is
//   the tree's links × flits × bits × millimetres; an unknown key is counted unroutable.
// - The same multicast traffic in four logical processes gives the digest of the run in one.

#include <computer_engineering/interconnect/mesh.hpp>
#include <computer_engineering/interconnect/router.hpp>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <cmath>
#include <set>
#include <string>
#include <vector>

namespace ic = computer_engineering::interconnect;
namespace en = computer_engineering::energy;
namespace sim = calx::simulation;
using sim::Time;

namespace {

// Sends the packets given at their times on port 0; records what arrives.
struct Endpoint : sim::Component<ic::Packet> {
  std::vector<std::pair<Time, ic::Packet>> plan;
  std::size_t next = 0;
  std::vector<std::pair<Time, ic::Packet>> arrived;
  void initialise(sim::Context<ic::Packet>& ctx) override {
    if (next < plan.size()) ctx.wake_at(plan[next].first);
  }
  void step(sim::Context<ic::Packet>& ctx, std::span<const sim::Input<ic::Packet>> in, bool internal) override {
    for (const auto& x : in) arrived.emplace_back(ctx.now(), x.payload);
    if (internal) {
      while (next < plan.size() && plan[next].first == ctx.now()) ctx.send(0, plan[next++].second);
      if (next < plan.size()) ctx.wake_at(plan[next].first);
    }
  }
};

struct Built {
  std::unique_ptr<sim::Model<ic::Packet>> model;
  ic::Fabric fabric;
  std::vector<Endpoint*> ends;
};

Built build(const ic::Mesh& mesh, const ic::RouterParams& p, const std::vector<ic::RoutingTable>* tables, en::Ledger* ledger, Time edge) {
  Built b{std::make_unique<sim::Model<ic::Packet>>(), {}, {}};
  std::vector<std::size_t> comps(static_cast<std::size_t>(mesh.nodes()));
  for (std::size_t i = 0; i < comps.size(); i++) comps[i] = i;
  b.fabric = ic::build_fabric(*b.model, mesh, p, tables, ledger, comps, 0, 1);
  for (int n = 0; n < mesh.nodes(); n++) {
    auto e = std::make_unique<Endpoint>();
    b.ends.push_back(e.get());
    const auto id = b.model->add(std::move(e), "endpoint " + std::to_string(n));
    b.model->connect(id, 0, b.fabric.routers[static_cast<std::size_t>(n)], ic::local, edge);
    b.model->connect(b.fabric.routers[static_cast<std::size_t>(n)], ic::local, id, 0, edge);
  }
  return b;
}

}  // namespace

int main() {
  calx::verification::Suite s;

  // ---- Mean hops ------------------------------------------------------------------------------------------------------------------
  {
    double worst = 0;
    for (int w = 1; w <= 8; w++)
      for (int h = 1; h <= 8; h++) {
        const ic::Mesh m(w, h);
        double sum = 0;
        for (int a = 0; a < m.nodes(); a++)
          for (int b = 0; b < m.nodes(); b++) sum += m.distance(a, b);
        worst = std::max(worst, std::fabs(sum / (m.nodes() * m.nodes()) - m.mean_distance()));
      }
    s.check("mean hops under uniform traffic on every mesh up to 8 × 8: enumeration against (w² − 1)/(3w) + (h² − 1)/(3h)", worst, 1e-12);
  }

  // ---- XY routes ------------------------------------------------------------------------------------------------------------------
  {
    const ic::Mesh m(6, 5);
    bool ok = true;
    for (int a = 0; a < m.nodes(); a++)
      for (int b = 0; b < m.nodes(); b++) {
        const auto r = ic::route(m, a, b);
        int at = a;
        for (std::size_t k = 0; k + 1 < r.size(); k++) at = m.neighbour(at, r[k].second);
        ok = ok && static_cast<int>(r.size()) == m.distance(a, b) + 1 && at == b && r.back().second == ic::local;
      }
    s.require("every XY route on a 6 × 5 mesh: as many links as the Manhattan distance, ending at its destination", ok);
  }

  // ---- Multicast trees ------------------------------------------------------------------------------------------------------------
  {
    const ic::Mesh m(8, 8);
    calx::random::Stream g(20261206, 13, 0, 0);
    bool ok = true;
    long saved = 0;
    for (int t = 0; t < 300; t++) {
      const int src = static_cast<int>(g.below(64));
      std::set<int> dset;
      const int k = 1 + static_cast<int>(g.below(20));
      for (int i = 0; i < k; i++) dset.insert(static_cast<int>(g.below(64)));
      const std::vector<int> d(dset.begin(), dset.end());
      const auto tree = ic::multicast(m, src, d);
      int unicast = 0;
      for (int x : d) unicast += m.distance(src, x);
      std::set<int> locals;
      for (const auto& [n, mask] : tree)
        if (mask & 1) locals.insert(n);
      ok = ok && locals == dset && ic::tree_links(tree) == static_cast<int>(tree.size()) - 1 && ic::tree_links(tree) <= unicast;
      saved += unicast - ic::tree_links(tree);
    }
    s.require("300 random multicasts on 8 × 8: local deliveries exactly at the destinations, a tree, never more links than the unicasts", ok,
              std::to_string(saved) + " link traversals saved in all");
  }

  // ---- Deadlock -------------------------------------------------------------------------------------------------------------------
  {
    bool free = true;
    for (int k : {4, 8}) {
      const ic::Mesh m(k, k);
      free = free && ic::deadlock_free(m, {ic::xy}).free && ic::deadlock_free(m, {ic::yx}).free;
    }
    s.require("XY and YX routing on 4 × 4 and 8 × 8 meshes: acyclic channel dependency graphs, free of deadlock (Dally and Seitz)", free);
    const auto both = ic::deadlock_free(ic::Mesh(4, 4), {ic::xy, ic::yx});
    std::string cycle;
    for (const auto& [n, p] : both.cycle) cycle += " " + std::to_string(n) + ic::port_name(p);
    s.require("routing that may take XY or YX: a cycle of links, so deadlock is possible", !both.free && both.cycle.size() >= 4, cycle);
  }

  // ---- Zero-load latency ----------------------------------------------------------------------------------------------------------
  {
    const ic::Mesh m(4, 3);
    const ic::RouterParams p;  // pipeline 2000, flit 1000, wire 500
    const Time edge = 300;
    auto b = build(m, p, nullptr, nullptr, edge);
    ic::Packet pk;
    pk.flits = 2;
    pk.dest = m.node(3, 2);
    b.ends[0]->plan = {{1000, pk}};
    sim::Simulation<ic::Packet> run(*b.model);
    run.run_until(100000);
    // 5 links: 6 routers each add pipeline + 2 flits, 5 wires, and the two edges.
    const Time want = 1000 + edge + 6 * (p.pipeline + 2 * p.flit) + 5 * p.wire + edge;
    const auto& got = b.ends[static_cast<std::size_t>(m.node(3, 2))]->arrived;
    s.require("one packet of two flits across five links: it arrives at 1,000 + 300 + 6 × 4,000 + 5 × 500 + 300 = 28,100 ticks",
              got.size() == 1 && got[0].first == want, got.empty() ? "nothing arrived" : std::to_string(got[0].first));
  }

  // ---- M/D/1 ----------------------------------------------------------------------------------------------------------------------
  {
    const ic::Mesh m(2, 1);
    ic::RouterParams p;
    p.flit = 1000;
    const Time edge = 300;
    auto b = build(m, p, nullptr, nullptr, edge);
    calx::random::Stream g(20261206, 13, 1, 0);
    const double rho = 0.5, mean_gap = p.flit / rho;
    Time t = 0;
    const int n = 200000;
    for (int i = 0; i < n; i++) {
      t += std::max<Time>(1, static_cast<Time>(std::llround(g.exponential() * mean_gap)));
      ic::Packet pk;
      pk.dest = 1;
      pk.data = static_cast<std::uint64_t>(t);
      b.ends[0]->plan.emplace_back(t, pk);
    }
    sim::Simulation<ic::Packet> run(*b.model);
    run.run_until(t + 1000000);
    const auto& got = b.ends[1]->arrived;
    const Time fixed = edge + 2 * (p.pipeline + p.flit) + p.wire + edge;
    const int batches = 40;
    std::vector<double> sum(batches, 0.0), cnt(batches, 0.0);
    for (std::size_t i = 0; i < got.size(); i++) {
      const auto bidx = std::min<std::size_t>(batches - 1, i * batches / got.size());
      sum[bidx] += static_cast<double>(got[i].first - static_cast<Time>(got[i].second.data) - fixed);
      cnt[bidx] += 1;
    }
    double total = 0, count = 0;
    for (int k = 0; k < batches; k++) total += sum[static_cast<std::size_t>(k)], count += cnt[static_cast<std::size_t>(k)];
    const double mean = total / count;
    double v = 0;
    for (int k = 0; k < batches; k++) {
      const double d = sum[static_cast<std::size_t>(k)] / cnt[static_cast<std::size_t>(k)] - mean;
      v += d * d;
    }
    const double se = std::sqrt(v / (batches - 1) / batches);
    const double want = rho / (2 * (1.0 / p.flit) * (1 - rho));  // 500 ticks
    s.require("200,000 Poisson packets through one link: every packet delivered", static_cast<int>(got.size()) == n);
    s.check("their mean wait against ρ/(2μ(1 − ρ)) = 500 ticks (M/D/1), in standard errors (" + std::to_string(mean) + " ± " + std::to_string(se) + ")", (mean - want) / se, 4);
  }

  // ---- Multicast at L2, and partitions -----------------------------------------------------------------------------------------------
  {
    const ic::Mesh m(4, 4);
    const ic::RouterParams p;
    const int src = m.node(1, 1);
    const std::vector<int> dests = {m.node(0, 0), m.node(3, 3), m.node(3, 0), m.node(1, 3), m.node(2, 1)};
    const auto tree = ic::multicast(m, src, dests);
    std::vector<ic::RoutingTable> tables(16);
    for (const auto& [n, mask] : tree) tables[static_cast<std::size_t>(n)].add(77, mask);
    auto run_with = [&](std::vector<std::uint32_t> partition, std::size_t threads, en::Ledger& ledger) {
      auto b = build(m, p, &tables, &ledger, 300);
      ic::Packet pk;
      pk.key = 77;
      pk.flits = 1;
      for (int i = 0; i < 50; i++) b.ends[static_cast<std::size_t>(src)]->plan.emplace_back(1000 + 1700 * i, pk);
      ic::Packet stray;
      stray.key = 99;
      b.ends[static_cast<std::size_t>(src)]->plan.emplace_back(500, stray);
      std::sort(b.ends[static_cast<std::size_t>(src)]->plan.begin(), b.ends[static_cast<std::size_t>(src)]->plan.end(), [](const auto& x, const auto& y) { return x.first < y.first; });
      if (!partition.empty()) partition.resize(b.model->size(), 0);
      sim::Simulation<ic::Packet> run(*b.model, partition, threads);
      run.run_until(10000000);
      std::vector<std::size_t> received(16);
      for (int n = 0; n < 16; n++) received[static_cast<std::size_t>(n)] = b.ends[static_cast<std::size_t>(n)]->arrived.size();
      std::uint64_t unroutable = 0;
      for (auto* r : b.fabric.router) unroutable += r->statistics().unroutable;
      return std::make_tuple(received, unroutable, run.digest());
    };
    en::Ledger l1(16, 2, 0), l4(16, 2, 0);
    const auto [received, unroutable, digest] = run_with({}, 1, l1);
    bool ok = true;
    for (int n = 0; n < 16; n++) {
      const bool is_dest = std::find(dests.begin(), dests.end(), n) != dests.end();
      ok = ok && received[static_cast<std::size_t>(n)] == (is_dest ? 50u : 0u);
    }
    s.require("50 packets multicast by tables written from the tree: 50 copies at each of 5 destinations, none elsewhere", ok);
    s.check("the link energy counted against the tree's " + std::to_string(ic::tree_links(tree)) + " links × 50 × 32 bits × 1 mm, relative", l1.total(1) / (ic::tree_links(tree) * 50.0 * 32 * 1.0) - 1, 1e-15);
    s.require("a packet with a key no table holds is counted unroutable", unroutable == 1);
    std::vector<std::uint32_t> part(16);
    for (int n = 0; n < 16; n++) part[static_cast<std::size_t>(n)] = static_cast<std::uint32_t>(m.x(n) / 2 + 2 * (m.y(n) / 2));
    const auto [received4, unroutable4, digest4] = run_with(part, 4, l4);
    s.require("the same traffic in four logical processes (quadrants) on four threads: the same digest and counts", digest4 == digest && received4 == received && l4.total(1) == l1.total(1));
  }

  return s.done();
}
