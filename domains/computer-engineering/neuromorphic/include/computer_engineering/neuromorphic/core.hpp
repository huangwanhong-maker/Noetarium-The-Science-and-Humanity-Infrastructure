// A core's arithmetic: its neurons' state and accumulator rings, a step's update and a delivery's accumulation, bit for bit, with
// the actions each performs counted in an energy ledger. The functional machine (L1) and the machine of transactions (L2) both
// hold their cores' state in this class: they differ in when and in what order updates and deliveries happen, never in what one
// does, so that what the comparison of the two levels tests is the timing, the network and the barrier.
//
// THE STEP (timestep semantics, the design's §4.1). At the update of step t each neuron i reads and clears slot t mod D of its
// ring, adds its drive (K external spikes of weight w, K drawn from the counter-based generator keyed by the neuron's key and t),
// runs the neuron program on its state, its profile's params and that input, and writes its state back; a spike is sent under
// its key. A spike of step s reaching a synapse of delay d adds the synapse's weight into slot (s + d) mod D of its target, by
// the accumulator's overflow rule, before the update of step s + d. Since 1 ≤ d ≤ D − 1, that slot is never the one being read
// during step s + 1's update, so deliveries may proceed while a core updates. A delivery that reaches a core after it has begun
// the update of step s + d is LATE: its weight is lost and counted (a functional fault, which a machine whose barrier waits for
// quiescence never commits, and one whose tick comes too soon does).
//
// Wrapping addition makes accumulation order-free, so the input of every update is the same whatever order deliveries came in;
// with saturating accumulators that holds only while none saturates, so saturations are counted apart from the program's own.

#pragma once

#include <computer_engineering/arithmetic/random.hpp>
#include <computer_engineering/energy/energy.hpp>
#include <computer_engineering/neuromorphic/image.hpp>
#include <computer_engineering/neuromorphic/program.hpp>

#include <array>
#include <cstdint>
#include <memory>
#include <vector>

namespace computer_engineering::neuromorphic {

// The actions and power states a machine's ledger counts, as indices into its vocabulary.
struct Actions {
  std::size_t neuron_update = 0, state_read = 0, state_write = 0, accumulator_read = 0, drive_draw = 0, spike = 0, axon_lookup = 0,
              synapse_read = 0, synop = 0, router_flit = 0, link_bit_mm = 0, barrier_message = 0;
  std::array<std::size_t, 8> np{};
  std::size_t core_on = 0, core_busy = 0, router_on = 0;
};

inline Actions name_actions(energy::Vocabulary& v) {
  Actions a;
  a.neuron_update = v.action("neuron update");
  a.state_read = v.action("state word read");
  a.state_write = v.action("state word write");
  a.accumulator_read = v.action("accumulator read");
  a.drive_draw = v.action("drive draw");
  a.spike = v.action("spike sent");
  a.axon_lookup = v.action("axon lookup");
  a.synapse_read = v.action("synapse word read");
  a.synop = v.action("synop");
  a.router_flit = v.action("router flit");
  a.link_bit_mm = v.action("link bit-mm");
  a.barrier_message = v.action("barrier message");
  for (std::size_t k = 0; k < 8; k++) a.np[k] = v.action(Cost::actions[k]);
  a.core_on = v.state("core on");
  a.core_busy = v.state("core busy");
  a.router_on = v.state("router on");
  return a;
}

namespace detail_core {
inline std::uint64_t stream_seed(std::uint64_t seed, std::uint64_t which) { return ar::splitmix_finaliser(seed ^ (0x9e3779b97f4a7c15ULL * (which + 1))); }
}  // namespace detail_core

// The machine's draws for one neuron's execution at one step: counter-based, keyed by its key and the step.
struct KeyedDraws final : Draws {
  std::uint64_t seed = 0, key = 0, base = 0;
  std::uint32_t k = 0;
  std::uint64_t next() override { return ar::counter_bits(seed, key, base + k++); }
};

class CoreState {
 public:
  CoreState(const Image& im, const Program& program, std::size_t index, energy::Ledger* ledger, const Actions& actions)
      : im_(im), core_(im.cores[index]), program_(program), interp_(program), index_(index), ledger_(ledger), act_(actions) {
    state_regs_ = program.of(Role::state);
    param_regs_ = program.of(Role::param);
    input_reg_ = program.of(Role::input).at(0);
    state_ = core_.state;
    acc_.assign(static_cast<std::size_t>(core_.neurons) * static_cast<std::size_t>(im.delays), 0);
    values_.assign(program.registers().size(), 0);
    drive_seed_ = detail_core::stream_seed(im.seed, 1);
    draws_.seed = detail_core::stream_seed(im.seed, 2);
  }

  std::uint32_t neurons() const { return core_.neurons; }
  const CoreImage& image() const { return core_; }
  std::int64_t last_update() const { return last_update_; }
  const ar::Flags& program_flags() const { return program_flags_; }
  const ar::Flags& accumulator_flags() const { return accumulator_flags_; }
  std::uint64_t late() const { return late_; }
  std::uint64_t misdelivered() const { return misdelivered_; }
  const std::vector<std::int64_t>& state() const { return state_; }

  // The update of step t: the local indices of the neurons that spiked, in order.
  void update(std::uint32_t t, std::vector<std::uint32_t>& spiking) {
    spiking.clear();
    last_update_ = t;
    const std::size_t D = static_cast<std::size_t>(im_.delays), slot = t % D, S = state_regs_.size();
    const auto counts = program_.cost().counts();
    for (std::uint32_t i = 0; i < core_.neurons; i++) {
      std::int64_t& cell = acc_[i * D + slot];
      ar::Wide input = cell;
      cell = 0;
      const std::int32_t d = core_.drive[i];
      if (d >= 0) {
        const auto& drv = im_.drives[static_cast<std::size_t>(d)];
        const std::uint64_t u = ar::counter_bits(drive_seed_, core_.key[i], t) >> 32;
        std::uint64_t k = 0;
        while (k < drv.thresholds.size() && u >= drv.thresholds[k]) k++;
        input += static_cast<ar::Wide>(k) * drv.weight;
        count(act_.drive_draw, 1);
      }
      const std::int64_t in = ar::fit(input, im_.accumulator, im_.accumulate, accumulator_flags_);
      for (std::size_t j = 0; j < S; j++) values_[static_cast<std::size_t>(state_regs_[j])] = state_[i * S + j];
      const auto& prof = im_.profiles[core_.profile[i]];
      for (std::size_t j = 0; j < param_regs_.size(); j++) values_[static_cast<std::size_t>(param_regs_[j])] = prof[j];
      values_[static_cast<std::size_t>(input_reg_)] = in;
      draws_.key = core_.key[i], draws_.base = static_cast<std::uint64_t>(t) * 64, draws_.k = 0;
      const bool spike = interp_.run(values_, &draws_, program_flags_);
      for (std::size_t j = 0; j < S; j++) state_[i * S + j] = values_[static_cast<std::size_t>(state_regs_[j])];
      if (spike) spiking.push_back(i);
    }
    const double n = core_.neurons;
    count(act_.neuron_update, n);
    count(act_.accumulator_read, n);
    count(act_.state_read, n * static_cast<double>(S));
    count(act_.state_write, n * static_cast<double>(S));
    for (std::size_t k = 0; k < 8; k++)
      if (counts[k]) count(act_.np[k], n * counts[k]);
    std::uint64_t sent = 0;
    for (auto i : spiking) sent += core_.deliveries[i] > 0;
    count(act_.spike, static_cast<double>(sent));
  }

  // The length of the row a key reaches here (0 when this core holds none).
  std::uint32_t row_length(std::uint32_t key) const {
    const auto it = core_.axons.find(key);
    return it == core_.axons.end() ? 0 : it->second.length;
  }

  // A delivery of the spike sent under `key` at step s: its row's weights accumulated, or counted late when this core has begun
  // the update of the step it was meant for. Returns false when the core holds no row for the key.
  bool deliver(std::uint32_t key, std::uint32_t s) {
    const auto it = core_.axons.find(key);
    count(act_.axon_lookup, 1);
    if (it == core_.axons.end()) {
      misdelivered_++;
      return false;
    }
    const std::size_t D = static_cast<std::size_t>(im_.delays);
    const Row r = it->second;
    for (std::uint32_t k = 0; k < r.length; k++) {
      const Synapse& y = core_.synapses[r.start + k];
      const std::int64_t target_step = static_cast<std::int64_t>(s) + y.delay;
      if (target_step <= last_update_) {
        late_++;
        continue;
      }
      std::int64_t& cell = acc_[y.target * D + static_cast<std::size_t>(target_step % static_cast<std::int64_t>(D))];
      cell = ar::fit(static_cast<ar::Wide>(cell) + y.weight * (static_cast<ar::Wide>(1) << (im_.accumulator.fraction - im_.weight.fraction)), im_.accumulator, im_.accumulate, accumulator_flags_);
    }
    count(act_.synapse_read, r.length);
    count(act_.synop, r.length);
    return true;
  }

 private:
  void count(std::size_t action, double n) {
    if (ledger_ && n != 0) ledger_->add(index_, action, n);
  }

  const Image& im_;
  const CoreImage& core_;
  const Program& program_;
  Interpreter interp_;
  std::size_t index_;
  energy::Ledger* ledger_;
  Actions act_;
  std::vector<int> state_regs_, param_regs_;
  int input_reg_ = -1;
  std::vector<std::int64_t> state_, acc_, values_;
  std::uint64_t drive_seed_ = 0;
  KeyedDraws draws_;
  std::int64_t last_update_ = -1;
  ar::Flags program_flags_, accumulator_flags_;
  std::uint64_t late_ = 0, misdelivered_ = 0;
};

// What a run of a machine gives, at either level.
struct Run {
  std::vector<std::pair<std::uint32_t, std::uint32_t>> spikes;  // (step, key), sorted
  energy::Vocabulary vocabulary;
  energy::Ledger ledger;
  Actions actions;
  std::uint64_t program_overflows = 0, accumulator_overflows = 0, late = 0, misdelivered = 0;
  // L2 only
  std::vector<std::int64_t> ticks;    // when each step's tick was issued (ticks of simulated time)
  std::vector<int> critical;          // per step, the core whose report completed its barrier (−1 when the tick is periodic)
  std::int64_t end = -1;              // when the last step was complete everywhere
  bool complete = true;               // whether every step completed
  std::uint64_t events = 0, windows = 0, lagging = 0, unroutable = 0;
  double seconds_per_tick = 1e-12;
  std::size_t components = 0, routers_from = 0, controller = 0;  // the ledger's components: cores, then routers, then the controller
};

// The ledger's components for an image: cores 0 … N − 1, routers N … 2N − 1, the controller 2N.
inline Run start_run(const Image& im) {
  Run r;
  r.actions = name_actions(r.vocabulary);
  const std::size_t n = im.cores.size();
  r.components = 2 * n + 1;
  r.routers_from = n;
  r.controller = 2 * n;
  r.ledger = energy::Ledger(r.components, r.vocabulary.actions().size(), r.vocabulary.states().size());
  return r;
}

// The machine at the level of arithmetic (L1): untimed, step after step, every delivery made before the next update, in the
// order of the spikes (core, then neuron) and of the receiving cores. The reference for every lower level.
inline Run run_functional(const Image& im, std::uint32_t steps) {
  admit(im);
  const Program program = Program::read(im.program);
  Run run = start_run(im);
  std::vector<std::unique_ptr<CoreState>> cores;
  for (std::size_t c = 0; c < im.cores.size(); c++) cores.push_back(std::make_unique<CoreState>(im, program, c, &run.ledger, run.actions));
  std::unordered_map<std::uint32_t, std::vector<int>> receivers;
  for (std::size_t c = 0; c < im.cores.size(); c++)
    for (const auto& [key, row] : im.cores[c].axons) receivers[key].push_back(static_cast<int>(c));
  for (auto& [key, list] : receivers) std::sort(list.begin(), list.end());
  std::vector<std::uint32_t> spiking;
  std::vector<std::pair<int, std::uint32_t>> fired;
  for (std::uint32_t t = 0; t < steps; t++) {
    fired.clear();
    for (std::size_t c = 0; c < cores.size(); c++) {
      cores[c]->update(t, spiking);
      for (auto i : spiking) fired.emplace_back(static_cast<int>(c), i);
    }
    for (const auto& [c, i] : fired) {
      const std::uint32_t key = im.cores[static_cast<std::size_t>(c)].key[i];
      run.spikes.emplace_back(t, key);
      const auto it = receivers.find(key);
      if (it == receivers.end()) continue;
      for (int dest : it->second) cores[static_cast<std::size_t>(dest)]->deliver(key, t);
    }
  }
  for (const auto& c : cores) {
    run.program_overflows += c->program_flags().total();
    run.accumulator_overflows += c->accumulator_flags().total();
    run.late += c->late();
    run.misdelivered += c->misdelivered();
  }
  std::sort(run.spikes.begin(), run.spikes.end());
  return run;
}

}  // namespace computer_engineering::neuromorphic
