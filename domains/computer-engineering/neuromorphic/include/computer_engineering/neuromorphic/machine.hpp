// The machine at the level of transactions (L2): cores, routers and a barrier controller as components of calx's discrete-event
// kernel, exchanging packets with latencies and service times, every action counted in the energy ledger.
//
// A CORE has one engine, shared by its two kinds of work in the order they come (first in, first out):
//
//   - a delivery (a spike packet arriving from its router) holds the engine for an axon lookup and one synaptic operation per word
//     of its row, and is accumulated as CoreState says;
//   - an update (on the controller's tick) holds it for a fixed phase and one update time per neuron; the spike of neuron i is
//     sent at the end of i's update, under its key, when it reaches any core; when the update ends the core reports DONE with the
//     number of deliveries its spikes will make.
//
// Whenever its engine falls idle having processed deliveries it has not reported, it reports IDLE with the number processed so
// far. Reports and ticks travel on a control network (a tree, abstracted to a latency each way), and each is a barrier message
// in the ledger.
//
// THE BARRIER. In QUIESCENT mode the controller issues the tick of step t + 1 when every core has reported DONE for step t and the
// deliveries reported processed equal the deliveries announced: then every spike of step t has been accumulated everywhere, no
// delivery can be late, and the spikes are those of the functional machine, step for step (P5, checked). It is a counting
// termination detector: the counts are cumulative and each core's reports arrive in order, so the sums can meet only when all is
// done. In PERIODIC mode the controller ticks every period whatever has happened, as a machine with a global clock does; a period
// shorter than the slowest step makes deliveries late, and the run says how many weights were lost and how many updates began
// after their tick.
//
// Ticks of simulated time are picoseconds unless the parameters say otherwise.

#pragma once

#include <computer_engineering/interconnect/router.hpp>
#include <computer_engineering/neuromorphic/core.hpp>

#include <calx/simulation/simulation.hpp>

#include <memory>
#include <queue>
#include <vector>

namespace computer_engineering::neuromorphic {

namespace sim = calx::simulation;
using interconnect::Packet;

enum class Barrier { quiescent, periodic };

struct CoreTiming {
  sim::Time axon_lookup = 2000;  // per delivery
  sim::Time synop = 1000;        // per word of a row
  sim::Time update = 4000;       // per neuron
  sim::Time phase = 10000;       // per update, fixed (≥ 1)
};

struct MachineParams {
  interconnect::RouterParams router;
  CoreTiming core;
  sim::Time edge = 1000;      // core ↔ its router
  sim::Time control = 10000;  // core ↔ controller, each way
  Barrier barrier = Barrier::quiescent;
  sim::Time period = 1000000;  // the tick's period in periodic mode
  double seconds_per_tick = 1e-12;
};

enum PacketKind : std::uint8_t { spike_packet = 0, tick_packet = 1, done_packet = 2, idle_packet = 3 };

class CoreModel : public sim::Component<Packet> {
 public:
  CoreModel(std::unique_ptr<CoreState> state, const MachineParams& p, energy::Ledger* ledger, const Actions& a, std::size_t component)
      : core_(std::move(state)), p_(p), ledger_(ledger), act_(a), component_(component) {}

  CoreState& state() { return *core_; }
  sim::Time busy() const { return busy_; }
  std::uint64_t lagging() const { return lagging_; }
  const std::vector<std::pair<std::uint32_t, std::uint32_t>>& spikes() const { return spikes_; }

  void step(sim::Context<Packet>& ctx, std::span<const sim::Input<Packet>> inputs, bool internal) override {
    const sim::Time now = ctx.now();
    if (internal) {
      while (!out_.empty() && out_.top().time == now) {
        Out o = out_.top();
        out_.pop();
        if (o.check) {
          if (engine_free_ <= now && processed_ > reported_) report(ctx, idle_packet, processed_, 0);
        } else {
          ctx.send(o.port, o.packet);
        }
      }
    }
    // Deliveries first: a spike arriving with the tick is in time.
    for (const auto& in : inputs) {
      if (in.port != 0) continue;
      const Packet& pk = in.payload;
      const std::uint32_t len = core_->row_length(pk.key);
      const bool ok = core_->deliver(pk.key, pk.step);
      const sim::Time start = std::max(now, engine_free_);
      const sim::Time done = start + p_.core.axon_lookup + static_cast<sim::Time>(len) * p_.core.synop;
      busy_ += done - start;
      engine_free_ = done;
      if (ok) processed_++;
      later(done, 0, Packet{}, true);
    }
    for (const auto& in : inputs) {
      if (in.port != 1 || in.payload.kind != tick_packet) continue;
      const std::uint32_t t = in.payload.step;
      const sim::Time start = std::max(now, engine_free_);
      if (start > now) lagging_++;
      core_->update(t, spiking_);
      std::uint64_t expected = 0;
      for (auto i : spiking_) {
        spikes_.emplace_back(t, core_->image().key[i]);
        const auto deliveries = core_->image().deliveries[i];
        if (deliveries == 0) continue;
        expected += deliveries;
        Packet pk;
        pk.kind = spike_packet;
        pk.key = core_->image().key[i];
        pk.step = t;
        later(start + p_.core.phase + static_cast<sim::Time>(i + 1) * p_.core.update, 0, pk, false);
      }
      const sim::Time done = start + p_.core.phase + static_cast<sim::Time>(core_->neurons()) * p_.core.update;
      busy_ += done - start;
      engine_free_ = done;
      Packet d;
      d.kind = done_packet;
      d.step = t;
      d.data = expected;
      later(done, 1, d, false);
      later(done, 0, Packet{}, true);  // deliveries that waited behind the update are reported when it ends
      if (ledger_) ledger_->add(component_, act_.barrier_message, 1);
    }
    if (out_.empty()) {
      ctx.passivate();
    } else if (out_.top().time != ctx.scheduled()) {
      ctx.wake_at(out_.top().time);
    }
  }

 private:
  struct Out {
    sim::Time time;
    std::uint64_t seq;
    sim::Port port;
    Packet packet;
    bool check;
  };
  struct Later {
    bool operator()(const Out& a, const Out& b) const { return a.time != b.time ? a.time > b.time : a.seq > b.seq; }
  };

  void later(sim::Time t, sim::Port port, const Packet& pk, bool check) { out_.push(Out{t, seq_++, port, pk, check}); }

  void report(sim::Context<Packet>& ctx, PacketKind kind, std::uint64_t data, std::uint32_t step) {
    Packet pk;
    pk.kind = kind;
    pk.data = data;
    pk.step = step;
    ctx.send(1, pk);
    reported_ = data;
    if (ledger_) ledger_->add(component_, act_.barrier_message, 1);
  }

  std::unique_ptr<CoreState> core_;
  MachineParams p_;
  energy::Ledger* ledger_;
  Actions act_;
  std::size_t component_;
  std::priority_queue<Out, std::vector<Out>, Later> out_;
  std::uint64_t seq_ = 0;
  sim::Time engine_free_ = 0, busy_ = 0;
  std::uint64_t processed_ = 0, reported_ = 0, lagging_ = 0;
  std::vector<std::uint32_t> spiking_;
  std::vector<std::pair<std::uint32_t, std::uint32_t>> spikes_;
};

class Controller : public sim::Component<Packet> {
 public:
  Controller(std::size_t cores, std::uint32_t steps, const MachineParams& p, energy::Ledger* ledger, const Actions& a, std::size_t component)
      : n_(cores), steps_(steps), p_(p), ledger_(ledger), act_(a), component_(component), processed_(cores, 0), done_(cores, -1) {}

  const std::vector<std::int64_t>& ticks() const { return ticks_; }
  const std::vector<int>& critical() const { return critical_; }
  sim::Time end() const { return end_; }
  bool finished() const { return finished_; }

  void initialise(sim::Context<Packet>& ctx) override {
    if (steps_ == 0) {
      finished_ = true, end_ = 0;
      return;
    }
    tick(ctx, 0);
    if (p_.barrier == Barrier::periodic && steps_ > 1) ctx.wake_at(p_.period);
  }

  void step(sim::Context<Packet>& ctx, std::span<const sim::Input<Packet>> inputs, bool internal) override {
    const sim::Time now = ctx.now();
    int last = -1;
    for (const auto& in : inputs) {
      const int c = static_cast<int>(in.port);
      const Packet& pk = in.payload;
      if (pk.kind == done_packet) {
        done_[static_cast<std::size_t>(c)] = pk.step;
        expected_ += pk.data;
        if (static_cast<std::int64_t>(pk.step) == done_step_) dones_++;
      } else if (pk.kind == idle_packet) {
        processed_sum_ += pk.data - processed_[static_cast<std::size_t>(c)];
        processed_[static_cast<std::size_t>(c)] = pk.data;
      }
      last = c;
    }
    if (p_.barrier == Barrier::periodic && internal) {
      const auto t = static_cast<std::uint32_t>(ticks_.size());
      if (t < steps_) tick(ctx, t);
      if (t + 1 < steps_) ctx.wake_at(now + p_.period);
    }
    // A step is complete everywhere when every core has reported it done and every delivery announced has been processed.
    while (!finished_ && dones_ == n_ && processed_sum_ == expected_) {
      if (p_.barrier == Barrier::quiescent) critical_.push_back(last);
      if (done_step_ + 1 >= static_cast<std::int64_t>(steps_)) {
        finished_ = true;
        end_ = now;
        break;
      }
      done_step_++;
      dones_ = 0;
      for (std::size_t c = 0; c < n_; c++)
        if (done_[c] >= done_step_) dones_++;
      if (p_.barrier == Barrier::quiescent) tick(ctx, static_cast<std::uint32_t>(done_step_));
    }
  }

 private:
  void tick(sim::Context<Packet>& ctx, std::uint32_t t) {
    Packet pk;
    pk.kind = tick_packet;
    pk.step = t;
    ctx.send(0, pk);
    ticks_.push_back(ctx.now());
    if (ledger_) ledger_->add(component_, act_.barrier_message, static_cast<double>(n_));
  }

  std::size_t n_;
  std::uint32_t steps_;
  MachineParams p_;
  energy::Ledger* ledger_;
  Actions act_;
  std::size_t component_;
  std::vector<std::uint64_t> processed_;
  std::vector<std::int64_t> done_;
  std::uint64_t processed_sum_ = 0, expected_ = 0;
  std::size_t dones_ = 0;
  std::int64_t done_step_ = 0;
  std::vector<std::int64_t> ticks_;
  std::vector<int> critical_;
  sim::Time end_ = -1;
  bool finished_ = false;
};

// A machine assembled for an image: routers 0 … N − 1, cores N … 2N − 1, the controller 2N, as the kernel's components.
struct Assembly {
  std::unique_ptr<sim::Model<Packet>> model;
  interconnect::Fabric fabric;
  std::vector<CoreModel*> cores;
  Controller* controller = nullptr;
  std::unique_ptr<Program> program;
};

inline Assembly assemble(const Image& im, std::uint32_t steps, const MachineParams& p, Run& run) {
  admit(im);
  Assembly a;
  a.model = std::make_unique<sim::Model<Packet>>();
  a.program = std::make_unique<Program>(Program::read(im.program));
  const auto mesh = im.mesh();
  const std::size_t n = im.cores.size();
  std::vector<std::size_t> router_component(n);
  for (std::size_t i = 0; i < n; i++) router_component[i] = run.routers_from + i;
  a.fabric = interconnect::build_fabric(*a.model, mesh, p.router, &im.tables, &run.ledger, router_component, run.actions.router_flit, run.actions.link_bit_mm);
  std::vector<sim::Id> core_ids;
  for (std::size_t c = 0; c < n; c++) {
    auto core = std::make_unique<CoreModel>(std::make_unique<CoreState>(im, *a.program, c, &run.ledger, run.actions), p, &run.ledger, run.actions, c);
    a.cores.push_back(core.get());
    core_ids.push_back(a.model->add(std::move(core), "core " + std::to_string(mesh.x(static_cast<int>(c))) + "," + std::to_string(mesh.y(static_cast<int>(c)))));
  }
  auto ctl = std::make_unique<Controller>(n, steps, p, &run.ledger, run.actions, run.controller);
  a.controller = ctl.get();
  const sim::Id ctl_id = a.model->add(std::move(ctl), "controller");
  for (std::size_t c = 0; c < n; c++) {
    a.model->connect(core_ids[c], 0, a.fabric.routers[c], interconnect::local, p.edge);
    a.model->connect(a.fabric.routers[c], interconnect::local, core_ids[c], 0, p.edge);
    a.model->connect(core_ids[c], 1, ctl_id, static_cast<sim::Port>(c), p.control);
    a.model->connect(ctl_id, 0, core_ids[c], 1, p.control);
  }
  return a;
}

// A partition of an assembly's components into logical processes by bands of rows of the mesh (a core with its router), the
// controller with the first.
inline std::vector<std::uint32_t> partition_by_rows(const Image& im, std::uint32_t processes) {
  const std::size_t n = im.cores.size();
  std::vector<std::uint32_t> part(2 * n + 1, 0);
  const auto mesh = im.mesh();
  for (std::size_t c = 0; c < n; c++) {
    const auto lp = static_cast<std::uint32_t>(static_cast<std::uint64_t>(mesh.y(static_cast<int>(c))) * processes / static_cast<std::uint64_t>(im.height));
    part[c] = part[n + c] = lp;
  }
  return part;
}

// The machine at the level of transactions: `steps` steps of the image, in the logical processes and threads given.
inline Run run_transactions(const Image& im, std::uint32_t steps, const MachineParams& p, const std::vector<std::uint32_t>& partition = {}, std::size_t threads = 1,
                            sim::Time horizon = sim::never / 4) {
  Run run = start_run(im);
  run.seconds_per_tick = p.seconds_per_tick;
  auto a = assemble(im, steps, p, run);
  sim::Simulation<Packet> s(*a.model, partition, threads);
  s.run_until(horizon);
  const auto& stats = s.statistics();
  run.events = stats.transitions;
  run.windows = stats.windows;
  run.ticks = a.controller->ticks();
  run.critical = a.controller->critical();
  run.complete = a.controller->finished();
  run.end = a.controller->end();
  const double end_s = static_cast<double>(std::max<sim::Time>(run.end, 0)) * p.seconds_per_tick;
  for (std::size_t c = 0; c < a.cores.size(); c++) {
    auto& st = a.cores[c]->state();
    run.program_overflows += st.program_flags().total();
    run.accumulator_overflows += st.accumulator_flags().total();
    run.late += st.late();
    run.misdelivered += st.misdelivered();
    run.lagging += a.cores[c]->lagging();
    run.spikes.insert(run.spikes.end(), a.cores[c]->spikes().begin(), a.cores[c]->spikes().end());
    run.ledger.reside(c, run.actions.core_on, end_s);
    run.ledger.reside(c, run.actions.core_busy, static_cast<double>(a.cores[c]->busy()) * p.seconds_per_tick);
    run.ledger.reside(run.routers_from + c, run.actions.router_on, end_s);
  }
  for (auto* r : a.fabric.router) run.unroutable += r->statistics().unroutable;
  std::sort(run.spikes.begin(), run.spikes.end());
  return run;
}

}  // namespace computer_engineering::neuromorphic
